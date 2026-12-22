#!/usr/bin/env python3
"""Collect every view the decompilation has of each record and global, for writing native/include.

    python3 native/tools/viewdb.py        writes build/native/views/

The decompiled files each declare only the parts of a record they touch. This compiles every file
of src/ for the PSP's 32-bit ABI, takes clang's record layouts, and merges them by name:

    records.txt   each record: its sizes, then every named field by offset with the files using it
    globals.txt   each global: its address, every type it is declared with, and the files
    funcs.csv     each function: address, size, name, defining file, files that call it
"""
import collections
import csv
import glob
import os
import re
import subprocess
from concurrent.futures import ThreadPoolExecutor

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
OUT = os.path.join(ROOT, 'build/native/views')
INC = os.path.join(OUT, 'inc')
STUBS = {
    'string.h': 'typedef __SIZE_TYPE__ size_t;\nvoid *memcpy(void*,const void*,size_t);void *memset(void*,int,size_t);'
                'void *memmove(void*,const void*,size_t);int memcmp(const void*,const void*,size_t);'
                'size_t strlen(const char*);int strcmp(const char*,const char*);char *strcpy(char*,const char*);'
                'char *strcat(char*,const char*);int strncmp(const char*,const char*,size_t);char *strncpy(char*,const char*,size_t);',
    'stdlib.h': 'typedef __SIZE_TYPE__ size_t;\nvoid *malloc(size_t);void free(void*);void abort(void);int atoi(const char*);'
                'int rand(void);void srand(unsigned);void qsort(void*,size_t,size_t,int(*)(const void*,const void*));',
    'stdio.h': 'typedef __SIZE_TYPE__ size_t;\ntypedef struct FILE_ FILE;int printf(const char*,...);int sprintf(char*,const char*,...);',
    'math.h': 'double sin(double);double cos(double);double sqrt(double);float sqrtf(float);double fabs(double);double atan2(double,double);double floor(double);double pow(double,double);',
    'stdarg.h': 'typedef __builtin_va_list va_list;\n#define va_start(a,b) __builtin_va_start(a,b)\n#define va_end(a) __builtin_va_end(a)\n#define va_arg(a,t) __builtin_va_arg(a,t)',
    'stddef.h': 'typedef __SIZE_TYPE__ size_t;\n#define NULL 0\n#define offsetof(t,m) __builtin_offsetof(t,m)',
}


def dump(path):
    std = [] if path.endswith('.c') else ['-std=gnu++98']
    r = subprocess.run(['clang', '--target=mipsel-none-elf', '-fsyntax-only', '-w', '-ferror-limit=0', *std,
                        '-nostdinc', '-isystem', INC, '-I', ROOT + '/include', '-Xclang',
                        '-fdump-record-layouts-complete', path], capture_output=True, text=True, errors='replace')
    return path, r.stdout, r.stderr.count('error:')


def main():
    os.makedirs(INC, exist_ok=True)
    for name, text in STUBS.items():
        open(os.path.join(INC, name), 'w').write('#pragma once\n#ifdef __cplusplus\nextern "C" {\n#endif\n'
                                                 + text + '\n#ifdef __cplusplus\n}\n#endif\n')
    files = sorted(f for d in ('race', 'system', 'sequence', 'sound', 'rrbios')
                   for f in glob.glob(f'{ROOT}/src/{d}/*.c*'))
    sizes = collections.defaultdict(lambda: collections.defaultdict(set))
    fields = collections.defaultdict(lambda: collections.defaultdict(set))
    with ThreadPoolExecutor(8) as ex:
        for path, text, errs in ex.map(dump, files):
            f = os.path.relpath(path, ROOT + '/src')
            if errs:
                print(f'{f}: {errs} errors (its records may be incomplete)')
            for block in text.split('*** Dumping AST Record Layout')[1:]:
                lines = block.strip('\n').split('\n')
                m = re.match(r'\s*0 \| (?:struct|class|union) (.+?)(?: \(empty\))?$', lines[0])
                if not m or 'unnamed' in m[1] or '__NSC' in m[1]:
                    continue
                rec = re.sub(r'^\(anonymous namespace\)::', '', m[1])
                for ln in lines[1:]:
                    z = re.search(r'\[sizeof=(\d+)', ln)
                    if z:
                        sizes[rec][int(z[1])].add(f)
                        continue
                    z = re.match(r'\s*([\d:\-]+) \|(\s+)(.*)$', ln)
                    if not z or len(z[2]) != 3:     # direct members only: nested ones have their own record
                        continue
                    fields[rec][z[1]].add((z[3], f))
    key = lambda o: tuple(int(x) for x in re.findall(r'\d+', o))
    with open(OUT + '/records.txt', 'w') as o:
        for rec in sorted(fields):
            o.write(f'== {rec}  sizes: ' + '; '.join(f'{s} ({", ".join(sorted(fs))})' for s, fs in sorted(sizes[rec].items())) + '\n')
            for off in sorted(fields[rec], key=key):
                by = collections.defaultdict(list)
                for t, f in fields[rec][off]:
                    by[t].append(f)
                for t, fs in sorted(by.items()):
                    if re.search(r'char\[\d+\] p\d+$', t):
                        continue
                    o.write(f'  {off:>8}  {t:50s} {", ".join(sorted(fs))}\n')
            o.write('\n')
    addr = {}
    for p in glob.glob(ROOT + '/config/us/symbols*.csv') + glob.glob(ROOT + '/config/us/symbols.d/*.csv') + [ROOT + '/config/us/rtti.csv']:
        for r in csv.reader(open(p)):
            if len(r) > 1 and r[0].startswith('0x'):
                addr.setdefault(r[1], r[0])
    glob_t = collections.defaultdict(lambda: collections.defaultdict(set))
    funcs, calls, defs = {}, collections.defaultdict(set), collections.defaultdict(set)
    fsize = {r[0]: r[1] for r in csv.reader(open(ROOT + '/config/us/funcs.csv'))}
    for path in files:
        f = os.path.relpath(path, ROOT + '/src')
        raw = open(path, errors='replace').read()
        for m in re.finditer(r'@(implements|draft) (0x[0-9a-f]+) us (\S+)', raw):
            funcs[m[2]] = (m[3], f, m[1])
        s = re.sub(r'/\*.*?\*/', '', raw, flags=re.S)
        for m in re.finditer(r'^\s*extern\s+(?:"C"\s+)?(?!"C")([^;(){}]*?)\b(\w+)\s*((?:\[[^\]]*\])*)\s*(?:__asm__\s*\("(\w+)"\)\s*)?;', s, re.M):
            glob_t[m[4] or m[2]][m[1].strip() + m[3]].add(f)
        for m in re.finditer(r'^(?!extern|typedef|return|static)([A-Za-z_][\w:<> ]*?[\s*&]+)(\w+)\s*((?:\[[^\]]*\])*)\s*(=[^;]*?|)(;|\{)', s, re.M):
            if m[2] in addr or m[2].startswith('g_'):
                defs[m[2]].add(f)
                glob_t[m[2]][m[1].strip() + m[3]].add(f + '*')
        words = set(re.findall(r'\b\w+\b', s))
        for w in words:
            calls[w].add(f)
    with open(OUT + '/globals.txt', 'w') as o:
        o.write('name  address   type: files (a * marks the file that defines it)\n')
        for g in sorted(glob_t, key=lambda g: (addr.get(g, '~'), g)):
            o.write(f'{g}  {addr.get(g, "?")}\n')
            for t, fs in sorted(glob_t[g].items()):
                o.write(f'      {t}: {", ".join(sorted(fs))}\n')
    with open(OUT + '/funcs.csv', 'w', newline='') as o:
        w = csv.writer(o)
        w.writerow(['addr', 'size', 'name', 'status', 'file', 'also_named_in'])
        for a in sorted(funcs):
            n, f, st = funcs[a]
            w.writerow([a, fsize.get(a, ''), n, st, f, ' '.join(sorted(calls.get(n, set()) - {f}))[:300]])
    print(len(fields), 'records,', len(glob_t), 'globals,', len(funcs), 'functions')


if __name__ == '__main__':
    main()
