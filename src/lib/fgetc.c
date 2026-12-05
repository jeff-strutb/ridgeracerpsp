/* newlib libc/stdio/fgetc.c and getc.c (same code in this build): fgetc. */
#include <stdio.h>

extern int __srget(FILE *);

#define __sgetc(p) (--(p)->_r < 0 ? __srget(p) : (int)(*(p)->_p++))

/* @draft 0x16a60c us fgetc
   NOTE: 4 bytes over: retail keeps fp in v1 (move v1,a0 first) and loads the character into a0; here fp stays in a0 and the character goes to v1 (a register choice); cause not found.
   WHAT IT DOES: Reads one character from a stream (also getc: same bytes).
   HOW: takes the next byte of the buffer, or refills it through __srget when it is empty.
   WAITS: no
   entry: fp; exit: the character, or EOF */
int fgetc(FILE *fp)
{
    return __sgetc(fp);
}
