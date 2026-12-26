#!/bin/sh
# builder/toolchain/atrac3p.sh: FFmpeg's ATRAC3plus decoder, and nothing else of FFmpeg, as a static
# library for each system the builder runs on.
#
#   builder/toolchain/atrac3p.sh [macos-arm64] [macos-x86_64] [windows] [linux-x86_64] [linux-arm64]
#                                (none named: all)
#
# The jingles and the movies' sound on the disc are ATRAC3plus. A build from source has the ffmpeg program
# decode them (native/convert/conv_at3.c); players have none, so the builder carries the decoder
# (builder/src/core/at3.c). It is the same one, without its assembly, so every system hears the same samples.
#
# FFmpeg is LGPL 2.1 or later, and configured here with nothing that would change that. Its notice goes into
# every download (builder/LICENSES.txt); its source is the release named below, unchanged.
#
# Out: $OUT/SYSTEM/{include,lib}. OUT defaults to build/toolchains/atrac3p. The source is fetched once (12 MB).
set -e
cd "$(dirname "$0")/../.."
VERSION=9.0.2
SHA256=8c3850283eb25fa026482078a04051e0be17347b09ef81a0849bec15a96e002e
T=${RR_BUILD_TOOLS:-$PWD/build/toolchains}
OUT=${OUT:-$T/atrac3p}
SRC=$T/ffmpeg-src
. builder/toolchain/env.sh
[ $# -gt 0 ] || set -- macos-arm64 macos-x86_64 windows linux-x86_64 linux-arm64
need=
for s in "$@"; do [ -f "$OUT/$s/lib/libavcodec.a" ] || need="$need $s"; done
[ -n "$need" ] || exit 0

if [ ! -f "$SRC/configure" ]; then
    mkdir -p "$T/dl" "$SRC"
    [ -f "$T/dl/ffmpeg.tar.xz" ] || curl -L --fail -o "$T/dl/ffmpeg.tar.xz" "https://ffmpeg.org/releases/ffmpeg-$VERSION.tar.xz"
    [ "$(shasum -a 256 "$T/dl/ffmpeg.tar.xz" | cut -d' ' -f1)" = $SHA256 ] ||
        { echo "atrac3p.sh: $T/dl/ffmpeg.tar.xz is not FFmpeg $VERSION" >&2; exit 1; }
    tar xJf "$T/dl/ffmpeg.tar.xz" -C "$SRC" --strip-components 1
fi

for s in $need; do
    b=$T/atrac3p-$s
    rm -rf "$b" && mkdir -p "$b"
    case $s in
        macos-*) a=${s#macos-}
            set -- --enable-cross-compile --target-os=darwin --arch=$a "--cc=clang -arch $a -mmacosx-version-min=12.0" ;;
        windows) set -- --enable-cross-compile --target-os=mingw32 --arch=x86_64 --cross-prefix=x86_64-w64-mingw32- ;;
        linux-*) a=${s#linux-}
            [ $a = x86_64 ] || a=aarch64
            set -- --enable-cross-compile --target-os=linux --arch=$a "--cc=$LINUXCC $a" "--ld=$LINUXCC $a" \
                   "--ar=$LLVM_BIN/llvm-ar" "--ranlib=$LLVM_BIN/llvm-ranlib" "--nm=$LLVM_BIN/llvm-nm" ;;
        *) echo "atrac3p.sh: unknown system $s" >&2; exit 2 ;;
    esac
    if ! (cd "$b" && "$SRC/configure" --prefix="$OUT/$s" "$@" --disable-everything --disable-autodetect --disable-asm \
              --disable-programs --disable-doc --disable-avdevice --disable-avformat --disable-avfilter --disable-swscale \
              --disable-swresample --disable-network --disable-pthreads --disable-w32threads --disable-debug --enable-pic \
              --enable-static --disable-shared --enable-decoder=atrac3p &&
          make -j8 && make install) > "$b.log" 2>&1; then
        tail -20 "$b.log" >&2
        echo "atrac3p.sh: the decoder did not build for $s ($b.log)" >&2
        exit 1
    fi
    echo "built the ATRAC3plus decoder for $s"
done
