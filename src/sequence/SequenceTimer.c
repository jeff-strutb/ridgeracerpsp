/* A small object file (retail 0x03e344 to 0x03e364) after the time attack sequence: two
   routines that reset the same race counter to 1000. The sequence base calls the first when a
   sequence starts, the sequences call the second. */

extern int g_raceCounter;

/* @implements 0x03e344 us ResetRaceCounter
   WHAT IT DOES: Sets the race counter to 1000. */
void ResetRaceCounter(void)
{
    g_raceCounter = 1000;
}

/* @implements 0x03e354 us ResetRaceCounterDup
   WHAT IT DOES: Sets the race counter to 1000 (a second copy of the routine above). */
void ResetRaceCounterDup(void)
{
    g_raceCounter = 1000;
}
