#!/usr/bin/env python3
"""The todo list, from the last tools/progress.py run: routines not yet M1 (or not yet M2 with
--m2), grouped by object (a row of config/us/tus.csv), most remaining bytes first.

    todo.py [--m2]           one line per object: span, class, routines and bytes left, sources
    todo.py --tu N [--m2]    the routines left in object N (row N of tus.csv)
"""
import bisect
import csv
import glob
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def sources_by_object(tus):
    starts = [int(t['start'], 16) for t in tus]
    out = {}
    for p in glob.glob(os.path.join(ROOT, 'src', '**', '*.c*'), recursive=True):
        rel = os.path.relpath(p, ROOT)
        if rel.startswith('src/control/'):
            continue
        for a in re.findall(r'@(?:implements|draft)\s+0x([0-9a-fA-F]+)\s+us', open(p, encoding='latin-1').read()):
            out.setdefault(bisect.bisect_right(starts, int(a, 16)) - 1, set()).add(rel)
    return out


def main():
    want = ('todo', 'M1') if '--m2' in sys.argv else ('todo',)
    rows = list(csv.DictReader(open(os.path.join(ROOT, 'build', 'progress', 'funcs.csv'))))
    tus = list(csv.DictReader(open(os.path.join(ROOT, 'config', 'us', 'tus.csv'))))
    left = {}
    for r in rows:
        if r['status'] in want and r['copy'] == '0':
            left.setdefault(int(r['object']), []).append(r)
    if '--tu' in sys.argv:
        for r in left.get(int(sys.argv[sys.argv.index('--tu') + 1]), []):
            print(r['addr'], r['size'], r['class'], r['status'])
        return 0
    srcs = sources_by_object(tus)
    total = 0
    for k, fs in sorted(left.items(), key=lambda kv: -sum(int(r['size']) for r in kv[1])):
        b = sum(int(r['size']) for r in fs)
        total += b
        t = tus[k]
        print(f'tu {k:3d}  {t["start"]}-{t["end"]}  {t["kind"]:7s} {t["class"]:7s} {len(fs):4d} routines  {b:8,} B  '
              f'{",".join(sorted(srcs.get(k, []))) or "(no source yet)"}')
    print(f'{sum(len(v) for v in left.values()):,} routines, {total:,} B left')
    return 0


if __name__ == '__main__':
    sys.exit(main())
