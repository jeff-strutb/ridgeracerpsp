/* The global constructor and destructor entries of the object at retail 0x154df0 to 0x15572c
   (object 428, its start): one static object at D_290bdc is constructed by f_131e60 when the
   program starts and destroyed by f_131ee4 when it ends. */

extern char D_290bdc[];
extern "C" void f_131e60(void *obj);
extern "C" void f_131ee4(void *obj);

/* @implements 0x154df0 us _Z41__static_initialization_and_destruction_0ii
   WHAT IT DOES: constructs or destroys the static object at D_290bdc.
   HOW: acts only for priority 0xffff: initialize_p 1 runs the constructor f_131e60, initialize_p
   0 runs the destructor f_131ee4.
   WAITS: no
   entry: a0 = initialize_p, a1 = priority; exit: none */
static void __static_initialization_and_destruction_0(int initialize_p, int priority)
{
    if (priority == 0xffff && initialize_p == 1)
        f_131e60(D_290bdc);
    if (priority == 0xffff && initialize_p == 0)
        f_131ee4(D_290bdc);
}

/* @implements 0x154e6c us f_154e6c
   WHAT IT DOES: the global constructor entry (in .ctors): runs the static initialisation.
   HOW: calls the static initialisation with initialize_p = 1 and priority 0xffff.
   WAITS: no
   entry: none; exit: none */
extern "C" void f_154e6c(void)
{
    __static_initialization_and_destruction_0(1, 0xffff);
}

/* @implements 0x154e8c us f_154e8c
   WHAT IT DOES: the global destructor entry (in .dtors): runs the static destruction.
   HOW: calls the static initialisation function with initialize_p = 0 and priority 0xffff.
   WAITS: no
   entry: none; exit: none */
extern "C" void f_154e8c(void)
{
    __static_initialization_and_destruction_0(0, 0xffff);
}
