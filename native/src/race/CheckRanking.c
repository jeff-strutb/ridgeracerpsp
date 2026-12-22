/* The order of a race: by laps and distance while the cars drive, by time once they have finished. The
 * times of the line and of the sectors' ends are worked out within the frame, from how far the car moved. */
#include "race/CheckRanking.h"

#include <stdlib.h>

#include "race/CarJobCtrl.h"
#include "race/CarPhysics.h"
#include "sequence/InfoBase.h"

enum { NO_TIME = 10800000, FRAME_TICKS = 50 };      /* an hour; the clock's steps to a frame */

int32_t g_lapOffset;
int32_t g_rankByLaps;

/* ---- the comparison ---- */

/* @from 0x0edc98 */
int CompareFirstOrder(const CheckRankingEntry *a, const CheckRankingEntry *b)
{
    return CheckRankingEntry_IsBehind(a, b->lap, b->time, b->done, b->dist);
}

/* @from 0x0edcc4
   Gives the second time, but compares it with the first of a, as the original does. */
int CompareSecondOrder(const CheckRankingEntry *a, const CheckRankingEntry *b)
{
    return CheckRankingEntry_IsBehind(a, b->lap, b->time2, b->done, b->dist);
}

/* Whether a car with this lap, time and distance is behind the record, whose time is mine. */
static int IsBehind(const CheckRankingEntry *self, int32_t mine, int lap, int time, int done, float dist)
{
    if (lap < self->lap)
        return 1;
    if (self->lap < lap)
        return 0;
    if (self->done) {
        if (done)
            return mine < time;
        return g_rankByLaps == 0;
    }
    if (done)
        return g_rankByLaps != 0;
    return dist < self->dist;
}

/* @from 0x0edcf0 */
int CheckRankingEntry_IsBehind(const CheckRankingEntry *self, int lap, int time, int done, float dist)
{
    return IsBehind(self, self->time, lap, time, done, dist);
}

/* @from 0x0edd74 */
int CheckRankingEntry_IsBehindSecondOrder(const CheckRankingEntry *self, int lap, int time, int done, float dist)
{
    return IsBehind(self, self->time2, lap, time, done, dist);
}

/* @from 0x0eddf8
   Takes the car's lap and distance, until it has finished. */
void CheckRankingEntry_Refresh(CheckRankingEntry *self)
{
    const CarPhys *course = &self->car->base.course;

    if (self->done)
        return;
    self->dist = course->courseT;
    self->lap = g_rankByLaps ? course->lap + g_lapOffset : 0;
}

/* ---- the ranking ---- */

/* @from 0x0ede40 0x0ede54 */
void CCheckRanking_Init(CCheckRanking *self)
{
    self->m_pSortBuffers = NULL;
    self->count = 0;
    self->playerCar = NULL;
    self->m_pStandingCarBuffer = NULL;
}

/* @from 0x0ede68 0x0edec0 */
void CCheckRanking_Fini(CCheckRanking *self)
{
    free(self->m_pSortBuffers);
    free(self->m_pStandingCarBuffer);
}

static void StartRecord(CheckRankingEntry *e, CRidgeCar *car, int index)
{
    e->car = car;
    e->done = 0;
    e->time = NO_TIME;
    e->time2 = NO_TIME;
    e->index = index;
    CheckRankingEntry_Refresh(e);
}

/* @from 0x0edf18
   Makes a record for every car of the controller, the player's first, and sorts them. */
void CCheckRanking_InitCheckRanking(CCheckRanking *self, CCarJobCtrlPSP *ctrl, LapPair laps, int single,
                                    float courseLength)
{
    RaceLapTimes *times = g_raceInfoOwner->lapTimes;
    int i;

    free(self->m_pSortBuffers);
    free(self->m_pStandingCarBuffer);
    self->count = ctrl->myCarCount + ctrl->otherCarCount;
    /* One more than there are cars: the ghost's record is filled even when there is no ghost. */
    self->m_pSortBuffers = calloc((size_t)self->count + 1, sizeof *self->m_pSortBuffers);
    self->lapPair = laps;
    self->carFinished = 0;
    self->m_pStandingCarBuffer = calloc((size_t)self->count + 1, sizeof *self->m_pStandingCarBuffer);
    g_rankByLaps = 1;
    times->leaderLap = 0;
    times->leaderSector = 0;
    self->playerCar = &CCarJobCtrlPSP_GetMyCar(ctrl, 0)->base;
    StartRecord(&self->m_pSortBuffers[0], self->playerCar, -1);
    if (single) {
        StartRecord(&self->m_pSortBuffers[1], &CCarJobCtrlPSP_GetMyCar(ctrl, 1)->base, 0);
    } else {
        for (i = 1; i < self->count; i++)
            StartRecord(&self->m_pSortBuffers[i], &CCarJobCtrlPSP_GetOtherCar(ctrl, i - 1)->base, i - 1);
    }
    CCheckRanking_SortFirstOrder(self, 0);
    self->carCtrl = ctrl;
    self->courseLength = courseLength;
}

/* @from 0x0ee178 */
void CCheckRanking_RefreshAll(CCheckRanking *self)
{
    int i;

    for (i = 0; i < self->count; i++)
        CheckRankingEntry_Refresh(&self->m_pSortBuffers[i]);
}

/* Sorts the records after from by insertion, from the back: each moves down past those that are ahead of it.
   A car that does not take part goes to the end. */
static void Sort(CheckRankingEntry *e, int count, int from, bool second)
{
    int i, j;

    for (i = count - 1; from < i; i--) {
        CheckRankingEntry moved = e[i - 1];

        for (j = i; j < count; j++) {
            if (!e[i].car->base.active)
                break;
            if (moved.car->base.active) {
                int behind = second ? CheckRankingEntry_IsBehindSecondOrder(&e[j], moved.lap, moved.time2, moved.done,
                                                                            moved.dist)
                                    : CheckRankingEntry_IsBehind(&e[j], moved.lap, moved.time, moved.done, moved.dist);

                if (!behind)
                    break;
            }
            e[j - 1] = e[j];
        }
        if (j != i)
            e[j - 1] = moved;
    }
}

/* @from 0x0ee1d8
   Sorts the records after from by the first time, and lists the cars in their order. */
void CCheckRanking_SortFirstOrder(CCheckRanking *self, int from)
{
    int i;

    if (!self->m_pSortBuffers)
        return;
    Sort(self->m_pSortBuffers, self->count, from, false);
    for (i = 0; i < self->count; i++)
        self->m_pStandingCarBuffer[i] = self->m_pSortBuffers[i].car;
}

/* @from 0x0ee3cc
   Sorts them all by the second time. */
void CCheckRanking_SortSecondOrder(CCheckRanking *self)
{
    if (self->m_pSortBuffers)
        Sort(self->m_pSortBuffers, self->count, 0, true);
}

/* @from 0x0ee584
   Writes the order and the times to the race's result; -1 for a car that has not finished. */
void CCheckRanking_WriteResult(CCheckRanking *self)
{
    int i;

    CCheckRanking_SortFirstOrder(self, 0);
    g_raceResult.count = self->count;
    for (i = 0; i < self->count; i++) {
        const CheckRankingEntry *e = &self->m_pSortBuffers[i];

        g_raceResult.car[i] = e->car->base.name;
        g_raceResult.time[i] = e->done ? e->time2 : -1;
    }
}

/* @from 0x0ee624 */
void CCheckRanking_FreeRecords(CCheckRanking *self)
{
    free(self->m_pSortBuffers);
    self->m_pSortBuffers = NULL;
    self->count = 0;
    self->playerCar = NULL;
}

/* @from 0x0ee66c */
int CCheckRanking_GetPlayerPlace(CCheckRanking *self)
{
    int i;

    if (!self->m_pSortBuffers)
        return 0;
    for (i = 0; i < self->count; i++)
        if (self->playerCar == self->m_pSortBuffers[i].car)
            return i;
    return -1;
}

/* @from 0x0ee6b8
   The first car the computer drives; NULL when there is none. */
CRidgeCar *CCheckRanking_GetPlayerCar(CCheckRanking *self)
{
    int i;

    if (!self->m_pSortBuffers)
        return NULL;
    for (i = 0; i < self->count; i++) {
        CRidgeCar *c = self->m_pSortBuffers[i].car;

        if (c->base.carType & CAR_COMPUTER)
            return c;
    }
    return NULL;
}

/* @from 0x0ee704 */
void CCheckRanking_MarkPlayerFinished(CCheckRanking *self, int time, int time2)
{
    int i = CCheckRanking_GetPlayerPlace(self);

    if (i >= 0) {
        self->m_pSortBuffers[i].time2 = time2;
        self->m_pSortBuffers[i].done = 1;
        self->m_pSortBuffers[i].time = time;
        self->m_pSortBuffers[i].dist = 0.0f;
    }
}

/* @from 0x0ee76c */
void CCheckRanking_UpdateRace(CCheckRanking *self)
{
    CCheckRanking_UpdateRaceRanking(self);
}

/* @from 0x0ee788 */
void CCheckRanking_UpdateTimeAttack(CCheckRanking *self)
{
    CCheckRanking_UpdateTimeAttackRanking(self);
}

/* When in this frame the car crossed a course position, counted from the clock. */
static int CrossingTime(CheckRankingEntry *e, float at, int clock)
{
    return CrossingStep(&e->car->base.course, &at, FRAME_TICKS, 3, clock % 3);
}

static void Finish(CheckRankingEntry *e, int time)
{
    e->done = 1;
    e->time = time;
    e->time2 = time;
    e->dist = 0.0f;
    e->car->base.finishRecorded = 1;
}

/* The records before this one are of cars whose finish is recorded; they keep their places. (The original's
   race step does not stop at the last record.) */
static int CountFinished(const CCheckRanking *self)
{
    int k = 0;

    while (k < self->count && self->m_pSortBuffers[k].car->base.finishRecorded == 1)
        k++;
    return k;
}

/* The soonest a car the player does not drive crossed the position; more than a frame when none did. The
   first car that has not reached it ends the search. */
static int SoonestCrossing(CCheckRanking *self, float at, int clock)
{
    int best = FRAME_TICKS + 1;
    int i;

    for (i = 0; i < self->count; i++) {
        CheckRankingEntry *e = &self->m_pSortBuffers[i];
        int r;

        if (e->car->base.carType & CAR_PLAYER)
            continue;
        r = CrossingTime(e, at, clock);
        e->time = r;
        if (r < -2)
            break;
        if (r < best)
            best = r;
    }
    return best;
}

/* @from 0x0ee7a4
   A tick of a race. Until a car has finished it follows the first car from sector to sector and notes the
   time at the end of each. On the last lap the cars that cross the line get their times; the player's comes
   from the race's information (MarkPlayerFinished). */
void CCheckRanking_UpdateRaceRanking(CCheckRanking *self)
{
    const RaceInfo *race = g_raceInfoOwner;
    RaceLapTimes *times = race->lapTimes;
    int clock = race->clock;
    int lap = times->leaderLap;
    int sector = times->leaderSector;
    int32_t *noted = &times->bestTimes[0][0] + lap * LAP_SECTORS + sector;
    int best, k, i;

    CCheckRanking_RefreshAll(self);
    k = CountFinished(self);
    CCheckRanking_SortFirstOrder(self, k);
    if (k) {
        for (i = k; i < self->count; i++) {
            CheckRankingEntry *e = &self->m_pSortBuffers[i];
            int r;

            if (e->done || (e->car->base.carType & CAR_PLAYER))
                continue;
            r = CrossingTime(e, 0.0f, clock);
            if (e->lap == race->laps)
                Finish(e, clock + r);
        }
    } else if (sector != times->sectorCount - 1) {
        best = SoonestCrossing(self, times->sectorEnd[sector], clock);
        if (best <= FRAME_TICKS) {
            *noted = clock + best;
            times->leaderSector++;
        }
    } else if (lap != race->laps - 1) {
        best = SoonestCrossing(self, 0.0f, clock);
        if (best <= FRAME_TICKS) {
            *noted = clock + best;
            times->leaderLap++;
            times->leaderSector = 0;
        }
    } else {
        best = FRAME_TICKS + 1;
        for (i = 0; i < self->count; i++) {
            CheckRankingEntry *e = &self->m_pSortBuffers[i];
            int r = CrossingTime(e, 0.0f, clock);

            e->time = r;
            if (r >= -2 && e->lap == race->laps && !(e->car->base.carType & CAR_PLAYER)) {
                if (r < best) {
                    best = r;
                    *noted = clock + best;
                    times->leaderSector = 0;
                    times->leaderLap = race->laps;
                }
                Finish(e, clock + r);
                self->carFinished = 1;
            }
        }
    }
}

/* @from 0x0eec50
   A tick of a time attack: a car that the player does not drive gets its time when it has done its laps. The
   ghost counts as the player's. */
void CCheckRanking_UpdateTimeAttackRanking(CCheckRanking *self)
{
    const RaceInfo *race = g_raceInfoOwner;
    int clock = race->clock;
    int k, i;

    CCheckRanking_RefreshAll(self);
    k = CountFinished(self);
    CCheckRanking_SortFirstOrder(self, k);
    for (i = k; i < self->count; i++) {
        CheckRankingEntry *e = &self->m_pSortBuffers[i];

        if (e->done || (e->car->base.carType & CAR_PLAYER))
            continue;
        if (e->lap == race->laps)
            Finish(e, clock + CrossingTime(e, 0.0f, clock));
    }
}

/* @from 0x0eede0 */
float SectorDistanceToTime(int count, int n, float x)
{
    if (count <= 0)
        return 0.0f;
    return x * 10800.0f * (float)n / (float)count * 1.024f;
}
