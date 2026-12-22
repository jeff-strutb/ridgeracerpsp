/* What happens in the race that the DJ may talk about. Each frame the detector looks at the player's
   place, the lap, the gaps to the cars ahead and behind, the time and the corners, and raises a flag
   for each event it sees; the event monitor (DjEvent.c) queues them. The cornering judge keeps a
   record per lap and corner of the course. */
#include <math.h>
#include <stdlib.h>

#include "race/MapManager.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_math.h"
#include "sequence/InfoBase.h"
#include "sequence/SequenceManager.h"
#include "sound/DjDetect.h"
#include "sound/RadioInterface.h"
#include "system/DataBase.h"
#include "system/MainLoopJob.h"

/* What a free battle record holds instead of a car. */
static const char s_noBattle;
const CRidgeCar *const g_djNoBattle = (const CRidgeCar *)(const void *)&s_noBattle;

/* @from 0x08f608 0x08f628
   Makes the judge with its records. */
void CCorneringJudge_Init(CCorneringJudge *self)
{
    self->record = NULL;
    CCorneringJudge_Load(self);
}

/* @from 0x08f648 0x08f664 */
void CCorneringJudge_Fini(CCorneringJudge *self)
{
    CCorneringJudge_Free(self);
}

/* @from 0x08f680
   Makes a record for each lap and corner, with the corner's start, end and time to beat for the class
   of the player's car, and what the DJ may praise there. */
void CCorneringJudge_Load(CCorneringJudge *self)
{
    RadioDrive *drive = g_radioInterface.drive;
    const char *car = CSequence_GetPlayerCar(&g_sequence, 0).name;
    int cls = *(uint8_t *)CDataBase_Get(&g_carDataBase, "Class", car, 0, 0);
    int laps = g_raceInfo->laps;
    CCornerRecord *all;
    int i, j;

    self->nState = 0;
    self->corner = 0;
    self->reserved = 0;
    self->hits = 0;
    self->cornerCount = RadioDrive_GetPointCount(drive);
    self->record = NULL;
    if (self->cornerCount == 0)
        return;
    /* the rows and the records behind them are one block */
    self->record = malloc(laps * sizeof *self->record + laps * self->cornerCount * sizeof *all);
    all = (CCornerRecord *)(void *)(self->record + laps);
    for (i = 0; i < laps; i++) {
        self->record[i] = all + i * self->cornerCount;
        for (j = 0; j < self->cornerCount; j++) {
            CCornerRecord *r = &self->record[i][j];

            r->start = RadioDrive_GetCornerStart(drive, j, cls);
            r->end = RadioDrive_GetCornerEnd(drive, j, cls);
            r->limitTime = RadioDrive_GetCornerLimitTime(drive, j, cls);
            r->cornering = RadioDrive_TalksAboutCorner(drive, j);
            r->drift = RadioDrive_TalksAboutDrift(drive, j);
            r->exitTime = r->enterTime = 0;
        }
    }
}

/* @from 0x08f8e4 */
void CCorneringJudge_Free(CCorneringJudge *self)
{
    free(self->record);
    self->record = NULL;
}

/* @from 0x08f988
   Follows the player through the corner in turn: state 0 until he is in it, 1 while he is, with the
   times he enters and leaves it, 2 for the frame he has left it. Returns the state. */
int CCorneringJudge_Process(CCorneringJudge *self)
{
    float at = g_raceInfo->courseDistance;
    CCornerRecord *r;

    if (self->cornerCount == 0) {
        self->nState = 0;
        return self->nState;
    }
    r = &self->record[g_raceInfo->playerCar->base.course.lap][self->corner];
    if (self->nState == 0) {
        if (r->start < at && at < r->end && r->enterTime == 0)
            self->nState = 1;
    } else if (self->nState == 1) {
        if (r->enterTime == 0)
            r->enterTime = g_raceInfo->clock / 3;
        if (r->exitTime == 0 && r->end < at) {
            r->exitTime = g_raceInfo->clock / 3;
            self->nState = 2;
        }
    } else {
        self->nState = 0;
    }
    return self->nState;
}

/* @from 0x08fef4
   Counts the player's hits with walls and cars while in the corner, and returns the count. */
int CCorneringJudge_CountHits(CCorneringJudge *self)
{
    const CCarBufferPSP *car = &g_raceInfo->playerCar->base;

    if (self->nState == 0) {
        self->hits = 0;
        return 0;
    }
    if (self->nState != 1)
        return self->hits;
    if (car->hitKind)
        self->hits++;
    if (car->carHit)
        self->hits++;
    return self->hits;
}

/* @from 0x08ff5c
   The step of a frame, until the last lap. For a corner just left without a hit and within its time
   returns what may be praised: 1 the cornering, 2 the drift, 3 either, 4 neither; else 0. */
int CCorneringJudge_Judge(CCorneringJudge *self)
{
    int lap = g_raceInfo->playerCar->base.course.lap;
    int r = 0;

    if (g_raceInfo->phase == RACE_LAPS_LEFT && lap >= 0) {
        int state = CCorneringJudge_Process(self);
        int hits = CCorneringJudge_CountHits(self);

        if (state == 2) {
            const CCornerRecord *c = &self->record[lap][self->corner];

            if (hits == 0 && c->exitTime - c->enterTime < c->limitTime) {
                if (c->cornering && c->drift)
                    r = 3;
                else if (c->cornering)
                    r = 1;
                else
                    r = c->drift ? 2 : 4;
            }
            if (++self->corner == self->cornerCount)
                self->corner = 0;
        }
    }
    return r;
}

/* The distance from one place on the course on to another. */
static float Gap(CDjDetect *self, const CRidgeCar *front, const CRidgeCar *back)
{
    float d = front->base.course.courseT - back->base.course.courseT;

    if (d < 0)
        d += CDjDetect_CourseLength(self);
    return d;
}

/* @from 0x090094 0x0900b0 */
void CDjDetect_InitObject(CDjDetect *self)
{
    CDjDetect_Init(self);
}

/* @from 0x0900cc 0x0900e8 */
void CDjDetect_Fini(CDjDetect *self)
{
    CDjDetect_Free(self);
}

/* @from 0x090104
   Makes the cornering judge and the events' flags and counts, and clears everything seen. */
void CDjDetect_Init(CDjDetect *self)
{
    int i;

    self->cornering = malloc(sizeof *self->cornering);
    CCorneringJudge_Init(self->cornering);
    self->flag = malloc(DJ_EVENTS * sizeof *self->flag);
    self->count = malloc(DJ_EVENTS * sizeof *self->count);
    CDjDetect_ClearFlags(self);
    CDjDetect_ClearCounts(self);
    self->startCalls = 0;
    self->frames = 0;
    self->runFrames = 0;
    self->raceFrames = 0;
    for (i = 0; i < 32; i++) {
        self->lastBoost[i] = 0;
        self->boosting[i] = 0;
    }
    for (i = 0; i < 3; i++)
        self->gauge[i] = 0;
    self->fullGauges = 0;
    self->lastHeading = 0;
    self->turned = 0;
    self->turnFrames = 0;
    self->lastLap = -1;
    self->lastBestLap = -1;
    self->lastPosition = 0;     /* these three the original leaves as they are; the first frame sets them */
    self->lastDistance = 0;
    self->newLap = 0;
    self->behindFrames = 0;
    self->overtake = 0;
    self->overtakeFrames = 0;
    self->aheadFrames = 0;
    self->flagFrames = 0;
    self->idleFrames = 0;
    self->slowFrames = 0;
    self->finished = false;
    self->reserved = 0;
    for (i = 0; i < 3; i++) {
        self->battle[i].frame = 0;
        self->battle[i].ahead = g_djNoBattle;
        self->battle[i].behind = g_djNoBattle;
    }
}

/* @from 0x09022c */
void CDjDetect_Free(CDjDetect *self)
{
    free(self->flag);
    self->flag = NULL;
    free(self->count);
    self->count = NULL;
    if (self->cornering)
        CCorneringJudge_Fini(self->cornering);
    free(self->cornering);
    self->cornering = NULL;
}

/* @from 0x0902bc
   Raises an event and counts it. */
void CDjDetect_RaiseEvent(CDjDetect *self, int n)
{
    self->flag[n] = 1;
    self->count[n]++;
}

/* @from 0x0902e8
   Raises an event the first time only, and counts it. */
void CDjDetect_RaiseEventOnce(CDjDetect *self, int n)
{
    if (self->count[n] == 0)
        self->flag[n] = 1;
    self->count[n]++;
}

/* @from 0x090320 */
void CDjDetect_ClearFlags(CDjDetect *self)
{
    int i;

    for (i = 0; i < DJ_EVENTS; i++)
        self->flag[i] = 0;
}

/* @from 0x090340 */
void CDjDetect_ClearCounts(CDjDetect *self)
{
    int i;

    for (i = 0; i < DJ_EVENTS; i++)
        self->count[i] = 0;
}

/* @from 0x090360 */
int32_t *CDjDetect_GetFlags(CDjDetect *self)
{
    return self->flag;
}

/* @from 0x090370
   The cars still in the race. */
int CDjDetect_CountCars(CDjDetect *self)
{
    int n = 0, i;

    for (i = 0; i < g_raceInfo->carCount; i++)
        if (g_raceInfo->sortedCars[i]->base.active)
            n++;
    return n;
}

/* @from 0x0903c4 */
CRidgeCar *CDjDetect_PlayerCar(CDjDetect *self)
{
    return g_raceInfo->playerCar;
}

/* @from 0x0903d4
   The car the race marks: the one a replay shows. */
CRidgeCar *CDjDetect_MarkedCar(CDjDetect *self)
{
    return g_raceInfo->cameraShot;
}

/* The player's place in a list of the cars. */
static int PlaceIn(CDjDetect *self, CRidgeCar *const *list)
{
    int i;

    for (i = 0; i < g_raceInfo->carCount; i++)
        if (list[i] == CDjDetect_PlayerCar(self))
            break;
    return i;
}

/* @from 0x0903e4
   The car one place ahead of the player, NULL when he leads. */
CRidgeCar *CDjDetect_CarAhead(CDjDetect *self)
{
    int i = PlaceIn(self, g_raceInfo->standing);

    return i == 0 ? NULL : g_raceInfo->standing[i - 1];
}

/* @from 0x090474
   The car one place behind the player, NULL when he is the last still running. */
CRidgeCar *CDjDetect_CarBehind(CDjDetect *self)
{
    int i = PlaceIn(self, g_raceInfo->standing);

    return i < CDjDetect_CountCars(self) - 1 ? g_raceInfo->standing[i + 1] : NULL;
}

/* @from 0x090530
   The nearer of the cars ahead and behind, NULL when the player runs alone. His place is looked up in
   the list of the cars as they were made, but used in the ranking: so the original does it. */
CRidgeCar *CDjDetect_NearestCar(CDjDetect *self)
{
    CRidgeCar *const *o = g_raceInfo->standing;
    int n = CDjDetect_CountCars(self);
    int i;

    if (n <= 1)
        return NULL;
    i = PlaceIn(self, g_raceInfo->allCars);
    if (i >= n - 1)
        return o[i - 1];
    if (i == 0)
        return o[1];
    if (o[i - 1]->base.course.courseT - o[i]->base.course.courseT < o[i]->base.course.courseT - o[i + 1]->base.course.courseT)
        return o[i - 1];
    return o[i + 1];
}

/* The kind of the race.
   @from 0x090654 */
int CDjDetect_IsSequence1(CDjDetect *self) { return g_raceInfo->sequenceNumber == 1; }
/* @from 0x09066c
   Time attack. */
int CDjDetect_IsSequence2(CDjDetect *self) { return g_raceInfo->sequenceNumber == 2; }
/* @from 0x090684
   The wireless battle. */
int CDjDetect_IsSequence3(CDjDetect *self) { return g_raceInfo->sequenceNumber == 3; }
/* @from 0x09069c
   A race of a tour. */
int CDjDetect_IsSequence4(CDjDetect *self) { return g_raceInfo->sequenceNumber == 4; }
/* @from 0x0906b4
   A duel. */
int CDjDetect_IsSequence5(CDjDetect *self) { return g_raceInfo->sequenceNumber == 5; }

/* @from 0x0906cc */
int CDjDetect_IsPhase0(CDjDetect *self) { return g_raceInfo->phase == RACE_COUNTDOWN; }
/* @from 0x0906e0 */
int CDjDetect_IsPhase5(CDjDetect *self) { return g_raceInfo->phase == RACE_STARTED; }
/* @from 0x0906f8 */
int CDjDetect_IsPhase1(CDjDetect *self) { return g_raceInfo->phase == RACE_LAPS_LEFT; }
/* @from 0x090710 */
int CDjDetect_IsPhase2(CDjDetect *self) { return g_raceInfo->phase == RACE_FINAL_LAP; }

/* @from 0x090728 */
float CDjDetect_CourseLength(CDjDetect *self)
{
    return g_courseLength;
}

/* @from 0x090738
   Notes whether the player has begun a new lap since the last frame. */
void CDjDetect_NoteNewLap(CDjDetect *self)
{
    self->newLap = self->lastLap < CDjDetect_PlayerCar(self)->base.course.lap;
}

/* @from 0x090778
   Keeps the player's lap, distance and place for the next frame. */
void CDjDetect_SaveLast(CDjDetect *self)
{
    self->lastLap = CDjDetect_PlayerCar(self)->base.course.lap;
    self->lastDistance = CDjDetect_PlayerCar(self)->base.course.courseT;
    self->lastPosition = g_raceInfo->position;
}

/* @from 0x0907c4
   The step of a frame, unless the pause menu is open: all the checks until the player nears the
   finish, then only the finish's. */
void CDjDetect_Step(CDjDetect *self)
{
    if (g_mainLoopJob->pauseMenuOpen)
        return;
    CDjDetect_NoteNewLap(self);
    if (!self->finished) {
        CDjDetect_CheckStart(self);
        CDjDetect_CheckLap(self);
        CDjDetect_CheckPlayer(self);
        if (!CDjDetect_IsSequence2(self))
            CDjDetect_CheckRivals(self);
        CDjDetect_CheckTimes(self);
        CDjDetect_CheckCorner(self);
    }
    CDjDetect_CheckFinish(self);
    CDjDetect_SaveLast(self);
    self->frames++;
    if (CDjDetect_IsPhase5(self) || CDjDetect_IsPhase1(self))
        self->runFrames++;
    if (CDjDetect_IsPhase1(self))
        self->raceFrames++;
}

/* @from 0x0908c0
   The step of a replay: 63 in time attack, else 62. */
void CDjDetect_StepReplay(CDjDetect *self)
{
    CDjDetect_RaiseEventOnce(self, CDjDetect_IsSequence2(self) ? 63 : 62);
}

/* @from 0x090900
   The step before the race: event 0 the first time. */
void CDjDetect_StepBeforeRace(CDjDetect *self)
{
    if (self->startCalls == 0)
        CDjDetect_RaiseEventOnce(self, 0);
    self->startCalls++;
}

/* @from 0x090944
   The start: 5 to 8 nine, six and three seconds before it and at it; 120 frames later 11, 10 or 9 by
   how well the player got away; and 300 metres on 12, or 13 for the second of a wireless battle. */
void CDjDetect_CheckStart(CDjDetect *self)
{
    const CCarBufferPSP *car = &CDjDetect_PlayerCar(self)->base;

    if (g_raceInfo->clock > -9000)
        CDjDetect_RaiseEventOnce(self, 5);
    if (g_raceInfo->clock > -6000)
        CDjDetect_RaiseEventOnce(self, 6);
    if (g_raceInfo->clock > -3000)
        CDjDetect_RaiseEventOnce(self, 7);
    if (g_raceInfo->clock >= 0)
        CDjDetect_RaiseEventOnce(self, 8);
    if (self->runFrames == 120 && car->startGrade >= 0 && car->startGrade <= 2)
        CDjDetect_RaiseEventOnce(self, 11 - car->startGrade);
    if (car->course.lap == 0 && car->course.courseT > 300.0f) {
        if (CDjDetect_IsSequence3(self) && g_raceInfo->position == 1)
            CDjDetect_RaiseEventOnce(self, 13);
        else
            CDjDetect_RaiseEventOnce(self, 12);
    }
}

/* @from 0x090aa4
   A new lap: 14 for a new best one, 17 and 16 with three and two to go. With one to go 24 in time
   attack, else 18 to 23 by the player's place. */
void CDjDetect_CheckLap(CDjDetect *self)
{
    int left, place;

    if (self->newLap != 1)
        return;
    if (g_raceInfo->phase == RACE_FINAL_LAP)
        return;
    left = g_raceInfo->laps - g_raceInfo->lap;
    if (left != g_raceInfo->laps && CDjDetect_HasNewBestLap(self) == 1)
        CDjDetect_RaiseEvent(self, 14);
    if (left == 3)
        CDjDetect_RaiseEventOnce(self, 17);
    if (left == 2)
        CDjDetect_RaiseEventOnce(self, 16);
    if (left != 1)
        return;
    if (CDjDetect_IsSequence2(self)) {
        CDjDetect_RaiseEventOnce(self, 24);
        return;
    }
    place = g_raceInfo->position;
    if (place >= 0)
        CDjDetect_RaiseEvent(self, place < 4 ? 18 + place : place < 8 ? 22 : 23);
}

/* @from 0x090c2c
   The finish. On the last lap past the last corner 48 (or past the last straight, on a course that
   names no corner, 49), and the other checks end. In phase 2 the result: 50 to 53 by the place in a
   single race, 61 or 60 in time attack by the record, 58 or 59 in a battle or duel won or lost, and in
   a tour 57 for a race not qualified in, else 54 to 56 for the tours the race table marks. */
void CDjDetect_CheckFinish(CDjDetect *self)
{
    int corner = 1;
    float at = RadioDrive_GetLastCornerPos(g_radioInterface.drive);
    int place;

    if (at == 0) {
        at = RadioDrive_GetLastStraightPos(g_radioInterface.drive);
        corner = 0;
    }
    if (CDjDetect_PlayerCar(self)->base.course.lap == g_raceInfo->laps - 1 && at <= g_raceInfo->courseDistance) {
        CDjDetect_RaiseEventOnce(self, corner ? 48 : 49);
        self->finished = true;
    }
    if (g_raceInfo->phase != RACE_FINAL_LAP)
        return;
    place = g_raceInfo->position;
    if (CDjDetect_IsSequence1(self) && place >= 0)
        CDjDetect_RaiseEventOnce(self, place < 3 ? 50 + place : 53);
    if (CDjDetect_IsSequence2(self))
        CDjDetect_RaiseEventOnce(self, g_raceInfo->raceTime < g_raceInfo->recordTime ? 61 : 60);
    if (CDjDetect_IsSequence3(self))
        CDjDetect_RaiseEventOnce(self, place == 0 ? 58 : 59);
    if (CDjDetect_IsSequence4(self)) {
        if (place < g_raceInfo->qualifyPlace) {
            int extra = *(uint8_t *)CDataBase_Get(&g_raceDataBase, "TourExtra", g_raceInfo->sequence.name, 0, 0);

            if (extra >= 1 && extra <= 3)
                CDjDetect_RaiseEventOnce(self, 53 + extra);
        } else {
            CDjDetect_RaiseEventOnce(self, 57);
        }
    }
    if (CDjDetect_IsSequence5(self))
        CDjDetect_RaiseEventOnce(self, place == 0 ? 58 : 59);
}

/* @from 0x090ef0
   The player's driving: a nitro lit (25; a near rival's 26), one to three tanks full (27 to 29), a hit
   with a car (38 and 37 when the other was faster, else 40 and 39, the harder first), with a wall (41,
   42), a spin (45), a jump (46, 47 a large one). */
void CDjDetect_CheckPlayer(CDjDetect *self)
{
    int r = CDjDetect_WatchBoosts(self);

    if (r == 1)
        CDjDetect_RaiseEvent(self, 25);
    if (!CDjDetect_IsSequence2(self) && r == 2)
        CDjDetect_RaiseEvent(self, 26);
    r = CDjDetect_CountFullGauges(self);
    if (CDjDetect_IsPhase1(self) && r >= 1)
        CDjDetect_RaiseEvent(self, 26 + r);
    switch (CDjDetect_CarHitLevel(self)) {
    case -2:
        CDjDetect_RaiseEvent(self, 38);
        break;
    case -1:
        CDjDetect_RaiseEvent(self, 37);
        break;
    case 2:
        CDjDetect_RaiseEvent(self, 40);
        break;
    case 1:
        CDjDetect_RaiseEvent(self, 39);
        break;
    }
    r = CDjDetect_WallHitLevel(self);
    if (r == 1)
        CDjDetect_RaiseEvent(self, 41);
    if (r == 2)
        CDjDetect_RaiseEvent(self, 42);
    if (CDjDetect_WatchSpin(self) == 1)
        CDjDetect_RaiseEvent(self, 45);
    r = CDjDetect_JumpSize(self);
    if (r == 1)
        CDjDetect_RaiseEvent(self, 46);
    if (r == 2)
        CDjDetect_RaiseEvent(self, 47);
}

/* @from 0x0910f4
   The rivals, until the last lap: a car close behind (30, 31), one passed (33) or passing (32), one
   close ahead (36, 35), a battle with the same car (34). A wireless battle has only the passing. */
void CDjDetect_CheckRivals(CDjDetect *self)
{
    int r;

    if (g_raceInfo->phase != RACE_LAPS_LEFT)
        return;
    if (!CDjDetect_IsSequence3(self)) {
        r = CDjDetect_WatchCarBehind(self);
        if (r == 1)
            CDjDetect_RaiseEvent(self, 30);
        if (r == 2)
            CDjDetect_RaiseEvent(self, 31);
    }
    r = CDjDetect_WatchOvertake(self);
    if (r == 1)
        CDjDetect_RaiseEvent(self, 33);
    if (r == -1)
        CDjDetect_RaiseEvent(self, 32);
    if (!CDjDetect_IsSequence3(self)) {
        r = CDjDetect_WatchCarAhead(self);
        if (r == 1)
            CDjDetect_RaiseEvent(self, 36);
        if (r == 2)
            CDjDetect_RaiseEvent(self, 35);
        if (CDjDetect_WatchBattle(self) == 1)
            CDjDetect_RaiseEvent(self, 34);
    }
}

/* @from 0x091258
   What takes time: 300 frames the wrong way (78), 300 without a pedal (79), 180 at walking pace (81 in
   time attack, else 80); then 64 to 76 as the time left falls. */
void CDjDetect_CheckTimes(CDjDetect *self)
{
    static const struct {
        int32_t left;
        int32_t event;
    } limit[] = {
        {182700, 64}, {92700, 65}, {32699, 66}, {29699, 67}, {26699, 68}, {23700, 69}, {20700, 70},
        {17700, 71}, {14700, 72}, {11700, 73}, {8700, 74}, {5700, 75}, {150, 76}
    };
    const CCarBufferPSP *car = &CDjDetect_PlayerCar(self)->base;
    int i;

    if (g_raceInfo->phase != RACE_STARTED && g_raceInfo->phase != RACE_LAPS_LEFT)
        return;
    if (g_raceInfo->wrongWay == 0) {
        self->flagFrames = 0;
    } else if (++self->flagFrames == 300) {
        CDjDetect_RaiseEvent(self, 78);
        self->flagFrames = 0;
    }
    if (car->gas == 0 && car->brake == 0) {
        if (++self->idleFrames > 300) {
            CDjDetect_RaiseEvent(self, 79);
            self->idleFrames = 0;
        }
    } else {
        self->idleFrames = 0;
    }
    if (g_raceInfo->speed > 50.0f) {
        self->slowFrames = 0;
    } else if (++self->slowFrames > 180) {
        CDjDetect_RaiseEvent(self, CDjDetect_IsSequence2(self) ? 81 : 80);
        self->slowFrames = 0;
    }
    for (i = CDjDetect_IsSequence3(self) ? 2 : 0; i < (int)RR_COUNT(limit); i++)
        if (g_raceInfo->timeLeft < limit[i].left)
            CDjDetect_RaiseEventOnce(self, limit[i].event);
}

/* @from 0x091578
   A corner driven well: 43 for the drift, else 44; where either fits, one by the frame. */
void CDjDetect_CheckCorner(CDjDetect *self)
{
    int r = CCorneringJudge_Judge(self->cornering);

    if (r == 1 || r == 4)
        CDjDetect_RaiseEvent(self, 44);
    if (r == 2)
        CDjDetect_RaiseEvent(self, 43);
    if (r == 3)
        CDjDetect_RaiseEvent(self, (self->frames & 1) == 0 ? 44 : 43);
}

/* @from 0x091634
   Whether the car behind has stayed within 15 metres for 300 frames: 1 for the race's marked car, 2
   for another. */
int CDjDetect_WatchCarBehind(CDjDetect *self)
{
    CRidgeCar *behind = CDjDetect_CarBehind(self);

    if (!behind)
        return 0;
    if (Gap(self, CDjDetect_PlayerCar(self), behind) > 15.0f) {
        self->behindFrames = 0;
        return 0;
    }
    self->behindFrames++;
    if (self->behindFrames > 300) {
        self->behindFrames = 0;
        return behind != CDjDetect_MarkedCar(self) ? 2 : 1;
    }
    return 0;
}

/* @from 0x091714
   Whether a car was passed (1) or passed the player (-1): the place has changed and within 48 frames
   the two are 10 metres apart; going back meanwhile cancels it. */
int CDjDetect_WatchOvertake(CDjDetect *self)
{
    CRidgeCar *front = CDjDetect_CarAhead(self), *back = CDjDetect_CarBehind(self);
    float ahead = 500.0f, behind = 500.0f;
    int made;

    if (front)
        ahead = Gap(self, front, CDjDetect_PlayerCar(self));
    if (back)
        behind = Gap(self, CDjDetect_PlayerCar(self), back);
    if (ahead > 15.0f && behind > 15.0f) {
        self->overtake = 0;
        self->overtakeFrames = 0;
    }
    if (self->lastPosition != g_raceInfo->position) {
        made = g_raceInfo->position < self->lastPosition ? 1 : -1;
        self->overtakeFrames = 0;
        self->overtake = self->overtake == -made ? 0 : made;
        return 0;
    }
    if (self->overtake == 0)
        return 0;
    if (++self->overtakeFrames > 48) {
        self->overtake = 0;
        self->overtakeFrames = 0;
        return 0;
    }
    if ((self->overtake == 1 ? behind : ahead) > 10.0f) {
        made = self->overtake;
        self->overtake = 0;
        self->overtakeFrames = 0;
        return made;
    }
    return 0;
}

/* @from 0x09196c
   Whether the player has stayed within 15 metres of the car ahead for 180 frames: 1, or in second
   place, where 20 metres will do, 2. */
int CDjDetect_WatchCarAhead(CDjDetect *self)
{
    CRidgeCar *front = CDjDetect_CarAhead(self);
    int second = g_raceInfo->position == 1;

    if (!front || (second ? 20.0f : 15.0f) < Gap(self, front, CDjDetect_PlayerCar(self))) {
        self->aheadFrames = 0;
        return 0;
    }
    self->aheadFrames++;
    if (self->aheadFrames < 181)
        return 0;
    self->aheadFrames = 0;
    return second ? 2 : 1;
}

static void ForgetBattle(DjBattle *b)
{
    b->frame = 0;
    b->ahead = g_djNoBattle;
    b->behind = g_djNoBattle;
}

static int Has(const DjBattle *b, const CRidgeCar *car)
{
    return car == b->ahead || car == b->behind;
}

/* @from 0x091a4c
   Whether the player fights the same car all the time. Each time his place changes the cars ahead and
   behind are kept, three times over and for 3600 frames; returns 1 when a car of the first record is
   in the other two as well. The newest is then forgotten. */
int CDjDetect_WatchBattle(CDjDetect *self)
{
    DjBattle *b = self->battle;
    int r = 0, k = 0, i;

    if (self->lastPosition == g_raceInfo->position)
        return 0;
    for (i = 0; i < 3; i++)
        if (self->frames - b[i].frame > 3600)
            ForgetBattle(&b[i]);
    for (i = 0; i < 3; i++) {
        if (b[i].frame == 0) {
            b[i].frame = self->frames;
            b[i].ahead = CDjDetect_CarAhead(self);
            b[i].behind = CDjDetect_CarBehind(self);
            break;
        }
    }
    if (b[0].frame && b[1].frame && b[2].frame) {
        if (Has(&b[1], b[0].ahead))
            r = Has(&b[2], b[0].ahead);
        else if (Has(&b[1], b[0].behind))
            r = Has(&b[2], b[0].behind);
        for (i = 0; i < 3; i++)
            if (b[k].frame < b[i].frame)
                k = i;
        ForgetBattle(&b[k]);
    }
    return r;
}

/* @from 0x091bf0
   How hard cars have hit: 0 not worth a word, 1 or for a hit of 3 and more 2, negative when the
   nearest car is the faster one. A light hit counts in 20 of every 100 frames only. */
int CDjDetect_CarHitLevel(CDjDetect *self)
{
    const CCarBufferPSP *car = &CDjDetect_PlayerCar(self)->base;
    CRidgeCar *other;
    int sign;

    if (!car->carHit)
        return 0;
    other = CDjDetect_NearestCar(self);
    if (!other)
        return 0;
    sign = car->speed < other->base.speed ? -1 : 1;
    if (car->hitStrength < 1.5f)
        return 0;
    if (car->hitStrength < 3.0f)
        return self->frames % 100 < 20 ? sign : 0;
    return 2 * sign;
}

/* @from 0x091d9c
   The same for a wall: 0, 1 or 2. */
int CDjDetect_WallHitLevel(CDjDetect *self)
{
    const CCarBufferPSP *car = &CDjDetect_PlayerCar(self)->base;

    if (!car->hitKind || car->wallHitDamage < 1.5f)
        return 0;
    if (car->wallHitDamage < 3.0f)
        return self->frames % 100 < 20;
    return 2;
}

/* @from 0x091e74
   Whether the best lap is another than at the last call. */
int CDjDetect_HasNewBestLap(CDjDetect *self)
{
    if (g_raceInfo->bestLap == self->lastBestLap)
        return 0;
    self->lastBestLap = g_raceInfo->bestLap;
    return 1;
}

/* @from 0x091e9c
   Watches every car's nitro: 1 when the player's starts, 2 when that of a rival within 15 metres
   does. The cars after that one are left for the next frame. */
int CDjDetect_WatchBoosts(CDjDetect *self)
{
    const CRidgeCar *player = CDjDetect_PlayerCar(self);
    int i;

    for (i = 0; i < g_raceInfo->carCount; i++) {
        const CRidgeCar *c = g_raceInfo->sortedCars[i];
        float boost = c->base.boostShare;

        if (boost == 0) {
            self->lastBoost[i] = 0;
            self->boosting[i] = 0;
        } else if (self->lastBoost[i] < boost) {
            self->lastBoost[i] = boost;
            if (self->boosting[i] == 0) {
                self->boosting[i] = 1;
                if (c == player)
                    return 1;
                if (fabsf(player->base.course.courseT - c->base.course.courseT) < 15.0f)
                    return 2;
            }
        } else if (boost == 1.0f) {
            self->lastBoost[i] = 1.0f;
            self->boosting[i] = 1;
        } else if (boost < self->lastBoost[i]) {
            self->lastBoost[i] = boost;
            self->boosting[i] = 0;
        }
    }
    return 0;
}

/* @from 0x092080
   The number of the player's full nitro tanks when it has grown, else 0. */
int CDjDetect_CountFullGauges(CDjDetect *self)
{
    int n = 0, before = self->fullGauges, i;

    for (i = 0; i < 3; i++) {
        self->gauge[i] = CDjDetect_PlayerCar(self)->base.boostGauge[i];
        if (self->gauge[i] == 100.0f)
            n++;
    }
    self->fullGauges = n;
    return before < n ? n : 0;
}

/* @from 0x09211c
   Whether the car has spun a full turn: its turns the same way are added up, for 198 frames at
   most. */
int CDjDetect_WatchSpin(CDjDetect *self)
{
    Euler e;
    float d;
    int spun = 0;

    QuatToEulerDup(&e, &CDjDetect_PlayerCar(self)->base.rot, 4);
    d = e.a[1] - self->lastHeading;
    self->lastHeading = e.a[1];
    if (d < -3.14159265f)
        d += 6.2831853f;
    if (d > 3.14159265f)
        d -= 6.2831853f;
    self->turned += d;
    self->turnFrames++;
    if (!(self->turned > 0 && d < 0) && !(self->turned < 0 && d > 0) && self->turnFrames <= 198) {
        spun = fabs((double)self->turned) > 6.28318548202514648;
        if (!spun)
            return 0;
    }
    self->turned = 0;
    self->turnFrames = 0;
    return spun;
}

/* @from 0x0922a0
   A jump the DJ talks about: 1, or 2 for a large one; else 0. */
int CDjDetect_JumpSize(CDjDetect *self)
{
    const CCarBufferPSP *car = &CDjDetect_PlayerCar(self)->base;

    if (car->jumpEvent != 1 || !RadioDrive_TalksAboutJump(g_radioInterface.drive, car->jumpIndex))
        return 0;
    return RadioDrive_IsLargeJump(g_radioInterface.drive, car->jumpIndex) ? 2 : 1;
}
