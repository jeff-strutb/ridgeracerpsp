/* RaceRandomInit.c: the race's first generator started from the clock. */
#include "race/RaceRandom.h"
#include "rr/rr_os.h"

/* @from 0x0c2a08
   One of 65536 seeds, kept so that a race can be run again with the same numbers. */
void SeedRandom1FromClock(void)
{
    g_random1Seed = os_time_low() & 0xffff;
    g_random1State = g_random1Seed;
}
