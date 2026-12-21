#!/usr/bin/env python3
"""Lots: the unfinished functions of a source, cut into prepared listings a writer works from.

    lots.py make PREFIX FILE [--size N] [--far] [ADDR ...]   write build/lots/PREFIXnn.txt, about N
                                 instructions each (2,000), for FILE's drafts (or just ADDRs);
                                 --far leaves out near misses (under 15% of words differ)
    lots.py check LOT            compile the writer's build/lots/LOT.cpp in its file's place;
                                 prints compile errors only
    lots.py settle LOT ...       put the lots into their sources, grade each source once, tag
                                 what is EXACT, put back every old body the new one does not beat

A lot's answer, build/lots/LOT.cpp, holds for each function its header comment (`@draft 0xADDR us
Name`) and its definition, in any order. Text before the first header is placed ahead of the lot's
first function: new types and inline helpers, with names no other lot would choose.
"""
import difflib
import glob
import json
import os
import re
import shutil
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, d) for d in ('tools', 'tools/analysis', 'tools/toolchains')]
import cc  # noqa: E402
import grade  # noqa: E402
import names as namesmod  # noqa: E402
import rrdis  # noqa: E402

LOTS = os.environ.get('RR_LOTS', os.path.join(ROOT, 'build', 'lots'))
TAG = re.compile(r'@(implements|draft)\s+0x([0-9a-fA-F]+)\s+us\s+([A-Za-z_][\w:~]*)')


def skip(t, i):
    """The index after a comment, string or character constant at i, or i itself."""
    if t.startswith('/*', i):
        j = t.find('*/', i)
        return len(t) if j < 0 else j + 2
    if t.startswith('//', i):
        j = t.find('\n', i)
        return len(t) if j < 0 else j
    if t[i] in '"\'':
        j = i + 1
        while j < len(t) and t[j] != t[i]:
            j += 2 if t[j] == '\\' else 1
        return j + 1
    return i


def match(t, i):
    """The index after the brace that closes the one at i."""
    d = 0
    while i < len(t):
        j = skip(t, i)
        if j != i:
            i = j
            continue
        d += (t[i] == '{') - (t[i] == '}')
        i += 1
        if d == 0:
            return i
    raise ValueError('unbalanced braces')


def ident(name):
    if not name.startswith('_Z'):
        return name.split('::')[-1]
    ids = [x for x in grade.mangled_ids(name) if x]
    if not ids:
        return name
    if re.search(r'[CD][0-3]E', name):
        return ids[-1]
    return ids[-1] if name.startswith('_ZN') or not ids else ids[0]


def blocks(t):
    """{address: (start, end, kind, name)}: each tagged function, header comment to closing brace."""
    tags = list(TAG.finditer(t))
    out = {}
    for k, m in enumerate(tags):
        start = t.rfind('/*', 0, m.start())
        lim = t.rfind('/*', 0, tags[k + 1].start()) if k + 1 < len(tags) else len(t)
        i = t.find('*/', m.start()) + 2
        want, last = ident(m.group(3)), None
        head = i
        while i < lim:
            j = skip(t, i)
            if j != i:
                i = j
                continue
            if t[i] == ';':
                head = i + 1
            elif t[i] == '{':
                sig = t[head:i]
                if re.search(r'(namespace|extern\s+"C")\s*\w*\s*$', sig):
                    i += 1
                    head = i
                    continue
                e = match(t, i)
                if '(' in sig and not re.search(r'\b(struct|class|union|enum)\s+\w+\s*(:[^(]*)?$', sig):
                    if last is None or re.search(r'(?<!\w)~?%s\s*\(' % re.escape(want), sig):
                        last = e
                i = head = e
                continue
            elif t[i] == '}':
                break
            i += 1
        if last:
            out[int(m.group(2), 16)] = (start, last, m.group(1), m.group(3))
    return out


def signature(t, b):
    s = t[t.find('*/', b[0]) + 2:t.find('{', t.find('*/', b[0]))]
    return ' '.join(s.split())


# ------------------------------------------------------------------ make

DEF = re.compile(r'^[ \t]*(?:typedef\s+)?(?:struct|class|union|enum)\s+(\w+)[^;{}()]*\{|'
                 r'^[ \t]*#define\s+(\w+)|'
                 r'^[ \t]*(?:static\s+)?inline\s+[^;{}=]*?\b(\w+)\s*\([^;{}]*\)[^;{}]*\{|'
                 r'^(?!return\b|delete\b)(?:extern\s+)?[A-Za-z_][\w:<>,*&\s]*?\b(\w+)\s*(?:\([^;{}]*\)|\[[^;]*\])?'
                 r'(?:\s*__asm__\s*\([^;]*\))?(?:\s*throw\(\))?\s*;', re.M)


def definitions(t):
    out = {}
    code = re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m.group()), t, flags=re.S)
    for m in DEF.finditer(code):
        n = next(g for g in m.groups() if g)
        s = m.start()
        if m.group(1) or m.group(3):
            e = match(t, m.end() - 1)
            e = t.find(';', e) + 1 if m.group(1) else e
        elif m.group(2):
            e = s
            while True:
                e = t.find('\n', e + 1)
                if e < 0 or t[e - 1] != '\\':
                    break
        else:
            e = m.end()
        if '@' not in t[s:e] and e - s < 6000:
            out.setdefault(n, []).append((s, t[s:e].strip('\n')))
    return out


def constant(p, a):
    s = p.section_at(a)
    if s is None or not s.name.startswith(('.rodata', '.data')):
        return ''
    raw = p.read(a, min(48, s.end - a))
    z = raw.split(b'\0')[0]
    if len(z) >= 3 and all(32 <= c < 127 or c in (9, 10) for c in z):
        return json.dumps(z.decode())
    w, = struct.unpack('<I', raw[:4])
    f, = struct.unpack('<f', raw[:4])
    return f'{f:.9g}f' if w and 1e-9 < abs(f) < 1e12 else f'0x{w:x}'


def make(prefix, path, size, only, far=False):
    rel = os.path.relpath(os.path.abspath(path), ROOT)
    t = open(path, encoding='latin-1').read()
    bs, p = blocks(t), grade.retail()['p']
    st = {r['addr']: r for r in grade.grade_file(path)[0]}
    todo = [a for a in sorted(bs) if (a in only if only else bs[a][2] == 'draft' and st[a]['status'] != 'EXACT')]
    if far:
        def share(a):
            m = re.search(r'(\d+)/(\d+) words', st[a]['detail'])
            return int(m.group(1)) / int(m.group(2)) if m else 1
        todo = [a for a in todo if st[a]['status'] == 'SIZE' or share(a) >= 0.15]
    lister = rrdis.Lister(p)
    by = {}
    for n, a in namesmod.names(p).items():
        if a not in by or by[a].startswith('_Z') and not n.startswith('_Z'):
            by[a] = n
    callers = {}
    for f in lister.funcs:
        for r in p.relocs_in(f['addr'], f['addr'] + f['size']):
            if r.type_id == 4:
                callers.setdefault(r.target, set()).add(f['addr'])
    defs = definitions(t)
    os.makedirs(LOTS, exist_ok=True)
    groups, cur, n = [], [], 0
    for a in todo:
        w = lister.byaddr[a]['size'] // 4
        if cur and n + w > size:
            groups.append(cur)
            cur, n = [], 0
        cur.append(a)
        n += w
    if cur:
        groups.append(cur)
    for k, g in enumerate(groups, 1):
        lot, body, used = f'{prefix}{k:02d}', [], ''
        for a in g:
            lines, _ = lister.listing(a)
            txt = []
            for x in lines[2:-1]:
                m = re.match(r'\s+[0-9a-f]{6}: [0-9a-f]{8}  (.*)', x)
                if not m:
                    txt.append(x)
                    continue
                ins, _, note = m.group(1).partition(' ; ')
                if ins.startswith(('j ', 'b')) and '.L' in ins:
                    note = ''
                q = re.search(r'func_([0-9a-f]{6})', note) or re.search(r'= 0x([0-9a-f]+)', note)
                if note.startswith('jump table') or 'jump table' in note:
                    pass
                elif q:
                    ta = int(q.group(1), 16)
                    nm = by.get(ta, f'{"f" if "func_" in note else "D"}_{ta:06x}')
                    note = nm + ('' if '%hi' in note or 'R_MIPS_26' in note else ' ' + constant(p, ta))
                    used += ' ' + nm
                txt.append('    ' + (f'{ins.rstrip():34s} ; {note}' if note else ins.rstrip()))
            old = t[bs[a][0]:bs[a][1]]
            used += ' ' + old
            r = st[a]
            body.append(f'======== 0x{a:06x} {bs[a][3]}  {lister.byaddr[a]["size"]} bytes\n'
                        f'called by: {", ".join(by.get(c, f"f_{c:06x}") for c in sorted(callers.get(a, ()))) or "(no direct call)"}\n'
                        f'old draft grades: {r["status"]} {r["detail"][:120]}\n\n' + '\n'.join(txt)
                        + '\n\n-------- old draft\n' + old + '\n')
        seen, front = {}, used
        for _ in range(3):
            new = ''
            for w in sorted(set(re.findall(r'[A-Za-z_]\w*', front))):
                if w in defs and w not in seen:
                    c = [d for d in defs[w] if d[0] < bs[g[-1]][0]] or defs[w]
                    seen[w] = c[-1]
                    new += ' ' + c[-1][1]
            front = new
        ref = '\n'.join(d for _, d in sorted(set(seen.values())))
        words = sum(lister.byaddr[a]['size'] // 4 for a in g)
        open(os.path.join(LOTS, lot + '.txt'), 'w').write(
            f'lot {lot}: {len(g)} functions, {words} instructions, {rel}\n\n'
            f'######## declarations of {rel} these functions use\n{ref}\n\n' + '\n'.join(body))
        json.dump(dict(file=rel, addrs=g), open(os.path.join(LOTS, lot + '.json'), 'w'))
        print(lot, len(g), 'functions', words, 'instructions')


# ------------------------------------------------------------------ check, settle

def splice(t, lots, keep=None):
    """t with every lot's functions in place of its own (only the addresses in keep, if given)."""
    edits, bs = [], blocks(t)
    for lot in lots:
        info = json.load(open(os.path.join(LOTS, lot + '.json')))
        a = open(os.path.join(LOTS, lot + '.cpp'), encoding='latin-1').read()
        nb = blocks(a)
        extra = [x for x in nb if x not in info['addrs']]
        if extra:
            raise SystemExit(f'{lot}: not in this lot: ' + ', '.join(f'0x{x:06x}' for x in extra))
        used = [x for x in nb if keep is None or x in keep]
        if not used:
            continue
        order = sorted(nb, key=lambda x: nb[x][0])
        first = min(used, key=lambda x: bs[x][0])
        pre = a[:nb[order[0]][0]].strip()
        between, end = {}, nb[order[0]][0]
        for x in order:  # text written between two functions stays ahead of the later one
            between[x] = a[end:nb[x][0]].strip()
            end = nb[x][1]
        for x in used:
            s = (pre + '\n\n' if x == first and pre else '') + (between[x] + '\n\n' if between[x] else '')
            edits.append((bs[x][0], bs[x][1], s + a[nb[x][0]:nb[x][1]]))
    for s, e, new in sorted(edits, reverse=True):
        t = t[:s] + new + t[e:]
    return t


def check(lot):
    info = json.load(open(os.path.join(LOTS, lot + '.json')))
    src = os.path.join(ROOT, info['file'])
    t = splice(open(src, encoding='latin-1').read(), [lot])
    done = set(blocks(open(os.path.join(LOTS, lot + '.cpp'), encoding='latin-1').read()))
    d = os.path.join(ROOT, 'build', 'lotcheck', lot)
    os.makedirs(d, exist_ok=True)
    for h in glob.glob(os.path.join(os.path.dirname(src), '*.h')):
        shutil.copy(h, d)
    q = os.path.join(d, os.path.basename(src))
    open(q, 'w', encoding='latin-1').write(t)
    left = [f'0x{a:06x}' for a in info['addrs'] if a not in done]
    print(f'{lot}: {len(done)} of {len(info["addrs"])} functions written' + (f'; left: {", ".join(left)}' if left else ''))
    try:
        cc.compile_file(q)
    except RuntimeError as e:
        print('\n'.join(x for x in str(e).splitlines() if 'error' in x or 'before' in x or 'undeclared' in x)[:6000] or e)
        return 1
    print(f'{lot}: compiles')
    return 0


def likeness(out, ctx, a, size):
    """How much of retail's instruction stream the compiled function has, 0 to 1."""
    if not ctx or a not in ctx['found']:
        return 0.0
    r = next(x for x in out if x['addr'] == a)
    if r['status'] == 'EXACT':
        return 2.0
    p, obj, s = grade.retail()['p'], ctx['obj'], ctx['found'][a]
    rel = {o: ty for o, ty, _ in obj.rels.get(s['shndx'], [])}
    mask = lambda w, ty: w & ~grade.MASKS.get(ty, 0) & 0xffffffff  # noqa: E731
    mine = [mask(obj.word(s['shndx'], o), rel.get(o)) for o in range(s['value'], s['value'] + obj.size_of(s), 4)]
    his = []
    for x in range(a, a + size, 4):
        rr = grade.retail_reloc(x)
        his.append(mask(p.word(x), rr[0] if rr else None))
    return difflib.SequenceMatcher(None, his, mine, autojunk=False).ratio()


def settle(lots):
    files, sizes, tot = {}, grade.retail()['funcs'], [0, 0, 0, 0]
    for lot in lots:
        files.setdefault(json.load(open(os.path.join(LOTS, lot + '.json')))['file'], []).append(lot)
    for rel, ls in sorted(files.items()):
        src = os.path.join(ROOT, rel)
        base = open(src, encoding='latin-1').read()
        new = splice(base, ls)
        mine = [a for lot in ls for a in blocks(open(os.path.join(LOTS, lot + '.cpp'), encoding='latin-1').read())]
        o0, c0 = grade.grade_file(src)
        open(src, 'w', encoding='latin-1').write(new)
        namesmod._cache.clear()
        o1, c1 = grade.grade_file(src)
        if c1 is None:
            open(src, 'w', encoding='latin-1').write(base)
            print(f'{rel}: does not compile with {" ".join(ls)}: {o1[0]["detail"]}')
            continue
        was, now = ({r['addr']: r for r in o} for o in (o0, o1))
        keep = {a for a in mine if likeness(o1, c1, a, sizes[a]) >= likeness(o0, c0, a, sizes[a])}
        t = splice(base, ls, keep)
        good = {a for a in keep if now[a]['status'] == 'EXACT'}
        for a in good:
            t = re.sub(r'@draft(\s+0x0*%x\s+us\b)' % a, r'@implements\1', t)
        lost = [a for a, r in was.items() if r['kind'] == 'implements' and now[a]['status'] != 'EXACT']
        open(src, 'w', encoding='latin-1').write(t)
        print(f'{rel}: {len(mine)} written, {len(good)} EXACT ({sum(sizes[a] for a in good):,} B), '
              f'{len(keep) - len(good)} closer or equal, {len(mine) - len(keep)} old bodies kept')
        for a in sorted(mine):
            print(f'  0x{a:06x} {"EXACT" if a in good else "kept " if a in keep else "old  "} {now[a]["status"]:8s} '
                  f'{now[a]["detail"][:90]} (was {was[a]["status"]} {was[a]["detail"][:60]})')
        if lost:
            print('  LOST:', ', '.join(f'0x{a:06x} {now[a]["status"]}' for a in lost))
        for i, v in enumerate((len(mine), len(good), sum(sizes[a] for a in good), len(keep) - len(good))):
            tot[i] += v
    print(f'== {tot[0]} written, {tot[1]} EXACT ({tot[2]:,} B), {tot[3]} closer')


def main(v):
    if len(v) > 2 and v[0] == 'make':
        size = int(v[v.index('--size') + 1]) if '--size' in v else 2000
        only = {int(x, 16) for x in v[3:] if x.startswith('0x')}
        make(v[1], v[2], size, only, '--far' in v)
    elif len(v) == 2 and v[0] == 'check':
        return check(v[1])
    elif len(v) > 1 and v[0] == 'settle':
        settle(v[1:])
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
