/* The lean of another console's car, from its steering. */
#include "race/NetcarLean.h"

/* @from 0x0c2908
   Scales the limits of either side by the steering, moves the lean to the steered side by its step up to
   that limit, or lets it fade, and keeps its size as a share of the first limit. */
void NetcarLeanStep(CRidgeNetcar *car, const DriveBits *bits)
{
    CRidgeCar *c = &car->base.base;
    CCarDyn *ph = &c->base.dynamics;
    CarLimits *l = &c->limits;
    float size = (float)bits->steer;

    if (size < 0.0f)
        size = -size;
    l->leftLimit = l->leftGain * size / kNetcarFullSteer;
    l->rightLimit = l->rightGain * size / kNetcarFullSteer;
    if (bits->steer != 0) {
        if (bits->steer >= 0) {
            ph->travelAngle += l->rightStep;
            ph->travelAngle = ph->travelAngle > l->rightLimit ? ph->travelAngle : l->rightLimit;
        } else {
            ph->travelAngle += l->leftStep;
            ph->travelAngle = ph->travelAngle < l->leftLimit ? ph->travelAngle : l->leftLimit;
        }
    } else {
        ph->travelAngle *= kNetcarLeanDecay;
    }
    if (l->leftLimit != 0.0f) {
        float used = ph->travelAngle / l->leftLimit;

        l->used = used < 0.0f ? -used : used;
    } else {
        l->used = 0.0f;
    }
}
