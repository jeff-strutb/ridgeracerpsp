/* CamShake.h: CCamShake, how the eye shakes with the car: the engine and road rumble, the spring
 * set off by a hit, and the spring set off by a landing. */
#ifndef RACE_CAMSHAKE_H
#define RACE_CAMSHAKE_H

#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CRidgeCar CRidgeCar;

typedef struct CCamShake {
    uint8_t noise;              /* the next sample of g_shakeNoise */
    uint8_t unk_1[3];
    float rumble;               /* the rumble's strength, from the car's speed */
    float rumbleX, rumbleY;     /* the rumble this frame */
    float hitTime;              /* what is left of a hit's shake, seconds */
    float hitPos, hitVel;       /* the hit spring, sideways */
    float landKick;             /* the kick of the landing */
    float landTime;
    float landPos, landVel;     /* the landing spring, up and down */
    CRidgeCar *car;
} CCamShake;
RR_SIZE32(CCamShake, 0x30);
RR_OFF32(CCamShake, hitPos, 0x14);
RR_OFF32(CCamShake, landPos, 0x24);

extern const int8_t g_shakeNoise[256];      /* the rumble's samples (values in CamShake.cpp) */

void CCamShake_Init(CCamShake *self, CRidgeCar *car);
void CCamShake_Reset(CCamShake *self);      /* nothing */
void CCamShake_Update(CCamShake *self);     /* steps the three parts */
void CCamShake_Reset1(CCamShake *self);     /* 1: the rumble */
void CCamShake_Update1(CCamShake *self);
void CCamShake_Clear2(CCamShake *self);     /* 2: the hit spring */
void CCamShake_Reset2(CCamShake *self);
void CCamShake_Update2(CCamShake *self);
void CCamShake_Clear3(CCamShake *self);     /* 3: the landing spring */
void CCamShake_Reset3(CCamShake *self);
void CCamShake_Update3(CCamShake *self);

#endif
