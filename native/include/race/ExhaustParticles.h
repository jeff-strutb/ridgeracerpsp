/* ExhaustParticles.h: CParticles, the exhaust, the sparks and the smoke of the race (a part of
 * CRaceEffects): small sprites drawn back to front, whose look follows their age. */
#ifndef RACE_EXHAUSTPARTICLES_H
#define RACE_EXHAUSTPARTICLES_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CView CView;             /* system/CameraView.h */
typedef struct CInfo CInfo;             /* a loaded texture, system/TextureManager.h */

typedef struct Particle Particle;
struct Particle {
    Particle *next;             /* in its depth bucket */
    GfxColor color;
    uint8_t type;               /* 0 exhaust, 1 smoke: which table of looks */
    uint8_t unk_9;
    uint8_t scale;              /* of its opacity */
    uint8_t unk_b;
    uint16_t age;
    uint8_t unk_e[2];
    Vec4 pos;
    Vec4 vel;
    Vec4 screen;                /* the position in the view */
};
RR_SIZE32(Particle, 0x40);
RR_OFF32(Particle, pos, 0x10);

typedef struct ParticleRing {   /* the oldest makes room for a new one */
    int32_t size;
    int32_t head, tail;
    Particle *buf;              /* a slot is one sprite on the screen: gfx_object, gfx_object_cut */
} ParticleRing;
RR_SIZE32(ParticleRing, 0x10);

typedef struct CParticles {
    int32_t step;               /* the race has stepped: they move at the next draw */
    ParticleRing fire;          /* exhaust and sparks: 40 frames */
    ParticleRing smoke;         /* 60 frames */
    int32_t depthCount;
    Particle **depth;           /* lists by distance */
} CParticles;
RR_SIZE32(CParticles, 0x2c);

/* The look at an age. */
typedef struct ParticleCell {
    uint8_t u0, v0, u1, v1;
    uint8_t alpha;
    uint8_t size;               /* half its side */
} ParticleCell;
RR_SIZE32(ParticleCell, 0x6);

/* Opacity and size over a life: Bezier curves of four control values. */
typedef struct ParticleCurve {
    int32_t alpha[4];
    int32_t size[4];
    int32_t end;
} ParticleCurve;
RR_SIZE32(ParticleCurve, 0x24);

extern CInfo *g_exhaustTexture;
extern CInfo *g_smokeTexture;
extern ParticleCell g_exhaustCells[40];
extern ParticleCell g_smokeCells[60];
extern ParticleCell *const g_particleCellTables[2];     /* the two above; values, as of the rest, in */
extern const float g_particleDecay;                     /* ExhaustParticles.cpp */
extern const float g_particleFarDepth;
extern const ParticleCurve g_particleCurves[3];         /* exhaust, smoke, and one that is not used */

int32_t CParticles_Start(CParticles *self, int32_t n);
void CParticles_Stop(CParticles *self);
Particle *CParticles_EmitExhaust(CParticles *self, int32_t type, const Vec4 *pos, const Vec4 *vel);
void CParticles_EmitSmoke(CParticles *self, const Vec4 *pos, GfxColor color);
void CParticles_EnableStep(CParticles *self);
void CParticles_DrawView(CParticles *self, CView *view, GfxList *l);
/* Moves a particle when the race has stepped, and puts it into its depth list if it can be seen. */
void CParticles_MoveParticle(CParticles *self, CView *view, Particle *e);
void CParticles_DrawParticle(CParticles *self, Particle *e, GfxList *l);

void BuildLooks(void);
void EvalLookCurve(int32_t curve, int32_t *alpha, int32_t *size, float t);  /* t: 0..255 */

#endif
