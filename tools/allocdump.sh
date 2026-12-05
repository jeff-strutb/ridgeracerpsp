#!/bin/sh
# usage: allocdump.sh ABS_SRC OUTDIR [flags]: compile with -da -dl -dg (dumps in OUTDIR); then
#   python3 tools/allocpri.py OUTDIR FUNC  (priorities by the formulas of docs/handover/w75.md)
W=$(cd "$(dirname "$0")/.." && pwd)
SRC=$1; OUT=$2; shift; shift; mkdir -p $OUT; cd $OUT
EXTRA=$(sed -n 's#.*@cflags:\s*\(.*\)\*/.*#\1#p' $SRC | head -1)
$W/build/rrpsp/tc/1.3.1-nocmov/bin/psp-gcc -B$W/build/rrpsp/tc/1.3.1-nocmov/psp/bin/ -I$W/include -I$(dirname $SRC) -O2 $EXTRA "$@" -da -dl -dg -S $SRC -o out.s 2>&1 | grep -v pspspecs | grep -v "^psp-gcc:  " | head
