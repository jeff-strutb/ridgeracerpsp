/* InfoRaceNet.h: the information of a race between machines. */
#ifndef SEQUENCE_INFORACENET_H
#define SEQUENCE_INFORACENET_H

#include "sequence/InfoLaps.h"

typedef struct CInfoRaceNet {
    CInfoRace base;
    InfoLaps laps;
} CInfoRaceNet;

extern const CInfoBaseVtbl g_CInfoRaceNetVtbl;

void CInfoRaceNet_Init(CInfoRaceNet *self);
void CInfoRaceNet_Fini(CInfoRaceNet *self);
void CInfoRaceNet_Delete(CInfoRaceNet *self);
/* Sets it up from the sequence's race setup; the cars are made. */
void CInfoRaceNet_Setup(CInfoRaceNet *self, InfoSetup *s);
/* A tick. 1: the race is over; 2: the others are gone. */
int CInfoRaceNet_Step(CInfoRaceNet *self);
void CInfoRaceNet_Finish(CInfoRaceNet *self);
void CInfoRaceNet_StepInputProxy(CInfoRaceNet *self);

#endif
