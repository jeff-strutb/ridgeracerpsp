#!/usr/bin/env python3
"""M1 and M2 over the static map (docs/STANDARD.md), and the per-function status for todo.py.

The official count is the game class of config/us/fence.csv. The unknown class (code not yet
proven to be game or library) is decompiled too, and tracked as its own class with its own
M1/M2, out of the official count until it is identified. Library code is its own project.
Counted in code bytes, copies once: functions with identical retail bytes are one routine (raw
words, so the same calls and the same global references; branches are PC-relative).

  M1  filed byte exact: an @implements in src/ (not src/control/) that tools/grade.py grades
      EXACT
  M2  M1 and fully symbolic: no address-named placeholder (f_XXXXXX, D_XXXXXX) and no
      offset-named field (mN) in the function's tag or body (the text from its tag to the next
      tag in its file)
A routine is done when any of its copies is.

    progress.py      grade every source (one process per core), print M1/M2, write
                     build/progress/funcs.csv (addr,size,object,class,status,copy), and draw
                     the README's pictures (tools/pictures.py)
"""
import bisect
import csv
import glob
import os
import re
import sys
from multiprocessing import Pool

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, 'tools'), os.path.join(ROOT, 'tools', 'analysis')]
TAG = re.compile(r'@(?:implements|draft)\s+0x[0-9a-fA-F]+\s+us\b')
CLAIM = re.compile(r'@implements\s+0x([0-9a-fA-F]+)\s+us\b')
INFERRED = re.compile(r'@implements\s+0x([0-9a-fA-F]+)\s+us\b(?:(?!\*/).)*?\bINFERRED LINE:', re.S)
PLACEHOLDER = re.compile(r'\b[fD]_[0-9a-fA-F]{6}\b|\bm\d+\b')


def sources():
    return sorted(f for f in glob.glob(os.path.join(ROOT, 'src', '**', '*.c*'), recursive=True)
                  if '/src/control/' not in f and f.endswith(('.c', '.cpp', '.cc')))


def _grade(path):
    import grade
    out, _ = grade.grade_file(path)
    return [(r['addr'], r['kind'], r['status']) for r in out]


def symbolic(files):
    """{addr: True when the @implements function's text has no placeholder}"""
    out = {}
    for path in files:
        text = open(path, encoding='latin-1').read()
        tags = [m.start() for m in TAG.finditer(text)] + [len(text)]
        for m in CLAIM.finditer(text):
            end = tags[bisect.bisect_right(tags, m.start())]
            out[int(m.group(1), 16)] = not PLACEHOLDER.search(text[m.start():end])
    return out


def main():
    import grade
    files = sources()
    grade.hilo_targets()  # computed once, before the workers start
    with Pool(os.cpu_count() or 1) as pool:
        graded = {}
        for rows in pool.map(_grade, files, chunksize=1):
            for addr, kind, st in rows:
                if kind == 'implements':
                    graded[addr] = st
    sym = symbolic(files)
    p = grade.retail()['p']
    cls = {int(r['addr'], 16): r['class'] for r in csv.DictReader(open(os.path.join(ROOT, 'config/us/fence.csv')))}
    # reclassifications with evidence (config/us/classified.csv) override the fence for unknown code
    for r in csv.DictReader(open(os.path.join(ROOT, 'config/us/classified.csv'))):
        lo, hi = int(r['start'], 16), int(r['end'], 16)
        for a in cls:
            if lo <= a < hi and cls[a] == 'unknown':
                cls[a] = r['class']
    tus = list(csv.DictReader(open(os.path.join(ROOT, 'config/us/tus.csv'))))
    starts = [int(t['start'], 16) for t in tus]
    rows = []
    for r in csv.DictReader(open(os.path.join(ROOT, 'config/us/funcs.csv'))):
        a, z = int(r['addr'], 16), int(r['size'])
        c = cls.get(a, 'unknown')
        st = 'library' if c == 'library' else \
            ('M2' if sym.get(a) else 'M1') if graded.get(a) == 'EXACT' else 'todo'
        body = p.read(a, z) if c != 'library' else None
        rows.append(dict(addr=a, size=z, tu=bisect.bisect_right(starts, a) - 1, cls=c, st=st, body=body))
    rank = {'todo': 0, 'M1': 1, 'M2': 2}
    best = {}
    for r in rows:
        if r['body'] is not None and rank[r['st']] > rank[best.get(r['body'], 'todo')]:
            best[r['body']] = r['st']
    seen = set()
    for r in rows:
        r['copy'] = False
        if r['body'] is None:
            continue
        r['st'] = best.get(r['body'], 'todo')
        r['copy'] = r['body'] in seen
        seen.add(r['body'])
    os.makedirs(os.path.join(ROOT, 'build', 'progress'), exist_ok=True)
    with open(os.path.join(ROOT, 'build', 'progress', 'funcs.csv'), 'w') as f:
        f.write('addr,size,object,class,status,copy\n')
        for r in rows:
            f.write(f'0x{r["addr"]:06x},{r["size"]},{r["tu"]},{r["cls"]},{r["st"]},{int(r["copy"])}\n')

    import pictures
    pictures.draw(rows)

    def line(label, xs):
        rt = [r for r in xs if not r['copy']]
        b = sum(r['size'] for r in rt)
        m1 = [r for r in rt if r['st'] in ('M1', 'M2')]
        m2 = [r for r in rt if r['st'] == 'M2']
        f = lambda ys: sum(r['size'] for r in ys)  # noqa: E731
        print(f'{label}: {len(rt):,} routines, {b:,} B (copies once; {sum(1 for r in xs if r["copy"]):,} copies left out)')
        print(f'  M1 filed byte exact       {100 * f(m1) / b:5.1f}%  {f(m1):,} B  {len(m1):,} routines')
        print(f'  M2 and fully symbolic     {100 * f(m2) / b:5.1f}%  {f(m2):,} B  {len(m2):,} routines')
    line('Official count: game class', [r for r in rows if r['cls'] == 'game'])
    line('Tracked, not counted: unknown class', [r for r in rows if r['cls'] == 'unknown'])
    inferred = {int(m.group(1), 16) for f in files for m in INFERRED.finditer(open(f, encoding='latin-1').read())}
    print(f'Byte exact with one inferred line: {len(inferred)}: ' + ', '.join(f'0x{a:06x}' for a in sorted(inferred)))
    bad = [a for a, s in graded.items() if s != 'EXACT']
    print(f'@implements not EXACT: {len(bad)}' + (': ' + ', '.join(f'0x{a:06x}' for a in sorted(bad)[:10]) if bad else ''))
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
