# Ridge Racer (PSP) decompilation

A decompilation of *Ridge Racer* for the PSP (USA, `BOOT.BIN`) to C and C++ that compiles
back to the original bytes.

## Progress

<!-- progress:start -->
Measured 2026-12-22 by `python3 tools/progress.py` at `4be757b`.

| | Routines | Bytes | Share |
|---|---|---|---|
| Game code (the official count) | 3,369 | 897,740 | |
| **M1** byte exact | 3,349 | 879,280 | **97.9%** |
| **M2** byte exact and fully symbolic | 3,349 | 879,280 | **97.9%** |

Unknown code (decompiled and tracked, not counted until identified): M1 97.5%, M2 97.5% of
239,632 B. Library code is its own project. The image rebuilds with 0 differing bytes.
<!-- progress:end -->

## The standard

The game was compiled from C++ and C by SCE's GCC 3.3.3 for the Allegrex CPU, so one
source carries both proofs. A function is done when its source, compiled with
`psp-gcc-1.3.1-nocmov` and its object file's flags, gives the original's words and
relocations. **M1** counts those functions in code bytes over the game code (copies once),
and **M2** counts the ones that are also fully named. See [docs/STANDARD.md](docs/STANDARD.md).

## Building

```sh
./setup.sh                               # extract and verify the reference files
python3 tools/toolchains/cc.py --setup   # unpack the compilers on the compile host
python3 tools/image.py                   # rebuild BOOT.BIN: must be 0 differing bytes
python3 tools/progress.py                # grade every source; M1 and M2
```

The compilers are 32-bit Linux programs: on a Mac they run in a local Lima VM
([docs/COMPILER.md](docs/COMPILER.md)). The original game files are not included.

## Docs

- [docs/STANDARD.md](docs/STANDARD.md): the standard and its rulings
- [docs/WRITER.md](docs/WRITER.md): how each function is written
- [docs/HANDBOOK.md](docs/HANDBOOK.md): compiler findings, one rule per finding
- [docs/COMPILER.md](docs/COMPILER.md): the compiler, flags and how they were settled
- [docs/DENOMINATOR.md](docs/DENOMINATOR.md): the static map of the binary
