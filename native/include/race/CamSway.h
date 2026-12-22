/* CamSway.h: CamSway, a camera's slow sway: the sum of up to sixteen arms that turn at their own
 * speeds. */
#ifndef RACE_CAMSWAY_H
#define RACE_CAMSWAY_H

#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CamSwayArm {
    Angle angle;
    float speed;                /* radians a step */
    float len;
} CamSwayArm;
RR_SIZE32(CamSwayArm, 0xc);

typedef struct CamSway {
    int32_t n;                  /* arms in use */
    CamSwayArm arm[16];
    float x, y;                 /* the sum of the arms' ends */
} CamSway;
RR_SIZE32(CamSway, 0xcc);
RR_OFF32(CamSway, x, 0xc4);

void CamSway_SetDefault(CamSway *self);     /* eight arms with fixed speeds and lengths */
void CamSway_SetArms(CamSway *self, int32_t count, const CamSwayArm *src);  /* 16 at most */
void CamSway_Step(CamSway *self, float t);
float HalfSineRamp(float x);                /* 0..1 to 0..1 along half a sine wave */

#endif
