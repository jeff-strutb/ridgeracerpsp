# env.sh: where the builder's scripts find the cross compilers. Sourced from the repository's top folder.
#
# Windows: mingw-w64 (x86_64-w64-mingw32-*). Linux: clang and LLVM's lld against the sysroot that Boss Rally's
# tools/toolchains/linux/setup.sh makes (Steam Runtime 3: glibc 2.31), with SDL 3 and the AppImage runtime beside
# it. RR_TOOLCHAINS names that tools/toolchains folder: by default a checkout beside this one.
if [ -z "${RR_TOOLCHAINS:-}" ]; then
    _top=$(cd "$(git rev-parse --path-format=absolute --git-common-dir)/.." && pwd)
    RR_TOOLCHAINS=$(cd "$_top/../brally/tools/toolchains" 2>/dev/null && pwd) ||
        { echo "no toolchains beside this checkout: set RR_TOOLCHAINS to Boss Rally's tools/toolchains" >&2; exit 1; }
fi
export RR_TOOLCHAINS
LINUX_SYSROOT=$RR_TOOLCHAINS/linux/sysroot
export LINUX_SYSROOT
LINUXCC=$PWD/builder/toolchain/linuxcc.sh
