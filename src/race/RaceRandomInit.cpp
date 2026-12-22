/* The race random seed (retail 0x0c2a08 to 0x0c2a40, the object file before the race random
   numbers): seeds the first generator of RaceRandom.c from the system clock. */

extern "C" {
extern unsigned int g_random1Seed;   /* the seed the first generator is restarted from */
extern unsigned int g_random1State;   /* the first generator's state */
unsigned int sceKernelGetSystemTimeLow(void);
}

/* @implements 0x0c2a08 us SeedRandom1FromClock
   WHAT IT DOES: Seeds the first race generator and its restart seed with the low 16 bits of
   the system clock. */
extern "C" void SeedRandom1FromClock(void)
{
    volatile unsigned int t = sceKernelGetSystemTimeLow();
    g_random1State = g_random1Seed = t & 0xffff;
}
