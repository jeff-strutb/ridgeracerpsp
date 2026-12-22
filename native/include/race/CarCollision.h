/* CarCollision.h: cars against cars. */
#ifndef RACE_CARCOLLISION_H
#define RACE_CARCOLLISION_H

#include "race/RidgeCarBase.h"
#include "race/TrackGeometry.h"
#include "rr/rr_math.h"

/* The car's outline (CarHitData.car) turned by ang about the vertical and moved to pos. */
void BuildCarOutline(const CarHitData *m, const Vec4 *pos, const Angle *ang, Vec4 *out);
int CollideCarPair(CRidgeCar *a, CRidgeCar *b, int mode);
void CollideCars(int n, CRidgeCar **cars);      /* every pair; fills their push, carHit and hitTurn */

#endif
