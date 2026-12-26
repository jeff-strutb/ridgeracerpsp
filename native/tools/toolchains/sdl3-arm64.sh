#!/bin/sh
# sdl3-arm64.sh: SDL 3 for Linux on 64-bit ARM, static, from the source and with the options of Boss Rally's
# tools/toolchains/linux/setup.sh, which makes the one for x86-64.
#
# Out: $RR_BUILD_TOOLS/sdl3-linux-arm64 (RR_BUILD_TOOLS: build/toolchains unless set). Made once.
# RR_TOOLCHAINS and ARM_SYSROOT as in linux.cmake. The ARM sysroot has no headers of ALSA and udev, and its Vulkan's are
# too old for the game: those, the same for every processor, are the x86-64 one's, and Vulkan's go beside SDL's for the
# game to find. SDL opens every library of the system while it runs.
set -e
cd "$(dirname "$0")/../../.."
T=${RR_BUILD_TOOLS:-$PWD/build/toolchains}
OUT=$T/sdl3-linux-arm64
[ ! -f "$OUT/lib/libSDL3.a" ] || exit 0
L=${RR_TOOLCHAINS:-$(cd "$(git rev-parse --path-format=absolute --git-common-dir)/.." && pwd)/../brally/tools/toolchains}/linux
SR=${ARM_SYSROOT:-$HOME/jammy-sysroot-arm64}
[ -f "$SR/usr/include/stdio.h" ] || { echo "sdl3-arm64.sh: no ARM sysroot at $SR: set ARM_SYSROOT" >&2; exit 1; }
[ -f "$L/sdl3-src/CMakeLists.txt" ] || { echo "sdl3-arm64.sh: no SDL source in $L: run its setup.sh" >&2; exit 1; }
L=$(cd "$L" && pwd)
B=$T/sdl3-linux-arm64-build
X=$B/extra
rm -rf "$B" && mkdir -p "$X/include" "$X/lib"
cp -R "$L/sysroot/usr/include/alsa" "$L/sysroot/usr/include/libudev.h" "$X/include/"
A=$SR/usr/lib/aarch64-linux-gnu
ln -s "$A/libasound.so.2" "$X/lib/libasound.so"
ln -s "$A/libudev.so.1" "$X/lib/libudev.so"
export PKG_CONFIG_SYSROOT_DIR="$SR" PKG_CONFIG_LIBDIR="$A/pkgconfig:$SR/usr/share/pkgconfig"
if ! { cmake -S "$L/sdl3-src" -B "$B" -G Ninja "-DCMAKE_TOOLCHAIN_FILE=$PWD/native/tools/toolchains/linux-arm64.cmake" \
        "-DCMAKE_C_FLAGS=-isystem $X/include -ffile-prefix-map=$L/sdl3-src/= -ffile-prefix-map=$B/= -ffile-prefix-map=$SR/=" \
        "-DALSA_INCLUDE_DIR=$X/include" "-DALSA_LIBRARY=$X/lib/libasound.so" \
        "-DASOUND_LIB=$X/lib/libasound.so" "-DUDEV_LIB=$X/lib/libudev.so" \
        -DCMAKE_BUILD_TYPE=Release "-DCMAKE_INSTALL_PREFIX=$OUT" -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
        -DSDL_SHARED=OFF -DSDL_STATIC=ON -DSDL_TEST_LIBRARY=OFF -DSDL_TESTS=OFF -DSDL_EXAMPLES=OFF \
        -DSDL_DEPS_SHARED=ON -DSDL_WAYLAND_LIBDECOR=ON -DSDL_X11=ON -DSDL_WAYLAND=ON -DSDL_KMSDRM=OFF \
        -DSDL_ALSA=ON -DSDL_PULSEAUDIO=ON -DSDL_PIPEWIRE=ON -DSDL_JACK=OFF -DSDL_SNDIO=OFF \
        -DSDL_VULKAN=ON -DSDL_OPENGL=ON -DSDL_OPENGLES=ON -DSDL_HIDAPI=ON -DSDL_HIDAPI_LIBUSB=OFF \
        -DSDL_LIBUDEV=ON -DSDL_DBUS=ON -DSDL_IBUS=OFF -DSDL_RPATH=OFF &&
       cmake --build "$B" &&
       mkdir -p "$OUT/include" && cp -R "$L/sysroot/usr/include/vulkan" "$L/sysroot/usr/include/vk_video" "$OUT/include/" &&
       cmake --install "$B"; } > "$B.log" 2>&1; then
    tail -20 "$B.log" >&2
    echo "sdl3-arm64.sh: SDL did not build ($B.log)" >&2
    exit 1
fi
echo "built SDL 3 for Linux on ARM"
