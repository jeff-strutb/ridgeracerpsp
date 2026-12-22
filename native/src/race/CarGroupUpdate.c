/* CarGroupUpdate.c: a race's cars stepped as a group: every car takes one step before any takes the next. */
#include "race/CarGroupUpdate.h"

#include "race/CarPhysics.h"
#include "sequence/RacePace.h"
#include "system/DataBase.h"

enum { GROUP_MAX = 16 };

/* The cars of a group: those with physics, and those that are moved along the course without. */
typedef struct ComcarGroup {
    CRidgeComcar *full[GROUP_MAX];
    CRidgeComcar *far[GROUP_MAX];
    int nFull, nFar;
} ComcarGroup;

static void SplitComcars(ComcarGroup *g, int n, CRidgeComcar *c)
{
    g->nFull = 0;
    g->nFar = 0;
    for (int i = 0; i < n; i++) {
        if (!c[i].base.base.active)
            continue;
        if (!c[i].base.base.hidden)
            g->full[g->nFull++] = &c[i];
        else
            g->far[g->nFar++] = &c[i];
    }
}

/* One slot over a list of computer cars. */
#define EACH_COMCAR(list, count, slot) \
    for (int i_ = 0; i_ < (count); i_++) \
        CRidgeComcar_Vt((list)[i_])->slot((list)[i_])
#define EACH_COMCAR_PUBLISH(list, count) \
    for (int i_ = 0; i_ < (count); i_++) \
        CRidgeCar_Vt(&(list)[i_]->base)->PublishState(&(list)[i_]->base)

static void RunComcarSteps(ComcarGroup *g, float base, float ratio, float offset)
{
    EACH_COMCAR(g->full, g->nFull, TimeScaleStep);
    EACH_COMCAR(g->full, g->nFull, RoadStateStep);
    EACH_COMCAR(g->full, g->nFull, SweepStep);
    EACH_COMCAR(g->full, g->nFull, RoadBendStep);
    EACH_COMCAR(g->full, g->nFull, PedalStep);
    EACH_COMCAR(g->full, g->nFull, FollowerStep);
    EACH_COMCAR(g->full, g->nFull, SteeringStep);
    EACH_COMCAR(g->full, g->nFull, WheelLoadStep);
    EACH_COMCAR(g->full, g->nFull, WheelSlipStep);
    EACH_COMCAR(g->full, g->nFull, BodyRecordStep);
    EACH_COMCAR(g->full, g->nFull, MotionStep);
    EACH_COMCAR(g->full, g->nFull, IntegrateStep);
    EACH_COMCAR(g->full, g->nFull, DirectionStep);
    EACH_COMCAR_PUBLISH(g->full, g->nFull);

    EACH_COMCAR(g->far, g->nFar, TimeScaleStep);
    for (int i = 0; i < g->nFar; i++)
        CRidgeComcar_Vt(g->far[i])->MoveAlongCourse(g->far[i], base, ratio, offset);
    EACH_COMCAR(g->far, g->nFar, TrackCourse);
    EACH_COMCAR_PUBLISH(g->far, g->nFar);
}

/* @from 0x0c2f24
   A frame of the computer's cars: the thirteen steps of the cars with physics and the move along the
   course of the others, at a fixed pace. */
void StepGroupedCars(int n, CRidgeComcar *c)
{
    ComcarGroup g;

    if (n <= 0)
        return;
    SplitComcars(&g, n, c);
    RunComcarSteps(&g, 1.024f, 1.0f, 0.0f);
}

/* Reads a yes or no of the race's row in the race table. */
static uint8_t RaceFlag(const char *column)
{
    memcpy(&g_cellCopy, CDataBase_Get(&g_raceDataBase, column, g_rivalCars.sequence.name, 0, 0),
           s_cellSize[DB_CELL_1]);
    return *(const uint8_t *)&g_cellCopy;
}

/* Takes a car's physics away when it is more than on seconds' way from the player, and gives them back
   under off. */
static void SetFar(CCarBufferPSP *car, float d, float speed, float on, float off)
{
    d = d / speed;
    if (d < 0.0f)
        d = -d;
    if (!car->hidden) {
        if (d > on)
            car->hidden = 1;
    } else {
        if (d < off)
            car->hidden = 0;
    }
}

/* @from 0x0c32f0
   Decides which computer cars have physics, by their distance from the player along the course over their
   own speed. In a race that asks for it every car keeps them. A car out of use is always marked, and one
   that the computer does not drive never. */
void LevelGroupedCars(int n, CRidgeMycar *player, CRidgeComcar *c)
{
    if (RaceFlag("CCar_Each")) {
        if (!RaceFlag("CCar_Level")) {
            for (int i = 0; i < n; i++)
                c[i].base.base.hidden = 0;
            return;
        }
    }
    for (int i = 0; i < n; i++) {
        CCarBufferPSP *car = &c[i].base.base;
        float d, speed;

        if (!car->active) {
            car->hidden = 1;
            continue;
        }
        if (car->carType != CAR_COMPUTER) {
            car->hidden = 0;
            continue;
        }
        d = AngleDiffWrap(&player->base.base.course.courseT, &car->course.courseT);
        speed = car->course.courseStep > 42.66670227f ? car->course.courseStep : 42.66670227f;
        if (d < 0.0f)
            SetFar(car, d, speed, 5.0f, 4.5f);
        else
            SetFar(car, d, speed, 3.0f, 2.5f);
    }
}

/* @from 0x0c3514
   Decides which cars have physics and then runs their frame, the others at the race's easy pace. Returns
   how many have physics. */
int StepAndLevelCarGroup(int n, CRidgeMycar *player, CRidgeComcar *c)
{
    ComcarGroup g;

    if (n <= 0)
        return 0;
    LevelGroupedCars(n, player, c);
    SplitComcars(&g, n, c);
    RunComcarSteps(&g, g_comcarPace.easyPaceBase, g_comcarPace.easyPaceRatio, g_comcarPace.easyPaceOffset);
    return g.nFull;
}

/* @from 0x0c3e34
   Finds the place on the course of every car in use: the ten parts of the step one after another for the
   cars with physics, and one simple step over flat ground for the rest. */
void StepCarGroupPhysics(int n, CRidgeCar **cars)
{
    static void (*const parts[])(CarPhys *) = {
        GroupStepFindPolygon, GroupStepFollowSegments, GroupStepChooseMode, GroupStepLocateWheels,
        GroupStepProjectWheels, GroupStepWheelHeights, GroupStepWheelGround, GroupStepBody,
        GroupStepBlendOffRoad, GroupStepFinish,
    };
    CRidgeCar *full[GROUP_MAX], *rest[GROUP_MAX];
    int nFull = 0, nRest = 0;

    if (n <= 0)
        return;
    for (int i = 0; i < n; i++) {
        CRidgeCar *p = cars[i];
        if (!p->base.active)
            continue;
        if ((p->base.carType & 1) || !p->base.hidden)
            full[nFull++] = p;
        else
            rest[nRest++] = p;
    }
    for (int k = 0; k < RR_COUNT(parts); k++) {
        for (int i = 0; i < nFull; i++)
            parts[k](&full[i]->base.course);
    }
    for (int i = 0; i < nRest; i++)
        StepOnFlatGround(&rest[i]->base.course);
}

#define EACH_CAR(list, count, slot) \
    for (int i_ = 0; i_ < (count); i_++) \
        (list)[i_]->base.vt->slot(&(list)[i_]->base)

/* @from 0x0c40b4
   The second half of a frame for every car in use that has physics: the wheels, the body and the
   course's zones, one after another. */
void FinishCarGroupStep(int n, CRidgeCar **cars)
{
    CRidgeCar *a[GROUP_MAX];
    int na = 0;

    if (n <= 0)
        return;
    for (int i = 0; i < n; i++) {
        CRidgeCar *p = cars[i];
        if (p->base.active && ((p->base.carType & 1) || !p->base.hidden))
            a[na++] = p;
    }
    EACH_CAR(a, na, UpdateWheels);
    EACH_CAR(a, na, UpdateOrientation);
    EACH_CAR(a, na, UpdateCoursePosition);
    EACH_CAR(a, na, ApplySteering);
    EACH_CAR(a, na, UpdateLimits);
    EACH_CAR(a, na, UpdateBodyMatrix);
    EACH_CAR(a, na, UpdateCourseZones);
    EACH_CAR(a, na, UpdateHeading);
}

/* @from 0x0c42ac
   Runs twenty steps in place, so that the cars rest on their wheels when the race is shown. The players'
   cars are held meanwhile. */
void SettleCarGroup(int n1, CRidgeCar **list1, int n2, CRidgeMycar *arr2, int n3, CRidgeComcar *arr3)
{
    for (int k = 0; k < 20; k++) {
        if (arr2) {
            for (int i = 0; i < n2; i++) {
                CCarBufferPSP *car = &arr2[i].base.base;
                if (car->active) {
                    RidgeCarSetReplayState(&arr2[i].base, CAR_HELD, 0);
                    car->vt->Step(car);
                }
            }
        }
        FinishCarGroupStep(n1, list1);
        if (arr2) {
            for (int i = 0; i < n2; i++) {
                CCarBufferPSP *car = &arr2[i].base.base;
                if (car->active)
                    car->vt->PlaceWheelsUnlessType1(car);
            }
        }
        if (arr3) {
            for (int i = 0; i < n3; i++) {
                CCarBufferPSP *car = &arr3[i].base.base;
                if (car->active)
                    car->vt->PlaceWheelsUnlessType1(car);
            }
        }
    }
    LevelGroupedCars(n3, arr2, arr3);
}
