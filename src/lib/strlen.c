/* newlib libc/machine/mips strlen. */
#include <string.h>

/* @draft 0x12805c us strlen
   NOTE: libc/machine/mips strlen, 24 bytes: addiu v0,a0,1 before the loop, then lbu/bnez with the pointer increment in the delay slot, subu at the end. Written as while (*s++) with a start pointer, the compiler gives 28 bytes (move v1,a0; subu; addiu -1) or 36 (str + 1 strength reduced); the form that hoists str + 1 without rotating the loop was not found.
   WHAT IT DOES: Length of a NUL terminated string.
   HOW: byte loop to the terminator.
   WAITS: no
   entry: str; exit: number of bytes before the NUL */
size_t strlen(const char *str)
{
    const char *start = str + 1;
    while (*str++)
        ;
    return str - start;
}
