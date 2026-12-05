#!/usr/bin/env python3
"""The one symbols list: every name a source may use for a retail address.

    from names import names
    n = names()        # {name: module address}

Sources, each checked when it is loaded:

  config/us/symbols.csv     addr,name,evidence: proven names (one owner)
  config/us/symbols.d/*.csv the same columns: a writer's requested rows, until the owner folds
                            them into symbols.csv when the branch lands
  config/us/rtti.csv        addr,name: _ZTS/_ZTI/_ZTV of every polymorphic class. Checked
                            against the binary: _ZTS<T> is the string T, _ZTI<T>+4 is a
                            relocated pointer to _ZTS<T>, _ZTV<T>+4 a relocated pointer to
                            _ZTI<T>.
  config/us/imports.csv     stub,library,nid,name: the import stubs. Checked against the
                            module's own .lib.stub table: each stub belongs to that library and
                            carries that NID. (The name for a NID comes from PPSSPP's HLE tables
                            and is not provable from the binary.)
  config/us/libfuncs.csv    identified library functions (symbol column)
  every function tag in src/ outside src/control/: `@implements|@draft 0xADDR us NAME`

A name given two different addresses resolves to neither and is reported by --check.

    names.py --check     load everything, print the counts and every problem; exit 1 on any
"""
import csv
import glob
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, 'tools'), os.path.join(ROOT, 'tools', 'analysis')]
CFG = os.path.join(ROOT, 'config', 'us')
TAG_RE = re.compile(r'@(?:implements|draft)\s+0x([0-9a-fA-F]+)\s+us\s+([A-Za-z_][\w:~]*)')

_cache = {}


def _rows(path):
    return list(csv.DictReader(open(path))) if os.path.exists(path) else []


def _cstr(p, a):
    out = bytearray()
    while True:
        b = p.read(a, 1)
        if b == b'\0':
            return out.decode('latin-1')
        out += b
        a += 1


def _ptr(p, a):
    r = [x for x in p.reloc_at(a) if x.type_id == 2]
    return r[0].target if r else None


def _stub_table(p):
    """{stub address: (library, nid)} from .lib.stub. Entry: name ptr +0, version +4,
    attribute +6, length in words +8, stub count +10, NID table ptr +12, stub table ptr +16."""
    s = p.section('.lib.stub')
    out, a = {}, s.addr
    while a < s.end:
        n = p.read(a + 8, 1)[0]
        cnt, = struct.unpack('<H', p.read(a + 10, 2))
        lib, nids, stubs = _cstr(p, _ptr(p, a)), _ptr(p, a + 12), _ptr(p, a + 16)
        for i in range(cnt):
            out[stubs + 8 * i] = (lib, p.word(nids + 4 * i))
        a += 4 * n
    return out


def load(p=None):
    """(names, problems). p: a Prx of the USA BOOT.BIN (read through refcheck when None)."""
    if p is None:
        from prx import Prx
        p = Prx.from_ref('us')
    seen, problems = {}, []
    statics = {r['name'] for r in _rows(os.path.join(CFG, 'static-names.csv'))}

    def add(name, addr, where):
        """A tag name two sources both use (a file-local static such as
        __static_initialization_and_destruction_0, or a tag that is a prefix like _GLOBAL__I_)
        is local to each file: it leaves the global table, which is not a problem. A clash
        involving a config table is."""
        if not name:
            return
        if name in seen and seen[name][0] != addr:
            local = lambda w: w.startswith('src/') or w == 'libfuncs.csv'  # noqa: E731 (per-object names)
            if (where.startswith('src/') and not local(seen[name][1]) and seen[name][0] is not None
                    and name in statics):
                # a static function with one copy per object, listed with its evidence in
                # config/us/static-names.csv: the config row is the global name; the tag stays
                # local to its own file, which the grader resolves first. Any other clash between
                # a config row and a tag is a problem (two things given one name).
                return
            if not (local(where) and local(seen[name][1])):
                old = 'cleared' if seen[name][0] is None else f'0x{seen[name][0]:06x}'
                problems.append(f'{name}: {old} ({seen[name][1]}) and 0x{addr:06x} ({where})')
            seen[name] = (None, seen[name][1])
        elif name not in seen:
            seen[name] = (addr, where)

    for r in _rows(os.path.join(CFG, 'symbols.csv')):
        add(r['name'], int(r['addr'], 16), 'symbols.csv')
    for path in sorted(glob.glob(os.path.join(CFG, 'symbols.d', '*.csv'))):
        for r in _rows(path):
            add(r['name'], int(r['addr'], 16), os.path.relpath(path, ROOT))

    rtti = _rows(os.path.join(CFG, 'rtti.csv'))
    by = {r['name']: int(r['addr'], 16) for r in rtti}
    for r in rtti:
        n, a = r['name'], int(r['addr'], 16)
        kind, t = n[:4], n[4:]
        ok = (kind == '_ZTS' and _cstr(p, a) == t) or \
             (kind == '_ZTI' and _ptr(p, a + 4) == by.get('_ZTS' + t)) or \
             (kind == '_ZTV' and (_ptr(p, a + 4) == by.get('_ZTI' + t) or
                              _ptr(p, a + 8) == by.get('_ZTI' + t)))  # a vbase offset first
        if ok:
            add(n, a, 'rtti.csv')
        else:
            problems.append(f'rtti.csv: {n} at 0x{a:06x} does not have its structure in the binary')

    stubs = _stub_table(p)
    for r in _rows(os.path.join(CFG, 'imports.csv')):
        a = int(r['stub'], 16)
        if stubs.get(a) == (r['library'], int(r['nid'], 16)):
            add(r['name'], a, 'imports.csv')
        else:
            problems.append(f'imports.csv: {r["name"]} at 0x{a:06x} is not stub {r["library"]} {r["nid"]}')

    for r in _rows(os.path.join(CFG, 'libfuncs.csv')):
        for sym in (r.get('symbol') or '').split(';'):  # identical members: atoi;atol;atoll
            add(sym, int(r['addr'], 16), 'libfuncs.csv')

    for path in sorted(glob.glob(os.path.join(ROOT, 'src', '**', '*.c*'), recursive=True)):
        rel = os.path.relpath(path, ROOT)
        if rel.startswith('src/control/'):
            continue
        for a, n in TAG_RE.findall(open(path, encoding='latin-1').read()):
            add(n, int(a, 16), rel)

    return {n: a for n, (a, _) in seen.items() if a is not None}, problems


def names(p=None):
    if 'n' not in _cache:
        _cache['n'], _cache['problems'] = load(p)
    return _cache['n']


def main():
    if sys.argv[1:] != ['--check']:
        print(__doc__)
        return 2
    n, problems = load()
    for x in problems:
        print('PROBLEM', x)
    print(f'names: {len(n)} names, {len(problems)} problem(s)')
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
