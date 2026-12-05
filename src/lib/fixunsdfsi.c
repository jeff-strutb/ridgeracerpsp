/* libgcc2.c, L_fixunsdfsi: __fixunsdfsi. */

extern int __fixdfsi(double);

/* @implements 0x1634c0 us __fixunsdfsi
   WHAT IT DOES: Converts a double to an unsigned int.
   HOW: values below 2^31 go through the signed conversion; larger ones are shifted down by 2^31 first and the 2^31 added back.
   WAITS: no
   entry: a; exit: the unsigned value */
unsigned int __fixunsdfsi(double a)
{
    if (!(a < -(double)(-2147483647 - 1)))
        return (int)(a + (-2147483647 - 1)) - (-2147483647 - 1);
    return (int)a;
}
