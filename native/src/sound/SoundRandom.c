/* The sound code's random numbers: a linear congruential generator. */
#include "sound/SoundMath.h"

uint32_t g_soundRandomSeed;

/* @from 0x0f6b90
   Steps the seed and returns its top 31 bits. */
uint32_t SoundRandom(void)
{
    g_soundRandomSeed = g_soundRandomSeed * 1664525 + 1013904223;
    return g_soundRandomSeed >> 1;
}

/* @from 0x0f6bc0
   Sets the seed. */
void SeedSoundRandom(uint32_t s)
{
    g_soundRandomSeed = s;
}
