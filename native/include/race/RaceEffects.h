/* RaceEffects.h: CRaceEffects, the effects of the race: exhaust, sparks and nitro flames, leaves, and
 * the marks of the tyres. */
#ifndef RACE_RACEEFFECTS_H
#define RACE_RACEEFFECTS_H

#include "race/CarEffects.h"
#include "race/ExhaustParticles.h"
#include "race/Leaves.h"
#include "race/SkidMarks.h"
#include "rr/rr_math.h"

typedef struct RaceView RaceView;               /* sequence/RaceView.h */

typedef struct CRaceEffects {
    CParticles particles;
    CCarEffects carEffects;
    CLeaves leaves;
    CSkidMarks skidMarks;
    Mat44 viewOverlay;          /* the view's turn undone: sprites placed with it face the camera */
} CRaceEffects;
RR_SIZE32(CRaceEffects, 0xd0);
RR_OFF32(CRaceEffects, carEffects, 0x2c);
RR_OFF32(CRaceEffects, leaves, 0x48);
RR_OFF32(CRaceEffects, skidMarks, 0x5c);
RR_OFF32(CRaceEffects, viewOverlay, 0x90);

extern CRaceEffects g_raceEffects;

void CRaceEffects_Init(CRaceEffects *self);
void CRaceEffects_Start(CRaceEffects *self, int32_t cars);
void CRaceEffects_StepFrame(CRaceEffects *self);
/* The two draw to the frame's own list (BeginCallList, system/Graphics.h). */
void CRaceEffects_DrawSkidMarks(CRaceEffects *self, RaceView *view);
void CRaceEffects_DrawView(CRaceEffects *self, RaceView *view);
void CRaceEffects_Stop(CRaceEffects *self);
/* The particle; the caller sets its opacity (scale), and its colour when it is not to be white. */
Particle *CRaceEffects_EmitExhaust(CRaceEffects *self, int32_t type, const Vec4 *pos, const Vec4 *vel);
/* As SkidTrackFeed and SkidTrackEnd, for tyre j of car i. */
int32_t CRaceEffects_FeedSkidTrack(CRaceEffects *self, int32_t i, int32_t j, const Vec4 *pos,
                                   const Vec4 *ofs, float mark, float alpha);
void CRaceEffects_EndSkidTrack(CRaceEffects *self, int32_t i, int32_t j);
void CRaceEffects_RaceEffectsNothing(CRaceEffects *self);
/* Throws a leaf; the ground is 50 metres below pos. The caller sets its colour. */
Leaf *CRaceEffects_BlowLeaves(CRaceEffects *self, uint8_t *count, const Vec4 *pos, const Vec4 *vel);
void CRaceEffects_LoadTextures(CRaceEffects *self);

#endif
