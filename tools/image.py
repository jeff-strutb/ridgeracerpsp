#!/usr/bin/env python3
"""Rebuild the USA BOOT.BIN from every filed function and compare it with retail.

    image.py            must end with 0 differing bytes and 0 problems (exit 0)
    image.py --plant    the same build with one byte of one placed function changed: must fail

For every source under src/ (not src/control/), each `@implements` function is graded
(tools/grade.py). A function that is not EXACT is a problem. Each EXACT function is placed at
its retail address: the compiled bytes, with every relocated field written from the target the
grader resolved (a data reference takes retail's target, whose contents the grader proved
equal), and its entry in .rel.text regenerated at the position retail's entry for that word
occupies (type, offset base, address base). Everything else comes from the original. The whole
file is then compared byte for byte.
"""
import glob
import hashlib
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path[:0] = [os.path.join(ROOT, 'tools'), os.path.join(ROOT, 'tools', 'analysis')]
import grade  # noqa: E402
from prx import SHT_PSPREL  # noqa: E402


def sources():
    return sorted(f for f in glob.glob(os.path.join(ROOT, 'src', '**', '*.c*'), recursive=True)
                  if '/src/control/' not in f and f.endswith(('.c', '.cpp', '.cc')))


def digest(paths):
    h = hashlib.sha256()
    for p in paths:
        h.update(open(p, 'rb').read())
    return h.hexdigest()


def main(argv):
    plant = '--plant' in argv
    srcs = sources()
    before = digest(srcs)
    c = grade.retail()
    p = c['p']
    img = bytearray(p.data)
    segs = p.segments

    def seg_of(addr):
        for g in segs:
            if g.vaddr <= addr < g.vaddr + max(g.memsz, g.filesz):
                return g.index
        return max(g.index for g in segs if g.vaddr <= addr)

    # retail relocation entries for code: address -> file offset of the entry
    entry_at = {}
    for s in p.sections:
        if s.type == SHT_PSPREL and p.sections[s.info].execinstr:
            for k in range(s.size // 8):
                off, info = struct.unpack_from('<II', p.data, s.offset + 8 * k)
                entry_at.setdefault(segs[(info >> 8) & 0xff].vaddr + off, s.offset + 8 * k)

    problems, claimed, placed_n = [], [], 0
    for src in srcs:
        rel = os.path.relpath(src, ROOT)
        results, ctx = grade.grade_file(src)
        for r in results:
            if r['kind'] != 'implements':
                continue
            if r['status'] != 'EXACT':
                problems.append(f'{rel}: 0x{r["addr"]:06x} {r["name"]}: {r["status"]} {r["detail"]}')
                continue
            obj, res = ctx['obj'], ctx['resolver']
            s = ctx['found'][r['addr']]
            addr, sec, cstart, size = r['addr'], s['shndx'], s['value'], s['size']
            if any(a < addr + size and addr < b for a, b in claimed):
                problems.append(f'{rel}: 0x{addr:06x}: overlaps another placed function')
                continue
            claimed.append((addr, addr + size))
            body = bytearray(obj.data(sec)[cstart:cstart + size])
            for off, rtype, si in obj.rels.get(sec, []):
                if not cstart <= off < cstart + size:
                    continue
                at = addr + off - cstart
                tgt = res.target(sec, off, rtype, si)
                rr = grade.retail_reloc(at)
                if tgt[0] == 'addr':
                    t = tgt[1]
                elif tgt[0] == 'data' and rr and rr[1] is not None:
                    t = rr[1]  # the grader proved the contents equal
                else:
                    problems.append(f'{rel}: 0x{at:06x}: reference cannot be placed ({tgt[-1]})')
                    continue
                ab = 0 if rtype == 4 else seg_of(t)
                v = t - segs[ab].vaddr
                w = struct.unpack_from('<I', body, off - cstart)[0]
                if rtype == 4:
                    w = (w & 0xfc000000) | ((v >> 2) & 0x03ffffff)
                elif rtype == 5:
                    w = (w & 0xffff0000) | (((v + 0x8000) >> 16) & 0xffff)
                elif rtype == 6:
                    w = (w & 0xffff0000) | (v & 0xffff)
                elif rtype == 2:
                    w = v & 0xffffffff
                struct.pack_into('<I', body, off - cstart, w)
                eo = entry_at.get(at)
                if eo is None:
                    problems.append(f'{rel}: 0x{at:06x}: relocation where retail has none')
                    continue
                ob = seg_of(at)
                struct.pack_into('<II', img, eo, at - segs[ob].vaddr, rtype | (ob << 8) | (ab << 16))
            if plant and placed_n == 0:
                body[0] ^= 0x01
            o = p._file_off(addr)
            img[o:o + size] = body
            placed_n += 1
    if digest(srcs) != before:
        print('image: sources changed during the run; nothing to report')
        return 2
    ndiff = sum(1 for a, b in zip(img, p.data) if a != b) + abs(len(img) - len(p.data))
    ok = not problems and ndiff == 0
    os.makedirs(os.path.join(ROOT, 'build', 'image'), exist_ok=True)
    out = os.path.join(ROOT, 'build', 'image', 'BOOT.BIN' if ok else 'BOOT.BIN.FAILED')
    open(out, 'wb').write(img)
    for x in problems:
        print('  ' + x)
    print(f'image: {placed_n} functions placed from {len(srcs)} sources; {ndiff} differing bytes; '
          f'{len(problems)} problem(s){" (planted)" if plant else ""} -> {os.path.relpath(out, ROOT)}')
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
