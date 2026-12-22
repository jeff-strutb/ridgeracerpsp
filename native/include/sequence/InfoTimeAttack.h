/* InfoTimeAttack.h: the information of a time attack, with its ghost. */
#ifndef SEQUENCE_INFOTIMEATTACK_H
#define SEQUENCE_INFOTIMEATTACK_H

#include "sequence/InfoLaps.h"

typedef struct CInfoTimeAttack CInfoTimeAttack;

struct CInfoTimeAttack {
    CInfoRace base;
    CRidgeCar *view;        /* the ghost's car: shown or hidden, stepped or not */
    InfoLaps laps;
    int32_t recording;
    int32_t ghostPlaying;
    float ghostEndFrame;
    float progressLimit;        /* a car that falls back past here is out of the race */
};
RR_SIZE32(CInfoTimeAttack, 0xa4);
RR_OFF32(CInfoTimeAttack, view, 0x60);
RR_OFF32(CInfoTimeAttack, laps, 0x64);
RR_OFF32(CInfoTimeAttack, recording, 0x94);

typedef struct CInfoTimeAttackHandler {
    int (*run)(CInfoTimeAttack *self);
    int32_t adjust;                     /* always 0 */
} CInfoTimeAttackHandler;
/* The handlers by state: the countdown, the laps, the final lap, the result, over after the final
   lap, over after the race, the replay. They return whether the race is over. */
extern const CInfoTimeAttackHandler g_timeAttackStates[7] RR_DATA(0x1d5a98);

extern const CInfoBaseVtbl g_CInfoTimeAttackVtbl;

void CInfoTimeAttack_Init(CInfoTimeAttack *self);
void CInfoTimeAttack_Fini(CInfoTimeAttack *self);
void CInfoTimeAttack_Delete(CInfoTimeAttack *self);
/* Sets the information up for the race. */
void CInfoTimeAttack_SetupTimeAttack(CInfoTimeAttack *self, InfoSetup *s);
/* The per frame step. */
int CInfoTimeAttack_Step(CInfoTimeAttack *self);
/* The end of the race. */
void CInfoTimeAttack_Finish(CInfoTimeAttack *self);
/* The per frame display step. */
void CInfoTimeAttack_StepInputProxy(CInfoTimeAttack *self);
/* The countdown state. */
int CInfoTimeAttack_TimeAttackCountdownState(CInfoTimeAttack *self);
/* The race state. */
int CInfoTimeAttack_TimeAttackRaceState(CInfoTimeAttack *self);
/* The final lap state. */
int CInfoTimeAttack_TimeAttackFinalLapState(CInfoTimeAttack *self);
/* The result state. */
int CInfoTimeAttack_TimeAttackResultState(CInfoTimeAttack *self);
/* The finish state after the final lap step. */
int CInfoTimeAttack_TimeAttackFinishAfterFinalLap(CInfoTimeAttack *self);
/* The same finish state after the race step. */
int CInfoTimeAttack_TimeAttackFinishAfterRace(CInfoTimeAttack *self);
/* The replay state. */
int CInfoTimeAttack_TimeAttackReplayState(CInfoTimeAttack *self);
/* The race step of the final laps. */
void CInfoTimeAttack_TimeAttackFinalLapsStep(CInfoTimeAttack *self);
/* The race step before the final laps. */
void CInfoTimeAttack_TimeAttackEarlyLapsStep(CInfoTimeAttack *self);

#endif
