/* The information of a race against the computer's cars. */
#include "sequence/InfoRaceNormalCircuit.h"

#include <stdlib.h>
#include <string.h>

#include "race/CarJobCtrl.h"
#include "race/PlayerInputProxy.h"
#include "sequence/RacePace.h"
#include "system/MainLoopJob.h"

/* What is left of the race once the first car is home: five minutes. */
enum { TIME_AFTER_FIRST = 5 * 60 * 3000 };

/* The slots of the table, which take the base. */
static void Fini(CInfoBase *self) { CInfoRaceNormalCircuit_Fini((CInfoRaceNormalCircuit *)self); }
static void Delete(CInfoBase *self) { CInfoRaceNormalCircuit_Delete((CInfoRaceNormalCircuit *)self); }
static int  Step(CInfoBase *self) { return CInfoRaceNormalCircuit_Step((CInfoRaceNormalCircuit *)self); }
static void Finish(CInfoBase *self) { CInfoRaceNormalCircuit_Finish((CInfoRaceNormalCircuit *)self); }
static void StepInputProxy(CInfoBase *self) { CInfoRaceNormalCircuit_StepInputProxy((CInfoRaceNormalCircuit *)self); }

const CInfoBaseVtbl g_CInfoRaceNormalCircuitVtbl = {
    .Fini = Fini,
    .Delete = Delete,
    .Step = Step,
    .Update = CInfoBase_Update,
    .Finish = Finish,
    .StepInputProxy = StepInputProxy,
};

/* @from 0x03e364 0x03e3b8 */
void CInfoRaceNormalCircuit_Init(CInfoRaceNormalCircuit *self)
{
    CInfoBase_Init(&self->base.base);
    CCheckRanking_Init(&self->laps.director);
    self->base.base.vt = &g_CInfoRaceNormalCircuitVtbl;
}

/* @from 0x03e40c 0x03e464 */
void CInfoRaceNormalCircuit_Fini(CInfoRaceNormalCircuit *self)
{
    CCheckRanking_Fini(&self->laps.director);
    CInfoBase_Fini(&self->base.base);
}

/* @from 0x03e4bc */
void CInfoRaceNormalCircuit_Delete(CInfoRaceNormalCircuit *self)
{
    CInfoRaceNormalCircuit_Fini(self);
    free(self);
}

/* The race's kind: 4 and 5 are the races of a tour, 5 the one against the clock. */
static bool IsTour(int number) { return number == 4 || number == 5; }

/* @from 0x03e51c */
void CInfoRaceNormalCircuit_SetupNormalCircuit(CInfoRaceNormalCircuit *self, InfoSetup *s)
{
    CInfoRace *race = &self->base;
    RaceInfo *ri = g_raceInfoOwner;

    InfoLaps_SetupObject(race, &self->laps, s);
    if (s->replay) {
        CPlayerInputProxy_Open(race->playerInput, INPUT_PLAY, s->mirrored);
    } else {
        CPlayerInputProxy_Open(race->playerInput, INPUT_RECORD, s->mirrored);
        CPlayerInputProxy_ResetChannels(race->ghostInput);
    }
    InfoLaps_SetupRecord(race, s, -CInfoBase_RandomTime(&race->base));
    ri->timeTrial = race->base.sequenceNumber == 5;
    ri->qualifyPlace = 0;
    if (IsTour(race->base.sequenceNumber))
        ri->qualifyPlace = *(const uint8_t *)CDataBase_Get(&g_raceDataBase, "QualifyPos", ri->sequence.name, 0, 0);
    ri->rubberBandLevel = 0;
    ri->showGhost = 0;
    ri->customTourMinutes = s->customTourMinutes;
    ri->customTourRace = s->customTourRace;
    InfoLaps_SetupPlayer(race, s);
    ri->position = ri->cars - 1;
    InfoLaps_SetupTargets(s);
    InfoLaps_SetupRanking(&self->laps, s, 0);
    ri->cameraShot = CCheckRanking_GetPlayerCar(&self->laps.director);
    InfoLaps_SetupOtherCars(s);
}

/* @from 0x03ed4c
   Nothing while the game is paused. */
int CInfoRaceNormalCircuit_Step(CInfoRaceNormalCircuit *self)
{
    if (g_mainLoopJob->pauseMenuOpen || g_mainLoopJob->paused)
        return 0;
    if (self->base.resultPulse == 1)
        self->base.resultPulse = 2;
    return InfoLaps_EndFrame(&self->base, &self->laps, g_normalCircuitStates[self->base.state].run(self));
}

/* @from 0x03ee54
   A replay leaves the race's result as it is. */
void CInfoRaceNormalCircuit_Finish(CInfoRaceNormalCircuit *self)
{
    CInfoRace *race = &self->base;

    if (!race->replay)
        CCheckRanking_WriteResult(&self->laps.director);
    CCheckRanking_FreeRecords(&self->laps.director);
    if (race->playerInput)
        CPlayerInputProxy_FinishRecording(race->playerInput);
    if (race->replay)
        return;
    InfoLaps_KeepResult(race, true);
    g_raceResult.me = g_raceInfoOwner->position;
    InfoLaps_KeepSectors(g_raceInfoOwner->lapTimes->sectorTimes[g_raceInfoOwner->laps][0]);
}

/* @from 0x03f1ac */
void CInfoRaceNormalCircuit_StepInputProxy(CInfoRaceNormalCircuit *self)
{
    CPlayerInputProxy_Do(self->base.playerInput);
}

/* ---- the states ---- */

/* @from 0x03f1c8 */
int CInfoRaceNormalCircuit_NormalCircuitCountdownState(CInfoRaceNormalCircuit *self)
{
    CInfoBase_CopyCarState();
    InfoLaps_StepCountdown(&self->base);
    g_raceInfoOwner->playerFinishKind = self->base.car->base.finishRecorded;
    return 0;
}

/* @from 0x03f25c
   From the grid to the line. */
int CInfoRaceNormalCircuit_NormalCircuitRaceState(CInfoRaceNormalCircuit *self)
{
    if (!self->base.replay)
        self->base.raceRunning = 1;
    CInfoRaceNormalCircuit_NormalCircuitEarlyLapsStep(self);
    if (g_raceInfoOwner->timeLeft <= 0)
        InfoLaps_TimeUp(&self->base, &self->laps, INFO_TIME_UP_TO_LINE);
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* @from 0x03f2f0
   The laps. */
int CInfoRaceNormalCircuit_NormalCircuitFinalLapState(CInfoRaceNormalCircuit *self)
{
    if (!self->base.replay)
        self->base.raceRunning = 1;
    CInfoRaceNormalCircuit_NormalCircuitFinalLapsStep(self);
    if (g_raceInfoOwner->timeLeft <= 0 && self->laps.lapKind != LAP_LAST)
        InfoLaps_TimeUp(&self->base, &self->laps, INFO_TIME_UP);
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* @from 0x03f394
   The player is home; the others drive on. */
int CInfoRaceNormalCircuit_NormalCircuitResultState(CInfoRaceNormalCircuit *self)
{
    CCheckRanking_UpdateTimeAttack(&self->laps.director);
    g_raceInfoOwner->cameraShot = CCheckRanking_GetPlayerCar(&self->laps.director);
    CInfoBase_CopyCarState();
    InfoLaps_StepClock(&self->base);
    self->laps.lapKind = LAP_NONE;
    InfoLaps_ScheduleEndAfterSpeech(&self->base, &self->laps);
    return 0;
}

/* @from 0x03f480 */
int CInfoRaceNormalCircuit_NormalCircuitFinishAfterFinalLap(CInfoRaceNormalCircuit *self)
{
    CInfoRaceNormalCircuit_NormalCircuitFinalLapsStep(self);
    if (--self->laps.finishWait == 0 && self->laps.lapKind != LAP_LAST) {
        g_raceInfoOwner->phase = RACE_RESULT;
        InfoLaps_ShowResult(&self->base, &self->laps);
    }
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* @from 0x03f51c */
int CInfoRaceNormalCircuit_NormalCircuitFinishAfterRace(CInfoRaceNormalCircuit *self)
{
    CInfoRaceNormalCircuit_NormalCircuitEarlyLapsStep(self);
    if (--self->laps.finishWait == 0 && self->laps.lapKind != LAP_LAST) {
        g_raceInfoOwner->phase = RACE_RESULT;
        InfoLaps_ShowResult(&self->base, &self->laps);
    }
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* @from 0x03f5b8
   Behind the result nothing moves on. */
int CInfoRaceNormalCircuit_NormalCircuitReplayState(CInfoRaceNormalCircuit *self)
{
    g_raceInfoOwner->cameraShot = CCheckRanking_GetPlayerCar(&self->laps.director);
    g_raceInfoOwner->playerFinishKind = self->base.car->base.finishRecorded;
    CInfoBase_CopyCarState();
    return 0;
}

/* @from 0x03f61c */
void CInfoRaceNormalCircuit_NormalCircuitFinalLapsStep(CInfoRaceNormalCircuit *self)
{
    InfoLaps_StepLaps(&self->base, &self->laps, false);
    g_raceInfoOwner->cameraShot = CCheckRanking_GetPlayerCar(&self->laps.director);
    InfoLaps_StepTimeLeft(&self->laps, TIME_AFTER_FIRST);
}

/* @from 0x03fb40 */
void CInfoRaceNormalCircuit_NormalCircuitEarlyLapsStep(CInfoRaceNormalCircuit *self)
{
    InfoLaps_StepToLine(&self->base, &self->laps, false);
    g_raceInfoOwner->cameraShot = CCheckRanking_GetPlayerCar(&self->laps.director);
    InfoLaps_StepTimeLeft(&self->laps, TIME_AFTER_FIRST);
}

/* ---- the other cars of a race (sequence/RacePace.h) ---- */

/* @from 0x03fe1c
   No cars; the wireless players' numbers and names stay. */
void RaceCars_Clear(RaceCars *self)
{
    self->carClass = 0;
    self->rivalCount = 0;
    self->hostNameIndex = 0;
    self->seed = 0;
    self->sequence = (DbRow){ NULL, 0 };
    for (int i = 0; i < 13; i++) {
        self->cars[i] = (DbRow){ NULL, 0 };
        self->colour565[i] = -1;
        self->colour555[i] = -1;
        self->nameIndex[i] = -1;
    }
}
