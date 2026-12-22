#!/bin/sh
# Builds the game and its data.
#
#   native/build.sh [macos|linux|windows] [--render R] [--no-data] [--no-media] [cmake -D options]
#
#   macos, linux, windows   the system to build for (default: this one); the others are cross builds
#   --render R              metal, vulkan, d3d or null (default: the system's own)
#   --no-data               only the program, not rrdata.bin
#   --no-media              rrdata.bin without music and movies
#
# The result is in build/native/<system>/: ridgeracer and rrdata.bin. The disc is converted once: a
# build for another system takes the rrdata.bin that is already there. Converting music and movies needs
# ffmpeg ($FFMPEG, or on the path).
set -e
cd "$(dirname "$0")/.."
case $(uname -s) in
    Darwin) here=macos ;;
    Linux) here=linux ;;
    *) here=windows ;;
esac
sys=$here targets="ridgeracer rrdata" render="" media=OFF
for a in "$@"; do
    case $a in macos|linux|windows) sys=$a ;; esac
done
out=build/native/$sys
n=$#
while [ "$n" -gt 0 ]; do                # what is not ours stays for cmake
    a=$1
    shift
    n=$((n - 1))
    case $a in
        macos|linux|windows) ;;
        --render) render=$1; shift; n=$((n - 1)) ;;
        --no-data) targets=ridgeracer ;;
        --no-media) media=ON ;;
        -D*) set -- "$@" "$a" ;;
        *) echo "build.sh: unknown argument $a" >&2; exit 2 ;;
    esac
done
set -- "$@" "-DRR_NO_MEDIA=$media"
if [ -n "$render" ]; then
    set -- "$@" "-DRR_RENDER=$render"
    out=$out-$render
fi
if [ "$sys" != "$here" ]; then
    set -- "$@" "-DCMAKE_TOOLCHAIN_FILE=$PWD/native/tools/toolchains/$sys.cmake"
fi
if [ "$out" != "build/native/$here" ] && [ -f "build/native/$here/rrdata.bin" ] && [ "$media" = OFF ]; then
    set -- "$@" "-DRR_DATAFILE=$PWD/build/native/$here/rrdata.bin"
fi
cmake -S native -B "$out" -G Ninja "$@"
# shellcheck disable=SC2086
cmake --build "$out" --target $targets
echo "built in $out"
