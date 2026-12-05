/* The guard around one object of the C++ exception runtime (retail 0x1525d0 to 0x15267c,
   object 409): a flag word D_1d8294 that is cleared on entry and that must be zero before the
   runtime object at D_290bc0 is handed out. */

namespace std { void terminate(); }

extern int D_1d8294;
extern char D_290bc0[];
extern "C" void f_1525c4(void);
extern "C" void malloc(int n);

/* @implements 0x1525d0 us f_1525d0
   WHAT IT DOES: clears the flag word, and forces it to zero when it is negative.
   HOW: calls f_1525c4, then re-reads the flag and stores zero if it is below zero.
   WAITS: no
   entry: none; exit: D_1d8294 >= 0 */
extern "C" void f_1525d0(void)
{
    f_1525c4();
    if (D_1d8294 < 0)
        D_1d8294 = 0;
}

/* @implements 0x1525fc us __cxa_get_globals_fast
   WHAT IT DOES: returns the runtime object at D_290bc0 when the flag word is zero, else null.
   HOW: tests the flag and returns the address or 0.
   WAITS: no
   entry: reads D_1d8294; exit: v0 = &D_290bc0 or 0 */
extern "C" char *__cxa_get_globals_fast(void)
{
    if (D_1d8294 != 0)
        return 0;
    return D_290bc0;
}

/* @draft 0x15261c us __cxa_get_globals
   WHAT IT DOES: hands out the runtime object at D_290bc0 once the flag word is zero.
   HOW: a negative flag is cleared by f_1525d0; any flag still non zero calls malloc(8) and
   terminates.
   WAITS: no
   entry: reads D_1d8294; exit: v0 = &D_290bc0
   Remaining difference: same blocks as retail, but retail keeps the flag address as one
   hi part in s0 and builds &D_290bc0 before the first test; ours hoists a second copy
   (move s0,v1) and builds it at the exit. Cause not found. */
extern "C" char *__cxa_get_globals(void)
{
    while (D_1d8294 != 0) {
        if (D_1d8294 >= 0) {
            malloc(8);
            std::terminate();
        }
        f_1525d0();
    }
    return D_290bc0;
}
