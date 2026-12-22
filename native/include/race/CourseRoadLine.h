/* CourseRoadLine.h: how a computer's car chooses its place across the road: a share of the racing line
 * or of the room at its side, the gaps between the cars ahead, the wobble, and its speed in bends.
 * These work on CCarDyn.drive.com (race/CarDyn.h). */
#ifndef RACE_COURSEROADLINE_H
#define RACE_COURSEROADLINE_H

#include "race/CarDyn.h"
#include "rr/rr_types.h"

typedef struct CRidgeComcar CRidgeComcar;       /* race/RidgeComcar.h */

typedef struct RoadShare {
    float f;                    /* the share of the room to aim for */
    int32_t flag;               /* there is one */
} RoadShare;
RR_SIZE32(RoadShare, 0x8);

int32_t WrapRoadIndexSum(CRidgeComcar *unused, int32_t a, int32_t b);
/* The way to the car's place on its line, as an angle in the car's axes: where it steers to. */
float PlaceOnRoadLine(CRidgeComcar *o);
void UpdateBodyTurn(CRidgeComcar *o);
/* How far one car's rear corner is behind the other's front one, plus 0.5. */
float BoxGap(CRidgeComcar *unused, const CCarDyn *a, const CCarDyn *b, int32_t flag);
/* A lateral position as a share of the way from the racing line to the road's edge at road point k, and
   back; and as a share of the room between the middle and the edge, and back. */
float LateralShareFromLine(CRidgeComcar *o, int32_t k, float x);
float LateralFromLineShare(CRidgeComcar *o, float x, int32_t k);
float LateralShareOfRoom(CRidgeComcar *o, int32_t i, float x);
float LateralFromRoomShare(CRidgeComcar *o, float x, int32_t i);
void SetLateralMode(CRidgeComcar *o, int32_t mode);     /* LATERAL_* */
void FindPassingShare(CRidgeComcar *o, CCarDyn *s, RoadShare *out);
int32_t FindNearCars(CRidgeComcar *o);
int32_t FindGapBetweenCars(CRidgeComcar *o, RoadShare *out);
CCarDyn *FindCarTowardsLine(CRidgeComcar *o);
void KeepInFreeRoom(CRidgeComcar *o);
void FollowPlayerLateral(CRidgeComcar *o);
void HoldRoadSide(CRidgeComcar *o);
void ComcarSlot61Nothing(CRidgeComcar *o);              /* a method of the car's vtable */
void UpdateLateralTarget(CRidgeComcar *o);
void StepLateralMove(CRidgeComcar *o);
void MeasureRoadBend(CRidgeComcar *o);
void StartWobble(CRidgeComcar *o);
void StepWobble(CRidgeComcar *o);
void SetBelowLevel(CRidgeComcar *o);                    /* full gas */
void UpdateBendLevel(CRidgeComcar *o);                  /* the pedals, from the bend ahead */
void ComcarDriveStep(CRidgeComcar *o);
void UpdateSteering(CRidgeComcar *o);

#endif
