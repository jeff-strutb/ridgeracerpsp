#!/usr/bin/env python3
"""check_payload.py -- prove that what the builder ships carries none of the disc's data.

The programs in a release are built with the data left out: the game's tables come from the player's disc when the
game is built (native/tools/liftdata.py --tables), and so does everything else. This takes windows of 32 bytes
from the disc, keeps those with enough different bytes to mean something, and fails if a shipped file has one of
them anywhere:

    the program's data (BOOT.BIN, all that is not code)    a window every 16 bytes
    the whole disc image                                   a window every 512 bytes

So 48 bytes in a row of a table, or 544 of a picture, model, sound or movie, are found. A window that is text (names
of files and classes, which the decompiled source has too) is counted but does not fail. An .apk is looked at file by
file, unpacked.

Some numbers are in the program because they are in its C, which is in this repository (KNOWN, below): they are let
through at those places only, and none of the tables that come from the disc may be among them.

    check_payload.py DISC.iso BOOT.BIN FILE...
"""
import glob
import mmap
import os
import re
import struct
import sys
import zipfile

WIN = 32
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# (address in the program, bytes, where the same numbers are)
KNOWN = [
    (0x1a1800, 0x020, 'native/src/race/CarModel.c: angles'),
    (0x1a1d50, 0x270, 'native/src/sequence/RallyX.c: its texts'),
    (0x1a20f0, 0x020, 'constants of expressions'),
    (0x1aa5e0, 0x110, 'native/src/race/CamShake.c: the noise'),
    (0x1abed0, 0x020, 'native/src/system/FastMath.c: coefficients'),
    (0x1ad500, 0x080, 'native/src/sound/EngineCurve.c: cubes'),
    (0x1aea90, 0x020, 'constants of expressions'),
    (0x1b0460, 0x030, 'constants of expressions: km/h, pi'),
    (0x1b0c00, 0x230, 'native/src/race/Race2DPieces.c'),
    (0x1b1860, 0x020, 'native/src/race/Race2DBeforeRace.c'),
    (0x1b3e60, 0x1c00, 'the C library: series of sin, exp, log, pow; digits of 2/pi; powers of ten'),
]


def meaningful(w):
    return len(set(w)) >= 12


def is_text(w):
    return all(32 <= b < 127 or b in (0, 9, 10, 13) for b in w)


def program_windows(path):
    """The windows of the sections of BOOT.BIN that hold values: loaded, in the file, and not code."""
    p = open(path, 'rb').read()
    shoff, = struct.unpack_from('<I', p, 0x20)
    size, count = struct.unpack_from('<HH', p, 0x2e)
    out = {}
    for i in range(count):
        _, kind, flags, _, off, n = struct.unpack_from('<6I', p, shoff + i * size)
        if kind != 1 or not flags & 2 or flags & 4:         # PROGBITS, ALLOC, not EXECINSTR
            continue
        for o in range(off, off + n - WIN + 1, 16):
            w = p[o:o + WIN]
            if meaningful(w):
                out.setdefault(w, 'BOOT.BIN at 0x%x' % o)
    return out


def known_windows(path):
    """Every window that is wholly in KNOWN, at any byte."""
    p = open(path, 'rb').read()
    first, = struct.unpack_from('<I', p, struct.unpack_from('<I', p, 0x20)[0] + 3 * 40 + 16)    # .text in the file
    base = first - struct.unpack_from('<I', p, struct.unpack_from('<I', p, 0x20)[0] + 3 * 40 + 12)[0]
    tables = [int(a, 16) for f in glob.glob(HERE + '/native/include/**/*.h', recursive=True)
              for a in re.findall(r'RR_DATA\((0x[0-9a-fA-F]+)\)', open(f).read())]
    if len(tables) < 100:
        sys.exit('check_payload: the headers name no tables')
    out = set()
    for at, n, where in KNOWN:
        inside = [t for t in tables if at <= t < at + n]
        if inside:
            sys.exit('check_payload: a table of the disc is in KNOWN: 0x%x (%s)' % (inside[0], where))
        for o in range(at + base, at + base + n - WIN + 1):
            out.add(p[o:o + WIN])
    return out


def disc_windows(path):
    out = set()
    with open(path, 'rb') as f, mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as m:
        for o in range(0, len(m) - WIN + 1, 512):
            w = m[o:o + WIN]
            if meaningful(w):
                out.add(w)
    return out


def bodies(path):
    if path.endswith('.apk'):
        with zipfile.ZipFile(path) as z:
            for n in z.namelist():
                yield '%s: %s' % (os.path.basename(path), n), z.read(n)
    else:
        yield os.path.relpath(path), open(path, 'rb').read()


def main():
    if len(sys.argv) < 4:
        sys.exit(__doc__)
    program, disc, known = program_windows(sys.argv[2]), disc_windows(sys.argv[1]), known_windows(sys.argv[2])
    if len(program) < 1000 or len(disc) < 100000:
        sys.exit('check_payload: too little was read from the disc to prove anything')
    print('check_payload: %d windows of the program, %d of the disc' % (len(program), len(disc)))
    bad = 0
    for path in sys.argv[3:]:
        for name, body in bodies(path):
            hits = text = source = 0
            for i in range(len(body) - WIN + 1):
                w = body[i:i + WIN]
                if w not in program and w not in disc:
                    continue
                if is_text(w):
                    text += 1
                    continue
                if w in known:
                    source += 1
                    continue
                hits += 1
                if hits <= 3:
                    print('%s: at 0x%x, %s' % (name, i, program.get(w, 'the disc')))
            print('%s: %d windows found (and %d of the C\'s own numbers, %d of text)' % (name, hits, source, text))
            bad += hits
    if bad:
        sys.exit('check_payload: data of the disc is in what ships')
    print('check_payload: clean')


if __name__ == '__main__':
    main()
