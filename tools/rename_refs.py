#!/usr/bin/env python3
"""Replace address placeholders (f_XXXXXX, D_XXXXXX) with the names the symbols list already
gives those addresses, file by file, keeping a file only if it grades exactly as before.

    rename_refs.py [--skip FILE ...] FILE ...      rewrite these sources in place

A placeholder is replaced only when its address has exactly one plain C identifier among the
names (config/us/symbols.csv and every function tag; mangled C++ names are left alone, since a
call by a C++ name is written as a method call, not a rename). After rewriting a file it is
graded: if any function's status changes, or the file no longer compiles, the file is put back
as it was and reported. Names change no code, so a file that grades the same is the same code.
"""
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, 'tools'), os.path.join(ROOT, 'tools', 'analysis')]
import grade  # noqa: E402
import names as namesmod  # noqa: E402

PH = re.compile(r'\b([fD])_([0-9a-f]{6})\b')
PLAIN = re.compile(r'[A-Za-z_][A-Za-z0-9_]*$')


def plain_names():
    """{address: name} for addresses with exactly one plain, non-placeholder identifier."""
    by = {}
    for n, a in namesmod.names(grade.retail()['p']).items():
        if PLAIN.match(n) and not n.startswith('_Z') and not re.fullmatch(r'[fD]_[0-9a-f]{6}', n) \
                and not n.startswith(('_GLOBAL_', '__static')):
            by.setdefault(a, set()).add(n)
    return {a: next(iter(s)) for a, s in by.items() if len(s) == 1}


def statuses(path):
    out, _ = grade.grade_file(path)
    return {(r['addr'], r['kind']): r['status'] for r in out}


def main(argv):
    skip = set()
    files = []
    it = iter(argv)
    for a in it:
        if a == '--skip':
            skip.add(os.path.abspath(next(it)))
        else:
            files.append(os.path.abspath(a))
    nm = plain_names()
    changed, kept_back = 0, []
    for path in files:
        if path in skip:
            continue
        text = open(path, encoding='latin-1').read()
        own = {n for n in re.findall(r'\b[A-Za-z_]\w*\b', text)}

        def sub(m):
            a = int(m.group(2), 16)
            n = nm.get(a)
            # never introduce an identifier the file already uses for something else
            return n if n and n not in own else m.group(0)
        new = PH.sub(sub, text)
        if new == text:
            continue
        before = statuses(path)
        open(path, 'w', encoding='latin-1').write(new)
        try:
            after = statuses(path)
        except Exception as e:  # noqa: BLE001
            after = {'error': str(e)}
        if after != before:
            open(path, 'w', encoding='latin-1').write(text)
            kept_back.append(os.path.relpath(path, ROOT))
            continue
        n = len(PH.findall(text)) - len(PH.findall(new))
        changed += 1
        print(f'{os.path.relpath(path, ROOT)}: {n} placeholders named')
    for p in kept_back:
        print(f'{p}: grades differently after renaming; left as it was')
    print(f'rename_refs: {changed} files rewritten, {len(kept_back)} left as they were')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
