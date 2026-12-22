/* SequenceRaceNet.h: a race of the wireless battle. */
#ifndef SEQUENCE_SEQUENCERACENET_H
#define SEQUENCE_SEQUENCERACENET_H

#include "sequence/SequenceStandard.h"

typedef CSequenceStandard CSequenceRaceNet;     /* adds nothing to the base */

extern const CSequenceBaseVtbl g_CSequenceRaceNetVtbl;
/* By state: GetResult, CountdownState, RaceState. */
extern const CSequenceHandler g_raceNetStates[3] RR_DATA(0x1d1c7c);

void CSequenceRaceNet_Init(CSequenceRaceNet *self);
void CSequenceRaceNet_Fini(CSequenceRaceNet *self);
void CSequenceRaceNet_Delete(CSequenceRaceNet *self);
/* Makes the cars, the information, the cameras, the sounds and the display of the race. */
void CSequenceRaceNet_Start(CSequenceRaceNet *self, RaceSetup *setup);
/* A frame: runs the state's handler. */
int  CSequenceRaceNet_Step(CSequenceRaceNet *self);
void CSequenceRaceNet_End(CSequenceRaceNet *self);

#endif
