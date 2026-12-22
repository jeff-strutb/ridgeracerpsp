/* One word flag of the C++ exception runtime (retail 0x1525c4, the gap object 408 in front of
   the object at 0x1525d0): the clear function. */

extern int use_thread_key;

/* @implements 0x1525c4 us get_globals_init
   WHAT IT DOES: clears the flag word at use_thread_key.
   HOW: one store of zero.
   WAITS: no
   entry: none; exit: use_thread_key = 0 */
extern "C" void get_globals_init(void)
{
    use_thread_key = 0;
}

extern "C" void free(void *);

/* @implements 0x1525a4 us get_globals_dtor
   WHAT IT DOES: frees a block when the pointer is not null (retail's last function of the
   exception object before the flag clear; nothing in the static map calls it).
   HOW: a null test and a call to free.
   WAITS: no
   entry: a0 = pointer; exit: none
   (unreached: no call or data reference reaches it) */
extern "C" void get_globals_dtor(void *p)
{
    if (p)
        free(p);
}
