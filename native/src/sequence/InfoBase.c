/* What is known of the race while it runs, and what the three kinds of race do alike to keep it so. */
#include "sequence/InfoBase.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "race/CarJobCtrl.h"
#include "race/MapManager.h"
#include "race/PlayerInputProxy.h"
#include "sequence/InfoLaps.h"
#include "sound/RadioInterface.h"

enum { TICK = 50, SECOND = 60, NOT_TIMED = -1, NO_RECORD = 0x7fffffff };

RaceInfo *g_raceInfo;
RaceInfo *g_raceInfoOwner;
RaceResult g_raceResult;
int32_t g_racePhase;

const CInfoBaseVtbl g_CInfoBaseVtbl = {
    .Fini = CInfoBase_Fini,
    .Delete = CInfoBase_Delete,
    .Step = CInfoBase_Step,
    .Update = CInfoBase_Update,
    .Finish = CInfoBase_Finish,
    .StepInputProxy = CInfoBase_StepInputProxy,
};

/* ---- the records ---- */

/* @from 0x038780
   A new empty record in place of any there is. */
void CInfoBase_CreateInfo(void)
{
    if (g_raceInfoOwner)
        CInfoBase_DeleteInfo();
    g_raceInfo = g_raceInfoOwner = calloc(1, sizeof *g_raceInfoOwner);
    g_raceInfoOwner->lapTimes = calloc(1, sizeof *g_raceInfoOwner->lapTimes);
}

/* @from 0x038828 */
void CInfoBase_DeleteInfo(void)
{
    if (!g_raceInfoOwner)
        return;
    free(g_raceInfoOwner->lapTimes);
    free(g_raceInfoOwner);
    g_raceInfoOwner = NULL;
    g_raceInfo = NULL;
}

/* @from 0x0388b4 */
void CInfoBase_ClearInfo(void) { memset(g_raceInfoOwner, 0, sizeof *g_raceInfoOwner); }

/* @from 0x0388d8 */
void CInfoBase_ClearLapBlock(void) { memset(g_raceInfoOwner->lapTimes, 0, sizeof *g_raceInfoOwner->lapTimes); }

/* @from 0x038900
   All but what the race's setup always gives and what each kind of race gives itself. */
void CInfoBase_ResetInfo(void)
{
    RaceInfo *ri = g_raceInfoOwner;

    if (!ri)
        return;
    ri->sequence = (DbRow){ NULL, 0 };
    ri->course = (DbRow){ NULL, 0 };
    ri->sequenceNumber = 0;
    ri->replay = 0;
    ri->recordTime = 0;
    ri->recordLapTime = 0;
    ri->timeLeft = 0;
    ri->laps = 0;
    ri->coursePos = 0.0f;
    ri->clock = 0;
    ri->clockBase = 0;
    ri->phase = RACE_COUNTDOWN;
    ri->cars = 0;
    memset(&ri->car, 0, offsetof(RaceInfo, lapTimes) - offsetof(RaceInfo, car));
    if (ri->lapTimes)
        CInfoBase_ClearLapBlock();
    ri->sortedCars = NULL;
    ri->allCars = NULL;
    ri->standing = NULL;
    ri->carCount = 0;
    ri->cameraShot = NULL;
}

/* @from 0x0389c0 */
void CInfoBase_ClearResult(void) { memset(&g_raceResult, 0, sizeof g_raceResult); }

/* @from 0x038bc8 */
void RaceResult_Init(RaceResult *self) { memset(self, 0, sizeof *self); }

/* @from 0x038b64 0x038ba8 */
void InfoBase_InitStatics(void) { RaceResult_Init(&g_raceResult); }

/* ---- the base class ---- */

/* @from 0x0389e4 0x0389f8 */
void CInfoBase_Init(CInfoBase *self)
{
    self->vt = &g_CInfoBaseVtbl;
    self->seed = 0;
}

/* @from 0x038a0c 0x038a1c
   Nothing to free. */
void CInfoBase_Fini(CInfoBase *self) {}

/* @from 0x038a2c */
void CInfoBase_Delete(CInfoBase *self)
{
    CInfoBase_Fini(self);
    free(self);
}

/* @from 0x038a54 */
int CInfoBase_Step(CInfoBase *self) { return 1; }

/* @from 0x038a5c */
void CInfoBase_Update(CInfoBase *self) {}

/* @from 0x038a64 */
void CInfoBase_Finish(CInfoBase *self) {}

/* @from 0x038a6c */
void CInfoBase_ClearLapOffset(CInfoBase *self) { g_lapOffset = 0; }

/* @from 0x038a78 */
void CInfoBase_StepInputProxy(CInfoBase *self) {}

/* @from 0x038a80
   What the display shows of the player's car. */
void CInfoBase_CopyCarState(void)
{
    RaceInfo *ri = g_raceInfoOwner;
    const CCarBufferPSP *c = &ri->playerCar->base;

    ri->speed = c->speed;
    ri->gear = c->meterGear;
    ri->courseDistance = c->course.courseT;
    ri->courseSide = c->course.lateral;
    ri->wrongWay = c->wrongWay;
    ri->rpm = c->meterRpm;
    ri->copyOf1808 = c->clearedAtReset710;
    ri->copyOf1812 = c->clearedAtReset714;
    ri->boostPressure = c->boostPressure;
    for (int i = 0; i < 3; i++)
        ri->boostGauge[i] = c->boostGauge[i];
}

/* @from 0x038af4
   In steps of a tenth of a second. */
int CInfoBase_RandomTime(CInfoBase *self)
{
    self->seed = self->seed * 0x19660du + 0x3c6ef35fu;
    return (int)((self->seed >> 4) % 21 * 300 + 9000);
}

/* ---- the setup of a race ---- */

void InfoLaps_SetupObject(CInfoRace *self, InfoLaps *laps, const InfoSetup *s)
{
    CInfoBase_ClearLapOffset(&self->base);
    self->base.sequence = DbFindRow(&g_raceDataBase, s->sequence.name, 0);
    self->base.sequenceNumber =
        *(const uint8_t *)CDataBase_Get(&g_raceDataBase, "SequenceNumber", self->base.sequence.name, 0, 0);
    self->base.seed = (uint32_t)s->seed;
    self->base.frameCount = 0;
    self->state = INFO_COUNTDOWN;
    self->replay = s->replay;
    laps->endFrame = self->finishFrame = s->replay ? s->endFrame : -1;
    self->fadeOut = 0;
    self->fadeOutFrame = s->replay ? s->endFrame - SECOND : -1;
    self->playerInput = s->playerInput;
    self->ghostInput = s->ghostInput;
    self->startEventFrame = -1;
    self->raceRunning = 0;
    self->startEvent = 0;
    self->resultPulse = 0;
    laps->lapKind = LAP_NONE;
    self->started = 0;
}

void InfoLaps_SetupRecord(CInfoRace *self, const InfoSetup *s, int clockBase)
{
    RaceInfo *ri = g_raceInfoOwner;

    ri->sequence = DbFindRow(&g_raceDataBase, self->base.sequence.name, 0);
    ri->course = DbFindRow(&g_courseDataBase,
                           CDataBase_Get(&g_raceDataBase, "CourseNumber", self->base.sequence.name, 0, 0), 0);
    ri->sequenceNumber = self->base.sequenceNumber;
    ri->replay = s->replay;
    ri->recordTime = s->recordTime;
    ri->recordLapTime = s->recordLapTime;
    ri->timeLeft = 60 * 60 * 3000;      /* an hour */
    ri->laps = s->laps;
    ri->clockBase = clockBase;
    ri->clock = clockBase - s->replayLength * TICK - 3000;
    ri->cars = s->cars->myCarCount + s->cars->otherCarCount;
}

static int CarShort(const char *column) { return DbShort(CDataBase_Get(&g_carDataBase, column, g_raceInfoOwner->car.name, 0, 0)); }

void InfoLaps_SetupPlayer(CInfoRace *self, const InfoSetup *s)
{
    RaceInfo *ri = g_raceInfoOwner;
    RaceLapTimes *l = ri->lapTimes;
    CRidgeCar *car = &CCarJobCtrlPSP_GetMyCar(s->cars, 0)->base;

    ri->playerCar = car;
    self->car = car;
    car->base.finishRecorded = FINISH_NOT_STARTED;
    car->inputProxy = self->playerInput;
    ri->car = car->base.name;
    ri->playerFinishKind = car->base.finishRecorded;
    ri->bestLapTime = ri->recordLapTime;
    ri->bestLap = -1;
    ri->lap = 0;
    ri->lapClock = 0;
    ri->lastLapTime = 0;
    ri->raceTime = 0;
    ri->finishTime = 0;
    ri->redZone = CarShort("RedRev");
    ri->topRevs = CarShort("MaxRev");
    CInfoBase_CopyCarState();

    l->sector = 0;
    l->lap = 0;
    l->sectorCount = *(const uint8_t *)CDataBase_Get(&g_courseDataBase, "SectionNum", ri->course.name, 0, 0);
    for (int j = 0; j < l->sectorCount; j++) {
        l->sectorEnd[j] = DbShort(CDataBase_Get(&g_courseDataBase, "SectionRzp_0", ri->course.name, j, 0));
        for (int k = 0; k < RACE_LAPS; k++)
            l->sectorTimes[k][j] = NOT_TIMED;
    }
}

/* Without a record the time to beat is ten minutes a lap less a moment, so that any time is better. */
void InfoLaps_SetupTargets(const InfoSetup *s)
{
    RaceLapTimes *l = g_raceInfoOwner->lapTimes;

    if (g_raceInfoOwner->replay)
        return;
    if (s->targetTimes[0][0] != NO_RECORD) {
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < l->sectorCount; j++)
                l->targetTimes[i][j] = s->targetTimes[i][j];
        return;
    }
    for (int i = 0, t = 0; i < 3; i++) {
        if (l->sectorCount == 2) {
            l->targetTimes[i][0] = t += 899295;
            l->targetTimes[i][1] = t += 900000;
            l->targetTimes[i][2] = NOT_TIMED;
        } else if (l->sectorCount == 3) {
            l->targetTimes[i][0] = t += 719295;
            l->targetTimes[i][1] = t += 540000;
            l->targetTimes[i][2] = t += 540000;
        }
    }
}

void InfoLaps_SetupRanking(InfoLaps *laps, const InfoSetup *s, int single)
{
    RaceInfo *ri = g_raceInfoOwner;

    ri->carCount = s->cars->myCarCount + s->cars->otherCarCount;
    ri->phase = RACE_COUNTDOWN;
    ri->sortedCars = s->cars->sortedCars;
    ri->allCars = s->cars->allCars;
    g_racePhase = RACE_COUNTDOWN;
    CCheckRanking_InitCheckRanking(&laps->director, s->cars, (LapPair){ 0, ri->course.row }, single,
                                   (float)g_courseAreas.n);
    ri->standing = laps->director.m_pStandingCarBuffer;
}

void InfoLaps_SetupOtherCars(const InfoSetup *s)
{
    for (int i = 0; i < s->cars->otherCarCount && i < RACE_CARS; i++)
        g_raceInfoOwner->lapTimes->cars[i] = &CCarJobCtrlPSP_GetOtherCar(s->cars, i)->base;
}

/* ---- a tick of a race ---- */

int InfoLaps_EndFrame(CInfoRace *self, InfoLaps *laps, int answer)
{
    int frame = ++self->base.frameCount;

    if (frame == laps->endFrame)
        answer = 1;
    if (frame == self->startEventFrame)
        self->startEvent = 1;
    if (frame == self->fadeOutFrame)
        self->fadeOut = 1;
    return answer;
}

void InfoLaps_StepCountdown(CInfoRace *self)
{
    RaceInfo *ri = g_raceInfoOwner;

    ri->clock += TICK;
    if (ri->clock < 0)
        return;
    self->state = INFO_TO_LINE;
    ri->phase = RACE_STARTED;
    g_racePhase = RACE_STARTED;
    self->car->base.finishRecorded = FINISH_NONE;
    if (!self->replay)
        self->startEventFrame = self->base.frameCount + 2 * SECOND;
    self->started = 1;
}

void InfoLaps_TimeUp(CInfoRace *self, InfoLaps *laps, int state)
{
    g_raceInfoOwner->phase = RACE_FINISHED;
    g_racePhase = RACE_FINISHED;
    self->car->base.finishRecorded = FINISH_TIME_UP;
    self->state = state;
    laps->finishWait = 2 * SECOND;
    self->raceRunning = 0;
}

void InfoLaps_ScheduleEnd(CInfoRace *self, InfoLaps *laps)
{
    laps->endFrame = self->base.frameCount + 2 * SECOND;
    self->fadeOutFrame = self->base.frameCount + SECOND;
}

void InfoLaps_ScheduleEndAfterSpeech(CInfoRace *self, InfoLaps *laps)
{
    if (self->replay || laps->endFrame >= 0)
        return;
    if (CRadioInterface_HasFinishedPendingCondition(&g_radioInterface) == 1 ||
        self->finishFrame + 8 * SECOND < self->base.frameCount)
        InfoLaps_ScheduleEnd(self, laps);
}

void InfoLaps_ShowResult(CInfoRace *self, InfoLaps *laps)
{
    self->state = INFO_RESULT;
    self->resultPulse = 1;
    if (!self->replay)
        InfoLaps_ScheduleEnd(self, laps);
}

void InfoLaps_StepClock(CInfoRace *self)
{
    g_raceInfoOwner->playerFinishKind = self->car->base.finishRecorded;
    g_raceInfoOwner->clock += TICK;
}

/* When in this tick the car crossed a place of the course, as a time to add to a clock that stands at time:
   it lies between -2 and the tick's end. Below -2 it did not, or backwards. */
static int CrossedAt(CRidgeCar *car, float place, int time)
{
    return CrossingStep(&car->base.course, &place, TICK, 3, time % 3);
}
static bool Crossed(int at) { return at >= -2; }

/* The sector times of the other cars, by the race's clock. The list ends with the first empty place. */
static void StepOtherSectors(void)
{
    RaceInfo *ri = g_raceInfoOwner;
    RaceLapTimes *l = ri->lapTimes;

    for (int i = 0; i < RACE_CARS && l->cars[i]; i++) {
        int lap = l->carLap[i];
        int sector = l->carSector[i];

        if (lap == ri->laps)
            continue;
        int at = CrossedAt(l->cars[i], l->sectorEnd[sector], ri->clock);
        if (!Crossed(at) || l->cars[i]->base.course.lap < lap)
            continue;
        l->carSectorTimes[i][lap][sector] = ri->clock + at;
        if (++l->carSector[i] == l->sectorCount) {
            l->carSector[i] = 0;
            l->carLap[i]++;
        }
    }
}

/* The order of the race, and what follows from it. */
static void StepOrder(InfoLaps *laps)
{
    CCheckRanking_SortFirstOrder(&laps->director, 0);
    g_raceInfoOwner->position = CCheckRanking_GetPlayerPlace(&laps->director);
    StepOtherSectors();
}

/* The end of a sector, but for the lap's last, which ends with the lap. */
static void StepSector(CInfoRace *self, bool timeAttack)
{
    RaceInfo *ri = g_raceInfoOwner;
    RaceLapTimes *l = ri->lapTimes;
    int at = CrossedAt(self->car, l->sectorEnd[l->sector], ri->raceTime);

    if (Crossed(at) && self->car->base.course.lap == l->lap && l->sector != l->sectorCount - 1) {
        l->sectorTimes[l->lap][l->sector] = (timeAttack ? ri->raceTime : ri->clock) + at;
        l->sector++;
    }
    ri->lapClock += TICK;
    ri->raceTime += TICK;
}

/* A lap ends and the next begins, at within the tick. */
static void EndLap(int at, bool timeAttack)
{
    RaceInfo *ri = g_raceInfoOwner;
    RaceLapTimes *l = ri->lapTimes;

    ri->lastLapTime = ri->lapClock + at;
    ri->lapClock = TICK - at;
    l->sectorTimes[l->lap][l->sector] = (timeAttack ? ri->raceTime : ri->clock) + at;
    l->lap++;
    l->sector = 0;
    ri->raceTime += TICK;
}

/* The player finishes, at within the tick. */
static void EndRaceOfPlayer(CInfoRace *self, InfoLaps *laps, int at, bool timeAttack)
{
    RaceInfo *ri = g_raceInfoOwner;
    RaceLapTimes *l = ri->lapTimes;

    ri->lapClock = ri->lastLapTime = ri->lapClock + at;
    ri->raceTime += at;
    ri->finishTime = ri->clock + at;
    self->car->base.finishRecorded = FINISH_DONE;
    ri->phase = RACE_FINAL_LAP;
    g_racePhase = RACE_FINAL_LAP;
    self->state = INFO_FINISHED;
    if (!self->replay && self->finishFrame < 0)
        self->finishFrame = self->base.frameCount + 2 * SECOND;
    InfoLaps_ScheduleEndAfterSpeech(self, laps);
    l->sectorTimes[l->lap][l->sector] = timeAttack ? ri->raceTime : ri->finishTime;
    l->lap++;
    l->sector = 0;
    CCheckRanking_MarkPlayerFinished(&laps->director, ri->finishTime, ri->raceTime);
    self->raceRunning = 0;
}

void InfoLaps_StepLaps(CInfoRace *self, InfoLaps *laps, bool timeAttack)
{
    RaceInfo *ri = g_raceInfoOwner;

    CInfoBase_CopyCarState();
    CCheckRanking_UpdateRace(&laps->director);

    int at = CrossedAt(self->car, 0.0f, ri->lapClock);
    int lap = self->car->base.course.lap;
    laps->lapKind = LAP_NONE;
    if (Crossed(at) && ri->lap < lap) {
        ri->lap = lap;
        laps->lapKind = lap == ri->laps ? LAP_LAST : LAP_LINE;
    }

    if (laps->lapKind == LAP_NONE) {
        StepSector(self, timeAttack);
    } else {
        if (laps->lapKind == LAP_LINE)
            EndLap(at, timeAttack);
        else
            EndRaceOfPlayer(self, laps, at, timeAttack);
        if (ri->lastLapTime < ri->bestLapTime) {
            ri->bestLapTime = ri->lastLapTime;
            ri->bestLap = ri->lap - 1;
        }
    }
    StepOrder(laps);
}

void InfoLaps_StepToLine(CInfoRace *self, InfoLaps *laps, bool timeAttack)
{
    RaceInfo *ri = g_raceInfoOwner;

    CInfoBase_CopyCarState();
    CCheckRanking_UpdateRace(&laps->director);

    int at = CrossedAt(self->car, 0.0f, ri->lapClock);
    laps->lapKind = LAP_NONE;
    if (Crossed(at) && self->car->base.course.lap >= 0) {
        laps->lapKind = LAP_LINE;
        ri->lap = self->car->base.course.lap;
        ri->raceTime = ri->lapClock = TICK - at;
        /* When the car crossed the line stands behind the last lap's sectors. */
        if (!timeAttack)
            ri->lapTimes->sectorTimes[ri->laps][0] = ri->clock + at;
        self->state = INFO_LAPS;
        ri->phase = RACE_LAPS_LEFT;
        g_racePhase = RACE_LAPS_LEFT;
    }
    StepOrder(laps);
}

void InfoLaps_StepTimeLeft(InfoLaps *laps, int hold)
{
    RaceInfo *ri = g_raceInfoOwner;

    if (hold && laps->director.carFinished && laps->lapKind != LAP_LAST && ri->timeLeft > hold + TICK)
        ri->timeLeft = hold;
    else
        ri->timeLeft -= TICK;
}

/* ---- the end of a race ---- */

/* Whether every sector of the lap has its time. */
static bool LapTimed(const RaceLapTimes *l, int lap)
{
    for (int j = 0; j < l->sectorCount; j++)
        if (l->sectorTimes[lap][j] < 0)
            return false;
    return l->sectorCount == 2 || l->sectorCount == 3;
}

void InfoLaps_KeepResult(CInfoRace *self, bool fromLine)
{
    const RaceInfo *ri = g_raceInfoOwner;
    const RaceLapTimes *l = ri->lapTimes;
    RaceResult *r = &g_raceResult;
    int last = l->sectorCount - 1;

    if (self->finishFrame < 0)
        self->finishFrame = self->base.frameCount;
    r->finalPhase = ri->phase;
    for (int i = 0; i < 3; i++)
        r->best[i] = NOT_TIMED;
    for (int i = 0; i < 3 && LapTimed(l, i); i++) {
        int before = i ? l->sectorTimes[i - 1][last] : fromLine ? l->sectorTimes[ri->laps][0] : 0;
        r->best[i] = l->sectorTimes[i][last] - before;
    }
    for (int i = 0; i < ri->laps && i < 3; i++)
        r->lap[i] = r->best[i] > 0 ? SectorDistanceToTime(r->best[i], 1, (float)g_courseAreas.n) : 0.0f;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < LAP_SECTORS; j++)
            r->rec[i][j] = NOT_TIMED;
}

void InfoLaps_KeepSectors(int start)
{
    const RaceInfo *ri = g_raceInfoOwner;

    if (ri->raceTime >= ri->recordTime)
        return;
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < ri->lapTimes->sectorCount; j++)
            g_raceResult.rec[i][j] = ri->lapTimes->sectorTimes[i][j] - start;
}
