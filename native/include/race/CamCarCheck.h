/* CamCarCheck.h: CCamCarCheck, a camera that circles the car, turned by hand from the pad. */
#ifndef RACE_CAMCARCHECK_H
#define RACE_CAMCARCHECK_H

#include "race/CamProto.h"

typedef struct CCamCarCheck {
    CCamProto base;
    float dist;
    float yaw, pitch;
    float lens;                 /* the lens angle, 48 degrees at start */
    int32_t spin;               /* it turns on its own */
    float spinRate;
    int32_t setAtStart;
} CCamCarCheck;
RR_SIZE32(CCamCarCheck, 0x38);

extern const CCamProtoVtbl CCamCarCheck_vtbl;

void CCamCarCheck_Fini(CCamCarCheck *self);
void CCamCarCheck_Delete(CCamCarCheck *self);
void CCamCarCheck_Set(CCamCarCheck *self, const CamParam *p);
void CCamCarCheck_Reset(CCamCarCheck *self);
void CCamCarCheck_Start(CCamCarCheck *self, int32_t *arg);
void CCamCarCheck_ApplyToView(CCamCarCheck *self);
void CCamCarCheck_Stop(CCamCarCheck *self);

#endif
