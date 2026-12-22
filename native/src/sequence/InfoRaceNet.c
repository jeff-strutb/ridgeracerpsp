/* The information of a race between machines. What the cars have done is worked out by race/NetSim.h, the same on
 * every machine, and may be taken back for a moment when a guess was wrong; this makes the race's display of it anew
 * in every tick. Only what cannot be shown twice goes one way: the start, the finish, the end. */
#include "sequence/InfoRaceNet.h"

#include <stdlib.h>
#include <string.h>

#include "net/NetSession.h"
#include "race/CarJobCtrl.h"
#include "race/NetSim.h"
#include "race/PlayerInputProxy.h"
#include "sound/RadioInterface.h"

enum { TICK = 50, NOT_TIMED = -1 };

_Static_assert((int)SIM_SECTORS == (int)LAP_SECTORS, "the display has as many sectors as the race");

/* The slots of the table, which take the base. */
static void Fini(CInfoBase *self) { CInfoRaceNet_Fini((CInfoRaceNet *)self); }
static void Delete(CInfoBase *self) { CInfoRaceNet_Delete((CInfoRaceNet *)self); }
static int  Step(CInfoBase *self) { return CInfoRaceNet_Step((CInfoRaceNet *)self); }
static void Finish(CInfoBase *self) { CInfoRaceNet_Finish((CInfoRaceNet *)self); }
static void StepInputProxy(CInfoBase *self) { CInfoRaceNet_StepInputProxy((CInfoRaceNet *)self); }

const CInfoBaseVtbl g_CInfoRaceNetVtbl = {
    .Fini = Fini,
    .Delete = Delete,
    .Step = Step,
    .Update = CInfoBase_Update,
    .Finish = Finish,
    .StepInputProxy = StepInputProxy,
};

/* @from 0x0f089c 0x0f08f0 */
void CInfoRaceNet_Init(CInfoRaceNet *self)
{
    CInfoBase_Init(&self->base.base);
    CCheckRanking_Init(&self->laps.director);
    self->base.base.vt = &g_CInfoRaceNetVtbl;
}

/* @from 0x0f0944 0x0f099c */
void CInfoRaceNet_Fini(CInfoRaceNet *self)
{
    CCheckRanking_Fini(&self->laps.director);
    CInfoBase_Fini(&self->base.base);
}

/* @from 0x0f09f4 */
void CInfoRaceNet_Delete(CInfoRaceNet *self)
{
    CInfoRaceNet_Fini(self);
    free(self);
}

/* @from 0x0f0a54 0x0f0aa8 */
void CInfoRaceNet_Setup(CInfoRaceNet *self, InfoSetup *s)
{
    CInfoRace *race = &self->base;
    RaceInfo *ri = g_raceInfoOwner;

    InfoLaps_SetupObject(race, &self->laps, s);
    CPlayerInputProxy_Open(race->playerInput, INPUT_RECORD, s->mirrored);
    CPlayerInputProxy_ResetChannels(race->ghostInput);
    InfoLaps_SetupRecord(race, s, 0);
    ri->timeTrial = 0;
    ri->qualifyPlace = 0;
    ri->rubberBandLevel = g_net.lobby.catchUp;
    ri->showGhost = 0;
    ri->customTourMinutes = 0;
    ri->customTourRace = 0;
    InfoLaps_SetupPlayer(race, s);
    InfoLaps_SetupRanking(&self->laps, s, 0);
    ri->position = CCheckRanking_GetPlayerPlace(&self->laps.director);
    ri->cameraShot = CCheckRanking_GetPlayerCar(&self->laps.director);
    InfoLaps_SetupOtherCars(s);
    NetSim_SetRace(ri->clock, ri->laps, ri->lapTimes->sectorCount, ri->lapTimes->sectorEnd);
}

/* ---- the display of what the cars have done ---- */

static const SimLaps *LapsOf(const CRidgeCar *c) { return NetSim_Laps(c->base.linkId); }
static const SimLaps *Mine(const CInfoRaceNet *self) { return LapsOf(self->base.car); }

/* A car's sector times, and the sector it is in. */
static void ShowSectors(int32_t times[][LAP_SECTORS], int32_t *lap, int32_t *sector, const SimLaps *l)
{
    const RaceInfo *ri = g_raceInfoOwner;

    for (int i = 0; i < ri->laps && i < SIM_LAPS; i++)
        for (int k = 0; k < LAP_SECTORS; k++)
            times[i][k] = l->sectors[i][k];
    *lap = l->laps > 0 ? l->laps : 0;
    *sector = l->sector;
}

/* The first of the other cars' times at each sector's end, as far as one has come. */
static void ShowLeader(void)
{
    const RaceInfo *ri = g_raceInfoOwner;
    RaceLapTimes *t = ri->lapTimes;

    for (int lap = 0; lap < ri->laps && lap < SIM_LAPS; lap++)
        for (int k = 0; k < t->sectorCount; k++) {
            int32_t best = NOT_TIMED;

            for (int i = 0; i < RACE_CARS && t->cars[i]; i++) {
                int32_t at = t->carSectorTimes[i][lap][k];
                if (at != NOT_TIMED && (best == NOT_TIMED || at < best))
                    best = at;
            }
            t->leaderLap = lap;
            t->leaderSector = k;
            if (best == NOT_TIMED)
                return;
            t->bestTimes[lap][k] = best;
        }
    t->leaderLap = ri->laps;
    t->leaderSector = 0;
}

/* The order of the race: who is home by the time, the others by the way. */
static void ShowOrder(CInfoRaceNet *self)
{
    RaceInfo *ri = g_raceInfoOwner;
    CCheckRanking *r = &self->laps.director;

    ri->cars = 0;
    for (int i = 0; i < r->count; i++) {
        CheckRankingEntry *e = &r->m_pSortBuffers[i];
        const SimLaps *l = LapsOf(e->car);

        ri->cars += e->car->base.active != 0;
        e->done = l->finish == FINISH_DONE;
        CheckRankingEntry_Refresh(e);
        if (e->done) {
            r->carFinished = 1;
            e->time = e->time2 = l->line[l->laps];
            e->lap = ri->laps;
            e->dist = 0.0f;
        }
    }
    CCheckRanking_SortFirstOrder(r, 0);
    ri->position = CCheckRanking_GetPlayerPlace(r);
    ri->cameraShot = CCheckRanking_GetPlayerCar(r);
}

/* The clocks and times of all cars, as the race has them now. */
static void ShowTimes(CInfoRaceNet *self)
{
    RaceInfo *ri = g_raceInfoOwner;
    RaceLapTimes *t = ri->lapTimes;
    const SimLaps *l = Mine(self);
    int done = l->laps;

    ri->clock = NetSim_Clock();
    ri->timeLeft = NetSim_TimeLeft();
    if (done >= 0) {
        bool home = done >= ri->laps;
        int32_t until = home ? l->line[done] : ri->clock;

        ri->raceTime = until - l->line[0];
        ri->lapClock = until - l->line[home ? done - 1 : done];
        if (home)
            ri->finishTime = until;
    }
    ri->bestLapTime = ri->recordLapTime;
    ri->bestLap = -1;
    for (int i = 0; i < done; i++) {
        ri->lastLapTime = l->line[i + 1] - l->line[i];
        if (ri->lastLapTime < ri->bestLapTime) {
            ri->bestLapTime = ri->lastLapTime;
            ri->bestLap = i;
        }
    }
    ShowSectors(t->sectorTimes, &t->lap, &t->sector, l);
    t->sectorTimes[ri->laps][0] = l->line[0];
    for (int i = 0; i < RACE_CARS && t->cars[i]; i++)
        ShowSectors(t->carSectorTimes[i], &t->carLap[i], &t->carSector[i], LapsOf(t->cars[i]));
    ShowLeader();
}

/* ---- the race's course ---- */

static void SetPhase(int phase) { g_raceInfoOwner->phase = g_racePhase = phase; }

/* The player is home; the others drive on. */
static void GoHome(CInfoRaceNet *self)
{
    CInfoRace *race = &self->base;

    race->state = INFO_FINISHED;
    race->raceRunning = 0;
    race->finishFrame = race->base.frameCount + 120;
    SetPhase(RACE_FINAL_LAP);
}

static void StepState(CInfoRaceNet *self)
{
    CInfoRace *race = &self->base;
    RaceInfo *ri = g_raceInfoOwner;
    const SimLaps *l = Mine(self);
    bool out = NetSim_CertainLaps(race->car->base.linkId)->finish == FINISH_TIME_UP;

    self->laps.lapKind = LAP_NONE;
    switch (race->state) {
    case INFO_COUNTDOWN:
        if (ri->clock >= 0) {
            ri->clock -= TICK;              /* it counts the tick itself */
            InfoLaps_StepCountdown(race);
            ri->clock = NetSim_Clock();
        }
        break;
    case INFO_TO_LINE:
        race->raceRunning = 1;
        if (l->laps >= 0) {
            self->laps.lapKind = LAP_LINE;
            ri->lap = 0;
            race->state = INFO_LAPS;
            SetPhase(RACE_LAPS_LEFT);
        } else if (out) {
            InfoLaps_TimeUp(race, &self->laps, INFO_TIME_UP_TO_LINE);
        }
        break;
    case INFO_LAPS:
        race->raceRunning = 1;
        if (l->laps > ri->lap) {
            ri->lap = l->laps;
            self->laps.lapKind = ri->lap >= ri->laps ? LAP_LAST : LAP_LINE;
            if (self->laps.lapKind == LAP_LAST)
                GoHome(self);
        } else if (out) {
            InfoLaps_TimeUp(race, &self->laps, INFO_TIME_UP);
        }
        break;
    case INFO_FINISHED:
        /* everybody is home, and nothing can change that any more */
        if (NetSim_Over())
            InfoLaps_ScheduleEndAfterSpeech(race, &self->laps);
        break;
    case INFO_TIME_UP:
    case INFO_TIME_UP_TO_LINE:
        if (--self->laps.finishWait <= 0 && NetSim_Over()) {
            ri->phase = RACE_RESULT;
            InfoLaps_ShowResult(race, &self->laps);
        }
        break;
    }
}

/* @from 0x0f0a70 0x0f10bc
   A race between machines does not pause. 1 at its end, 2 when the others are gone. */
int CInfoRaceNet_Step(CInfoRaceNet *self)
{
    CInfoRace *race = &self->base;

    if (race->resultPulse == 1)
        race->resultPulse = 2;
    CInfoBase_CopyCarState();
    ShowTimes(self);
    StepState(self);
    ShowOrder(self);
    g_raceInfoOwner->playerFinishKind = race->car->base.finishRecorded;
    if (NetSim_Over())
        NetSession_SetDone();
    /* The host does not wait for ever for one that has not seen the end. */
    if (g_net.state != NET_IN_GAME)
        return 2;
    return InfoLaps_EndFrame(race, &self->laps, !NetSim_Over() && g_net.lobby.phase == NET_PHASE_LOBBY);
}

/* @from 0x0f0a8c 0x0f1474
   The result. */
void CInfoRaceNet_Finish(CInfoRaceNet *self)
{
    CInfoRace *race = &self->base;

    CCheckRanking_WriteResult(&self->laps.director);
    CCheckRanking_FreeRecords(&self->laps.director);
    if (race->playerInput)
        CPlayerInputProxy_FinishRecording(race->playerInput);
    InfoLaps_KeepResult(race, true);
    g_raceResult.me = g_raceInfoOwner->position;
}

/* @from 0x0f1770 */
void CInfoRaceNet_StepInputProxy(CInfoRaceNet *self) { CPlayerInputProxy_Do(self->base.playerInput); }
