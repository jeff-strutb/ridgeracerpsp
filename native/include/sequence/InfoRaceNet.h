/* InfoRaceNet.h: the information of a wireless race. */
#ifndef SEQUENCE_INFORACENET_H
#define SEQUENCE_INFORACENET_H

#include "sequence/InfoLaps.h"

typedef struct CInfoRaceNet CInfoRaceNet;

struct CInfoRaceNet {
    CInfoRace base;
    InfoLaps laps;
    int32_t clockSampleCount;
    int32_t clockSamples[3];    /* how far the host's clock was found to be from this one's */
    int32_t firstStep;
    int32_t startTimePending;   /* the start time has not been applied yet */
};
RR_SIZE32(CInfoRaceNet, 0xa8);
RR_OFF32(CInfoRaceNet, laps, 0x60);
RR_OFF32(CInfoRaceNet, clockSampleCount, 0x90);
RR_OFF32(CInfoRaceNet, startTimePending, 0xa4);

typedef struct CInfoRaceNetHandler {
    int (*run)(CInfoRaceNet *self);
    int32_t adjust;                     /* always 0 */
} CInfoRaceNetHandler;
/* The handlers by state: the countdown, the laps, the final lap, the result, over after the final
   lap, over after the race, the replay. They return whether the race is over. */
extern const CInfoRaceNetHandler g_raceNetInfoStates[7] RR_DATA(0x1d5ad0);

extern const CInfoBaseVtbl g_CInfoRaceNetVtbl;

extern uint32_t g_raceNetLastFrameTime;
extern int32_t g_raceNetTimingRequestTick;
extern int32_t g_raceNetHostRepeatTick;

/* Orders two ints for qsort. */
int CompareInts(const void *a, const void *b);

void CInfoRaceNet_Init(CInfoRaceNet *self);
void CInfoRaceNet_Fini(CInfoRaceNet *self);
void CInfoRaceNet_Delete(CInfoRaceNet *self);
/* Passes on to SetupRace. */
void CInfoRaceNet_Setup(CInfoRaceNet *self, InfoSetup *s);
/* A frame: RaceNetStep. */
int CInfoRaceNet_Step(CInfoRaceNet *self);
/* The end of the race: RaceNetFinish. */
void CInfoRaceNet_Finish(CInfoRaceNet *self);
/* Sets the information up for the race from the sequence's race setup. */
void CInfoRaceNet_SetupRace(CInfoRaceNet *self, InfoSetup *s);
/* The per frame step. */
int CInfoRaceNet_RaceNetStep(CInfoRaceNet *self);
/* The end of the race. */
void CInfoRaceNet_RaceNetFinish(CInfoRaceNet *self);
/* Records or plays the player's input. */
void CInfoRaceNet_StepInputProxy(CInfoRaceNet *self);
/* The countdown state. */
int CInfoRaceNet_RaceNetCountdownState(CInfoRaceNet *self);
/* The race state. */
int CInfoRaceNet_RaceNetRaceState(CInfoRaceNet *self);
/* The final lap state. */
int CInfoRaceNet_RaceNetFinalLapState(CInfoRaceNet *self);
/* The result state. */
int CInfoRaceNet_RaceNetResultState(CInfoRaceNet *self);
/* The finish state after the final lap step. */
int CInfoRaceNet_RaceNetFinishAfterFinalLap(CInfoRaceNet *self);
/* The same finish state after the race step, the retired member's converted time being one lap
   short. */
int CInfoRaceNet_RaceNetFinishAfterRace(CInfoRaceNet *self);
/* The replay state. */
int CInfoRaceNet_RaceNetReplayState(CInfoRaceNet *self);
/* The race step of the final laps. */
void CInfoRaceNet_RaceNetFinalLapsStep(CInfoRaceNet *self);
/* The race step before the final laps. */
void CInfoRaceNet_RaceNetEarlyLapsStep(CInfoRaceNet *self);

#endif
