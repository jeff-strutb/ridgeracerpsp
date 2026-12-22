/* CarEffects.h: what a race car throws off: sparks from under it, the flash of a backfire and the
 * flames of the nitro. Original name: CCarEffects, a part of CRaceEffects (race/RaceEffects.h).
 */
#ifndef RACE_CAREFFECTS_H
#define RACE_CAREFFECTS_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CRidgeCar CRidgeCar;     /* race/RidgeCarBase.h */
typedef struct CView CView;             /* system/CameraView.h */
typedef struct CInfo CInfo;             /* a loaded texture, system/TextureManager.h */

enum { NITRO_FLAMES = 18 };

/* A burst of four sparks. */
typedef struct Spark {
    Vec4 pos[4];
    Vec4 prev[4];
    Vec4 vel[4];
    float ground;               /* they bounce at this height */
    uint8_t age;
    uint8_t unk_c5[11];
} Spark;
RR_SIZE32(Spark, 0xd0);
RR_OFF32(Spark, ground, 0xc0);

typedef struct SparkRing {
    int32_t cap;
    int32_t head;               /* the oldest burst */
    int32_t tail;               /* where the next one goes */
    Spark *buf;
} SparkRing;
RR_SIZE32(SparkRing, 0x10);

/* One car's effects. */
typedef struct CarFx {
    Vec4 pipe[2];               /* the exhaust pipes in the world */
    Vec4 flamePos[2][NITRO_FLAMES];
    Vec4 flameVel[2][NITRO_FLAMES];
    Vec4 pipeDir[2];
    SparkRing ring;
    int8_t faded;               /* too far away to be drawn */
    CRidgeCar *car;
    float nitro;                /* the size of the nitro flames */
    int32_t backfire;           /* the flash's picture, -1 none */
    int8_t flame[NITRO_FLAMES]; /* each particle's age, -1 none */
    float fade;                 /* by the distance from the camera */
    uint8_t alpha;
    uint8_t clearedAtNitroOn;
    uint8_t nitroOn;
    uint8_t nitroEverOn;
    uint8_t flameIdx;           /* the particle that starts next */
} CarFx;
RR_SIZE32(CarFx, 0x500);
RR_OFF32(CarFx, ring, 0x4c0);
RR_OFF32(CarFx, faded, 0x4d0);
RR_OFF32(CarFx, flame, 0x4e0);
RR_OFF32(CarFx, alpha, 0x4f8);

typedef struct CCarEffects {
    int32_t nsparks;
    int32_t clearedAtStart4;
    int32_t clearedAtStart8;
    void *sparks;               /* room for vertices that nothing used: NULL here */
    CarFx *cars;
    int32_t step;               /* the race has stepped: animate at the next draw */
    int32_t ncars;
} CCarEffects;
RR_SIZE32(CCarEffects, 0x1c);

extern uint32_t g_carEffectsRandom;         /* the seed of the effects' own random numbers */
extern CInfo *g_sparkTexture;
extern CInfo *g_backfireTexture;
extern CInfo *g_nitroFlameTexture;
extern const float g_sparkDrag RR_DATA(0x1d1bc8);
extern const float g_sparkGravity RR_DATA(0x1d1bcc);
extern const float g_sparkSpread RR_DATA(0x1d1bd0);

int CarEffectsStart(CCarEffects *m, int ncars, int nsparks);    /* returns the bytes it took */
void CarEffectsStop(CCarEffects *m);
void CarEffectsEnableStep(CCarEffects *m);
/* pass: MODEL_PASS_* (system/Model.h). Every particle has a name of its own for gfx_object, by the slot it
   lives in, with ModelObjectPart(pass, 0): a burst of sparks its Spark, a flame &flamePos[pipe][i], the
   backfire &backfire with ModelObjectPart(pass, pipe). A slot used again is announced with gfx_object_cut of that owner. The distance at
   which effects fade goes by the opened view (rr_view_open). */
void CarEffectsDraw(CCarEffects *m, CView *view, int pass, GfxList *l);
/* i is the car's index. t: where between the two rear wheels, 0 left to 1 right. */
void CarEffectsThrowSparks(CCarEffects *m, int i, float t);
void CarEffectsBackfire(CCarEffects *m, int i);
void CarEffectsNitroOn(CCarEffects *m, int i);
void CarEffectsSetNitroSize(CCarEffects *m, int i, float s);
void CarEffectsNitroOff(CCarEffects *m, int i);
void MoveSparks(CCarEffects *m, Spark *s);
void DrawSparks(CCarEffects *m, CarFx *e, Spark *s, CView *view, int pass, GfxList *l);
void DrawBackfire(CCarEffects *m, CarFx *e, CView *view, int pass, GfxList *l);
void DrawNitroFlames(CCarEffects *m, CarFx *e, CView *view, int pass, GfxList *l);

#endif
