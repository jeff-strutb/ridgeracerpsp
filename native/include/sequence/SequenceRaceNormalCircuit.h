/* SequenceRaceNormalCircuit.h: a race against the computer's cars. */
#ifndef SEQUENCE_SEQUENCERACENORMALCIRCUIT_H
#define SEQUENCE_SEQUENCERACENORMALCIRCUIT_H

#include "sequence/SequenceStandard.h"

typedef CSequenceStandard CSequenceRaceNormalCircuit;     /* adds nothing to the base */

extern const CSequenceBaseVtbl g_CSequenceRaceNormalCircuitVtbl;
/* By state: GetResult, CountdownState, RaceState. */
extern const CSequenceHandler g_circuitStates[3] RR_DATA(0x1d1c14);

void CSequenceRaceNormalCircuit_Init(CSequenceRaceNormalCircuit *self);
void CSequenceRaceNormalCircuit_Fini(CSequenceRaceNormalCircuit *self);
void CSequenceRaceNormalCircuit_Delete(CSequenceRaceNormalCircuit *self);
/* Makes the cars, the information, the cameras, the sounds and the display of the race. */
void CSequenceRaceNormalCircuit_Start(CSequenceRaceNormalCircuit *self, RaceSetup *setup);
/* A frame: runs the state's handler. */
int  CSequenceRaceNormalCircuit_Step(CSequenceRaceNormalCircuit *self);
void CSequenceRaceNormalCircuit_End(CSequenceRaceNormalCircuit *self);

#endif
