/* The cars of a race: making them for each kind of race and putting them on the grid, their frame, and the
 * pace of the computer's cars against the player's. */
#include "race/CarJobCtrl.h"

#include <stdio.h>
#include <stdlib.h>

#include "net/NetSession.h"
#include "race/CarCollision.h"
#include "race/CarGroupUpdate.h"
#include "race/CourseData.h"
#include "race/NetSim.h"
#include "race/RaceRandom.h"
#include "race/SlotResetChain.h"
#include "rr/rr_os.h"
#include "sequence/RacePace.h"
#include "system/DataBase.h"

/* CCarJobCtrlPSP.stepFlags */
enum { STEP_CARS = 1, STEP_RACE = 2 };
enum { MOST_MY_CARS = 2, MOST_OTHER_CARS = 13 };

#define METRES_PER_COUNT 0.009765f      /* of CCarDyn.distance, for the pace */

/* ---- the controller ---- */

/* @from 0x03a2fc 0x03a31c */
void CCarJobCtrlPSP_Init(CCarJobCtrlPSP *self)
{
    self->startSeed = 0;
    CCarJobCtrlPSP_Clear(self);
}

/* @from 0x03a33c 0x03a42c */
void CCarJobCtrlPSP_Fini(CCarJobCtrlPSP *self)
{
    CCarJobCtrlPSP_FreeCars(self);
}

/* @from 0x03a51c
   Makes the cars that the race's sequence needs. */
void CCarJobCtrlPSP_Setup(CCarJobCtrlPSP *self, const CarSetup *s, int seed, const CarList *l)
{
    CCarJobCtrlPSP_Clear(self);
    self->raceMode = s->mode;
    self->raceCourse = s->course;
    self->raceSeed = seed;
    self->startSeed = seed;
    self->carEach = *(const uint8_t *)CDataBase_Get(&g_raceDataBase, "CCar_Each", self->raceMode, 0, 0);
    switch (*(const uint8_t *)CDataBase_Get(&g_raceDataBase, "SequenceNumber", s->mode, 0, 0)) {
    case 1:
    case 4:
    case 5:
        self->stepFlags = STEP_CARS | STEP_RACE;
        CCarJobCtrlPSP_BuildCircuitCars(self, l);
        break;
    case 2:
        self->stepFlags = STEP_CARS;
        CCarJobCtrlPSP_BuildTimeAttackCars(self, l);
        break;
    case 3:
        self->stepFlags = STEP_CARS | STEP_RACE;
        CCarJobCtrlPSP_BuildNetRaceCars(self, l);
        break;
    }
    CCarJobCtrlPSP_SortCars(self);
}

/* ---- the frame ---- */

/* The slots of a car of any kind. */
static inline const CCarBufferPSPVtbl *Vt(const CRidgeCar *c) { return c->base.vt; }

/* Notes the cars up to two places ahead of and behind each, and how far they are. The order goes round: the
   last car is ahead of the first. */
static void LinkNeighbours(CCarJobCtrlPSP *self)
{
    int n = self->myCarCount + self->otherCarCount;
    int i, k;

    for (i = 0; i < n; i++) {
        CCarDyn *me = &self->allCars[i]->base.dynamics;

        for (k = 0; k < 2; k++) {
            CRidgeCar *ahead = k == 1 && n < 3 ? NULL : self->allCars[(i + n - 1 - k) % n];
            CRidgeCar *behind = k == 1 && n < 3 ? NULL : self->allCars[(i + 1 + k) % n];

            me->ahead[k] = ahead ? &ahead->base.dynamics : NULL;
            if (ahead)
                me->gapToAhead[k] = me->distance - ahead->base.dynamics.distance;
            me->behind[k] = behind ? &behind->base.dynamics : NULL;
            if (behind)
                me->gapToBehind[k] = behind->base.dynamics.distance - me->distance;
        }
    }
}

/* How a computer car's speed goes by its distance from the player, on one side of him: 1 near him, going
   over to rate between the two distances. */
typedef struct PaceSide {
    float rate, from, to, slope;
} PaceSide;

typedef struct PaceCurve {
    PaceSide behind, ahead;
} PaceCurve;

/* The curve of the race's pace table. */
static PaceCurve SharedPace(void)
{
    const ComcarPace *p = &g_comcarPace;
    PaceCurve c = {
        { p->behindRate, p->behindDistMin, p->behindDistMax, p->behindSlope },
        { p->forwardRate, p->forwardDistMin, p->forwardDistMax, p->forwardSlope },
    };

    return c;
}

/* A curve kept in the last six of the table's rates per car. */
static PaceCurve OwnPace(const float *v)
{
    PaceCurve c = {
        { v[0], v[1], v[2], (1.0f - v[0]) / (v[2] - v[1]) },
        { v[3], v[4], v[5], (v[3] - 1.0f) / (v[5] - v[4]) },
    };

    return c;
}

static float PaceAt(const PaceCurve *c, float d)
{
    if (0.0f < d) {
        if (c->ahead.to < d)
            return c->ahead.rate;
        if (c->ahead.from < d)
            return (d - c->ahead.from) * c->ahead.slope + 1.0f;
    } else {
        if (d < c->behind.from)
            return c->behind.rate;
        if (d < c->behind.to)
            return (d - c->behind.to) * c->behind.slope + 1.0f;
    }
    return 1.0f;
}

/* How far the computer car j is ahead of the player. */
static float DistanceAhead(CCarJobCtrlPSP *self, int j)
{
    int32_t other = CCarJobCtrlPSP_GetOtherCar(self, j)->base.base.dynamics.distance;
    int32_t mine = CCarJobCtrlPSP_GetMyCar(self, 0)->base.base.dynamics.distance;

    return (float)other * METRES_PER_COUNT - (float)mine * METRES_PER_COUNT;
}

/* Paces a computer car, times its own factor while its dash after the start lasts. */
static void SetPace(CCarJobCtrlPSP *self, int j, float pace)
{
    CRidgeCar *c = &self->otherCars[j].base;

    if (0.0f < c->boostTime && self->myCars->base.base.finishRecorded != 2) {
        c->boostTime = c->boostTime - 0.016666668f;
        c->speedFactor = pace * c->boostFactor;
    } else {
        c->speedFactor = pace;
    }
}

/* The computer cars' speeds: either each goes by its own distance from the player, or all by the best
   one's. */
static void PaceOtherCars(CCarJobCtrlPSP *self)
{
    PaceCurve curve = SharedPace();
    int j;

    if (self->carEach) {
        /* The table has three curves; such a race has no more cars. */
        for (j = 0; j < self->otherCarCount; j++) {
            if (j == 1)
                curve = OwnPace(&g_comcarPace.dashRate[7]);
            else if (j == 2)
                curve = OwnPace(&g_comcarPace.normalRate[7]);
            SetPace(self, j, PaceAt(&curve, DistanceAhead(self, j)));
        }
    } else {
        float pace = PaceAt(&curve, DistanceAhead(self, g_comcarPace.bestCars[0]));

        for (j = 0; j < self->otherCarCount; j++)
            SetPace(self, j, pace);
    }
}

/* Moves a car that was hit by another. */
static void MoveHitCar(CRidgeCar *c)
{
    if (c->base.active && Vt(c)->GetHitFlag(&c->base))
        Vt(c)->Move(&c->base);
}

static void TurnCar(CRidgeCar *c)
{
    if (c->base.active && Vt(c)->BuildDirections(&c->base))
        Vt(c)->TrackPeakSpeed(&c->base);
}

static void PlaceWheels(CRidgeCar *c)
{
    if (c->base.active)
        Vt(c)->PlaceWheelsUnlessType1(&c->base);
}

/* @from 0x03a70c
   A tick of all the cars: the player's own steps, the computer cars', the order, the pace, then the steps all cars
   share, slot by slot, with the hits between cars in a race. In a race between machines the cars here only show
   those of race/NetSim.h. */
void CCarJobCtrlPSP_Step(CCarJobCtrlPSP *self)
{
    int all = self->myCarCount + self->otherCarCount;
    uint32_t start;
    int i;

    if (self->stepFlags == 0)
        return;
    start = os_time_low();
    if (NetSim_Running()) {
        CRidgeMycar *car = self->myCars;

        CRidgeMycar_ReadInput(car);
        NetSim_Step(car->base.input.word & (NET_INPUT & ~NET_GONE), true);
        CCarJobCtrlPSP_SortCars(self);
        self->stepTime = (int32_t)(os_time_low() - start);
        return;
    }
    for (i = 0; i < self->myCarCount; i++) {
        CRidgeMycar *car = &self->myCars[i];

        if (!car->base.base.active)
            continue;
        ApplyRubberBand(self->otherCarCount, self->myCars, self->otherCars);
        CRidgeMycar_ReadInput(car);
        RidgeCarSetReplayState(&car->base, self->myCars->base.base.finishRecorded, 0);
        Vt(&car->base)->Step(&car->base.base);
    }
    if (self->otherCars) {
        for (i = 0; i < self->otherCarCount; i++)
            if (self->otherCars[i].base.base.active)
                RidgeCarSetReplayState(&self->otherCars[i].base, self->myCars->base.base.finishRecorded, 0);
        StepAndLevelCarGroup(self->otherCarCount, self->myCars, self->otherCars);
    }
    CCarJobCtrlPSP_SortCars(self);
    if (self->otherCarCount > 0) {
        LinkNeighbours(self);
        PaceOtherCars(self);
    }
    StepCarGroupPhysics(all, self->allCars);
    if (self->stepFlags & STEP_RACE) {
        CollideCars(all, self->allCars);
        for (i = 0; i < self->myCarCount; i++)
            MoveHitCar(&self->myCars[i].base);
        for (i = 0; i < self->otherCarCount; i++)
            MoveHitCar(&self->otherCars[i].base);
    }
    for (i = 0; i < self->myCarCount; i++)
        TurnCar(&self->myCars[i].base);
    for (i = 0; i < self->otherCarCount; i++)
        TurnCar(&self->otherCars[i].base);
    FinishCarGroupStep(all, self->allCars);
    for (i = 0; i < self->myCarCount; i++)
        PlaceWheels(&self->myCars[i].base);
    for (i = 0; i < self->otherCarCount; i++)
        PlaceWheels(&self->otherCars[i].base);
    self->stepTime = (int32_t)(os_time_low() - start);
}

/* @from 0x03b400 */
void CCarJobCtrlPSP_Shutdown(CCarJobCtrlPSP *self)
{
    int i;

    NetSim_End();
    for (i = 0; i < self->myCarCount; i++)
        Vt(&self->myCars[i].base)->Stop(&self->myCars[i].base.base);
    for (i = 0; i < self->otherCarCount; i++)
        Vt(&self->otherCars[i].base)->Stop(&self->otherCars[i].base.base);
    for (i = 0; i < self->myCarCount; i++)
        CCarBufferPSP_ReleaseModel(&self->myCars[i].base.base);
    for (i = 0; i < self->otherCarCount; i++)
        CCarBufferPSP_ReleaseModel(&self->otherCars[i].base.base);
    CCarJobCtrlPSP_FreeCars(self);
    CCarJobCtrlPSP_Clear(self);
}

/* @from 0x03b518 */
CRidgeMycar *CCarJobCtrlPSP_GetMyCar(CCarJobCtrlPSP *self, int i)
{
    return &self->myCars[i];
}

/* @from 0x03b530 */
CRidgeComcar *CCarJobCtrlPSP_GetOtherCar(CCarJobCtrlPSP *self, int i)
{
    return &self->otherCars[i];
}

/* @from 0x03b548
   The car at place i, once they are sorted. */
CRidgeCar *CCarJobCtrlPSP_GetCarBySlot(CCarJobCtrlPSP *self, int i)
{
    return self->allCars[i];
}

/* @from 0x03b55c
   The place of the player's car n; 0 without cars, -1 when it is not among them. */
int CCarJobCtrlPSP_GetSlotOfMyCar(CCarJobCtrlPSP *self, int n)
{
    int i;

    if (!self->allCars)
        return 0;
    for (i = 0; i < self->myCarCount + self->otherCarCount; i++)
        if (&CCarJobCtrlPSP_GetMyCar(self, n)->base == CCarJobCtrlPSP_GetCarBySlot(self, i))
            return i;
    return -1;
}

/* @from 0x03b614 */
void CCarJobCtrlPSP_Clear(CCarJobCtrlPSP *self)
{
    self->stepFlags = 0;
    self->myCarCount = 0;
    self->otherCarCount = 0;
    self->myCars = NULL;
    self->otherCars = NULL;
    self->allCars = NULL;
    self->sortedCars = NULL;
    self->startSeed = 0;
    self->raceSeed = 0;
    self->stepTime = 0;
}

/* ---- making the cars ---- */

static CRidgeMycar *NewMycars(int n)
{
    CRidgeMycar *cars = calloc((size_t)n, sizeof *cars);
    int i;

    for (i = 0; i < n; i++)
        CRidgeMycar_Init(&cars[i]);
    return cars;
}

/* The two lists of all cars, the player's first. */
static void ListCars(CCarJobCtrlPSP *self)
{
    int all = self->myCarCount + self->otherCarCount;
    int i;

    self->allCars = calloc((size_t)all, sizeof *self->allCars);
    self->sortedCars = calloc((size_t)all, sizeof *self->sortedCars);
    for (i = 0; i < all; i++) {
        CRidgeCar *c = i < self->myCarCount ? &self->myCars[i].base : &self->otherCars[i - self->myCarCount].base;

        self->allCars[i] = c;
        self->sortedCars[i] = c;
    }
}

/* @from 0x03b640
   Makes the cars of the list, up to its first empty entry: the player's, and the others. */
void CCarJobCtrlPSP_BuildCars(CCarJobCtrlPSP *self, const CarList *l)
{
    int n, i;

    for (n = 0; n < MOST_MY_CARS && l->my[n].name; n++)
        ;
    if (n > 0) {
        self->myCarCount = n;
        self->myCars = NewMycars(n);
    }
    for (n = 0; n < MOST_OTHER_CARS && l->other[n].name; n++)
        ;
    self->otherCarCount = n;
    self->otherCars = n > 0 ? calloc((size_t)n, sizeof *self->otherCars) : NULL;
    for (i = 0; i < n; i++)
        CRidgeComcar_Init(&self->otherCars[i]);
    ListCars(self);
}

/* @from 0x03b9bc */
void CCarJobCtrlPSP_FreeCars(CCarJobCtrlPSP *self)
{
    int i;

    free(self->sortedCars);
    self->sortedCars = NULL;
    free(self->allCars);
    self->allCars = NULL;
    if (self->otherCars) {
        for (i = self->otherCarCount - 1; i >= 0; i--)
            Vt(&self->otherCars[i].base)->Fini(&self->otherCars[i].base.base);
        free(self->otherCars);
    }
    self->otherCars = NULL;
    self->otherCarCount = 0;
    if (self->myCars) {
        /* A time attack makes the ghost's car even when there is none. */
        int made = self->stepFlags & STEP_RACE ? self->myCarCount : MOST_MY_CARS;

        for (i = made - 1; i >= 0; i--)
            Vt(&self->myCars[i].base)->Fini(&self->myCars[i].base.base);
        free(self->myCars);
    }
    self->myCars = NULL;
    self->myCarCount = 0;
}

/* @from 0x03bab8
   Sorts the cars of a race by how far along the course they are, the furthest first. */
void CCarJobCtrlPSP_SortCars(CCarJobCtrlPSP *self)
{
    int n = self->myCarCount + self->otherCarCount;
    int i, j;

    if (!self->allCars || !(self->stepFlags & STEP_RACE))
        return;
    for (i = n - 1; i > 0; i--) {
        CRidgeCar *c = self->allCars[i - 1];
        float at = c->base.course.courseT;

        for (j = i; j < n; j++) {
            if (!(at < self->allCars[j]->base.course.courseT))
                break;
            self->allCars[j - 1] = self->allCars[j];
        }
        if (j != i)
            self->allCars[j - 1] = c;
    }
}

/* @from 0x03bbb4 */
void CCarJobCtrlPSP_BuildCarModels(CCarJobCtrlPSP *self)
{
    int i;

    for (i = 0; i < self->myCarCount + self->otherCarCount; i++) {
        CCarBufferPSP_LoadResources(&self->sortedCars[i]->base);
        CCarBufferPSP_BuildModel(&self->sortedCars[i]->base);
    }
}

/* The row of the race's course in the course table. */
static const char *CourseRow(const CCarJobCtrlPSP *self)
{
    const char *course = CDataBase_Get(&g_raceDataBase, "CourseNumber", self->raceMode, 0, 0);

    return DbFindRow(&g_courseDataBase, course, 0).name;
}

/* A place on the grid: along the course and to the side. */
typedef struct GridPlace {
    float along, side;
} GridPlace;

static GridPlace GetGridPlace(const CCarJobCtrlPSP *self, int slot)
{
    const char *course = CourseRow(self);
    GridPlace p;

    p.along = DbFloat(CDataBase_Get(&g_courseDataBase, "GridRzp_0", course, slot * 2, 0));
    p.side = DbFloat(CDataBase_Get(&g_courseDataBase, "GridRxp_0", course, slot * 2, 0));
    return p;
}

static uint32_t NextRandom(CCarJobCtrlPSP *self)
{
    self->startSeed = (int32_t)((uint32_t)self->startSeed * 0x19660du + 0x3c6ef35fu);
    return (uint32_t)self->startSeed;
}

/* A car's random value, from two steps of the race's seed. */
static int RandomForCar(CCarJobCtrlPSP *self)
{
    uint32_t a = NextRandom(self);
    uint32_t b = NextRandom(self);

    return (int)((a + b) >> 1);
}

static void SetColours(CRidgeCar *c, int32_t body, int32_t light)
{
    c->base.colour = body;
    c->base.light = light;
}

/* Sets one of the player's cars up for the race. */
static void SetupMyCar(CCarJobCtrlPSP *self, const CarList *l, int i, int type)
{
    CRidgeCar *c = &self->myCars[i].base;
    GridPlace p = GetGridPlace(self, l->gridSlot[0]);

    RidgeCarSetupRace(c, type, 1, l->my[i], RandomForCar(self), p.along, p.side, -1);
    SetColours(c, l->bodyColour[i], l->lightColour[i]);
}

/* Sets one of the other cars up. */
static void SetupOtherCar(CCarJobCtrlPSP *self, const CarList *l, int i, int type)
{
    CRidgeCar *c = &self->otherCars[i].base;
    GridPlace p = GetGridPlace(self, l->otherGridSlot[i]);

    RidgeCarSetupRace(c, type, 0, l->other[i], RandomForCar(self), p.along, p.side, p.along < 0.0f ? -1 : 0);
    SetColours(c, l->otherBodyColour[i], l->otherLightColour[i]);
    g_playerCar = &self->myCars->base;
}

/* What a car on the grid needs before it can go: the course's points and the state it is in. */
static void ReadyCar(CCarJobCtrlPSP *self, CRidgeCar *c)
{
    RidgeCarLoadPointLists(c, CourseRow(self));
    RidgeCarSetWord9904(c, 0);
    RidgeCarSetReplayState(c, c->base.finishRecorded, 0);
}

/* Puts one of the player's cars on the grid, once its files are loaded. */
static void StartMyCar(CCarJobCtrlPSP *self, const CarList *l, int i)
{
    CRidgeMycar *car = &self->myCars[i];
    CRidgeCar *c = &car->base;

    CRidgeMycar_LoadSpec(car, c->base.dyn);
    RidgeCarPlaceAtStart(c);
    c->engine.manual = l->myTransmission[i];
    c->nitroSupply = l->myNitroSupply[i];
    ReadyCar(self, c);
    if (i == 0)
        g_bodyRecord = &g_bodyRecordStorage.rec;
    Vt(c)->Start(&c->base);
}

/* Puts one of the other cars on the grid. */
static void PlaceOtherCar(CCarJobCtrlPSP *self, int i, const ComCarLinePoint *line)
{
    CRidgeComcar *car = &self->otherCars[i];
    CRidgeCar *c = &car->base;

    CRidgeComcar_SetupFromSpec(car, c->base.dyn);
    RidgeCarPlaceAtStart(c);
    c->courseLine = (const CourseLine *)line;       /* the same record */
    ReadyCar(self, c);
}

static void SettleCars(CCarJobCtrlPSP *self)
{
    SettleCarGroup(self->myCarCount + self->otherCarCount, self->sortedCars, self->myCarCount, self->myCars,
                   self->otherCarCount, self->otherCars);
}

/* @from 0x03bc38
   The cars of a race against the computer. paceOn is 1 to 3 for the three best of them. */
void CCarJobCtrlPSP_BuildCircuitCars(CCarJobCtrlPSP *self, const CarList *l)
{
    const ComCarLinePoint *line;
    int i, j;

    CCarJobCtrlPSP_BuildCars(self, l);
    SetupMyCar(self, l, 0, CAR_PLAYER);
    for (i = 0; i < self->otherCarCount; i++) {
        SetupOtherCar(self, l, i, CAR_COMPUTER);
        if (*(const uint8_t *)CDataBase_Get(&g_raceDataBase, "CCar_Each", self->raceMode, 0, 0))
            self->otherCars[i].base.nitroFreq = -1;
    }
    CCarJobCtrlPSP_BuildCarModels(self);
    StartMyCar(self, l, 0);
    line = GetComCarLine();
    for (i = 0; i < self->otherCarCount; i++) {
        CRidgeCar *c = &self->otherCars[i].base;

        PlaceOtherCar(self, i, line);
        c->timeScaleBase = g_comcarPace.normalRate[i];
        c->boostFactor = g_comcarPace.dashRate[i];
        c->boostTime = g_comcarPace.dashTime[i];
        Vt(c)->Start(&c->base);
    }
    for (i = 0; i < self->otherCarCount; i++) {
        self->otherCars[i].base.paceOn = 0;
        for (j = 0; j < 3; j++) {
            if (g_comcarPace.bestCars[j] == i) {
                self->otherCars[i].base.paceOn = j + 1;
                break;
            }
        }
    }
    SettleCars(self);
}

/* @from 0x03c340
   The cars of a time attack: the player's, and the ghost's on the same place of the grid when there is
   one. */
void CCarJobCtrlPSP_BuildTimeAttackCars(CCarJobCtrlPSP *self, const CarList *l)
{
    bool ghost = l->my[1].name != NULL;

    self->myCarCount = ghost ? 2 : 1;
    self->myCars = NewMycars(MOST_MY_CARS);
    self->otherCarCount = 0;
    self->otherCars = NULL;
    ListCars(self);
    SetupMyCar(self, l, 0, CAR_PLAYER);
    if (ghost)
        SetupMyCar(self, l, 1, CAR_GHOST);
    CCarJobCtrlPSP_BuildCarModels(self);
    StartMyCar(self, l, 0);
    if (ghost) {
        StartMyCar(self, l, 1);
        self->myCars[1].base.base.active = CAR_GHOST;
    }
    SettleCars(self);
}

/* A car of a race between machines: whose it is, and the name shown with it. */
static void SetPlayer(CCarBufferPSP *c, int player, SimCar *sim)
{
    c->linkId = player;
    snprintf(c->playerName, sizeof c->playerName, "%s", g_net.lobby.player[player].name);
    sim->present = true;
    sim->shown = (CRidgeCar *)c;
    sim->manual = g_net.lobby.player[player].manual;
    sim->along = sim->shown->startDist;
    sim->side = sim->shown->startSide;
}

/* @from 0x03c8c8
   The cars of a race between machines: these are only shown. Those that count are race/NetSim.h's, made after them;
   the players' numbers are the same everywhere, and so is what every machine makes of them. */
void CCarJobCtrlPSP_BuildNetRaceCars(CCarJobCtrlPSP *self, const CarList *l)
{
    SimCar sim[SIM_CARS] = { { 0 } };
    int me = l->myLinkId[0];
    int i;

    CCarJobCtrlPSP_BuildCars(self, l);
    SetupMyCar(self, l, 0, CAR_NET_PLAYER);
    SetPlayer(&self->myCars->base.base, me, &sim[me]);
    for (i = 0; i < self->otherCarCount; i++) {
        SetupOtherCar(self, l, i, CAR_NET_OTHER);
        SetPlayer(&self->otherCars[i].base.base, l->otherLinkId[i], &sim[l->otherLinkId[i]]);
    }
    CCarJobCtrlPSP_BuildCarModels(self);
    NetSim_Begin(sim, me, g_net.lobby.seed, CourseRow(self), g_net.lobby.catchUp);
}
