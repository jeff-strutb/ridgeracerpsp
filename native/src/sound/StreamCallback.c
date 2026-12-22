/* The stream library's loop callback and the count of loops it keeps for each stream. The library
   never calls it, in the original either: the counts stay 0. */
#include "sound/StreamChannels.h"

int32_t g_streamLoopCounts[1];

/* @from 0x095660
   Counts a loop of stream 0. */
void OnStreamLoop(int ch)
{
    if (ch == 0)
        g_streamLoopCounts[ch]++;
}

/* @from 0x0956a8
   Clears the counts. */
void ResetStreamLoops(void)
{
    ClearAllLoopCounts();
}

/* @from 0x0956c4
   A stream's count. */
int GetLoopCount(int ch)
{
    return g_streamLoopCounts[ch];
}

/* @from 0x0956dc
   Clears a stream's count. */
int ClearLoopCount(int ch)
{
    g_streamLoopCounts[ch] = 0;
    return 0;
}

/* @from 0x0956f8
   Clears every stream's count. */
void ClearAllLoopCounts(void)
{
    int i;

    for (i = 0; i < 1; i++)
        g_streamLoopCounts[i] = 0;
}
