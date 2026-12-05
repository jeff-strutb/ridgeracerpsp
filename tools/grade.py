#!/usr/bin/env python3
"""The per-function grader: is a tagged function byte exact against the USA BOOT.BIN?

    grade.py FILE [FILE ...] [--cc VER] [-v]      grade every @implements / @draft in each file
    grade.py --selftest                           planted faults must each be caught

A tagged function is EXACT when all of these hold:

  * its tag address is a function start in config/us/funcs.csv, and the compiled function has
    that map entry's size;
  * every word agrees once each side's relocated field is masked by that side's own relocation;
  * every word carries the same relocation type on both sides (or none on both);
  * every relocation resolves to the same thing as retail's (prx.py gives retail's targets; a
    LO16 whose high half no relocation records gets its target from hilo.py's data flow):
      - a symbol defined in an executable section of the object (a function or a label): its
        place inside a tagged function of the same object, mapped to that function's retail
        address (drafts included: a call to a draft goes to the draft's retail address);
      - a symbol defined in a data section (.rodata*, .data, .bss, .gnu.linkonce.[rdb]*): by
        CONTENT. The bytes referred to must equal retail's bytes at retail's target (a string
        to its NUL, a .rodata.cstN constant N bytes, a sized object to its end, else up to 64
        bytes); words of that data carrying relocations (jump tables) must resolve the same,
        recursively; .bss on both sides for NOBITS;
      - any other symbol: by name, from this file's own tags first, then the one symbols list
        (tools/names.py), then an address name f_XXXXXX / D_XXXXXX (also inside a mangled name).

Results: EXACT; BADREF (every word and type agrees but a reference does not); DIFFERS; SIZE
(the map size differs); BADADDR (the tag is not a function start); MISSING (no such function in
the object); NOCOMPILE.

Compiles go through tools/toolchains/cc.py (pinned compiler and flags, cached).
"""
import argparse
import bisect
import csv
import hashlib
import json
import os
import re
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, 'tools'), os.path.join(ROOT, 'tools', 'analysis'),
                os.path.join(ROOT, 'tools', 'toolchains')]
import cc  # noqa: E402
from prx import Prx, sext16  # noqa: E402
import names as namesmod  # noqa: E402

TAG_RE = re.compile(r'@(implements|draft)\s+0x([0-9a-fA-F]+)\s+us\s+([A-Za-z_][\w:~]*)')
MASKS = {2: 0xffffffff, 4: 0x03ffffff, 5: 0xffff, 6: 0xffff}
NAMED = re.compile(r'(?<![A-Za-z_0-9])[fD]_([0-9a-f]{6})(?![0-9a-f])')
DATA_PREFIXES = ('.rodata', '.data', '.bss', '.sdata', '.sbss', '.gnu.linkonce.r', '.gnu.linkonce.d',
                 '.gnu.linkonce.b', '.gnu.linkonce.s')
SHT_NOBITS, SHT_REL, SHT_SYMTAB = 8, 9, 2
SHF_EXECINSTR = 4

_ctx = {}


# ------------------------------------------------------------------ retail

def retail():
    """The USA BOOT.BIN (through refcheck), its function map and recovered LO16 targets."""
    if not _ctx:
        p = Prx.from_ref('us')
        funcs = {}
        for r in csv.DictReader(open(os.path.join(ROOT, 'config', 'us', 'funcs.csv'))):
            funcs[int(r['addr'], 16)] = int(r['size'])
        _ctx.update(p=p, funcs=funcs, hilo=None)
    return _ctx


def hilo_targets():
    c = retail()
    if c['hilo'] is None:
        key = hashlib.md5(c['p'].data).hexdigest()
        path = os.path.join(cc.BUILD, 'grade', f'hilo-{key}.json')
        if os.path.exists(path):
            c['hilo'] = {int(k): v for k, v in json.load(open(path)).items()}
        else:
            import funcmap
            import hilo
            rec = hilo.recover(c['p'], funcmap.load())
            c['hilo'] = {a: t for a, (t, _) in rec.items()}
            os.makedirs(os.path.dirname(path), exist_ok=True)
            json.dump({str(k): v for k, v in c['hilo'].items()}, open(path, 'w'))
    return c['hilo']


def retail_reloc(addr):
    """(type id, target or None) of retail's relocation on the code word at addr, or None."""
    p = retail()['p']
    rs = [r for r in p.reloc_at(addr) if p.section(r.section).execinstr]
    if not rs:
        return None
    r = rs[0]
    t = r.target
    if t is None and r.type_id == 6:
        t = hilo_targets().get(addr)
    # lo: the field's low half relative to its segment base, as stored
    return r.type_id, t, None if r.lo is None else r.lo + p.segments[r.addrbase].vaddr


def retail_data_reloc(addr):
    p = retail()['p']
    rs = [r for r in p.reloc_at(addr) if not p.section(r.section).execinstr]
    return (rs[0].type_id, rs[0].target) if rs else None


# ------------------------------------------------------------------ object

class Obj:
    def __init__(self, path):
        d = self.d = open(path, 'rb').read()
        shoff, = struct.unpack_from('<I', d, 0x20)
        shnum, shstrndx = struct.unpack_from('<HH', d, 0x30)
        raw = [struct.unpack_from('<10I', d, shoff + i * 40) for i in range(shnum)]
        so = raw[shstrndx][4]
        self.sh = [dict(name=d[so + s[0]:d.index(b'\0', so + s[0])].decode(), type=s[1], flags=s[2],
                        off=s[4], size=s[5], link=s[6], info=s[7]) for s in raw]
        st = next(s for s in self.sh if s['type'] == SHT_SYMTAB)
        stro = self.sh[st['link']]['off']
        self.syms = []
        for i in range(0, st['size'], 16):
            nm, val, size, info, _o, shndx = struct.unpack_from('<IIIBBH', d, st['off'] + i)
            self.syms.append(dict(name=d[stro + nm:d.index(b'\0', stro + nm)].decode(), value=val,
                                  size=size, type=info & 0xf, bind=info >> 4, shndx=shndx))
        self.rels = {}  # target section -> sorted [(offset, type, symidx)]
        for s in self.sh:
            if s['type'] == SHT_REL:
                rl = [struct.unpack_from('<II', d, s['off'] + i) for i in range(0, s['size'], 8)]
                self.rels[s['info']] = [(o, inf & 0xff, inf >> 8) for o, inf in rl]

    def data(self, i):
        s = self.sh[i]
        return b'' if s['type'] == SHT_NOBITS else self.d[s['off']:s['off'] + s['size']]

    def word(self, i, off):
        return struct.unpack_from('<I', self.d, self.sh[i]['off'] + off)[0]

    def exec_(self, i):
        return 0 < i < len(self.sh) and bool(self.sh[i]['flags'] & SHF_EXECINSTR)

    def funcsyms(self):
        return [s for s in self.syms if s['type'] == 2 and self.exec_(s['shndx'])]

    def find(self, name):
        """Tag name -> function symbol: exact, else the unique symbol starting with it, else the
        unique symbol containing it (a file's _GLOBAL__I_/_GLOBAL__D_ only when the tag names one)."""
        fs = self.funcsyms()
        ex = [s for s in fs if s['name'] == name]
        if ex:
            return ex[0], None
        pool = [s for s in fs if name.startswith('_GLOBAL__') or not s['name'].startswith('_GLOBAL__')]
        for how, pred in (('prefix', lambda s: s['name'].startswith(name)), ('substring', lambda s: name in s['name'])):
            c = [s for s in pool if pred(s)]
            if len(c) == 1:
                return c[0], None
            if len(c) > 1:
                return None, f'ambiguous {how} match: ' + ', '.join(sorted(s['name'] for s in c))
        return None, 'no function symbol matches'

    def size_of(self, s):
        if s['size']:
            return s['size']
        later = [x['value'] for x in self.funcsyms() if x['shndx'] == s['shndx'] and x['value'] > s['value']]
        return (min(later) if later else self.sh[s['shndx']]['size']) - s['value']


def addend(obj, sec, off, rtype):
    """The implicit (REL) addend of the relocation at sec+off, in the same raw convention prx.py
    uses for retail: HI16/LO16 combine as (hi << 16) + sext16(lo)."""
    w = obj.word(sec, off)
    if rtype == 2:
        return w
    if rtype == 4:
        return (w & 0x03ffffff) << 2
    rl = obj.rels[sec]
    k = next(j for j, r in enumerate(rl) if r[0] == off)
    sym = rl[k][2]
    if rtype == 5:
        lo = next((r for r in rl[k + 1:] if r[1] == 6 and r[2] == sym), None)
        return ((w & 0xffff) << 16) + (sext16(obj.word(sec, lo[0])) if lo else 0)
    hi = next((r for r in reversed(rl[:k]) if r[1] == 5 and r[2] == sym), None)
    return ((obj.word(sec, hi[0]) & 0xffff) << 16 if hi else 0) + sext16(w)


def mangled_ids(name):
    """The <length><identifier> parts of an Itanium mangled name, in order."""
    out, i = [], 2
    while i < len(name):
        if name[i].isdigit():
            j = i
            while j < len(name) and name[j].isdigit():
                j += 1
            n = int(name[i:j])
            out.append(name[j:j + n])
            i = j + n
        else:
            i += 1
    return out


def named_addr(name):
    """The address in an f_XXXXXX / D_XXXXXX name, plain or as a part of a mangled name
    (_ZN6Elem248f_099640Ev: class Elem24, method f_099640)."""
    if name.startswith('_Z'):
        for ident in mangled_ids(name):
            m = re.fullmatch(r'[fD]_([0-9a-f]{6})', ident)
            if m:
                return int(m.group(1), 16)
        return None
    m = NAMED.fullmatch(name) or NAMED.search(name)
    return int(m.group(1), 16) if m else None


# ------------------------------------------------------------------ resolution

class Resolver:
    def __init__(self, obj, placed, local):
        self.obj, self.placed, self.local = obj, placed, local  # placed: [(shndx, cstart, size, raddr)]
        self.names = namesmod.names(retail()['p'])

    def by_name(self, n):
        if n in self.local:
            return self.local[n]
        if n in self.names:
            return self.names[n]
        return named_addr(n) if n else None

    def target(self, sec, off, rtype, symidx):
        """('addr', a) | ('data', shndx, offset) | ('unresolved', why). Order: code of this object
        by its place in a tagged function; then a proven name (this file's tags, the symbols list,
        an address name); then data of this object by content."""
        s = self.obj.syms[symidx]
        add = addend(self.obj, sec, off, rtype)
        defined = 0 < s['shndx'] < 0xff00
        if defined and self.obj.exec_(s['shndx']):
            val = s['value'] + add
            for psec, cstart, csize, raddr in self.placed:
                if psec == s['shndx'] and cstart <= val < cstart + csize:
                    return ('addr', raddr + val - cstart)
            sname = self.obj.sh[s['shndx']]['name']
            if sname.startswith('.gnu.linkonce.t.'):  # an inline function emitted out of line
                a = self.by_name(sname[len('.gnu.linkonce.t.'):])
                if a is not None:
                    return ('addr', a + val)
            return ('unresolved', f'{sname}+0x{val:x} is outside every tagged function')
        a = self.by_name(s['name']) if s['type'] != 3 else None
        if a is not None:
            return ('addr', a + add)
        if defined:
            if self.obj.sh[s['shndx']]['name'].startswith(DATA_PREFIXES):
                return ('data', s['shndx'], s['value'] + add)
            return ('unresolved', f'symbol in section {self.obj.sh[s["shndx"]]["name"]}')
        return ('unresolved', f'no address for symbol {s["name"] or "?"}')

    def check(self, tgt, rt, depth=0, lo=None):
        """None when the candidate reference tgt matches retail target rt, else a reason. When
        retail records only a LO16's low half (rt None, lo given), that half is what is compared."""
        if tgt[0] == 'unresolved':
            return tgt[1]
        if rt is None and lo is not None and tgt[0] == 'addr':
            return None if (tgt[1] - lo) & 0xffff == 0 else f'low half of 0x{tgt[1]:x}, retail low half {lo & 0xffff:#06x}'
        if rt is None:
            return 'retail target unknown (unpaired LO16 not recovered)'
        if tgt[0] == 'addr':
            return None if tgt[1] == rt else f'refers to 0x{tgt[1]:x}, retail 0x{rt:x}'
        _, sec, val = tgt
        p = retail()['p']
        sh = self.obj.sh[sec]
        if sh['type'] == SHT_NOBITS:
            rs = p.section_at(rt)
            return None if rs is not None and rs.name.startswith(('.bss', '.sbss')) else \
                f'candidate {sh["name"]}, retail 0x{rt:x} is not .bss'
        data = self.obj.data(sec)
        objs = [s for s in self.obj.syms if s['shndx'] == sec and s['type'] == 1 and s['size']
                and s['value'] <= val < s['value'] + s['size']]
        if objs:
            n = objs[0]['value'] + objs[0]['size'] - val
        elif 'str' in sh['name'] and b'\0' in data[val:]:
            n = data.index(b'\0', val) + 1 - val
        elif re.search(r'cst(\d+)', sh['name']):
            # a mergeable constant of N bytes; a reference may point inside it (the second
            # word of a double): compare the whole constant from its start on both sides
            size = int(re.search(r'cst(\d+)', sh['name']).group(1))
            inside = val % size
            val, rt, n = val - inside, rt - inside, size
        elif re.fullmatch(rb'[\x20-\x7e\t\n\r]*\0', data[val:data.find(b'\0', val) + 1] if b'\0' in data[val:val + 64] else b'x'):
            # a string literal in plain .rodata ($LC labels are not in the symbol table): the
            # literal is its text and its NUL; what follows is another literal
            n = data.index(b'\0', val) + 1 - val
        else:
            # other unsized data: it ends at the next symbol of the same section; with none after
            # it, compare up to 64 bytes
            nxt = [s['value'] for s in self.obj.syms if s['shndx'] == sec and s['value'] > val]
            n = (min(nxt) - val) if nxt else min(len(data) - val, 64)
        n = min(n, len(data) - val)
        if n <= 0:
            return f'reference past the end of {sh["name"]}'
        relmap = {r[0]: r for r in self.obj.rels.get(sec, [])}
        k = 0
        while k < n:
            if val + k in relmap:
                if depth < 2:
                    _, typ, si = relmap[val + k]
                    rr = retail_data_reloc(rt + k)
                    if rr is None or rr[0] != typ:
                        return f'data +{k}: relocation type {typ}, retail {rr[0] if rr else None}'
                    why = self.check(self.target(sec, val + k, typ, si), rr[1], depth + 1)
                    if why:
                        return f'data +{k}: {why}'
                k += 4
                continue
            try:
                rb = p.read(rt + k, 1)
            except ValueError:
                return f'retail 0x{rt + k:x} has no file bytes'
            if data[val + k:val + k + 1] != rb:
                return f'data byte +{k} differs ({data[val + k]:02x} vs {rb[0]:02x})'
            k += 1
        return None


# ------------------------------------------------------------------ grading

def tags(path):
    return [(k, int(a, 16), n) for k, a, n in TAG_RE.findall(open(path, encoding='latin-1').read())]


def masked(w, t):
    return w if not t else w & ~MASKS.get(t, 0xffffffff) & 0xffffffff


def locate(obj, tg):
    """placed [(shndx, cstart, size, raddr)], local {symbol: raddr}, found {raddr: symbol}, why {raddr: reason}"""
    placed, local, found, why = [], {}, {}, {}
    for kind, addr, name in tg:
        s, err = obj.find(name)
        if s is None:
            why[addr] = err
            continue
        size = obj.size_of(s)
        placed.append((s['shndx'], s['value'], size, addr))
        found[addr] = dict(s, size=size)
        local.setdefault(s['name'], addr)
        local.setdefault(name, addr)
    return placed, local, found, why


def grade_obj(obj, tg, verbose=False):
    c = retail()
    p, fmap = c['p'], c['funcs']
    placed, local, found, why = locate(obj, tg)
    res = Resolver(obj, placed, local)
    out = []
    for kind, addr, name in tg:
        if addr not in fmap:
            out.append(dict(kind=kind, addr=addr, name=name, status='BADADDR', detail='not a function start in funcs.csv'))
            continue
        if addr not in found:
            out.append(dict(kind=kind, addr=addr, name=name, status='MISSING', detail=why.get(addr, '')))
            continue
        s = found[addr]
        sec, cstart, size, rsize = s['shndx'], s['value'], s['size'], fmap[addr]
        orel = {o: (t, si) for o, t, si in obj.rels.get(sec, [])}
        n = max(size, rsize) // 4
        first, diffs, refbad, lines = None, 0, [], []
        for i in range(n):
            ra, co = addr + 4 * i, cstart + 4 * i
            rw = p.word(ra) if i < rsize // 4 else None
            cw = obj.word(sec, co) if i < size // 4 else None
            rr = retail_reloc(ra) if rw is not None else None
            rt = rr[0] if rr else 0
            ct, csym = orel.get(co, (0, None)) if cw is not None else (0, None)
            ok = rw is not None and cw is not None and rt == ct and masked(rw, rt) == masked(cw, ct)
            note = ''
            if ok and ct:
                note = res.check(res.target(sec, co, ct, csym), rr[1], lo=rr[2] if rr[0] == 6 else None)
                if note:
                    ok = False
                    refbad.append(f'+0x{4 * i:x}: {note}')
            if not ok:
                diffs += 1
                first = i if first is None else first
            if verbose:
                lines.append((i, rw, cw, ok, note))
        if size != rsize:
            st, det = 'SIZE', f'compiled {size} bytes, retail {rsize}; {diffs}/{n} words differ'
        elif diffs == 0:
            st, det = 'EXACT', f'{rsize} bytes'
        elif refbad and diffs == len(refbad):
            st, det = 'BADREF', f'{len(refbad)} reference(s) differ: ' + '; '.join(refbad[:3])
        else:
            st, det = 'DIFFERS', f'{diffs}/{n} words differ, first at +0x{4 * first:x}' + \
                (f'; references: ' + '; '.join(refbad[:2]) if refbad else '')
        out.append(dict(kind=kind, addr=addr, name=name, status=st, detail=det, lines=lines))
    return out, res, placed, found


def grade_file(src, ver=None, verbose=False):
    """(results, ctx). ctx = dict(obj, resolver, placed, found) or None when it did not compile."""
    tg = tags(src)
    try:
        r = cc.compile_file(src, ver)
    except RuntimeError as e:
        msg = str(e).strip().splitlines()
        return [dict(kind=k, addr=a, name=n, status='NOCOMPILE', detail=msg[-1] if msg else '')
                for k, a, n in tg], None
    obj = Obj(r['o'])
    out, res, placed, found = grade_obj(obj, tg, verbose)
    return out, dict(obj=obj, resolver=res, placed=placed, found=found)


def show(rel, r):
    print(f'{r["status"]:8s} 0x{r["addr"]:06x} {r["name"]:42s} {r["detail"]}  [{rel}]')
    for i, rw, cw, ok, note in r.get('lines') or []:
        if ok and r['status'] == 'EXACT':
            continue
        try:
            from allegrex import decode
            txt = decode(rw, r['addr'] + 4 * i).text() if rw is not None else ''
        except Exception:  # noqa: BLE001 (the listing is a convenience)
            txt = ''
        f = lambda w: '--------' if w is None else f'{w:08x}'  # noqa: E731
        print(f'   {"  " if ok else "!!"} +{4 * i:04x}  {f(rw)}  {f(cw)}  {txt:32s} {note or ""}')


# ------------------------------------------------------------------ selftest

def selftest():
    """Grade one EXACT function, then plant faults in the compiled object and in the names:
    each must be reported."""
    src = os.path.join(ROOT, 'src', 'system', 'AdhocControl.cpp')  # EXACT functions with external calls
    out, ctx = grade_file(src)
    exact = [r for r in out if r['status'] == 'EXACT']
    fails = []
    if not exact:
        fails.append(f'{src}: no EXACT function to plant into')
    obj = ctx['obj']
    tg = [(k, a, n) for k, a, n in tags(src)]
    # 1: flip an unrelocated word of the first EXACT function
    r0 = exact[0]
    s = ctx['found'][r0['addr']]
    rel = {o for o, _, _ in obj.rels.get(s['shndx'], [])}
    off = next((s['value'] + 4 * i for i in range(s['size'] // 4) if s['value'] + 4 * i not in rel
                and obj.word(s['shndx'], s['value'] + 4 * i)), None)
    if off is not None:
        d = bytearray(obj.d)
        struct.pack_into('<I', d, obj.sh[s['shndx']]['off'] + off, obj.word(s['shndx'], off) ^ (1 << 16))
        o2 = Obj.__new__(Obj)
        o2.__dict__.update(obj.__dict__, d=bytes(d))
        st = {r['addr']: r['status'] for r in grade_obj(o2, tg)[0]}
        print(f'planted word flip in 0x{r0["addr"]:06x}: {st[r0["addr"]]}')
        if st[r0['addr']] == 'EXACT':
            fails.append('a flipped word was not caught')
    # 2: move every named reference of the EXACT functions by 4 bytes
    namedrefs = [(r['addr'], o, si) for r in exact for o, t, si in obj.rels.get(ctx['found'][r['addr']]['shndx'], [])
                 if ctx['found'][r['addr']]['value'] <= o < ctx['found'][r['addr']]['value'] + ctx['found'][r['addr']]['size']
                 and t == 4 and not obj.syms[si]['shndx']]
    if not namedrefs:
        fails.append('no EXACT function with an external call to plant into')
    else:
        a0, _, si = namedrefs[0]
        nm = obj.syms[si]['name']
        saved = dict(namesmod._cache)
        n2 = dict(namesmod.names())
        base = n2.get(nm, named_addr(nm))
        if base is not None:
            n2[nm] = base + 4  # the names table is consulted before address names
            namesmod._cache['n'] = n2
            st = {r['addr']: r['status'] for r in grade_obj(obj, tg)[0]}
            print(f'planted wrong call target {nm} (+4) in 0x{a0:06x}: {st[a0]}')
            if st[a0] == 'EXACT':
                fails.append('a wrong call target was not caught')
        else:
            fails.append(f'no address for {nm} to plant')
        namesmod._cache.clear()
        namesmod._cache.update(saved)
    for f in fails:
        print('FAIL', f)
    print('selftest:', 'FAIL' if fails else 'PASS')
    return 1 if fails else 0


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--cc', choices=sorted(cc.COMPILERS), default=None)
    ap.add_argument('-v', '--verbose', action='store_true')
    ap.add_argument('--selftest', action='store_true')
    ap.add_argument('files', nargs='*')
    a = ap.parse_args()
    if a.selftest:
        return selftest()
    if not a.files:
        ap.error('give source files')
    total = {}
    for f in a.files:
        out, _ = grade_file(f, a.cc, a.verbose)
        rel = os.path.relpath(os.path.abspath(f), ROOT)
        for r in out:
            total[r['status']] = total.get(r['status'], 0) + 1
            show(rel, r)
    n = sum(total.values())
    print(f'== {total.get("EXACT", 0)}/{n} EXACT  (' + ', '.join(f'{k} {v}' for k, v in sorted(total.items())) + ')')
    return 0


if __name__ == '__main__':
    sys.exit(main())
