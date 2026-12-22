#!/usr/bin/env python3
"""Lift the tables that only the program on the disc has into C.

    python3 native/tools/liftdata.py BOOT.BIN OUT.c [--allow-missing]
    python3 native/tools/liftdata.py BOOT.BIN --tables FOLDER

Every `extern TYPE name[...] RR_DATA(0xADDR);` in native/include names a table and its address in the
game's program. clang gives the types; the values come from BOOT.BIN, laid out as the PSP had them.
A pointer is followed through the program's relocations: to another such table or an object inside
it, to a string, to a global that the headers declare under the decompilation's name, or to the
function whose @from tag in native/ has that address. Whatever leads nowhere is an error with the
table, the element and the address; with --allow-missing it becomes NULL and only a warning, for
building while parts of the game are still being written.

With --tables no value of the program is written, only where each belongs, for a game that is built
before the disc is there (the builder's, builder/README.md):

    rr_tables_store.c   the tables, all zero, for the game
    rr_tables.c         for the game: where they are, what their pointers may lead to, and a check that
                        the compiler lays them out as is assumed here
    rr_recipe.c         for the converter: what to copy from the player's program to where
"""
import collections
import csv
import glob
import json
import os
import re
import struct
import subprocess
import zlib
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NATIVE = os.path.join(ROOT, 'native')
INCLUDE = os.path.join(NATIVE, 'include')
STUBS = os.path.join(ROOT, 'build/native/inc32')       # made by layout32.sh
BSS = 0x1d8880                                          # from here on the program only has zeros
sys.setrecursionlimit(10000)


# ---- the program ---------------------------------------------------------------------------------

class Program:
    """BOOT.BIN: a relocatable ELF. Addresses are those of the image as it is linked, from 0."""

    def __init__(self, path):
        d = self.data = open(path, 'rb').read()
        if d[:4] != b'\x7fELF' or d[4] != 1:
            sys.exit(f'{path} is not the program (an unencrypted BOOT.BIN)')
        h = struct.unpack_from('<HHIIIIIHHHHHH', d, 16)
        phoff, shoff, phentsize, phnum, shentsize, shnum = h[4], h[5], h[8], h[9], h[10], h[11]
        self.segments = [struct.unpack_from('<8I', d, phoff + i * phentsize) for i in range(phnum)]
        self.relocs = {}                                # address of a word -> what it points at
        for i in range(shnum):
            s = struct.unpack_from('<10I', d, shoff + i * shentsize)
            if s[1] != 0x700000a0:
                continue
            for k in range(s[5] // 8):
                off, info = struct.unpack_from('<II', d, s[4] + 8 * k)
                if info & 0xff != 2:                    # R_MIPS_32: a word that holds an address
                    continue
                at = self.segments[info >> 8 & 0xff][2] + off
                self.relocs[at] = self.segments[info >> 16 & 0xff][2] + self.word(at)

    def offset(self, addr):
        for typ, off, vaddr, _p, filesz, *_ in reversed(self.segments):
            if typ == 1 and vaddr <= addr < vaddr + filesz:
                return off + addr - vaddr
        return None

    def read(self, addr, n):
        o = self.offset(addr)
        if o is None or self.offset(addr + n - 1) is None:
            return None
        return self.data[o:o + n]

    def word(self, addr):
        return struct.unpack('<I', self.read(addr, 4))[0]

    def string(self, addr):
        o = self.offset(addr)
        if o is None:
            return None
        return self.data[o:self.data.index(b'\0', o)]


# ---- types ---------------------------------------------------------------------------------------

class Type:
    kind = ''       # int float bool void ptr array rec func
    size = align = 0
    text = ''


def make(kind, size=0, align=0, **kw):
    t = Type()
    t.kind, t.size, t.align = kind, size, align or size
    t.__dict__.update(kw)
    return t


BUILTIN = {
    'char': make('int', 1, signed=True, char=True), 'signed char': make('int', 1, signed=True),
    'unsigned char': make('int', 1, signed=False), 'short': make('int', 2, signed=True),
    'unsigned short': make('int', 2, signed=False), 'int': make('int', 4, signed=True),
    'unsigned int': make('int', 4, signed=False), 'long': make('int', 4, signed=True),
    'unsigned long': make('int', 4, signed=False), 'long long': make('int', 8, signed=True),
    'unsigned long long': make('int', 8, signed=False), 'float': make('float', 4),
    'double': make('float', 8), '_Bool': make('bool', 1), 'bool': make('bool', 1), 'void': make('void'),
}


class Record:
    """A struct or union with the 32-bit layout worked out from its fields."""

    def __init__(self, tag):
        self.tag, self.fields, self.type, self.done = tag, [], make('rec', record=self), False
        self.align_as, self.name, self.packed = 0, '', False


def align_up(n, a):
    return (n + a - 1) // a * a


class Headers:
    """The declarations of every header, from clang's own syntax tree."""

    def __init__(self, allow_missing=False):
        headers = sorted(os.path.relpath(p, INCLUDE) for p in glob.glob(INCLUDE + '/**/*.h', recursive=True))
        self.skipped = []
        if allow_missing:               # leave out the headers that need one not written yet
            good = [h for h in headers if self.compiles(h)]
            self.skipped = [h for h in headers if h not in good]
            headers = good
        self.headers = headers
        text = ''.join(f'#include "{h}"\n' for h in headers)
        if not os.path.exists(STUBS + '/string.h'):
            subprocess.run(['sh', NATIVE + '/tools/layout32.sh', 'include/rr/rr_types.h'],
                           stdout=subprocess.DEVNULL)
        base = ['clang', '--target=mipsel-none-elf', '-Umips', '-std=gnu17', '-ffreestanding', '-w',
                '-ferror-limit=0', '-DRR_LIFT', '-DRR_LAYOUT32', '-isystem', STUBS, '-I', INCLUDE, '-I',
                NATIVE + '/platform', '-fsyntax-only', '-x', 'c', '-']
        r = subprocess.run(base + ['-Xclang', '-ast-dump=json'], input=text, capture_output=True, text=True)
        self.problems = [ln for ln in r.stderr.split('\n') if 'error:' in ln]
        if not r.stdout:
            sys.exit(r.stderr or 'clang gave no syntax tree')
        self.typedefs = {}
        self.tags = {}          # name -> Record
        self.enums = {}
        self.variables = {}     # name -> type text
        self.functions = {}     # name -> type text
        self.by_id = {}
        for node in json.loads(r.stdout).get('inner', []):
            self.declaration(node)
        self.check_layouts(subprocess.run(base + ['-Xclang', '-fdump-record-layouts-complete'], input=text,
                                          capture_output=True, text=True).stdout)

    @staticmethod
    def compiles(header):
        return subprocess.run(['clang', '-std=gnu17', '-w', '-I', INCLUDE, '-I', NATIVE + '/platform',
                               '-fsyntax-only', '-x', 'c', '-'], input=f'#include "{header}"\n', text=True,
                              capture_output=True).returncode == 0

    def declaration(self, n):
        kind = n.get('kind')
        if kind == 'RecordDecl':
            self.record(n)
        elif kind == 'EnumDecl':
            t = self.parse(n['fixedUnderlyingType']['qualType']) if 'fixedUnderlyingType' in n else BUILTIN['unsigned int']
            if not n.get('fixedUnderlyingType'):
                # an enumeration with a negative constant is an int
                if any(self.negative(c) for c in n.get('inner', []) if c.get('kind') == 'EnumConstantDecl'):
                    t = BUILTIN['int']
            self.by_id[n['id']] = t
            if n.get('name'):
                self.enums[n['name']] = t
        elif kind == 'TypedefDecl':
            owned = next((i['ownedTagDecl']['id'] for i in n.get('inner', []) if 'ownedTagDecl' in i), None)
            if owned in self.by_id and not n['inner'][0]['ownedTagDecl'].get('name'):
                t = self.by_id[owned]           # typedef struct { ... } Name;
                self.typedefs[n['name']] = t.type if isinstance(t, Record) else t
                if isinstance(t, Record):
                    t.name = n['name']
            else:
                self.typedefs[n['name']] = n['type']['qualType']
        elif kind == 'VarDecl':
            self.variables[n['name']] = n['type']['qualType']
        elif kind == 'FunctionDecl':
            self.functions[n['name']] = n['type']['qualType']

    @staticmethod
    def negative(constant):
        for i in constant.get('inner', []):
            if str(i.get('value', '')).startswith('-'):
                return True
        return False

    def record(self, n):
        name = n.get('name')
        r = self.tags.get(name) if name else None
        if r is None:
            r = Record(n.get('tagUsed', 'struct'))
            r.name = name or ''
            if name:
                self.tags[name] = r
        self.by_id[n['id']] = r
        if not n.get('completeDefinition'):
            return r
        inner = None
        r.fields = []
        for k in n.get('inner', []):
            kind = k.get('kind')
            if kind == 'RecordDecl':
                inner = self.record(k)
            elif kind == 'EnumDecl':
                self.declaration(k)
            elif kind == 'PackedAttr':
                r.packed = True
            elif kind == 'AlignedAttr':
                r.align_as = max(r.align_as, self.alignment(k))
            elif kind == 'FieldDecl':
                text = k['type']['qualType']
                bits = None
                if k.get('isBitfield'):
                    bits = next(int(v['value']) for v in k['inner'] if 'value' in v)
                aligned = max([self.alignment(a) for a in k.get('inner', []) if a.get('kind') == 'AlignedAttr'] or [0])
                r.fields.append([k.get('name'), text, inner if '(unnamed' in text or '(anonymous' in text else None,
                                 bits, aligned])
        return r

    @staticmethod
    def alignment(attr):
        for i in attr.get('inner', []):
            if 'value' in i:
                return int(i['value'])
        return 16

    # A type as clang writes it: a base, then a declarator without a name.
    def parse(self, text, unnamed=None):
        text = text.strip()
        m = re.match(r'(?:(?:const|volatile|restrict)\s+)*(struct|union|enum)?\s*'
                     r'((?:\w+::)*\((?:unnamed|anonymous)[^)]*\)|(?:[A-Za-z_]\w*\s*)+)', text)
        if not m:
            raise ValueError(f'type {text!r} is not understood')
        words = [w for w in m[2].split() if w not in ('const', 'volatile', 'restrict')] if '(' not in m[2] else None
        rest = text[m.end():]
        if words is None:
            if unnamed is None:
                raise ValueError(f'type {text!r} has no name')
            base = unnamed.type
        else:
            name = ' '.join(words)
            if m[1] in ('struct', 'union'):
                if name not in self.tags:
                    self.tags[name] = Record(m[1])
                    self.tags[name].name = name
                base = self.tags[name].type
            elif m[1] == 'enum':
                base = self.enums.get(name, BUILTIN['unsigned int'])
            else:
                base = self.named(name)
        tokens = re.findall(r'\*|\(|\)|\[\d*\]|,|\.\.\.|[^\s*()\[\],]+(?:\s+[^\s*()\[\],]+)*', rest)
        t, left = self.declarator(tokens, base)
        if left:
            raise ValueError(f'type {text!r} is not understood')
        return t

    def named(self, name):
        if name in BUILTIN:
            return BUILTIN[name]
        t = self.typedefs.get(name)
        if t is None:
            if name in self.tags:
                return self.tags[name].type
            raise ValueError(f'type {name} is not declared')
        if isinstance(t, str):
            t = self.typedefs[name] = self.parse(t)
        return t

    def declarator(self, tokens, base):
        while tokens and (tokens[0] == '*' or tokens[0] in ('const', 'volatile', 'restrict', '_Nullable')):
            if tokens[0] == '*':
                base = make('ptr', 4, target=base)
            tokens = tokens[1:]
        group = None
        if tokens and tokens[0] == '(' and len(tokens) > 1 and tokens[1] == '*':
            depth, i = 0, 0
            for i, tok in enumerate(tokens):
                depth += (tok == '(') - (tok == ')')
                if depth == 0:
                    break
            group, tokens = tokens[1:i], tokens[i + 1:]
        dims = []
        while tokens and tokens[0][0] == '[':
            dims.append(int(tokens[0][1:-1]) if tokens[0] != '[]' else None)
            tokens = tokens[1:]
        if tokens and tokens[0] == '(':
            depth = 0
            for i, tok in enumerate(tokens):
                depth += (tok == '(') - (tok == ')')
                if depth == 0:
                    break
            base, tokens = make('func'), tokens[i + 1:]
        for n in reversed(dims):
            base = make('array', count=n, item=base)
        if group is not None:
            base, left = self.declarator(group, base)
            if left:
                raise ValueError('declarator')
        return base, tokens

    def lay_out(self, t):
        """Fills in the size and alignment of arrays and records."""
        if t.kind == 'array':
            self.lay_out(t.item)
            t.size, t.align = (t.count or 0) * t.item.size, t.item.align
        elif t.kind == 'rec':
            r = t.record
            if r.done:
                return
            r.done = True
            if not r.fields:
                raise ValueError(f'{r.tag} {r.name} is never defined')
            at = bit = 0
            size, align, out = 0, 1, []
            for name, text, unnamed, bits, aligned in r.fields:
                ft = self.parse(text, unnamed)
                self.lay_out(ft)
                fa = max(1 if r.packed else ft.align, aligned)
                align = max(align, fa)
                if bits is not None:
                    unit = ft.size * 8
                    if r.tag == 'union':
                        bit = 0
                    elif bits == 0:
                        bit = align_up(bit, unit)
                        continue
                    elif bit // unit != (bit + bits - 1) // unit:
                        bit = align_up(bit, unit)
                    if name:
                        out.append((name, ft, bit // unit * ft.size, (bit % unit, bits)))
                    bit += bits
                    at = (bit + 7) // 8
                else:
                    at = 0 if r.tag == 'union' else align_up(at, fa)
                    out.append((name, ft, at, None))
                    at += ft.size
                    bit = at * 8
                size = max(size, at)
            align = max(align, r.align_as)
            r.laid = out
            t.size, t.align = align_up(size, align), align

    def check_layouts(self, dump):
        """Holds the layout worked out here against clang's for every record with a name."""
        self.sizes = {}
        for block in dump.split('*** Dumping AST Record Layout')[1:]:
            m = re.match(r'\s*0 \| (?:struct|union) (\w+)\n', block)
            z = re.findall(r'\[sizeof=(\d+), align=(\d+)', block)
            if m and z:
                self.sizes[m[1]] = tuple(map(int, z[-1]))

    def verify(self, t, seen):
        if t.kind == 'array':
            self.verify(t.item, seen)
        elif t.kind == 'rec' and id(t) not in seen:
            seen.add(id(t))
            want = self.sizes.get(t.record.name)
            if want and want != (t.size, t.align):
                raise ValueError(f'{t.record.name} came out as {t.size} bytes, clang says {want[0]}')
            for _n, ft, _o, _b in t.record.laid:
                self.verify(ft, seen)


# ---- the tables ----------------------------------------------------------------------------------

def strip_comments(s):
    return re.sub(r'/\*.*?\*/|//[^\n]*', lambda m: re.sub(r'[^\n]', ' ', m[0]), s, flags=re.S)


def find_tables(headers):
    """The RR_DATA declarations: name -> (address, declaration text without `extern`, header)."""
    out, bad = collections.OrderedDict(), []
    for h in headers:
        s = strip_comments(open(os.path.join(INCLUDE, h)).read())
        if h == 'rr/rr_types.h':
            continue
        for m in re.finditer(r'\bRR_DATA\s*\(\s*(0x[0-9a-fA-F]+)\s*\)', s):
            start = max(s.rfind(';', 0, m.start()), s.rfind('}', 0, m.start()), s.rfind('{', 0, m.start())) + 1
            decl = re.sub(r'^\s*(?:#[^\n]*\n\s*)*', '', s[start:m.start()])
            decl = ' '.join(decl.split())
            d = re.match(r'extern\s+(.*?)(\w+)\s*((?:\[[^\]]*\]\s*)*)$', decl)
            f = d or re.match(r'extern\s+(.*?\(\s*\*\s*(?:const\s+)?)(\w+)\s*((?:\[[^\]]*\]\s*)*\).*)$', decl)
            line = s.count('\n', 0, m.start()) + 1
            if not f:
                bad.append(f'{h}:{line}: not an extern declaration: {decl}')
                continue
            out[f[2]] = (int(m[1], 16), f[1] + f[2] + f[3], h)
    return out, bad


def find_functions():
    """Address -> the function that carries it in its @from tag, over all of native/."""
    out, static = {}, set()
    for path in glob.glob(NATIVE + '/**/*.[chm]', recursive=True):
        s = open(path, errors='replace').read()
        if '@from' not in s:
            continue
        for m in re.finditer(r'/\*(?:(?!\*/).)*?@from((?:\s+0x[0-9a-fA-F]+)+)(?:(?!\*/).)*?\*/', s, re.S):
            after = strip_comments(s[m.end():m.end() + 1500])
            after = re.sub(r'__attribute__\s*\(\(.*?\)\)|^\s*#[^\n]*', '', after, flags=re.M)
            d = re.match(r'\s*([\w\s\*]*?)\b(\w+)\s*\(', after)
            if not d:
                continue
            for a in m[1].split():
                out.setdefault(int(a, 16), d[2])
            if re.search(r'\bstatic\b', d[1]) and 'inline' not in d[1]:
                static.add(d[2])
    return out, static


def find_symbols():
    """Address -> the decompilation's names of a global."""
    out = collections.defaultdict(list)
    for p in glob.glob(ROOT + '/config/us/symbols*.csv') + glob.glob(ROOT + '/config/us/symbols.d/*.csv'):
        for r in csv.reader(open(p)):
            if len(r) > 1 and r[0].startswith('0x'):
                out[int(r[0], 16)].append(r[1])
    p = ROOT + '/build/native/views/funcs.csv'
    if os.path.exists(p):
        for r in csv.DictReader(open(p)):
            out[int(r['addr'], 16)].append(r['name'])
    return out


class Lift:
    def __init__(self, program, headers, allow_missing):
        self.p, self.h, self.allow = program, headers, allow_missing
        self.tables, self.errors = find_tables(headers.headers)
        self.warnings = []
        self.functions, self.static = find_functions()
        self.symbols = find_symbols()
        self.dropped = {}
        for path in glob.glob(NATIVE + '/dropped/*.csv'):
            for r in csv.reader(open(path)):
                if r and r[0].startswith('0x'):
                    self.dropped[int(r[0], 16)] = r[1] if len(r) > 1 else ''
        self.externs = {}
        self.places = []
        for name, (addr, _decl, header) in self.tables.items():
            try:
                t = headers.parse(headers.variables[name])
                headers.lay_out(t)
                headers.verify(t, set())
                if t.kind == 'array' and t.count is None:
                    if getattr(t.item, 'char', False):
                        t.count = len(program.string(addr)) + 1
                    else:
                        raise ValueError('give the table its size')
                    headers.lay_out(t)
                self.places.append((addr, t.size, name, t))
            except (ValueError, KeyError) as e:
                self.errors.append(f'{header}: {name}: {e}' if not isinstance(e, KeyError)
                                   else f'{header}: {name}: clang does not see its declaration')
        self.places.sort(key=lambda x: (x[0], x[1]))

    # -- values --
    def fail(self, where, text):
        (self.warnings if self.allow else self.errors).append(f'{where}: {text}')
        return 'NULL'

    def number(self, t, raw):
        if t.kind == 'bool':
            return 'true' if raw[0] else 'false'
        if t.kind == 'float':
            v = struct.unpack('<f' if t.size == 4 else '<d', raw)[0]
            if v != v:
                bits = int.from_bytes(raw, 'little')
                return f'__builtin_nanf("0x{bits & 0x3fffff:x}")' if t.size == 4 else '__builtin_nan("")'
            if v in (float('inf'), float('-inf')):
                return ('-' if v < 0 else '') + ('__builtin_inff()' if t.size == 4 else '__builtin_inf()')
            if t.size == 8:
                s = repr(v)
                return s if '.' in s or 'e' in s else s + '.0'
            for n in range(1, 10):
                s = f'{v:.{n}g}'
                if struct.pack('<f', float(s)) == raw:
                    break
            if 'e+' in s and abs(v) < 1e9:
                s = f'{v:.1f}'
            if '.' not in s and 'e' not in s:
                s += '.0'
            return s + 'f'
        v = int.from_bytes(raw, 'little', signed=t.signed)
        if t.size == 8:
            return f'{v}ull' if not t.signed else ('(-9223372036854775807ll - 1)' if v == -2**63 else f'{v}ll')
        if v == -2**31:
            return '(-2147483647 - 1)'
        return f'{v}u' if not t.signed and v > 0x7fffffff else str(v)

    @staticmethod
    def quote(raw):
        out = '"'
        for i, c in enumerate(raw):
            if c in (0x22, 0x5c):
                out += '\\' + chr(c)
            elif c == 10:
                out += '\\n'
            elif 32 <= c < 127 and not (c == 63 and raw[i + 1:i + 2] == b'?'):
                out += chr(c)
            else:
                out += f'\\{c:03o}'
        return out + '"'

    def path_to(self, addr, want):
        """An expression for the object at an address inside one of the tables."""
        best = None
        for base, size, name, t in self.places:
            if base > addr:
                break
            if not (base <= addr < base + size):
                continue
            off, expr = addr - base, name
            options = []
            while True:
                if off == 0:
                    options.append((expr, t))
                if t.kind == 'array' and t.item.size:
                    expr += f'[{off // t.item.size}]'
                    off %= t.item.size
                    t = t.item
                elif t.kind == 'rec':
                    f = [x for x in t.record.laid if x[3] is None and x[2] <= off < x[2] + max(x[1].size, 1)]
                    if not f:
                        break
                    n, ft, fo, _b = f[0]
                    if n:
                        expr += '.' + n
                    off -= fo
                    t = ft
                else:
                    break
            for expr, t in options:
                if t is want or (t.kind == want.kind and t.kind != 'rec' and t.size == want.size and t.kind != 'array'):
                    return f'&{expr}' if not expr.endswith('[0]') else expr[:-3]
            if options and best is None:
                best = f'(void *)&{options[0][0]}'
        return best

    def pointer(self, t, addr, raw, where):
        target = t.target
        value = int.from_bytes(raw, 'little')
        to = self.p.relocs.get(addr)
        if to is None:
            if value == 0:
                return 'NULL'
            return self.fail(where, f'a pointer of 0x{value:x}, which the program does not relocate')
        if target.kind == 'func' or to < 0x16e418:
            name = self.functions.get(to)
            if name is None:
                why = f' (left out: {self.dropped[to]})' if to in self.dropped else ''
                names = '/'.join(self.symbols.get(to, [])[:1])
                return self.fail(where, f'no function in native/ has the tag @from 0x{to:06x} ({names}){why}')
            if name in self.static:
                return self.fail(where, f'{name} (0x{to:06x}) is static')
            if name not in self.h.functions:
                self.externs[name] = True
            return name if target.kind == 'func' and name in self.h.functions else f'(void *){name}'
        expr = self.path_to(to, target)
        if expr:
            return expr
        for name in self.symbols.get(to, []):
            if name in self.h.variables:
                v = self.h.parse(self.h.variables[name])
                return name if v.kind == 'array' else f'&{name}'
        if (target.kind == 'int' and target.size == 1) or target.kind == 'void':
            s = self.p.string(to)
            if s is not None and to < BSS:
                q = self.quote(s)
                return q if getattr(target, 'char', False) else f'(const void *){q}'
        names = ', '.join(self.symbols.get(to, [])) or 'no name in config/us'
        return self.fail(where, f'0x{to:06x} ({names}) is no table, string or global of the headers')

    def value(self, t, addr, where):
        """The initialiser of an object, or None when it is all zero."""
        if t.kind == 'array':
            if t.item.kind == 'int' and getattr(t.item, 'char', False) and t.count:
                raw = self.p.read(addr, t.count)
                body = raw.rstrip(b'\0')
                if not body:
                    return None
                if b'\0' not in body and len(body) < t.count:
                    return self.quote(body)
            items = [self.value(t.item, addr + i * t.item.size, f'{where}[{i}]') for i in range(t.count)]
            while items and items[-1] is None:
                items.pop()
            if not items:
                return None
            simple = t.item.kind in ('int', 'float', 'bool')
            zero = '0' if simple else ('NULL' if t.item.kind == 'ptr' else '{0}')
            if simple and t.item.kind == 'float':
                zero = '0.0f'
            return self.wrap([zero if i is None else i for i in items])
        if t.kind == 'rec':
            if t.record.tag == 'union':
                return self.union(t, addr, where)
            out = []
            for name, ft, off, bits in t.record.laid:
                w = f'{where}.{name}' if name else where
                if bits:
                    v = int.from_bytes(self.p.read(addr + off, ft.size), 'little') >> bits[0] & ((1 << bits[1]) - 1)
                    if v and getattr(ft, 'signed', False) and v >> (bits[1] - 1):
                        v -= 1 << bits[1]
                    v = str(v) if v else None
                else:
                    v = self.value(ft, addr + off, w)
                if v is not None:
                    out.append(f'.{name} = {v}' if name else self.inside(v))
            return self.wrap(out) if out else None
        raw = self.p.read(addr, t.size)
        if raw is None:
            raise ValueError(f'{where}: 0x{addr:x} has no value in the program (it starts as zero)')
        if t.kind == 'ptr':
            v = self.pointer(t, addr, raw, where)
            return None if v == 'NULL' else v
        if t.size == 4 and addr in self.p.relocs:
            self.fail(where, 'a number that holds an address: give the field its pointer type')
            return None
        return self.number(t, raw) if any(raw) else None

    def union_member(self, t, addr):
        """The member that fits: the one with a pointer where the program has one, else the first of
        the largest ones."""
        def pointers(x, a):
            if x.kind == 'ptr':
                return {a}
            if x.kind == 'array' and x.item.kind in ('ptr', 'rec', 'array'):
                return set().union(*[pointers(x.item, a + i * x.item.size) for i in range(x.count)] or [set()])
            if x.kind == 'rec':
                return set().union(*[pointers(f[1], a + f[2]) for f in x.record.laid])
            return set()
        there = {a for a in range(addr, addr + t.size, 4) if a in self.p.relocs}
        laid = t.record.laid
        fits = [f for f in laid if pointers(f[1], addr) & there == there and (there or not pointers(f[1], addr))]
        return max(fits or laid, key=lambda f: f[1].size)

    def union(self, t, addr, where):
        pick = self.union_member(t, addr)
        v = self.value(pick[1], addr, f'{where}.{pick[0]}' if pick[0] else where)
        if v is None:
            return None
        return self.wrap([f'.{pick[0]} = {v}' if pick[0] else self.inside(v)])

    @staticmethod
    def inside(v):
        """The members of an unnamed struct belong to the one around it."""
        return v[1:-1].strip()

    @staticmethod
    def wrap(items):
        one = '{' + ', '.join(items) + '}'
        if len(one) <= 96 and '\n' not in one:
            return one
        lines, line = [], ''
        for i in items:
            if '\n' in i or len(i) > 70:
                if line:
                    lines.append(line)
                    line = ''
                lines.append(i.replace('\n', '\n    ') + ',')
            elif len(line) + len(i) > 92:
                lines.append(line)
                line = i + ','
            else:
                line += (' ' if line else '') + i + ','
        if line:
            lines.append(line)
        return '{\n    ' + '\n    '.join(lines) + '\n}'

    def run(self):
        body = []
        for addr, size, name, t in self.places:
            decl = self.tables[name][1]
            decl = re.sub(re.escape(name) + r'\s*\[\s*\]', f'{name}[{t.count}]' if t.kind == 'array' else name, decl, count=1)
            try:
                v = self.value(t, addr, name)
            except ValueError as e:
                self.errors.append(str(e))
                continue
            body.append(f'/* 0x{addr:06x}, {size} bytes */\n{decl} = {v if v is not None else "{0}"};\n')
        return body


# ---- the tables as data --------------------------------------------------------------------------

TABLE, FUNCTION, GLOBAL, STRING = range(4)              # RrTableFix.kind, os/tables_format.h


class Recipe:
    """What the tables are made of, for the 64-bit machines the port runs on: there a pointer has eight
    bytes, and every other type its 32-bit size and alignment."""

    def __init__(self, lift):
        self.l, self.p = lift, lift.p
        self.copies, self.fixes = [], []
        self.functions, self.globals, self.asserts = {}, {}, {}
        at = 0
        self.at = []
        for _addr, _size, _name, t in lift.places:
            self.lay_out(t)
            at = align_up(at, 64)
            self.at.append(at)
            at += t.size64
        self.size = align_up(at, 64)

    def lay_out(self, t):
        if hasattr(t, 'size64'):
            return
        if t.kind == 'ptr':
            t.size64 = t.align64 = 8
        elif t.kind == 'array':
            self.lay_out(t.item)
            t.size64, t.align64 = t.count * t.item.size64, t.item.align64
        elif t.kind == 'rec':
            r, at, size, align, out = t.record, 0, 0, 1, []
            fields = {f[0]: f for f in r.fields}
            for name, ft, _off, bits in r.laid:
                if bits:
                    raise ValueError(f'{r.name}.{name}: bit fields are laid out differently by each system')
                self.lay_out(ft)
                fa = max(1 if r.packed else ft.align64, fields[name][4] if name in fields else 0)
                align = max(align, fa)
                at = 0 if r.tag == 'union' else align_up(at, fa)
                out.append(at)
                at += ft.size64
                size = max(size, at)
            align = max(align, r.align_as)
            r.at64 = out
            t.size64, t.align64 = align_up(size, align), align
        else:
            t.size64, t.align64 = t.size, t.align

    def has_pointer(self, t):
        if t.kind == 'array':
            return self.has_pointer(t.item)
        return t.kind == 'ptr' or t.kind == 'rec' and any(self.has_pointer(f[1]) for f in t.record.laid)

    def inside(self, addr):
        """The table and the offset in it of the object at an address."""
        for k, (base, size, _name, t) in enumerate(self.l.places):
            if base > addr:
                break
            if not base <= addr < base + size:
                continue
            off, to = addr - base, 0
            while off:
                if t.kind == 'array' and t.item.size:
                    to += off // t.item.size * t.item.size64
                    off %= t.item.size
                    t = t.item
                elif t.kind == 'rec':
                    f = [(x, a) for x, a in zip(t.record.laid, t.record.at64) if x[2] <= off < x[2] + max(x[1].size, 1)]
                    if not f:
                        break
                    off -= f[0][0][2]
                    to += f[0][1]
                    t = f[0][0][1]
                else:
                    break
            if off == 0:
                return k, to
        return None

    def pointer(self, t, addr, to64, where):
        to = self.p.relocs.get(addr)
        raw = self.p.read(addr, 4)
        text = self.l.pointer(t, addr, raw, where)      # (says what is wrong, if anything is)
        if text == 'NULL':
            return
        if t.target.kind == 'func' or to < 0x16e418:
            name = self.l.functions[to]
            self.fixes.append((to64, FUNCTION, self.functions.setdefault(name, len(self.functions)), 0))
            return
        place = self.inside(to)
        if place:
            self.fixes.append((to64, TABLE) + place)
            return
        if '"' in text:
            self.fixes.append((to64, STRING, to, len(self.p.string(to)) + 1))
            return
        self.fixes.append((to64, GLOBAL, self.globals.setdefault(text, len(self.globals)), 0))

    def value(self, t, addr, to, where):
        if not self.has_pointer(t):
            if t.size != t.size64:
                raise ValueError(f'{where}: {t.size} bytes on the PSP, {t.size64} here')
            if self.p.read(addr, t.size) is None:
                raise ValueError(f'{where}: 0x{addr:x} has no value in the program (it starts as zero)')
            last = self.copies[-1] if self.copies else None
            if last and last[0] + last[2] == addr and last[1] + last[2] == to:
                last[2] += t.size
            else:
                self.copies.append([addr, to, t.size])
        elif t.kind == 'array':
            for i in range(t.count):
                self.value(t.item, addr + i * t.item.size, to + i * t.item.size64, f'{where}[{i}]')
        elif t.kind == 'rec':
            laid = list(zip(t.record.laid, t.record.at64))
            if t.record.tag == 'union':
                pick = self.l.union_member(t, addr)
                laid = [x for x in laid if x[0] is pick]
            for (name, ft, off, _bits), at in laid:
                self.value(ft, addr + off, to + at, f'{where}.{name}' if name else where)
        else:
            self.pointer(t, addr, to, where)

    def check(self, t, path):
        """The compiler's own word for the layout, once for each record."""
        if t.kind == 'array':
            self.check(t.item, path + '[0]')
        elif t.kind == 'rec' and id(t) not in self.asserts:
            lines = self.asserts[id(t)] = [f'sizeof({path}) == {t.size64}']
            if t.record.name in self.l.h.typedefs:
                for (name, _ft, _off, _bits), at in zip(t.record.laid, t.record.at64):
                    if name:
                        lines.append(f'offsetof({t.record.name}, {name}) == {at}')
            for (name, ft, _off, _bits) in t.record.laid:
                if name:
                    self.check(ft, f'{path}.{name}')

    def write(self, folder):
        lift = self.l
        for (addr, _size, name, t), at in zip(lift.places, self.at):
            try:
                self.value(t, addr, at, name)
                self.check(t, name)
            except ValueError as e:
                lift.errors.append(str(e))
        if lift.errors:
            return
        # strings: each once, one after the other
        pool, strings = {}, 0
        for k, (at, kind, a, b) in enumerate(self.fixes):
            if kind == STRING:
                if a not in pool:
                    pool[a] = (strings, b)
                    strings += b
                self.fixes[k] = (at, kind, 0, pool[a][0])
        self.fixes.sort()
        recipe = ('static const RrTableCopy k_copies[] = {\n'
                  + rows(f'{{0x{a:x}, {to}, {n}}}' for a, to, n in self.copies) + '};\n\n'
                  '/* the strings the tables point to: where they are, their place among the strings, their length */\n'
                  'static const RrTableCopy k_strings[] = {\n'
                  + rows(f'{{0x{a:x}, {to}, {n}}}' for a, (to, n) in pool.items()) + '};\n\n'
                  'static const RrTableFix k_fixes[] = {\n'
                  + rows('{%d, %d, %d, %d}' % f for f in self.fixes) + '};\n')
        places = ''.join(f'    {{(void *){name}, {at}, {t.size64}}},\n' if t.kind == 'array' else
                         f'    {{(void *)&{name}, {at}, {t.size64}}},\n'
                         for (_a, _s, name, t), at in zip(lift.places, self.at))
        functions = ''.join(f'    (void *){n},\n' for n in self.functions)
        globals_ = ''.join(f'    (void *){n},\n' for n in self.globals)
        mark = zlib.crc32((recipe + places + functions + globals_).encode())
        note = '/* %s Made by tools/liftdata.py --tables; it holds no value of the game\'s program. */\n'
        used = sorted({lift.tables[p[2]][2] for p in lift.places})
        with open(folder + '/rr_tables_store.c', 'w') as o:
            o.write(note % 'The tables of the game, filled by os/tables.c when the game starts.')
            for _addr, _size, name, t in lift.places:
                o.write(f'_Alignas({max(16, t.align64)}) unsigned char {name}[{t.size64}];\n')
        with open(folder + '/rr_tables.c', 'w') as o:
            o.write(note % 'Where the tables are, and what their pointers may lead to.')
            o.write(''.join(f'#include "{h}"\n' for h in used) + '#include "os/tables_format.h"\n\n')
            o.write(''.join(f'extern void {n}();\n' for n in sorted(lift.externs)) + '\n')
            for lines in self.asserts.values():
                o.write(''.join(f'_Static_assert({x}, "layout");\n' for x in lines))
            o.write(f'\nconst RrTablePlace rr_table_places[] = {{\n{places}}};\n'
                    f'void *const rr_table_functions[] = {{\n{functions}    NULL}};\n'
                    f'void *const rr_table_globals[] = {{\n{globals_}    NULL}};\n'
                    f'const RrTableCounts rr_table_counts = {{0x{mark:08x}u, {len(lift.places)}, {len(self.functions)}, '
                    f'{len(self.globals)}}};\n')
        with open(folder + '/rr_recipe.c', 'w') as o:
            o.write(note % 'Which bytes of the player\'s program go where in the tables.')
            o.write('#include "os/tables_format.h"\n\n' + recipe + '\n'
                    f'const RrTableRecipe rr_table_recipe = {{\n    0x{mark:08x}u, {self.size}, {strings},\n'
                    f'    k_copies, {len(self.copies)}, k_strings, {len(pool)}, k_fixes, {len(self.fixes)}\n}};\n')
        print(f'{folder}: {len(lift.places)} tables of {self.size} bytes, {len(self.copies)} copies, '
              f'{len(self.fixes)} pointers')


def rows(items):
    out, line = '', ''
    for i in items:
        if len(line) + len(i) > 108:
            out += line + '\n'
            line = ''
        line += (' ' if line else '    ') + i + ','
    return out + line + '\n'


def main():
    args = [a for a in sys.argv[1:] if not a.startswith('--')]
    if len(args) != 2:                  # (with --tables the second is the folder)
        sys.exit(__doc__)
    program = Program(args[0])
    headers = Headers('--allow-missing' in sys.argv)
    for h in headers.skipped:
        print(f'liftdata: warning: {h} does not compile yet and is left out', file=sys.stderr)
    if headers.problems:
        print('\n'.join(headers.problems[:40]), file=sys.stderr)
    if headers.problems and '--allow-missing' not in sys.argv:
        sys.exit(f'liftdata: the headers do not compile together ({len(headers.problems)} errors)')
    lift = Lift(program, headers, '--allow-missing' in sys.argv)
    body = lift.run()
    if '--tables' in sys.argv and not lift.errors:
        os.makedirs(args[1], exist_ok=True)
        Recipe(lift).write(args[1])
    for w in lift.warnings:
        print('liftdata: warning:', w, file=sys.stderr)
    for e in lift.errors:
        print('liftdata:', e, file=sys.stderr)
    if lift.errors:
        sys.exit(f'liftdata: {len(lift.errors)} errors, nothing written')
    if '--tables' in sys.argv:
        return
    used = sorted({lift.tables[p[2]][2] for p in lift.places})
    with open(args[1], 'w') as o:
        o.write('/* Tables of the game, taken from the program on the disc by tools/liftdata.py. Made by the\n'
                '   build; not to be edited and not to be passed on. */\n')
        o.write(''.join(f'#include "{h}"\n' for h in used) + '\n')
        for name in sorted(lift.externs):
            o.write(f'extern void {name}();\n')
        o.write('\n' + '\n'.join(body))
    print(f'{args[1]}: {len(body)} tables, {len(lift.warnings)} warnings')


if __name__ == '__main__':
    main()
