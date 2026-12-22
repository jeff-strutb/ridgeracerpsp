/* SequenceTimer.h: the race counter. */
#ifndef SEQUENCE_SEQUENCETIMER_H
#define SEQUENCE_SEQUENCETIMER_H

#include "rr/rr_types.h"

extern int32_t g_raceCounter;

/* Both set the counter to 1000: the first when a sequence starts, the second in its states. */
void ResetRaceCounter(void);
void ResetRaceCounterDup(void);

#endif
