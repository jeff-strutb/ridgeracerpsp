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

extern "C" void free(void *);

/* @implements 0x1525a4 us f_1525a4
   WHAT IT DOES: frees a block when the pointer is not null (retail's last function of the
   exception object before the flag clear; nothing in the static map calls it).
   HOW: a null test and a call to free.
   WAITS: no
   entry: a0 = pointer; exit: none
   (unreached: no call or data reference reaches it) */
extern "C" void f_1525a4(void *p)
{
    if (p)
        free(p);
}
