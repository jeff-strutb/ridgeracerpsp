/* newlib libc/stdio/rget.c: __srget. */
#include <stdio.h>

extern int __srefill(FILE *);

/* @implements 0x16aa54 us __srget
   WHAT IT DOES: Slow path of getc: refills the buffer and returns its first character.
   HOW: __srefill; on success takes one character from the new buffer, otherwise EOF.
   WAITS: no
   entry: fp; exit: the character or EOF */
int __srget(register FILE *fp)
{
    if (__srefill(fp) == 0) {
        fp->_r--;
        return *fp->_p++;
    }
    return EOF;
}
