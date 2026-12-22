/* SequenceStandard.h: the states every kind of race shares. */
#ifndef SEQUENCE_SEQUENCESTANDARD_H
#define SEQUENCE_SEQUENCESTANDARD_H

#include "sequence/SequenceBase.h"

typedef CSequenceBase CSequenceStandard;        /* adds nothing to the base */

void CSequenceStandard_Fini(CSequenceStandard *self);
void CSequenceStandard_Delete(CSequenceStandard *self);
/* The handlers: they step the information, the cars, the cameras, the music and the sounds, draw the
   views, and leave for the next state when the information says so. They return 0. */
int  CSequenceStandard_CountdownState(CSequenceStandard *self);
int  CSequenceStandard_RaceState(CSequenceStandard *self);
int  CSequenceStandard_ReplayState(CSequenceStandard *self);

/* What the Start of every kind of race does (the original has it once in each), but for the state it
   begins in and the information object, which makeInfo makes and sets up. */
void CSequenceStandard_StartRace(CSequenceStandard *self, const RaceSetup *setup, int state,
                                 CInfoRace *(*makeInfo)(InfoSetup *s));
/* The same of End. */
void CSequenceStandard_EndRace(CSequenceStandard *self);
/* The base, with the table of a class of its own. */
void CSequenceStandard_Init(CSequenceStandard *self, const CSequenceBaseVtbl *vt);

#endif
