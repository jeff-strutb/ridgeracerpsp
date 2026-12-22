#!/usr/bin/env python3
"""Replace address placeholders (f_XXXXXX, D_XXXXXX) whose address has a proven C++ name.

    rename_calls.py FILE ...      rewrite these sources in place

The name is the function's own tag name when the address has several. In the code a free function
gets its own name (AllocFrameData), a member called through a class its method name (Step), a member
called as a plain function a readable one (CamTVStep, Huffman_ctor; the plain C name the address
has already, when it has one). Tags and __asm__ labels get the mangled name.

Each placeholder is tried in up to three ways, and the first that holds is kept:
  known  the file declares the function under its real name already: that declaration is used and
         the placeholder's own one goes;
  plain  only the name changes, where the declaration then gives the right symbol by itself;
  label  the declaration also gets __asm__("symbol") (a definition without one gets one before it).
A way holds when every function keeps its status and the file refers to the same addresses as
before. All placeholders are tried together; when that fails the set is halved until the names at
fault are found, and only those stay as they were. The compiler hashes the names of globals, so a
new name alone can change the code.

The work is done on a hidden copy beside the file (one run per file at a time). The file is written
once at the end, and not at all if it was edited meanwhile. A second run finds only what the first
one left.
rename_refs.py uses the same code for plain C names.
"""
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, 'tools'), os.path.join(ROOT, 'tools', 'analysis')]
import grade  # noqa: E402
import names as namesmod  # noqa: E402

PH = re.compile(r'\b[fD]_[0-9a-f]{6}\b')
SKIP = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'', re.S)
DECL = re.compile(r'(?<=[;{}:\n])\s*(?P<type>(?:[A-Za-z_][\w:]*(?:<[^<>;(){}]*>)?[\s*&]+)+)(?P<cls>(?:\w+::)*)'
                  r'(?P<name>\w+)\s*(?:\([^(){};]*(?:\([^()]*\)[^(){};]*)*\)|(?:\[\w*\])+)?'
                  r'(?P<qual>(?:\s*\bconst\b|\s*\bthrow\s*\(\s*\))*)\s*(?P<asm>(?:__asm__|asm)\s*\(\s*\))?\s*(?P<end>[;,{=])')
NOTYPE = {'return', 'else', 'new', 'delete', 'case', 'goto', 'throw', 'typedef', 'using', 'do', 'struct', 'class'}


# ------------------------------------------------------------------ names

def plain_names():
    """{address: name} for addresses with exactly one plain, non-placeholder identifier."""
    by = {}
    for n, a in namesmod.names(grade.retail()['p']).items():
        if re.fullmatch(r'[A-Za-z_]\w*', n) and not PH.fullmatch(n) \
                and not n.startswith(('_Z', '_GLOBAL_', '__static')):
            by.setdefault(a, set()).add(n)
    return {a: next(iter(s)) for a, s in by.items() if len(s) == 1}


def readable(cpp, sym, plain):
    """(name as a plain function, name as a method, name for a comment) of a demangled name."""
    kind = re.match(r'(typeinfo name|typeinfo|vtable) for ', cpp)
    cpp = cpp[kind.end():] if kind else cpp
    while re.search(r'<[^<>]*>', cpp):
        cpp = re.sub(r'<[^<>]*>', '', cpp)
    doc = cpp.split('(')[0]
    if doc.startswith('operator '):
        n = 'Operator' + doc[9:].replace('[]', ' array').title().replace(' ', '')
        return n, n, doc
    outer, cls, f = ['', '', *doc.split('::')][-3:]
    short = re.sub(r'^C(?=[A-Z])', '', cls)
    if short in ('Init', 'Interface'):  # says nothing without the name around it
        short = outer + short
    if kind:
        n = re.sub(r'^C(?=[A-Z])', '', f) + '_' + kind[1].replace(' ', '_')
        return n, n, f'{kind[1]} of {doc}'
    if f.strip('~') == cls:
        base = '_base' if re.search(r'[CD]2E', sym) else ''
        f = n = short + base + ('_dtor' if f[0] == '~' else '_ctor')
    elif sym.startswith('_ZN') and outer + cls != 'std':
        n = short + f
    else:  # not a member
        n = f
    return plain or n, f, doc


def cpp_names():
    """{placeholder: (plain function's name, method's name, name for a comment, symbol)}"""
    by, tags = {}, {}
    for n, a in namesmod.names(grade.retail()['p']).items():
        if n.startswith('_Z') and grade.named_addr(n) is None:
            by.setdefault(a, set()).add(n)
    for path in glob.glob(os.path.join(ROOT, 'src', '**', '*.c*'), recursive=True):
        for a, n in namesmod.TAG_RE.findall(open(path, encoding='latin-1').read()):
            tags.setdefault(int(a, 16), set()).add(n)
    sym = {}
    for a, s in by.items():
        own = s & tags.get(a, set())
        # a tag may be cut short: the full name, when the lists have it, is the same function
        s = {max((m for m in s if m.startswith(n)), key=len) for n in own} or s
        s = {n for n in s if not re.search(r'\dElem\d', n)} or s  # a class known by its size only
        if len(s) == 1:
            sym[a] = s.pop()
    text = '\n'.join(n if re.search(r'E[\w]+$|^_Z(?!N)', n) else n + 'Ev' for n in sym.values())
    cpp = subprocess.run(['c++filt'], input=text, capture_output=True, text=True, check=True).stdout.split('\n')
    plain, out = plain_names(), {}
    for (a, s), c in zip(sym.items(), cpp):
        if not c.startswith('_Z'):
            free, method, doc = readable(c, s, plain.get(a))
            for p in 'fD':
                out[f'{p}_{a:06x}'] = (free, method, doc, s)
    return out


# ------------------------------------------------------------------ one source

class Source:
    def __init__(self, text, names):
        self.text, self.names = text, names
        self.code = SKIP.sub(lambda m: re.sub(r'[^\n]', ' ', m[0]), text)
        self.scopes, heads = [], []  # (start, end, is it a class body) of every block
        for m in re.finditer(r'[{}]', self.code):
            if m[0] == '{':
                head = re.split(r'[;{}]', self.code[max(0, m.start() - 400):m.start()])[-1]
                heads.append((m.start(), bool(re.search(r'\b(struct|class|union)\s+\w[^()]*$', head))))
            elif heads:
                a, is_class = heads.pop()
                self.scopes.append((a, m.start(), is_class))
        self.decls = {}
        for m in DECL.finditer(self.code):
            if not NOTYPE & set(re.findall(r'\w+', m['type'])):
                self.decls.setdefault(m['name'], []).append(m)
        self.labels = {}  # symbol -> name declared for it
        for n, ds in self.decls.items():
            for m in ds:
                if m['asm'] and not self.member(m):
                    self.labels.setdefault(self.label(m), n)
        self.items = sorted({m[0] for m in PH.finditer(text)} & set(names))

    def label(self, m):
        return m['asm'] and re.search(r'"(\w+)"', self.text[m.start('asm'):m.end('asm')])[1]

    def member(self, m):
        """Is this declaration in a class body, or a method's definition?"""
        at = m.start('type')
        around = max((x for x in self.scopes if x[0] < at < x[1]), default=(0, 0, False))  # the innermost
        return bool(m['cls'] or around[2])

    def known(self, ph):
        """The name under which the file declares ph's function already, or None."""
        free, _, _, sym = self.names[ph]
        n = self.labels.get(sym)
        if n and not PH.fullmatch(n):
            return n
        ok = any(not self.member(m) and self.label(m) in (None, sym) for m in self.decls.get(free, []))
        return free if ok else None

    def refuse(self, ph):
        """Why ph cannot be renamed at all, or None."""
        free = self.names[ph][0]
        if re.search(r'\b(struct|class)\s+%s\b' % ph, self.code):
            return "it is a type's name here"
        if free not in self.decls and re.search(r'\b%s\b' % free, self.code) \
                and re.search(r'(?<![.>:])\b%s\b' % ph, self.code):
            return f'the file uses {free} for something else'
        return None

    def can(self, ph, way):
        ds = self.decls.get(ph, [])
        return way != 'known' or (self.known(ph) and all(m['end'] == ';' and not self.member(m) for m in ds))

    def rewrite(self, ways):
        """The text with the placeholders of ways {placeholder: way} replaced."""
        edits = []
        for ph, way in ways.items():
            free, method, doc, sym = self.names[ph]
            if way == 'known':
                free = self.known(ph)
            ds = self.decls.get(ph, [])
            inside = [self.member(m) for m in ds]
            bare = method if ds and all(inside) else free
            gone = []
            for m, mem in zip(ds, inside):
                a, b = m.start('type'), m.end('end')
                if way == 'known':
                    line = self.text.rfind('\n', 0, a) + 1, (self.text + '\n').index('\n', b)
                    if self.text[line[0]:line[1]].strip() == self.text[a:b].strip():
                        a, b = line[0], line[1] + 1
                    a = a if not self.text[a:].startswith('"C"') else self.text.rindex('extern', 0, a)
                    gone.append((a, b))
                    edits.append((a, b, ''))
                elif way == 'label' and not m['asm'] and m['end'] in ';,':
                    edits.append((m.end('qual'), m.end('qual'), f' __asm__("{sym}")'))
                elif way == 'label' and m['end'] == '{' and not mem and all(d['end'] == '{' for d in ds):
                    head = re.sub(r'\b%s\b' % ph, free, self.text[a:m.end('qual')])
                    edits.append((a, a, f'{head} __asm__("{sym}");\n'))
            for m in re.finditer(r'(@(?:implements|draft)\s+0x\w+\s+us\s+)\w*%s\w*|\b%s\b' % (ph, ph), self.text):
                a, b = m.span()
                if any(x <= a < y for x, y in gone):
                    continue
                if m[1]:
                    edits.append((m.end(1), b, sym))
                elif self.code[a] != ' ':  # code
                    before = self.code[:a][-40:].rstrip()
                    is_member = before.endswith(('.', '->', '::')) or any(
                        mem and d.start('name') == a for d, mem in zip(ds, inside))
                    edits.append((a, b, method if is_member else bare))
                elif re.search(r'"[^"\n]*$', self.text[:a][-200:]) and '"' in self.text[b:b + 200].split('\n')[0]:
                    edits.append((a, b, sym))  # a string: an assembler name
                else:
                    edits.append((a, b, bare if re.search(r'\b%s\b' % ph, self.code) else doc))
        out, at = [], 0
        for a, b, s in sorted(edits):
            out += [self.text[at:a], s]
            at = b
        return ''.join(out) + self.text[at:]


# ------------------------------------------------------------------ trying

def state(path, text):
    """({(address, kind): status}, addresses and names outside the file, symbols), or the
    compiler's messages when it does not compile. A compile host that fails is no verdict."""
    open(path, 'w', encoding='latin-1', newline='').write(text)
    for left in (3, 2, 1, 0):
        try:
            grade.cc.compile_file(path)
            break
        except (RuntimeError, subprocess.TimeoutExpired) as e:
            if str(e).startswith('compile failed'):
                return str(e)
            if not left:
                raise
    out, ctx = grade.grade_file(path)  # from the cache
    outside = {s['name'] for s in ctx['obj'].syms if s['name'] and not s['shndx']}
    refs = set()
    for n in outside:
        a = ctx['resolver'].by_name(n)
        refs.add(n if a is None else a)
    return {(r['addr'], r['kind']): r['status'] for r in out}, refs, {s['name'] for s in ctx['obj'].syms}


def why(before, after):
    if isinstance(after, str):
        return 'the file does not compile with it: ' + (re.findall(r':(\d+: .*)', after) or [''])[-1]
    ch = [f'0x{k[0]:06x} {s} -> {after[0].get(k)}' for k, s in before[0].items() if after[0].get(k) != s]
    return ', '.join(ch) or 'the file would refer to another address'


def rename(path, names):
    """Rename in one file. (number of placeholders replaced, {placeholder: why it was left})"""
    text = open(path, encoding='latin-1', newline='').read()
    src = Source(text, names)
    left = {ph: src.refuse(ph) for ph in src.items if src.refuse(ph)}
    todo = [ph for ph in src.items if ph not in left]
    if not todo:
        return 0, left
    good = {}
    tmp = os.path.join(os.path.dirname(path), '.rename-' + os.path.basename(path))

    def split(batch, got):
        """Two parts of batch: those the compiler's messages name and the others, else halves."""
        if isinstance(got, str):
            bad = [ph for ph in batch if re.search(r'\b(%s|%s|%s)\b' % (names[ph][0], names[ph][1], names[ph][3]), got)]
            if 0 < len(bad) < len(batch):
                return [ph for ph in batch if ph not in bad], bad
        return batch[:len(batch) // 2], batch[len(batch) // 2:]

    def natural(batch):
        """Those of batch whose new name alone gives the right symbol."""
        got = state(tmp, src.rewrite({**good, **dict.fromkeys(batch, 'plain')}))
        if isinstance(got, str):
            return [ph for part in split(batch, got) for ph in natural(part)] if len(batch) > 1 else []
        tagged = {a for _, a, _ in grade.tags(tmp)}

        def right(ph):
            free, _, _, sym = names[ph]
            if not re.search(r'\b%s\b' % ph, src.code) or sym[:2] != '_Z' and int(ph[2:], 16) in tagged:
                return True
            other = f'_Z{len(free)}{free}'  # what a declaration with other parameter types gives
            return sym in got[2] and not any(n == free or n.startswith(other) for n in got[2] - {sym})
        return [ph for ph in batch if right(ph)]

    def settle(batch, way):
        if not batch:
            return
        trial = {**good, **dict.fromkeys(batch, way)}
        after = state(tmp, src.rewrite(trial))
        if not isinstance(after, str) and after[:2] == before[:2]:
            good.update(trial)
        elif len(batch) == 1:
            left[batch[0]] = why(before, after)
        else:
            for part in split(batch, after):
                settle(part, way)

    try:
        before = state(tmp, text)
        if isinstance(before, str):
            return 0, dict.fromkeys(src.items, 'the file does not compile as it is')
        for way in ('known', 'plain', 'label'):
            batch = [ph for ph in todo if ph not in good and src.can(ph, way)]
            settle(natural(batch) if way == 'plain' and batch else batch, way)
    finally:
        if os.path.exists(tmp):
            os.remove(tmp)
    if open(path, encoding='latin-1', newline='').read() != text:
        return 0, dict.fromkeys(src.items, 'the file was edited meanwhile, run again')
    if good:
        open(path, 'w', encoding='latin-1', newline='').write(src.rewrite(good))
    return len(good), {ph: w for ph, w in left.items() if ph not in good}


def run(files, names):
    total = 0
    for path in map(os.path.abspath, files):
        n, left = rename(path, names)
        total += n
        rel = os.path.relpath(path, ROOT)
        if n:
            print(f'{rel}: {n} placeholders named', flush=True)
        for ph, w in left.items():
            print(f'{rel}: {ph} left ({names[ph][0]}): {w}', flush=True)
    print(f'{total} placeholders named')
    return 0


if __name__ == '__main__':
    sys.exit(run(sys.argv[1:], cpp_names()))
