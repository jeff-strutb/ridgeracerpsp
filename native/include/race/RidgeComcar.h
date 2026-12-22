/* RidgeComcar.h: CRidgeComcar, a car the computer drives. It keeps to the course's line or to a share of
 * the road's width, and moves aside for the cars around it. Half of its slots are in CourseRoadLine.cpp
 * (race/CourseRoadLine.h), StepComcarPace in race/ComcarPace.h.
 */
#ifndef RACE_RIDGECOMCAR_H
#define RACE_RIDGECOMCAR_H

#include "race/CourseRoadLine.h"
#include "race/RidgeCarBase.h"

/* Its line is CRidgeCar.courseLine, its pace CRidgeCar.pace. */
typedef struct CRidgeComcar {
    CRidgeCar base;
    float catchUpTime;          /* what is left of its nitro, and the wait after it */
    int32_t catchUp;            /* it is the one that may use nitro now (g_comcarCatchUp) */
    int32_t lastStateTime;      /* both were for the cars of a wireless race, which race/NetSim.h drives now */
    int32_t waitingFirstState;
} CRidgeComcar;
RR_SIZE32(CRidgeComcar, 0x27a0);
RR_OFF32(CRidgeComcar, lastStateTime, 0x2798);

typedef struct CRidgeComcarVtbl {
    CRidgeCarVtbl base;
    void (*UpdateDirection)(CRidgeComcar *self);
    void (*UpdateBodyTurn)(CRidgeComcar *self);
    /* The lateral gap between two cars' boxes. */
    float (*BoxGap)(CRidgeComcar *self, const CCarDyn *a, const CCarDyn *b, int flag);
    CCarDyn *(*FindCarTowardsLine)(CRidgeComcar *self);
    /* Between a lateral position (metres) and the shares of race/CarDyn.h, at course point k. */
    float (*LateralShareFromLine)(CRidgeComcar *self, int k, float x);
    float (*LateralFromLineShare)(CRidgeComcar *self, float share, int k);
    float (*LateralShareOfRoom)(CRidgeComcar *self, int k, float x);
    float (*LateralFromRoomShare)(CRidgeComcar *self, float share, int k);
    void (*SetLateralMode)(CRidgeComcar *self, int mode);   /* LATERAL_* */
    int (*FindNearCars)(CRidgeComcar *self);
    void (*UpdateLateralTarget)(CRidgeComcar *self);
    void (*StepLateralMove)(CRidgeComcar *self);
    void (*MeasureRoadBend)(CRidgeComcar *self);
    void (*UpdateBendLevel)(CRidgeComcar *self);
    void (*ComcarDriveStep)(CRidgeComcar *self);
    void (*UpdateSteering)(CRidgeComcar *self);
    void (*FrameSteps)(CRidgeComcar *self);
    /* Slots 39 to 53: the frame's steps one by one, for the group's update (race/CarGroupUpdate.h). */
    void (*TimeScaleStep)(CRidgeComcar *self);
    void (*RoadStateStep)(CRidgeComcar *self);
    void (*SweepStep)(CRidgeComcar *self);
    void (*RoadBendStep)(CRidgeComcar *self);
    void (*PedalStep)(CRidgeComcar *self);
    void (*FollowerStep)(CRidgeComcar *self);
    void (*SteeringStep)(CRidgeComcar *self);
    void (*WheelLoadStep)(CRidgeComcar *self);
    void (*WheelSlipStep)(CRidgeComcar *self);
    void (*BodyRecordStep)(CRidgeComcar *self);
    void (*MotionStep)(CRidgeComcar *self);
    void (*IntegrateStep)(CRidgeComcar *self);
    void (*DirectionStep)(CRidgeComcar *self);
    /* A car far from the player is moved along its line without physics: the pace's three numbers. */
    void (*MoveAlongCourse)(CRidgeComcar *self, float base, float ratio, float offset);
    void (*TrackCourse)(CRidgeComcar *self);
    int (*WrapRoadIndexSum)(CRidgeComcar *self, int a, int b);
    float (*PlaceOnRoadLine)(CRidgeComcar *self);
    void (*FindPassingShare)(CRidgeComcar *self, CCarDyn *other, RoadShare *out);
    int (*FindGapBetweenCars)(CRidgeComcar *self, RoadShare *out);
    void (*KeepInFreeRoom)(CRidgeComcar *self);
    void (*FollowPlayerLateral)(CRidgeComcar *self);
    void (*HoldRoadSide)(CRidgeComcar *self);
    void (*ComcarSlot61Nothing)(CRidgeComcar *self);
    void (*StartWobble)(CRidgeComcar *self);
    void (*StepWobble)(CRidgeComcar *self);
    void (*SetBelowLevel)(CRidgeComcar *self);
    void (*StepComcarPace)(CRidgeComcar *self);
    void (*BoostGaugeStep)(CRidgeComcar *self);
    void (*StepBoostAndTimeScale)(CRidgeComcar *self);
    void (*Frame)(CRidgeComcar *self);
} CRidgeComcarVtbl;
RR_SIZE32(CRidgeComcarVtbl, 0x114);
RR_OFF32(CRidgeComcarVtbl, FrameSteps, 0x98);
RR_OFF32(CRidgeComcarVtbl, MoveAlongCourse, 0xd0);
RR_OFF32(CRidgeComcarVtbl, WrapRoadIndexSum, 0xd8);

extern const CRidgeComcarVtbl g_CRidgeComcarVtbl;
extern int32_t g_comcarCatchUp;         /* a computer car is using its nitro: the others wait */
extern CRidgeCar *g_playerCar;

static inline const CRidgeComcarVtbl *CRidgeComcar_Vt(const CRidgeComcar *c)
{
    return (const CRidgeComcarVtbl *)c->base.base.vt;
}

void CRidgeComcar_Init(CRidgeComcar *self);
void CRidgeComcar_Fini(CRidgeComcar *self);
void CRidgeComcar_Delete(CRidgeComcar *self);
void CRidgeComcar_Start(CRidgeComcar *self);                /* nothing */
void CRidgeComcar_Step(CRidgeComcar *self);
void CRidgeComcar_Stop(CRidgeComcar *self);                 /* nothing */
void CRidgeComcar_UpdateDirection(CRidgeComcar *self);

/* Sets the car up from row i of a table (nothing calls it) or from its parameter file. */
void CRidgeComcar_SetupFromTable(CRidgeComcar *self, int i, CarRow *tab);
void CRidgeComcar_SetupFromSpec(CRidgeComcar *self, CarSpec *s);
void CRidgeComcar_LoadSpec(CRidgeComcar *self, const CarSpec *s);

void CRidgeComcar_FrameSteps(CRidgeComcar *self);
void CRidgeComcar_BoostGaugeStep(CRidgeComcar *self);
void CRidgeComcar_StepBoostAndTimeScale(CRidgeComcar *self);
void CRidgeComcar_Frame(CRidgeComcar *self);
void CRidgeComcar_TimeScaleStep(CRidgeComcar *self);
void CRidgeComcar_RoadStateStep(CRidgeComcar *self);
void CRidgeComcar_SweepStep(CRidgeComcar *self);
void CRidgeComcar_RoadBendStep(CRidgeComcar *self);
void CRidgeComcar_PedalStep(CRidgeComcar *self);
void CRidgeComcar_FollowerStep(CRidgeComcar *self);
void CRidgeComcar_SteeringStep(CRidgeComcar *self);
void CRidgeComcar_WheelLoadStep(CRidgeComcar *self);
void CRidgeComcar_WheelSlipStep(CRidgeComcar *self);
void CRidgeComcar_BodyRecordStep(CRidgeComcar *self);
void CRidgeComcar_MotionStep(CRidgeComcar *self);
void CRidgeComcar_IntegrateStep(CRidgeComcar *self);
void CRidgeComcar_DirectionStep(CRidgeComcar *self);
void CRidgeComcar_MoveAlongCourse(CRidgeComcar *self, float base, float ratio, float offset);
void CRidgeComcar_TrackCourse(CRidgeComcar *self);

#endif
