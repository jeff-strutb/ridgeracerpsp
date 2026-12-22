/* The global constructor entry of the object at retail 0x1545f8 to 0x1549a0 (gap object 425):
   the function the .ctors table points at. */

extern "C" void CodecvtIdStaticInit(int initialize, int priority);

/* @implements 0x154734 us CodecvtIdGlobalCtor
   WHAT IT DOES: the global constructor entry of its object: runs the static initialisation
   for priority 0xffff.
   HOW: calls the object's static initialisation and destruction function CodecvtIdStaticInit with
   initialize = 1 and priority = 0xffff.
   WAITS: no
   entry: none; exit: none */
extern "C" void CodecvtIdGlobalCtor(void)
{
    CodecvtIdStaticInit(1, 0xffff);
}
