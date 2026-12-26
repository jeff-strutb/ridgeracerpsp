# env.sh: where the builder's scripts find the cross compilers. Sourced from the repository's top folder.
#
# Windows: mingw-w64 (x86_64-w64-mingw32-*). Linux: clang and LLVM's lld against the sysroot that Boss Rally's
# tools/toolchains/linux/setup.sh makes (Steam Runtime 3: glibc 2.31), with SDL 3 and the AppImage runtime beside
# it. RR_TOOLCHAINS names that tools/toolchains folder: by default a checkout beside this one.
# Linux on 64-bit ARM: ARM_SYSROOT, Ubuntu 22.04's C library and headers (glibc 2.35), by default ~/jammy-sysroot-arm64,
# and ARM_RUNTIME, the AppImage runtime for ARM, by default the one in the remotecodec checkout beside this one.
# LLVM_BIN: LLVM's ar and strip, which know both processors, by default those of Android's newest NDK.
if [ -z "${RR_TOOLCHAINS:-}" ]; then
    _top=$(cd "$(git rev-parse --path-format=absolute --git-common-dir)/.." && pwd)
    RR_TOOLCHAINS=$(cd "$_top/../brally/tools/toolchains" 2>/dev/null && pwd) ||
        { echo "no toolchains beside this checkout: set RR_TOOLCHAINS to Boss Rally's tools/toolchains" >&2; exit 1; }
fi
export RR_TOOLCHAINS
LINUX_SYSROOT=$RR_TOOLCHAINS/linux/sysroot
export LINUX_SYSROOT
LINUXCC=$PWD/builder/toolchain/linuxcc.sh       # (its first argument is the processor)
ARM_SYSROOT=${ARM_SYSROOT:-$HOME/jammy-sysroot-arm64}
export ARM_SYSROOT
ARM_RUNTIME=${ARM_RUNTIME:-$RR_TOOLCHAINS/../../../remotecodec/app/third_party/appimage/runtime-aarch64}
if [ -z "${LLVM_BIN:-}" ]; then
    _ndk=${ANDROID_NDK_HOME:-$(ls -d "${ANDROID_HOME:-$HOME/Library/Android/sdk}"/ndk/* 2>/dev/null | sort -V | tail -1)}
    LLVM_BIN=$(ls -d "$_ndk"/toolchains/llvm/prebuilt/*/bin 2>/dev/null | head -1)
fi
