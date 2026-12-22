/* Leaves.h: CLeaves, the leaves blown about (a part of CRaceEffects): each is thrown up, falls while
 * gusts push it, spins, and is gone when it reaches the ground or after 600 frames. */
#ifndef RACE_LEAVES_H
#define RACE_LEAVES_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_types.h"

typedef struct CInfo CInfo;             /* a loaded texture, system/TextureManager.h */

typedef struct Leaf {
    Vec4 pos;
    Vec4 vel;
    Vec4 gust;                  /* the push of the gust it is in, */
    float t;                    /* how far that is through, 0..1, */
    float dt;                   /* and how fast it passes */
    Angle rx, rz;
    int32_t unk_40;
    float ground;               /* the height it lands at */
    int32_t age;
    GfxColor color;
    uint8_t *count;             /* the thrower's count of leaves in the air */
    int32_t unk_54[3];
} Leaf;
RR_SIZE32(Leaf, 0x60);
RR_OFF32(Leaf, ground, 0x44);
RR_OFF32(Leaf, count, 0x50);

typedef struct CLeaves {
    int32_t size;               /* a ring; the oldest leaf makes room for a new one */
    int32_t head, tail;
    Leaf *buf;                  /* a slot is one leaf on the screen: gfx_object, gfx_object_cut */
    int32_t step;               /* the race has stepped: they move at the next draw */
} CLeaves;
RR_SIZE32(CLeaves, 0x14);

extern CInfo *g_leafTexture;
extern uint32_t g_leafRandom;           /* the seed of their own random numbers */
extern GfxVtx g_leafQuad[4];
extern const float g_leafDrag RR_DATA(0x1d1be8);
extern const float g_leafGravity RR_DATA(0x1d1bec);
extern const float g_leafGustStrength RR_DATA(0x1d1c08);

int32_t CLeaves_Start(CLeaves *self, int32_t n);
void CLeaves_Free(CLeaves *self);
void CLeaves_Step(CLeaves *self);
void CLeaves_Draw(CLeaves *self, GfxList *l);
/* Throws a leaf and raises *count, which goes down again when the leaf is gone. */
Leaf *CLeaves_Throw(CLeaves *self, const Vec4 *pos, const Vec4 *vel, uint8_t *count, float ground);

#endif
