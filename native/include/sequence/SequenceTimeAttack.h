/* SequenceTimeAttack.h: a time attack. */
#ifndef SEQUENCE_SEQUENCETIMEATTACK_H
#define SEQUENCE_SEQUENCETIMEATTACK_H

#include "sequence/SequenceStandard.h"

typedef CSequenceStandard CSequenceTimeAttack;     /* adds nothing to the base */

extern const CSequenceBaseVtbl g_CSequenceTimeAttackVtbl;
/* By state: GetResult, CountdownState, RaceState. */
extern const CSequenceHandler g_timeAttackSequenceStates[3] RR_DATA(0x1d1c2c);

void CSequenceTimeAttack_Init(CSequenceTimeAttack *self);
void CSequenceTimeAttack_Fini(CSequenceTimeAttack *self);
void CSequenceTimeAttack_Delete(CSequenceTimeAttack *self);
/* Makes the cars, the information, the cameras, the sounds and the display of the race. */
void CSequenceTimeAttack_Start(CSequenceTimeAttack *self, RaceSetup *setup);
/* A frame: runs the state's handler. */
int  CSequenceTimeAttack_Step(CSequenceTimeAttack *self);
void CSequenceTimeAttack_End(CSequenceTimeAttack *self);

#endif
