/* CarPhysUpdate.h: the wheels of a car on the road: the suspension, its springs, and the push out of the
 * ground when a wheel sinks into it.
 */
#ifndef RACE_CARPHYSUPDATE_H
#define RACE_CARPHYSUPDATE_H

#include "race/RidgeCarBase.h"
#include "rr/rr_math.h"

extern const int32_t g_wheelRoadRow[4] RR_DATA(0x1ac834);

void CarWheelReadRoad(CRidgeCar *car, int i);
void CarWheelMoveSuspension(CRidgeCar *car, int i);
void CarUpdateWheels(CRidgeCar *car);
void CarWheelsSetSpringForce(CRidgeCar *car);
void CarLiftSunkWheels(CRidgeCar *car);
/* The turn that lifts the point at (in the car's axes) by depth; spin: the change of the turning speed. */
void CarPushWheelOut(CRidgeCar *car, Vec4 at, Vec4 *turn, Vec4 *spin, float depth);

#endif
