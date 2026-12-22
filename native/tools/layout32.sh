#!/bin/sh
# Check that the port's records have the PSP's layout: compile headers for a 32-bit target.
#   native/tools/layout32.sh [HEADER...]     default: every header of the game
cd "$(dirname "$0")/.."
[ $# -gt 0 ] || set -- $(find include -name '*.h')
inc=../build/native/inc32
mkdir -p $inc
printf '#pragma once\n#include <stddef.h>\nvoid *memcpy(void*,const void*,size_t);void *memset(void*,int,size_t);void *memmove(void*,const void*,size_t);int memcmp(const void*,const void*,size_t);size_t strlen(const char*);int strcmp(const char*,const char*);int strncmp(const char*,const char*,size_t);char *strcpy(char*,const char*);char *strncpy(char*,const char*,size_t);char *strcat(char*,const char*);\n' > $inc/string.h
printf '#pragma once\nfloat sqrtf(float);float fabsf(float);float sinf(float);float cosf(float);float atan2f(float,float);float floorf(float);float fmodf(float,float);float powf(float,float);float copysignf(float,float);float ceilf(float);\n#define NAN __builtin_nanf("")\n#define INFINITY __builtin_inff()\ndouble sqrt(double);double fabs(double);double sin(double);double cos(double);double pow(double,double);double atan2(double,double);double floor(double);double ceil(double);\n' > $inc/math.h
printf '#pragma once\n#include <stddef.h>\nvoid *malloc(size_t);void *calloc(size_t,size_t);void *realloc(void*,size_t);void free(void*);void abort(void);\n' > $inc/stdlib.h
printf '#pragma once\n#include <stddef.h>\n#include <stdarg.h>\ntypedef struct FILE FILE;int printf(const char*,...);int snprintf(char*,size_t,const char*,...);\n' > $inc/stdio.h
bad=0
for h in "$@"; do
  h=${h#native/}
  clang --target=mipsel-none-elf -Umips -std=gnu17 -ffreestanding -fsyntax-only -Wall -Wno-pragma-once-outside-header \
        -Wno-unused-function -DRR_LAYOUT32 -isystem $inc -Iinclude -Iplatform -x c "$h" || { bad=1; echo "FAIL $h"; }
done
[ $bad = 0 ] && echo "layout32: ok"
exit $bad
