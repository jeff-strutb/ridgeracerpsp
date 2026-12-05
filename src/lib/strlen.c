/* newlib libc/machine/mips strlen. */
#include <string.h>

/* @draft 0x12805c us strlen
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
