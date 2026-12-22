/* The guard around one object of the C++ exception runtime (retail 0x1525d0 to 0x15267c,
   object 409): a flag word use_thread_key that is cleared on entry and that must be zero before the
   runtime object at globals_static is handed out. */

namespace std { void terminate(); }

extern int use_thread_key;
extern char globals_static[];
extern "C" void get_globals_init(void);
extern "C" void malloc(int n);

/* @implements 0x1525d0 us get_globals_init_once
   WHAT IT DOES: clears the flag word, and forces it to zero when it is negative.
   HOW: calls get_globals_init, then re-reads the flag and stores zero if it is below zero.
   WAITS: no
   entry: none; exit: use_thread_key >= 0 */
extern "C" void get_globals_init_once(void)
{
    get_globals_init();
    if (use_thread_key < 0)
        use_thread_key = 0;
}

/* @implements 0x1525fc us __cxa_get_globals_fast
   WHAT IT DOES: returns the runtime object at globals_static when the flag word is zero, else null.
   HOW: tests the flag and returns the address or 0.
   WAITS: no
   entry: reads use_thread_key; exit: v0 = &globals_static or 0 */
extern "C" char *__cxa_get_globals_fast(void)
{
    if (use_thread_key != 0)
        return 0;
    return globals_static;
}

/* @draft 0x15261c us __cxa_get_globals
   WHAT IT DOES: hands out the runtime object at globals_static once the flag word is zero.
   HOW: a negative flag is cleared by get_globals_init_once; any flag still non zero calls malloc(8) and
   terminates.
   WAITS: no
   entry: reads use_thread_key; exit: v0 = &globals_static
   Remaining difference: same blocks as retail, but retail keeps the flag address as one
   hi part in s0 and builds &globals_static before the first test; ours hoists a second copy
   (move s0,v1) and builds it at the exit. Cause not found. */
extern "C" char *__cxa_get_globals(void)
{
    while (use_thread_key != 0) {
        if (use_thread_key >= 0) {
            malloc(8);
            std::terminate();
        }
        get_globals_init_once();
    }
    return globals_static;
}
