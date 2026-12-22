#!/bin/sh
# linuxcc.sh: clang and lld as a C compiler for x86-64 Linux, against the sysroot LINUX_SYSROOT names (env.sh).
exec clang --target=x86_64-linux-gnu --sysroot="$LINUX_SYSROOT" --ld-path="$(command -v ld.lld)" \
    -Wno-unused-command-line-argument "$@"
