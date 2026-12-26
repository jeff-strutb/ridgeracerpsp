# Ridge Racer Builder

A native app for macOS, Windows and Linux that builds Ridge Racer from the player's own disc: the native game
(`native/`), compiled beforehand, with the data converted from the player's disc image. Nothing here ships game data,
and the player needs no compiler, ffmpeg, Python or Android tools.

| It runs on | and builds for |
|---|---|
| macOS 12 or later, Apple silicon and Intel | the Mac, the iPhone and iPad, Android |
| Windows 10 or later, 64-bit | Windows, Android |
| Linux on x86-64 with glibc 2.31 or later, or on 64-bit ARM with glibc 2.35 or later; GTK 3 for the window | Linux on either processor, Android |

## What the player sees

1. **What to build for.**
2. **The disc image and the folder to build into.** The builder shows the MD5 that it expects (Redump's
   *Ridge Racer (USA) (En,Fr,De,Es,It)*) and the file's own. Another dump of the same disc, with the original's
   program on it, is taken with a remark; anything else is refused with the reason: another region, a compressed image,
   an archive.
3. **The build,** with progress. It is made in a hidden folder at its destination and moved into place when it is
   whole. Cancel leaves nothing behind.
4. **The result,** or why there is none.

An earlier build is replaced after asking, and only when it carries the builder's marker. Saves are in the player's
own folders, never in what is replaced.

| Target | Result | |
|---|---|---|
| Mac | `Ridge Racer.app` | the data is in it; sealed with a signature that has no name |
| iPhone, iPad | `Ridge Racer.ipa` | signed with the player's Xcode signing when the Mac has a certificate with a provisioning profile for it (`src/mac/ios_sign.sh`), else unsigned, which the first page says |
| Android | `Ridge Racer.apk` | arm64 and x86-64 in one, whichever computer the builder runs on; signed with a key made once per player (`android-signing.key` in the builder's folder among the player's application data). `native/android/build.sh` has a key of its own, so neither build updates the other's |
| Windows | folder `Ridge Racer` | `Ridge Racer.exe` and `rrdata.bin` |
| Linux | folder `Ridge Racer` | the program, `rrdata.bin`, the icon and `Ridge Racer.desktop` |
| Linux on the other processor | folder `Ridge Racer (ARM)` or `Ridge Racer (x86-64)` | the same without `Ridge Racer.desktop`, to copy to the computer it is for |

Each is about 2 GB, and needs 3.2 GB (.ipa and .apk: 4 GB) free while it is made.

Without the window, and for scripts, on every system:

```sh
RidgeRacerBuilder --target mac|ios|windows|linux|linux-x86_64|linux-arm64|android --disc DISC.iso --dest FOLDER --build
```

`linux` is Linux on the processor that the builder runs on. Without `--build` the window opens with these choices made. The exit code is 0 when the build was made.

## How it works

- **The game** is compiled as from source, with one difference: its tables, which a build from source takes out of
  `BOOT.BIN` as C (`native/tools/liftdata.py`), are empty and filled from `rrdata.bin` when the game starts. `liftdata.py
  --tables` writes where each belongs, and no value (`native/platform/os/tables.c`, `native/convert/conv_tables.c`).
- **The converter** (`native/convert/`) is the one that a build from source uses, linked in. The jingles and the
  movies' sound are ATRAC3plus: a build from source has the ffmpeg program decode them, the builder carries FFmpeg's
  decoder (`src/core/at3.c`, `toolchain/atrac3p.sh`), which is under the LGPL ([LICENSES.txt](LICENSES.txt)).
- **The packages** are written in C: the zip of the .ipa and the .apk, and the .apk's signature (APK Signature Scheme
  v2, ECDSA P-256). `rrdata.bin` lies in the .apk uncompressed at the start of a page, as the game maps it from there.

## Layout

| | |
|---|---|
| `src/core/` | portable C: the check, the build (`build.c`), zip, .apk signing, ATRAC3plus, the command line (`cli.c`) |
| `src/mac/`, `src/win/`, `src/linux/` | the front ends: AppKit, Win32, GTK 3 (opened while it runs, not linked) |
| `toolchain/` | the cross compilers and FFmpeg's decoder |
| `build.sh` | builds all four into `build/builder/dist/` |
| `check_payload.py` | proves that what ships holds none of the disc's data |
| `release.sh` | builds and publishes them as a GitHub release |

## Building it

```sh
builder/build.sh                 # the four downloads (two for Linux), from HEAD
builder/build.sh macos --here    # one of them, from the files as they are
builder/release.sh --dry-run     # the release's notes and files, nothing published
builder/release.sh               # tag vVERSION at HEAD (already pushed) and publish
```

It is built on a Mac with Xcode, CMake, Ninja, Python 3, a JDK, the Android SDK and NDK, and Homebrew's `mingw-w64`, `lld`
and `squashfs`. The cross toolchains are [Boss Rally's](https://github.com/jeff-strutb/brally) `tools/toolchains`, in a
checkout beside this one or where `RR_TOOLCHAINS` says; Linux on ARM needs a sysroot and an AppImage runtime of its own
(`toolchain/env.sh`). The disc image and its `BOOT.BIN` are read too: for where the
tables are, and by `check_payload.py`.

`RB_SNAPSHOT=DIR RB_SNAPSHOT_QUIT=1` makes the Mac app write its pages to DIR as PNGs without showing a window.
