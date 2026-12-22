/* The race counter. */
#include "sequence/SequenceTimer.h"

int32_t g_raceCounter;

/* @from 0x03e344 */
void ResetRaceCounter(void) { g_raceCounter = 1000; }

/* @from 0x03e354 */
void ResetRaceCounterDup(void) { g_raceCounter = 1000; }
