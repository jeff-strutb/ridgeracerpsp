#!/bin/sh
# linuxcc.sh CPU ARGS...: clang and lld as a C compiler for Linux on CPU, x86_64 or aarch64, against that processor's
# sysroot, LINUX_SYSROOT or ARM_SYSROOT (env.sh).
CPU=$1
shift
case $CPU in
    x86_64) SR=$LINUX_SYSROOT ;;
    aarch64) SR=$ARM_SYSROOT ;;
    *) echo "linuxcc.sh: x86_64 or aarch64 first (got $CPU)" >&2; exit 2 ;;
esac
exec clang --target=$CPU-linux-gnu --sysroot="$SR" --ld-path="$(command -v ld.lld)" -Wno-unused-command-line-argument "$@"
