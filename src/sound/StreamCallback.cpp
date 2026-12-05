/* The stream callback object file (retail 0x095660 to 0x095704): the sound library's stream
   loop callback and the per channel loop counters it keeps (one stream channel). */

void SoundDebugPrint(const char *fmt, ...);

/* How many times each stream channel has looped. */
int g_streamLoopCounts[1];

void ClearAllLoopCounts();

/* @implements 0x095660 us _Z12OnStreamLoopi
   WHAT IT DOES: The stream loop callback: counts a loop of channel 0 and reports it. */
void OnStreamLoop(int ch)
{
    if (ch == 0) {
        g_streamLoopCounts[ch]++;
        SoundDebugPrint("StreamCallback: Stream[%d] LoopCnt:%d \n", ch, g_streamLoopCounts[ch]);
    }
}

/* @implements 0x0956a8 us _Z16ResetStreamLoopsv
   WHAT IT DOES: Clears the loop counters. */
void ResetStreamLoops()
{
    ClearAllLoopCounts();
}

/* @implements 0x0956c4 us _Z12GetLoopCounti
   WHAT IT DOES: Returns a channel's loop count. */
int GetLoopCount(int ch)
{
    return g_streamLoopCounts[ch];
}

/* @implements 0x0956dc us _Z14ClearLoopCounti
   WHAT IT DOES: Clears a channel's loop count. */
int ClearLoopCount(int ch)
{
    g_streamLoopCounts[ch] = 0;
    return 0;
}

/* @implements 0x0956f8 us _Z18ClearAllLoopCountsv
   WHAT IT DOES: Clears every channel's loop count. */
void ClearAllLoopCounts()
{
    int i;
    for (i = 0; i < 1; i++)
        g_streamLoopCounts[i] = 0;
}
