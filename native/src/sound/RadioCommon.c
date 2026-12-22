/* The stream channel each of the DJ radio's four speakers plays on. */
#include "sound/RadioData.h"

/* The speakers' stream channels. */
static const int32_t s_speakerStreamCh[4] = {0, 0, 0, 0};

/* @from 0x10ab7c
   Returns a speaker's stream channel, or -1 for an invalid speaker. */
int GetPlayCh(int n)
{
    int8_t speaker = (int8_t)n;

    if (speaker < 0 || speaker >= 4)
        return -1;
    return s_speakerStreamCh[speaker];
}

/* @from 0x10abd0
   Returns 0 when every speaker plays on channel 0, else -1. */
int CheckPlayCh(void)
{
    int i;

    for (i = 0; i < 4; i++)
        if (s_speakerStreamCh[i] != 0)
            return -1;
    return 0;
}
