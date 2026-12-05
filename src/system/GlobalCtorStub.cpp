/* The global constructor entry of the object at retail 0x1545f8 to 0x1549a0 (gap object 425):
   the function the .ctors table points at. */

extern "C" void f_1546f0(int initialize, int priority);

/* @implements 0x154734 us f_154734
   WHAT IT DOES: the global constructor entry of its object: runs the static initialisation
   for priority 0xffff.
   HOW: calls the object's static initialisation and destruction function f_1546f0 with
   initialize = 1 and priority = 0xffff.
   WAITS: no
   entry: none; exit: none */
extern "C" void f_154734(void)
{
    f_1546f0(1, 0xffff);
}
