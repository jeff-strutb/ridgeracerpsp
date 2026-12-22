/* RidgeNetcar.h: CRidgeNetcar, a car driven on another console: it follows the states that console
 * sends (race/NetRacePacket.h), and most of the physics' slots do nothing.
 */
#ifndef RACE_RIDGENETCAR_H
#define RACE_RIDGENETCAR_H

#include "race/RidgeComcar.h"

/* Same record as CRidgeComcar, so that one array of other cars holds either kind. */
typedef struct CRidgeNetcar {
    CRidgeComcar base;
} CRidgeNetcar;
RR_SIZE32(CRidgeNetcar, 0x27a0);

extern const CRidgeComcarVtbl g_CRidgeNetcarVtbl;
extern const float kNetcarFullSteer RR_DATA(0x1acfc8);      /* 127 */
extern const float kNetcarLeanDecay RR_DATA(0x1acfcc);

void CRidgeNetcar_Init(CRidgeNetcar *self);
void CRidgeNetcar_Fini(CRidgeNetcar *self);
void CRidgeNetcar_Delete(CRidgeNetcar *self);

void CRidgeNetcar_UpdateDirection(CRidgeNetcar *self);
void CRidgeNetcar_PublishState(CRidgeNetcar *self);
void CRidgeNetcar_PlaceWheels(CRidgeNetcar *self);
void CRidgeNetcar_UpdateCourseZones(CRidgeNetcar *self);
void CRidgeNetcar_BoostGaugeStep(CRidgeNetcar *self);
void CRidgeNetcar_StepBoostAndTimeScale(CRidgeNetcar *self);
void CRidgeNetcar_Frame(CRidgeNetcar *self);
void CRidgeNetcar_TimeScaleStep(CRidgeNetcar *self);
void CRidgeNetcar_ApplyReceivedState(CRidgeNetcar *self);   /* the slot RoadStateStep */
void CRidgeNetcar_DirectionStep(CRidgeNetcar *self);
void CRidgeNetcar_MoveAlongCourse(CRidgeNetcar *self, float base, float ratio, float offset);
void CRidgeNetcar_TrackCourse(CRidgeNetcar *self);

/* Nothing: */
void CRidgeNetcar_Start(CRidgeNetcar *self);
void CRidgeNetcar_Step(CRidgeNetcar *self);
void CRidgeNetcar_Stop(CRidgeNetcar *self);
void CRidgeNetcar_UpdateWheels(CRidgeNetcar *self);
void CRidgeNetcar_UpdateOrientation(CRidgeNetcar *self);
void CRidgeNetcar_UpdateCoursePosition(CRidgeNetcar *self);
void CRidgeNetcar_ApplySteering(CRidgeNetcar *self);
void CRidgeNetcar_UpdateLimits(CRidgeNetcar *self);
void CRidgeNetcar_UpdateBodyMatrix(CRidgeNetcar *self);
void CRidgeNetcar_UpdateHeading(CRidgeNetcar *self);
void CRidgeNetcar_FrameSteps(CRidgeNetcar *self);
void CRidgeNetcar_SweepStep(CRidgeNetcar *self);
void CRidgeNetcar_RoadBendStep(CRidgeNetcar *self);
void CRidgeNetcar_PedalStep(CRidgeNetcar *self);
void CRidgeNetcar_FollowerStep(CRidgeNetcar *self);
void CRidgeNetcar_SteeringStep(CRidgeNetcar *self);
void CRidgeNetcar_WheelLoadStep(CRidgeNetcar *self);
void CRidgeNetcar_WheelSlipStep(CRidgeNetcar *self);
void CRidgeNetcar_BodyRecordStep(CRidgeNetcar *self);
void CRidgeNetcar_MotionStep(CRidgeNetcar *self);
void CRidgeNetcar_IntegrateStep(CRidgeNetcar *self);

void Matrix43To44(Mat44 *d, const Mat43p *s);

#endif
