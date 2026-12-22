/* CarWheelEffects.h: tyre smoke and dust, skid marks, exhaust puffs on the grid and the car's flames, as
 * the car's state calls for them. What a car remembers for this is at the start of CCarBufferPSP.
 */
#ifndef RACE_CARWHEELEFFECTS_H
#define RACE_CARWHEELEFFECTS_H

#include "rr/rr_types.h"

typedef struct CRidgeCar CRidgeCar;

/* What a kind of ground does. */
typedef struct SurfaceEffect {
    uint8_t smoke;              /* sliding tyres smoke, */
    uint8_t skid;               /* and leave marks */
    uint8_t flame;              /* the car throws sparks */
    uint8_t dust;
} SurfaceEffect;
RR_SIZE32(SurfaceEffect, 0x4);

/* A colour in whole numbers. */
typedef struct Col3 {
    int32_t r, g, b;
} Col3;
RR_SIZE32(Col3, 0xc);

extern const SurfaceEffect g_surfaceEffects[8] RR_DATA(0x1d5e28);
extern Col3 g_smokeTint;                                        /* the course's smoke colour */
extern const float g_wheelEffectMinSpeed RR_DATA(0x1d1b34);     /* nothing is thrown below this speed */
extern const float g_smokeMinSlide RR_DATA(0x1d1b38);
extern const float g_smokePuffDistance RR_DATA(0x1d1b3c);
extern const float g_dustPuffDistance RR_DATA(0x1d1b40);
extern const float g_exhaustPuffDistance RR_DATA(0x1d1b44);
extern const float g_skidMinSlide RR_DATA(0x1d1bdc);

/* idx: the car's index in the race; colour: the tint of its smoke; all: the front wheels mark too. Nothing is drawn here: the smoke goes to race/ExhaustParticles.h, the marks
   to race/SkidMarks.h, the sparks and flames to race/CarEffects.h, once a tick. */
void ResetWheelEffects(CRidgeCar *c);
void StepWheelEffects(CRidgeCar *c, int idx, uint32_t colour, int all);
void ResetSmokeState(CRidgeCar *c);
void PuffBoostExhaust(CRidgeCar *c, uint32_t colour);
void RearWheelSmoke(CRidgeCar *c, uint32_t colour);
void SkidMarks(CRidgeCar *c, int idx, int all);
void Flames(CRidgeCar *c, int idx);

#endif
