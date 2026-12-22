/* The information of a time attack: the player alone on the course, or with the ghost of a record. */
#include "sequence/InfoTimeAttack.h"

#include <stdlib.h>

#include "race/CarJobCtrl.h"
#include "race/PlayerInputProxy.h"
#include "system/MainLoopJob.h"

/* From a car's distance to the metres the turning back is measured in. */
#define PROGRESS_SCALE 0.009765f

/* The slots of the table, which take the base. */
static void Fini(CInfoBase *self) { CInfoTimeAttack_Fini((CInfoTimeAttack *)self); }
static void Delete(CInfoBase *self) { CInfoTimeAttack_Delete((CInfoTimeAttack *)self); }
static int  Step(CInfoBase *self) { return CInfoTimeAttack_Step((CInfoTimeAttack *)self); }
static void Finish(CInfoBase *self) { CInfoTimeAttack_Finish((CInfoTimeAttack *)self); }
static void StepInputProxy(CInfoBase *self) { CInfoTimeAttack_StepInputProxy((CInfoTimeAttack *)self); }

const CInfoBaseVtbl g_CInfoTimeAttackVtbl = {
    .Fini = Fini,
    .Delete = Delete,
    .Step = Step,
    .Update = CInfoBase_Update,
    .Finish = Finish,
    .StepInputProxy = StepInputProxy,
};

/* @from 0x0eee20 0x0eee74 */
void CInfoTimeAttack_Init(CInfoTimeAttack *self)
{
    CInfoBase_Init(&self->base.base);
    CCheckRanking_Init(&self->laps.director);
    self->base.base.vt = &g_CInfoTimeAttackVtbl;
}

/* @from 0x0eeec8 0x0eef20 */
void CInfoTimeAttack_Fini(CInfoTimeAttack *self)
{
    CCheckRanking_Fini(&self->laps.director);
    CInfoBase_Fini(&self->base.base);
}

/* @from 0x0eef78 */
void CInfoTimeAttack_Delete(CInfoTimeAttack *self)
{
    CInfoTimeAttack_Fini(self);
    free(self);
}

static float Progress(const CRidgeCar *car) { return (float)car->base.dynamics.distance * PROGRESS_SCALE; }

/* The ghost: the player's second car, driven by the record's input and not seen before the start. */
static void SetupGhost(CInfoTimeAttack *self, const InfoSetup *s)
{
    CInfoRace *race = &self->base;
    RaceInfo *ri = g_raceInfoOwner;

    self->ghostEndFrame = 0.0f;
    race->ghost = s->cars->myCarCount == 2 ? 0 : -1;
    ri->ghostTime = s->ghostTime;
    ri->newGhost = 0;
    ri->showGhost = s->showGhost;
    self->view = NULL;
    if (race->ghost < 0)
        return;
    self->view = &CCarJobCtrlPSP_GetMyCar(s->cars, 1)->base;
    self->view->base.finishRecorded = FINISH_NOT_STARTED;
    self->view->inputProxy = race->ghostInput;
    /* The first channel has a byte a frame. */
    self->ghostEndFrame = (float)race->ghostInput->codec.chan[0].putCount;
    self->view->base.hidden = 1;
}

/* @from 0x0eefd8 */
void CInfoTimeAttack_SetupTimeAttack(CInfoTimeAttack *self, InfoSetup *s)
{
    CInfoRace *race = &self->base;
    RaceInfo *ri = g_raceInfoOwner;

    InfoLaps_SetupObject(race, &self->laps, s);
    if (s->replay) {
        CPlayerInputProxy_Open(race->playerInput, INPUT_PLAY, s->mirrored);
        CPlayerInputProxy_Open(race->ghostInput, INPUT_PLAY, s->mirrored);
    } else {
        CPlayerInputProxy_Open(race->playerInput, INPUT_RECORD, s->mirrored);
        CPlayerInputProxy_Open(race->ghostInput, INPUT_PLAY, 0);
    }
    InfoLaps_SetupRecord(race, s, -9000);
    ri->qualifyPlace = 0;
    ri->rubberBandLevel = 0;
    ri->customTourMinutes = 0;
    ri->customTourRace = 0;
    SetupGhost(self, s);
    InfoLaps_SetupPlayer(race, s);
    ri->position = 0;
    InfoLaps_SetupTargets(s);
    self->recording = 1;
    self->ghostPlaying = race->ghost >= 0;
    self->progressLimit = Progress(race->car) - 10.0f;
    InfoLaps_SetupRanking(&self->laps, s, race->ghost >= 0);
    ri->cameraShot = self->view;
    ri->lapTimes->cars[0] = self->view;
}

/* @from 0x0ef790
   Nothing while the game is paused. The ghost goes with the last frame of its record. */
int CInfoTimeAttack_Step(CInfoTimeAttack *self)
{
    CInfoRace *race = &self->base;

    if (g_mainLoopJob->pauseMenuOpen || g_mainLoopJob->paused)
        return 0;
    if (race->resultPulse == 1)
        race->resultPulse = 2;
    int answer = InfoLaps_EndFrame(race, &self->laps, g_timeAttackStates[race->state].run(self));
    if (race->ghost >= 0 && self->ghostPlaying && (float)race->base.frameCount == self->ghostEndFrame) {
        self->ghostPlaying = 0;
        self->view->base.hidden = 1;
        self->view->base.active = 0;
    }
    return answer;
}

/* @from 0x0ef8e0
   A replay leaves the race's result as it is. */
void CInfoTimeAttack_Finish(CInfoTimeAttack *self)
{
    CInfoRace *race = &self->base;

    if (!race->replay)
        CCheckRanking_WriteResult(&self->laps.director);
    CCheckRanking_FreeRecords(&self->laps.director);
    if (race->playerInput)
        CPlayerInputProxy_FinishRecording(race->playerInput);
    if (race->ghostInput)
        CPlayerInputProxy_FinishRecording(race->ghostInput);
    if (race->replay)
        return;
    if (g_raceResult.time[1] > 0)
        g_raceResult.time[0] = g_raceResult.time[1];
    InfoLaps_KeepResult(race, false);
    g_raceResult.me = 0;
    InfoLaps_KeepSectors(0);
}

/* @from 0x0efc08
   The ghost shows itself from the start on, and is no car of the race once its record is over. */
void CInfoTimeAttack_StepInputProxy(CInfoTimeAttack *self)
{
    CInfoRace *race = &self->base;

    if (g_raceInfoOwner->showGhost && race->ghost >= 0 && self->ghostPlaying && g_raceInfoOwner->clock >= 0)
        self->view->base.hidden = 0;
    if (!race->replay && race->ghost >= 0 && !self->ghostPlaying)
        self->view->base.active = 0;
    if (self->recording)
        CPlayerInputProxy_Do(race->playerInput);
    if (self->ghostPlaying)
        CPlayerInputProxy_Do(race->ghostInput);
}

/* ---- the states ---- */

/* @from 0x0efcc8 */
int CInfoTimeAttack_TimeAttackCountdownState(CInfoTimeAttack *self)
{
    CInfoBase_CopyCarState();
    InfoLaps_StepCountdown(&self->base);
    g_raceInfoOwner->playerFinishKind = self->base.car->base.finishRecorded;
    return 0;
}

/* @from 0x0efd5c
   From the grid to the line. Who drives the wrong way instead goes straight to the result. */
int CInfoTimeAttack_TimeAttackRaceState(CInfoTimeAttack *self)
{
    if (!self->base.replay)
        self->base.raceRunning = 1;
    CInfoTimeAttack_TimeAttackEarlyLapsStep(self);
    if (g_raceInfoOwner->timeLeft <= 0)
        InfoLaps_TimeUp(&self->base, &self->laps, INFO_TIME_UP_TO_LINE);
    if (Progress(self->base.car) < self->progressLimit) {
        g_raceInfoOwner->phase = RACE_TURNED_BACK;
        g_racePhase = RACE_TURNED_BACK;
        self->base.car->base.finishRecorded = FINISH_TURNED_BACK;
        InfoLaps_ShowResult(&self->base, &self->laps);
    }
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* @from 0x0efe5c
   The laps. */
int CInfoTimeAttack_TimeAttackFinalLapState(CInfoTimeAttack *self)
{
    if (!self->base.replay)
        self->base.raceRunning = 1;
    CInfoTimeAttack_TimeAttackFinalLapsStep(self);
    if (g_raceInfoOwner->timeLeft <= 0 && self->laps.lapKind != LAP_LAST)
        InfoLaps_TimeUp(&self->base, &self->laps, INFO_TIME_UP);
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* @from 0x0eff00
   The player is home. */
int CInfoTimeAttack_TimeAttackResultState(CInfoTimeAttack *self)
{
    CCheckRanking_UpdateTimeAttack(&self->laps.director);
    CInfoBase_CopyCarState();
    InfoLaps_StepClock(&self->base);
    self->laps.lapKind = LAP_NONE;
    InfoLaps_ScheduleEndAfterSpeech(&self->base, &self->laps);
    return 0;
}

/* @from 0x0effd0 */
int CInfoTimeAttack_TimeAttackFinishAfterFinalLap(CInfoTimeAttack *self)
{
    CInfoTimeAttack_TimeAttackFinalLapsStep(self);
    if (--self->laps.finishWait == 0 && self->laps.lapKind != LAP_LAST) {
        g_raceInfoOwner->phase = RACE_RESULT;
        InfoLaps_ShowResult(&self->base, &self->laps);
    }
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* @from 0x0f006c */
int CInfoTimeAttack_TimeAttackFinishAfterRace(CInfoTimeAttack *self)
{
    CInfoTimeAttack_TimeAttackEarlyLapsStep(self);
    if (--self->laps.finishWait == 0 && self->laps.lapKind != LAP_LAST) {
        g_raceInfoOwner->phase = RACE_RESULT;
        InfoLaps_ShowResult(&self->base, &self->laps);
    }
    InfoLaps_StepClock(&self->base);
    return 0;
}

/* @from 0x0f0108
   Behind the result nothing moves on. */
int CInfoTimeAttack_TimeAttackReplayState(CInfoTimeAttack *self)
{
    g_raceInfoOwner->playerFinishKind = self->base.car->base.finishRecorded;
    CInfoBase_CopyCarState();
    return 0;
}

/* @from 0x0f013c
   A race faster than the ghost, or the first one, gives the new ghost. */
void CInfoTimeAttack_TimeAttackFinalLapsStep(CInfoTimeAttack *self)
{
    RaceInfo *ri = g_raceInfoOwner;

    InfoLaps_StepLaps(&self->base, &self->laps, true);
    if (self->laps.lapKind == LAP_LAST && !self->base.replay) {
        ri->newGhost = self->base.ghost < 0 || ri->raceTime < ri->ghostTime;
        if (ri->newGhost)
            ri->ghostTime = ri->raceTime;
    }
    InfoLaps_StepTimeLeft(&self->laps, 0);
}

/* @from 0x0f0638 */
void CInfoTimeAttack_TimeAttackEarlyLapsStep(CInfoTimeAttack *self)
{
    InfoLaps_StepToLine(&self->base, &self->laps, true);
    InfoLaps_StepTimeLeft(&self->laps, 0);
}
