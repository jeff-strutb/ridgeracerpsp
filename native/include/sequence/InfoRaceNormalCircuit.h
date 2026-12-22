/* InfoRaceNormalCircuit.h: the information of a race against the computer's cars. */
#ifndef SEQUENCE_INFORACENORMALCIRCUIT_H
#define SEQUENCE_INFORACENORMALCIRCUIT_H

#include "sequence/InfoLaps.h"

typedef struct CInfoRaceNormalCircuit CInfoRaceNormalCircuit;

struct CInfoRaceNormalCircuit {
    CInfoRace base;
    InfoLaps laps;
};
RR_SIZE32(CInfoRaceNormalCircuit, 0x90);
RR_OFF32(CInfoRaceNormalCircuit, laps, 0x60);

typedef struct CInfoRaceNormalCircuitHandler {
    int (*run)(CInfoRaceNormalCircuit *self);
    int32_t adjust;                     /* always 0 */
} CInfoRaceNormalCircuitHandler;
/* The handlers by state: the countdown, the laps, the final lap, the result, over after the final
   lap, over after the race, the replay. They return whether the race is over. */
extern const CInfoRaceNormalCircuitHandler g_normalCircuitStates[7] RR_DATA(0x1d1c44);

extern const CInfoBaseVtbl g_CInfoRaceNormalCircuitVtbl;

void CInfoRaceNormalCircuit_Init(CInfoRaceNormalCircuit *self);
void CInfoRaceNormalCircuit_Fini(CInfoRaceNormalCircuit *self);
void CInfoRaceNormalCircuit_Delete(CInfoRaceNormalCircuit *self);
/* Sets the information up for the race from the sequence's race setup. */
void CInfoRaceNormalCircuit_SetupNormalCircuit(CInfoRaceNormalCircuit *self, InfoSetup *s);
/* The per frame step. */
int CInfoRaceNormalCircuit_Step(CInfoRaceNormalCircuit *self);
/* The end of the race. */
void CInfoRaceNormalCircuit_Finish(CInfoRaceNormalCircuit *self);
/* Records or plays the player's input. */
void CInfoRaceNormalCircuit_StepInputProxy(CInfoRaceNormalCircuit *self);
/* The countdown state. */
int CInfoRaceNormalCircuit_NormalCircuitCountdownState(CInfoRaceNormalCircuit *self);
/* The race state. */
int CInfoRaceNormalCircuit_NormalCircuitRaceState(CInfoRaceNormalCircuit *self);
/* The final lap state. */
int CInfoRaceNormalCircuit_NormalCircuitFinalLapState(CInfoRaceNormalCircuit *self);
/* The result state. */
int CInfoRaceNormalCircuit_NormalCircuitResultState(CInfoRaceNormalCircuit *self);
/* The finish state after the final lap step. */
int CInfoRaceNormalCircuit_NormalCircuitFinishAfterFinalLap(CInfoRaceNormalCircuit *self);
/* The same finish state after the race step. */
int CInfoRaceNormalCircuit_NormalCircuitFinishAfterRace(CInfoRaceNormalCircuit *self);
/* The replay state. */
int CInfoRaceNormalCircuit_NormalCircuitReplayState(CInfoRaceNormalCircuit *self);
/* The race step of the final laps. */
void CInfoRaceNormalCircuit_NormalCircuitFinalLapsStep(CInfoRaceNormalCircuit *self);
/* The race step before the final laps. */
void CInfoRaceNormalCircuit_NormalCircuitEarlyLapsStep(CInfoRaceNormalCircuit *self);

#endif
