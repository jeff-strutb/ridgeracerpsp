#!/usr/bin/env python3
"""Copy one file out of an ISO 9660 image, with no tools beyond Python.

    python3 tools/common/isoget.py IMAGE PATH/IN/ISO OUT [--md5 HEX]

Walks the directory records from the primary volume descriptor (sector 16), matching names
case-insensitively without their ';1' version suffix, and streams the file's extent to OUT.
With --md5 it exits 1 when the copy's MD5 differs.
"""
import hashlib
import struct
import sys

SECTOR = 2048


def records(f, lba, size):
    """(name, lba, size, is_dir) for every record of the directory extent at lba."""
    f.seek(lba * SECTOR)
    data = f.read(size)
    o = 0
    while o < len(data):
        n = data[o]
        if n == 0:  # records never cross a sector: skip to the next one
            o = (o // SECTOR + 1) * SECTOR
            continue
        ext, = struct.unpack_from('<I', data, o + 2)
        length, = struct.unpack_from('<I', data, o + 10)
        flags, nlen = data[o + 25], data[o + 32]
        name = data[o + 33:o + 33 + nlen].decode('ascii', 'replace').split(';')[0]
        yield name, ext, length, bool(flags & 2)
        o += n


def main():
    args = sys.argv[1:]
    want = None
    if '--md5' in args:
        i = args.index('--md5')
        want = args[i + 1].lower()
        del args[i:i + 2]
    image, path, out = args
    with open(image, 'rb') as f:
        f.seek(16 * SECTOR)
        pvd = f.read(SECTOR)
        if pvd[0] != 1 or pvd[1:6] != b'CD001':
            raise SystemExit(f'{image}: no primary volume descriptor at sector 16')
        lba, = struct.unpack_from('<I', pvd, 156 + 2)
        size, = struct.unpack_from('<I', pvd, 156 + 10)
        parts = [p for p in path.split('/') if p]
        for k, part in enumerate(parts):
            for name, ext, length, is_dir in records(f, lba, size):
                if name.upper() == part.upper() and is_dir == (k < len(parts) - 1):
                    lba, size = ext, length
                    break
            else:
                raise SystemExit(f'{image}: {path}: {part} not found')
        h = hashlib.md5()
        f.seek(lba * SECTOR)
        left = size
        with open(out, 'wb') as o:
            while left:
                chunk = f.read(min(left, 1 << 20))
                if not chunk:
                    raise SystemExit(f'{image}: {path}: image ends inside the file')
                o.write(chunk)
                h.update(chunk)
                left -= len(chunk)
    if want and h.hexdigest() != want:
        raise SystemExit(f'{out}: MD5 {h.hexdigest()}, expected {want}')


if __name__ == '__main__':
    main()
