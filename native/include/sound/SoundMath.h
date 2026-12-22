/* SoundMath.h: the sound library's helpers (src/sound/SoundMath.c, Pow07.c, TableLerp.c,
   SoundRandom.cpp, SoundNoOps.c). */
#ifndef RR_SOUND_SOUNDMATH_H
#define RR_SOUND_SOUNDMATH_H

#include "rr/rr_types.h"
#include "rr/rr_math.h"

/* Cubics for the arc cosine and arc sine (32 steps per unit), quintics for the arc tangent (4). */
extern const float g_sound3DAcosTable[25][4] RR_DATA(0x1b3160);
extern const float g_sound3DAsinTable[24][4] RR_DATA(0x1b32e0);
extern const float g_sound3DAtanTable[5][6] RR_DATA(0x1b3460);

/* The effect of the reverb bus, given to the mixer. */
int ApplyFirstBusFx(void);
int ApplyFxSlot(uint8_t i);

float Sound3DCos(float x);
float Sound3DAcos(float x);
Vec4 *Sound3DVecSub(Vec4 *out, const Vec4 *a, const Vec4 *b);
Vec4 *Sound3DVecNormalize(Vec4 *out, const Vec4 *a);
Vec4 *Sound3DVecCross(Vec4 *out, const Vec4 *a, const Vec4 *b);
float Sound3DVecDot(const Vec4 *a, const Vec4 *b);
float Sound3DVecLength(const Vec4 *a);
/* By the matrix of the last Sound3DLoadViewMatrix. */
Vec4 *Sound3DTransformPoint(Vec4 *out, const Vec4 *in);
void Sound3DLoadViewMatrix(const Vec4 *eye, const Vec4 *at, const Vec4 *up);
float Sound3DAtanKernel(float x);
float Sound3DAtan(float x);

/* x to the power 0.7 (Pow07.c). */
float Pow07(float x);
/* Table t of 128 values, one every 10 units, at x (TableLerp.c). */
float EngineTableLerp(int x, const float *t);

/* The sound code's random numbers, 31 bits (SoundRandom.cpp). */
extern uint32_t g_soundRandomSeed;
uint32_t SoundRandom(void);
void SeedSoundRandom(uint32_t s);

/* SoundNoOps.c */
void SoundEmptyHook(void);
void SoundEmptyHook2(void);

#endif
