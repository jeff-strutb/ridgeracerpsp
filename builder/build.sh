#!/bin/sh
# builder/build.sh: build Ridge Racer Builder for macOS, Windows and Linux.
#
#   builder/build.sh [macos] [windows] [linux] [--here]     (none named: all three)
#
#   build/builder/dist/RidgeRacerBuilder-VERSION-macOS.zip      Ridge Racer Builder.app, universal: builds the game for
#                                                               the Mac, the iPhone and iPad, or Android
#   build/builder/dist/RidgeRacerBuilder-VERSION-Windows.zip    Ridge Racer Builder\RidgeRacerBuilder.exe and game\,
#                                                               x64: builds for Windows or Android
#   build/builder/dist/RidgeRacerBuilder-VERSION-Linux-x86_64.AppImage    for a PC, and
#   build/builder/dist/RidgeRacerBuilder-VERSION-Linux-arm64.AppImage     for a 64-bit ARM processor: each builds for
#                                                               Linux on either processor, or Android
#
# The .apk that each of them makes is for ARM and x86-64 both.
#
# Each carries the game (native/) compiled with none of the disc's data in it, and the converter that takes the data
# from the player's own disc image. check_payload.py proves the first before anything is packaged.
#
# The source is HEAD, or REV: a worktree of it at build/builder/tree, so what is released is what is committed.
# --here takes the files as they are instead, to try something out; release.sh does not take the result.
#
# VERSION: 1.05 unless set. Needs a Mac with Xcode, CMake, Ninja, Python 3, mingw-w64, LLVM's lld, squashfs, the
# Android SDK and NDK and a JDK, Boss Rally's tools/toolchains, and a sysroot and an AppImage runtime for ARM
# (toolchain/env.sh); FFmpeg's source is fetched once (toolchain/atrac3p.sh). The disc image (DISC) and its BOOT.BIN
# (BOOT) are read to know where the tables are and to prove that nothing of them ships; by default references/ and
# orig/us/, here or in the main checkout.
set -e
cd "$(dirname "$0")/.."
ROOT=$PWD
MAIN=$(cd "$(git rev-parse --path-format=absolute --git-common-dir)/.." && pwd)
DO_MAC=1 DO_WIN=1 DO_LINUX=1 HERE=
for a in "$@"; do
    case $a in
        --here) HERE=1 ;;
        macos|windows|linux) [ -n "$SOME" ] || { SOME=1; DO_MAC='' DO_WIN='' DO_LINUX=''; } ;;
        *) echo "build.sh: macos, windows, linux or --here (got $a)" >&2; exit 2 ;;
    esac
    case $a in macos) DO_MAC=1 ;; windows) DO_WIN=1 ;; linux) DO_LINUX=1 ;; esac
done
VERSION=${VERSION:-1.05}
B=$ROOT/build/builder
DIST=$B/dist
LOG=$B/log
found() { for f in "$@"; do [ ! -f "$f" ] || { echo "$f"; return; }; done; echo "build.sh: $1 is missing" >&2; exit 1; }
ISO="references/Ridge Racer (USA) (En,Fr,De,Es,It).iso"
DISC=${DISC:-$(found "$ROOT/$ISO" "$MAIN/$ISO")}
BOOT=${BOOT:-$(found "$ROOT/orig/us/BOOT.BIN" "$MAIN/orig/us/BOOT.BIN")}
export RR_BUILD_TOOLS="$ROOT/build/toolchains"
mkdir -p "$DIST" "$LOG"

# a step, its words kept in a log
run() {     # NAME COMMAND...
    log=$LOG/$1.log
    echo "$1"
    shift
    "$@" > "$log" 2>&1 || { grep -E "error|Error" "$log" | head -20; tail -15 "$log"; echo "build.sh: failed ($log)" >&2; exit 1; }
}

# ---- the source ----
if [ -n "$HERE" ]; then
    TREE=$ROOT REV=uncommitted
else
    TREE=$B/tree REV=$(git rev-parse "${REV:-HEAD}")     # (release.sh: the commit that it tags)
    if [ -d "$TREE" ]; then
        git worktree remove --force "$TREE" 2> /dev/null || rm -rf "$TREE"
        git worktree prune
    fi
    git worktree add -q --detach "$TREE" "$REV"
fi
echo "Ridge Racer Builder $VERSION, from $REV"
rm -f "$DIST/REV"
cd "$TREE"
. builder/toolchain/env.sh
WSTRIP=x86_64-w64-mingw32-strip

run atrac3p builder/toolchain/atrac3p.sh

# ---- where the game's tables are (no value of them) ----
TABLES=$B/tables
rm -rf "$TABLES" && mkdir -p "$TABLES"
tables() { (cd native && sh tools/layout32.sh include/rr/rr_types.h && python3 tools/liftdata.py "$BOOT" --tables "$TABLES"); }
run tables tables

# ---- the game for each system, without the disc's data ----
cross() {   # SYSTEM
    cmake -S native -B build/native/bare-$1 -G Ninja "-DCMAKE_TOOLCHAIN_FILE=$TREE/native/tools/toolchains/$1.cmake" \
        "-DRR_TABLES_DIR=$TABLES" && cmake --build build/native/bare-$1 --target ridgeracer
}
G=$TREE/build/native
P=$B/payload
rm -rf "$P" && mkdir -p "$P/android"
run game-android native/android/build.sh --bare "$TABLES"
cp "$G/bare-android/game.apk" "$P/android/game.apk"
set -- "$P/android/game.apk"
if [ -n "$DO_MAC" ]; then
    run game-macos native/package_app.sh --bare "$TABLES"
    run game-ios native/ios/build.sh --bare "$TABLES"
    mkdir -p "$P/mac" "$P/ios"
    cp -R "$G/bare-macos/Ridge Racer.app" "$P/mac/app"
    cp -R "$G/bare-ios/Ridge Racer.app" "$P/ios/app"
    cp builder/src/mac/ios_sign.sh "$P/ios/ios_sign.sh"
    set -- "$@" "$P/mac/app/Contents/MacOS/ridgeracer" "$P/ios/app/ridgeracer"
fi
if [ -n "$DO_WIN" ]; then
    run game-windows cross windows
    mkdir -p "$P/windows"
    $WSTRIP -o "$P/windows/Ridge Racer.exe" "$G/bare-windows/ridgeracer.exe"
    set -- "$@" "$P/windows/Ridge Racer.exe"
fi
if [ -n "$DO_LINUX" ]; then
    run sdl3-arm64 native/tools/toolchains/sdl3-arm64.sh
    for A in x86_64 arm64; do
        [ $A = arm64 ] && SYS=linux-arm64 || SYS=linux
        D=$P/linux-$A
        run game-linux-$A cross $SYS
        mkdir -p "$D"
        "$LLVM_BIN/llvm-strip" -o "$D/Ridge Racer" "$G/bare-$SYS/ridgeracer"
        # SDL's assertions name the files that it was built from: without the folder of this computer they were in
        python3 - "$D/Ridge Racer" "$RR_TOOLCHAINS/" <<'PY'
import re, sys
path, folder = sys.argv[1], sys.argv[2].encode()
b = open(path, 'rb').read()
b = re.sub(re.escape(folder) + rb'([^\0]*)', lambda m: m.group(1) + bytes(len(folder)), b)
open(path, 'wb').write(b)
PY
        chmod 755 "$D/Ridge Racer"
        cp native/icon/linux.png "$D/icon.png"
        set -- "$@" "$D/Ridge Racer"
    done
fi

# ---- the builder's own program for each system ----
builder() { # SYSTEM OUT COMPILER ARGS...: the core, the converter and FFmpeg's decoder with ARGS
    sys=$1 out=$2
    shift 2
    # shellcheck disable=SC2046
    "$@" -std=gnu17 -O2 -Wall -Wno-unused-function -ffp-contract=off -fno-strict-aliasing -fsigned-char "-ffile-prefix-map=$B/=" \
        -DRRC_LIBRARY -DRR_TABLES_DATA=1 "-DRB_VERSION=\"$VERSION\"" -Inative/include -Inative/platform \
        -Inative/convert -Ibuilder/src/core "-I$RR_BUILD_TOOLS/atrac3p/$sys/include" \
        builder/src/core/*.c $(ls native/convert/*.c | grep -v conv_at3.c) native/platform/audio/flac.c \
        "$TABLES/rr_recipe.c" "$RR_BUILD_TOOLS/atrac3p/$sys/lib/libavcodec.a" \
        "$RR_BUILD_TOOLS/atrac3p/$sys/lib/libavutil.a" $LIBS -o "$out"
}
W=$B/work
rm -rf "$W" && mkdir -p "$W"
cat builder/LICENSES.txt "$RR_BUILD_TOOLS/ffmpeg-src/COPYING.LGPLv2.1" > "$W/Licenses.txt"
if [ -n "$DO_MAC" ]; then
    LIBS="-lm -framework Cocoa"
    for A in arm64 x86_64; do
        # (main.m takes the front end's one more option with it: the C files do not mind)
        run builder-macos-$A builder macos-$A "$W/builder-$A" clang -arch $A -mmacosx-version-min=12.0 -fobjc-arc \
            -Wno-unused-command-line-argument builder/src/mac/main.m
    done
    APP="$W/mac/Ridge Racer Builder.app"
    mkdir -p "$APP/Contents/MacOS" "$APP/Contents/Resources"
    lipo -create "$W/builder-arm64" "$W/builder-x86_64" -output "$APP/Contents/MacOS/RidgeRacerBuilder"
    strip -S -x "$APP/Contents/MacOS/RidgeRacerBuilder"
    set -- "$@" "$APP/Contents/MacOS/RidgeRacerBuilder"
fi
if [ -n "$DO_WIN" ]; then
    WIN="$W/win/Ridge Racer Builder"
    mkdir -p "$WIN/game"
    cat > "$W/payload.h" <<HEADER
#define RB_VER_MAJOR ${VERSION%%.*}
#define RB_VER_MINOR $(echo "${VERSION#*.}" | sed 's/^0*\([0-9]\)/\1/')
#define RB_VERSION_STR "$VERSION"
HEADER
    x86_64-w64-mingw32-windres -I"$W" -Ibuilder/src/win -Inative/icon builder/src/win/builder.rc -O coff -o "$W/builder.res.o"
    LIBS="-lbcrypt -lcomctl32 -lole32 -lshell32 -luuid -lm -lpthread"
    run builder-windows builder windows "$WIN/RidgeRacerBuilder.exe" x86_64-w64-mingw32-gcc -municode -mwindows -static -s \
        -DUNICODE -D_UNICODE -D__USE_MINGW_ANSI_STDIO=1 builder/src/win/main.c "$W/builder.res.o"
    set -- "$@" "$WIN/RidgeRacerBuilder.exe"
fi
if [ -n "$DO_LINUX" ]; then
    LIBS="-ldl -lm -lpthread"
    for A in x86_64 arm64; do
        [ $A = arm64 ] && CPU=aarch64 || CPU=$A
        AD=$W/linux-$A/RidgeRacerBuilder.AppDir
        mkdir -p "$AD/usr/bin"
        run builder-linux-$A builder linux-$A "$AD/usr/bin/RidgeRacerBuilder" "$LINUXCC" $CPU -static-libgcc \
            builder/src/linux/main.c
        "$LLVM_BIN/llvm-strip" "$AD/usr/bin/RidgeRacerBuilder"
        set -- "$@" "$AD/usr/bin/RidgeRacerBuilder"
    done
fi

# ---- nothing of the disc, and nothing of this computer ----
python3 builder/check_payload.py "$DISC" "$BOOT" "$@"
for f in "$@"; do
    if LC_ALL=C grep -aqF "$HOME" "$f"; then
        echo "build.sh: $f names a folder of this computer:" >&2
        LC_ALL=C grep -aoF "$HOME" "$f" | sort | uniq -c >&2
        exit 1
    fi
done

# ---- macOS: Ridge Racer Builder.app ----
if [ -n "$DO_MAC" ]; then
    mkdir -p "$APP/Contents/Resources/payload"
    sed "s/@VERSION@/$VERSION/g" builder/src/mac/Info.plist > "$APP/Contents/Info.plist"
    printf 'APPL????' > "$APP/Contents/PkgInfo"
    cp native/icon/macos.icns "$APP/Contents/Resources/AppIcon.icns"
    cp "$W/Licenses.txt" "$APP/Contents/Resources/Licenses.txt"
    cp "$W/Licenses.txt" "$W/mac/Licenses.txt"
    cp -R "$P/mac" "$P/ios" "$P/android" "$APP/Contents/Resources/payload/"
    codesign --force --sign - "$APP"
    codesign --verify --deep --strict "$APP"
    rm -f "$DIST"/RidgeRacerBuilder-*-macOS.zip
    ditto -c -k "$W/mac" "$DIST/RidgeRacerBuilder-$VERSION-macOS.zip"
fi

# ---- Windows: the program with the game beside it as plain files ----
if [ -n "$DO_WIN" ]; then
    cp -R "$P/windows" "$P/android" "$WIN/game/"
    cp "$W/Licenses.txt" "$WIN/"
    rm -f "$DIST"/RidgeRacerBuilder-*-Windows.zip
    (cd "$W/win" && zip -qrX "$DIST/RidgeRacerBuilder-$VERSION-Windows.zip" "Ridge Racer Builder")
fi

# ---- Linux: the AppImages: the runtime, and after it a squashfs of the AppDir ----
if [ -n "$DO_LINUX" ]; then
    rm -f "$DIST"/RidgeRacerBuilder-*-Linux-*.AppImage
    for A in x86_64 arm64; do
        [ $A = arm64 ] && RUNTIME=$ARM_RUNTIME || RUNTIME=$RR_TOOLCHAINS/linux/appimage/runtime-x86_64
        AD=$W/linux-$A/RidgeRacerBuilder.AppDir
        SHARE=$AD/usr/share/ridge-racer-builder
        IMAGE=$DIST/RidgeRacerBuilder-$VERSION-Linux-$A.AppImage
        mkdir -p "$SHARE/game"
        cp -R "$P/linux-x86_64" "$P/linux-arm64" "$P/android" "$SHARE/game/"
        cp "$W/Licenses.txt" "$SHARE/"
        ln -s usr/bin/RidgeRacerBuilder "$AD/AppRun"
        cp native/icon/linux.png "$AD/ridge-racer-builder.png"
        ln -s ridge-racer-builder.png "$AD/.DirIcon"
        cat > "$AD/ridge-racer-builder.desktop" <<DESKTOP
[Desktop Entry]
Type=Application
Name=Ridge Racer Builder
Comment=Builds the native game of Ridge Racer from your own disc
Exec=RidgeRacerBuilder
Icon=ridge-racer-builder
Terminal=false
Categories=Game;
X-AppImage-Version=$VERSION
DESKTOP
        mksquashfs "$AD" "$W/builder-$A.squashfs" -root-owned -noappend -no-xattrs -comp zstd -quiet -no-progress
        cat "$RUNTIME" "$W/builder-$A.squashfs" > "$IMAGE"
        chmod 755 "$IMAGE"
    done
fi

if [ -z "$HERE" ]; then
    cd "$ROOT"
    git worktree remove --force "$TREE"
fi
echo "$REV" > "$DIST/REV"               # what these are from (release.sh --no-build)
ls -la "$DIST"
