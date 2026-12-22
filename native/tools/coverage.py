#!/usr/bin/env python3
"""Which functions of the game the native source has.

    python3 native/tools/coverage.py [--missing [AREA]] [--check]

Holds every decompiled function (build/native/views/funcs.csv, made by viewdb.py) against the @from
tags in native/ and the lists of functions left out on purpose, native/dropped/<area>.csv
(addr,reason). Prints a line per area: functions, written, left out, missing.
  --missing [AREA]  also lists the functions that are neither (of one area, or of one file)
  --check           fails when any is missing, or a tag or a list is wrong
A function counts as written when some comment carries its address after @from; an address that is no
function's, and one that is both written and left out, are named as problems.
"""
import collections
import csv
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
NATIVE = os.path.join(ROOT, 'native')
FUNCS = os.path.join(ROOT, 'build/native/views/funcs.csv')


def tags():
    """Address -> the places that carry it."""
    out = collections.defaultdict(list)
    for path in sorted(glob.glob(NATIVE + '/**/*', recursive=True)):
        if not path.endswith(('.c', '.h', '.m', '.S')):
            continue
        s = open(path, errors='replace').read()
        for m in re.finditer(r'@from((?:[\s*,]+0x[0-9a-fA-F]+)+)', s):
            where = f'{os.path.relpath(path, ROOT)}:{s.count(chr(10), 0, m.start()) + 1}'
            for a in re.findall(r'0x[0-9a-fA-F]+', m[1]):
                out[int(a, 16)].append(where)
    return out


def left_out():
    out, bad = {}, []
    for path in sorted(glob.glob(NATIVE + '/dropped/*.csv')):
        name = os.path.relpath(path, ROOT)
        for n, r in enumerate(csv.reader(open(path)), 1):
            if not r or not r[0].strip() or r[0].startswith('#') or r[0] == 'addr':
                continue
            try:
                a = int(r[0], 16)
            except ValueError:
                bad.append(f'{name}:{n}: {r[0]!r} is no address')
                continue
            if len(r) < 2 or not r[1].strip():
                bad.append(f'{name}:{n}: 0x{a:06x} has no reason')
            out[a] = name
    return out, bad


def main():
    args = sys.argv[1:]
    if '-h' in args or '--help' in args:
        sys.exit(__doc__)
    if not os.path.exists(FUNCS):
        sys.exit(f'{FUNCS} is not there: run python3 native/tools/viewdb.py first')
    listing = '--missing' in args
    want = next((a for a in args if not a.startswith('--')), None)
    written, (dropped, problems) = tags(), left_out()
    known, areas = set(), collections.OrderedDict()
    for r in csv.DictReader(open(FUNCS)):
        a = int(r['addr'], 16)
        known.add(a)
        path = r['file'] or '(not decompiled)'
        area = path.split('/')[0] if '/' in path else path
        areas.setdefault(area, []).append((a, int(r['size']), r['name'], path))
    for a, places in sorted(written.items()):
        if a not in known:
            problems.append(f'{places[0]}: 0x{a:06x} is no function of the game')
        elif a in dropped:
            problems.append(f'0x{a:06x} is in {places[0]} and also left out in {dropped[a]}')
    for a, name in sorted(dropped.items()):
        if a not in known:
            problems.append(f'{name}: 0x{a:06x} is no function of the game')

    print(f'{"area":<18}{"functions":>10}{"written":>10}{"left out":>10}{"missing":>10}{"done":>8}')
    total = [0, 0, 0]
    missing = []
    for area, funcs in sorted(areas.items()):
        w = sum(1 for f in funcs if f[0] in written)
        d = sum(1 for f in funcs if f[0] in dropped and f[0] not in written)
        gone = [f for f in funcs if f[0] not in written and f[0] not in dropped]
        missing += [(area,) + f for f in gone]
        print(f'{area:<18}{len(funcs):>10}{w:>10}{d:>10}{len(gone):>10}{100 * (w + d) / len(funcs):>7.1f}%')
        total = [total[0] + len(funcs), total[1] + w, total[2] + d]
    print(f'{"all":<18}{total[0]:>10}{total[1]:>10}{total[2]:>10}{total[0] - total[1] - total[2]:>10}'
          f'{100 * (total[1] + total[2]) / max(total[0], 1):>7.1f}%')
    if listing:
        for area, a, size, name, path in missing:
            if want in (None, area, path, os.path.splitext(path)[0]):
                print(f'0x{a:06x} {size:>6}  {path}  {name}')
    for p in problems:
        print('problem:', p)
    if '--check' in args and (missing or problems):
        sys.exit(1)


if __name__ == '__main__':
    main()
