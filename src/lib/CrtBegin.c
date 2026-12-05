/* The crtbegin part of the start-up object at retail 0x000040 to 0x0000c8 and 0x0000c8 to
   0x000128 (object 1): GCC's crtstuff.c. __do_global_dtors_aux runs the .dtors list once and
   deregisters the exception frames; frame_dummy registers the exception frames and the Java
   class list at start-up. Both are linked in front of the program's own code. */

typedef void (*func_ptr)(void);

extern func_ptr __DTOR_LIST__[];
extern char __EH_FRAME_BEGIN__[];
extern void *__JCR_LIST__[];

extern void __register_frame_info(const void *, void *) __attribute__((weak));
extern void *__deregister_frame_info(const void *) __attribute__((weak));
extern void _Jv_RegisterClasses(void *) __attribute__((weak));

/* @implements 0x000040 us __do_global_dtors_aux
   WHAT IT DOES: Runs every global destructor of the .dtors list (once), then deregisters the
   exception frame table.
   HOW: walks the list from its second entry, remembering the position in a static, and sets a
   completed flag when done.
   WAITS: no
   entry: none; exit: none */
static void __do_global_dtors_aux(void)
{
    static func_ptr *p = __DTOR_LIST__ + 1;
    static unsigned char completed;
    func_ptr f;

    if (completed)
        return;
    while ((f = *p)) {
        p++;
        f();
    }
    if (__deregister_frame_info)
        __deregister_frame_info(__EH_FRAME_BEGIN__);
    completed = 1;
}

/* @draft 0x0000c8 us frame_dummy
   WHAT IT DOES: Registers the exception frame table and the Java class list.
   HOW: calls __register_frame_info and _Jv_RegisterClasses when they are linked in.
   WAITS: no
   entry: none; exit: none
   Remaining difference: every word matches; only the three words that use the weak undefined
   _Jv_RegisterClasses (lui, addiu, jal) differ for the grader: the linker resolved the symbol to
   0 and left no relocation in retail, while this object keeps R_MIPS_HI16/LO16/26 against it. */
static void frame_dummy(void)
{
    static char object[24];

    if (__register_frame_info)
        __register_frame_info(__EH_FRAME_BEGIN__, object);
    if (__JCR_LIST__[0] && _Jv_RegisterClasses)
        _Jv_RegisterClasses(__JCR_LIST__);
}
