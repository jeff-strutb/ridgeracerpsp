#!/usr/bin/env python3
"""Replace address placeholders (f_XXXXXX, D_XXXXXX) with the plain C names the symbols list
already gives those addresses, name by name, keeping each only if the file grades as before.

    rename_refs.py [--skip FILE ...] FILE ...      rewrite these sources in place

A placeholder is replaced only when its address has exactly one plain C identifier among the
names (config/us/symbols.csv and every function tag) and no C++ name (rename_calls.py does those).
The work is rename_calls.py's: a declaration that needs it gets the name as an __asm__ label, and
a name that changes a function's status is undone by itself and printed with what it changed.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rename_calls  # noqa: E402


def main(argv):
    skip, files = set(), []
    it = iter(argv)
    for a in it:
        if a == '--skip':
            skip.add(os.path.abspath(next(it)))
        else:
            files.append(a)
    cpp = rename_calls.cpp_names()
    names = {f'{p}_{a:06x}': (n, n, n, n) for a, n in rename_calls.plain_names().items() for p in 'fD'
             if f'{p}_{a:06x}' not in cpp and not re.match(r'__\w+_\d', n)}
    return rename_calls.run([f for f in files if os.path.abspath(f) not in skip], names)


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
