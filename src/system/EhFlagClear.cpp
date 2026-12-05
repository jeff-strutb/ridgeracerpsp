/* One word flag of the C++ exception runtime (retail 0x1525c4, the gap object 408 in front of
   the object at 0x1525d0): the clear function. */

extern int D_1d8294;

/* @implements 0x1525c4 us f_1525c4
   WHAT IT DOES: clears the flag word at D_1d8294.
   HOW: one store of zero.
   WAITS: no
   entry: none; exit: D_1d8294 = 0 */
extern "C" void f_1525c4(void)
{
    D_1d8294 = 0;
}
