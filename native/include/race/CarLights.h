/* CarLights.h: a car's light trails: each lamp keeps its strength at the last eight places the car was,
 * and a strip of light is drawn through them. The table also holds the lamps' brightness, which the car
 * model sets.
 */
#ifndef RACE_CARLIGHTS_H
#define RACE_CARLIGHTS_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"
#include "system/Model.h"          /* LampSet */

enum { CAR_LAMPS = 6, LIGHT_TRAIL_STEPS = 8 };

typedef struct LightStep {
    Mat44 m;                    /* where the car was, in the view */
    int16_t level[CAR_LAMPS];
    int16_t empty;              /* the trail stops here */
    int16_t unread4e;
} LightStep;
RR_SIZE32(LightStep, 0x50);

typedef struct LightTable {
    const LampSet *lamps;       /* NULL: a car without trails */
    int32_t unread4[3];
    LightStep step[LIGHT_TRAIL_STEPS];
    float bright[CAR_LAMPS];    /* 0 brake glow, 1 brake light, 2 to 5 lights 5 to 8 */
    int8_t done[CAR_LAMPS];     /* the lamp's whole trail has faded out */
    int8_t phase;               /* 0 to 15; half of it is the step being written */
    uint8_t unk_2af;
} LightTable;
RR_SIZE32(LightTable, 0x2b0);
RR_OFF32(LightTable, step, 0x10);
RR_OFF32(LightTable, bright, 0x290);
RR_OFF32(LightTable, phase, 0x2ae);

void BeginLightTrails(GfxList *l);
/* Draws the trails and records this tick's step. m: the car's matrix in the view, NULL to leave the
   step empty. instance (the CCarModel) and pass name each lamp's strip: CAR_OBJ_TRAIL in race/CarModel.h. */
void DrawLightTrails(LightTable *t, const Mat44 *m, int visible, const void *instance, int pass, GfxList *l);
void EndLightTrails(GfxList *l, const Mat44 *view);     /* puts the view matrix back, if one is given */

/* In CarPalette.cpp. */
void ResetLights(LightTable *t);
void FadeLights(LightTable *t);         /* a tick: every level falls by 21 */

#endif
