/* The effects of the race: the exhaust and smoke, what the cars throw off, the blown leaves and the marks
 * of the tyres, started, stepped, drawn and stopped together, and their textures. */
#include "race/RaceEffects.h"

#include <string.h>

#include "sequence/RaceView.h"
#include "sequence/SequenceManager.h"
#include "system/Dither.h"
#include "system/Graphics.h"
#include "system/Model.h"
#include "system/TextureManager.h"

CRaceEffects g_raceEffects;

/* @from 0x03200c
   Everything empty, nothing allocated. */
void CRaceEffects_Init(CRaceEffects *self)
{
    memset(self, 0, sizeof *self);
}

/* @from 0x031b98 */
void CRaceEffects_Start(CRaceEffects *self, int32_t cars)
{
    CParticles_Start(&self->particles, 50);
    CarEffectsStart(&self->carEffects, cars, 255);
    CLeaves_Start(&self->leaves, 30);
    SkidMarksInit(&self->skidMarks, cars, 64, 64, 40);
}

/* @from 0x031c04
   A tick: the cars' effects and the particles move at the next draw, the leaves now. */
void CRaceEffects_StepFrame(CRaceEffects *self)
{
    CarEffectsEnableStep(&self->carEffects);
    CParticles_EnableStep(&self->particles);
    CLeaves_Step(&self->leaves);
}

/* @from 0x031c40 */
void CRaceEffects_DrawSkidMarks(CRaceEffects *self, RaceView *view)
{
    float lo = view->coursePos - 200.0f;
    float hi = view->coursePos + 200.0f;

    SkidMarksDraw(&self->skidMarks, &view->base, MODEL_PASS_VIEW, BeginCallList(), lo, hi, view->coursePos);
    EndCallList();
}

/* @from 0x031cbc
   The leaves, the cars' effects and the particles of a view, whose matrices are set again afterwards. */
void CRaceEffects_DrawView(CRaceEffects *self, RaceView *view)
{
    WriteRotationTranspose(&view->base.view, &self->viewOverlay);
    GfxList *l = BeginCallList();
    WriteDitherAlternating(l);
    CLeaves_Draw(&self->leaves, l);
    CarEffectsDraw(&self->carEffects, &view->base, MODEL_PASS_VIEW, l);
    CParticles_DrawView(&self->particles, &view->base, l);
    CView_Put(&view->base, l);
    WriteDither(l);
    EndCallList();
}

/* @from 0x031d4c */
void CRaceEffects_Stop(CRaceEffects *self)
{
    CLeaves_Free(&self->leaves);
    CParticles_Stop(&self->particles);
    CarEffectsStop(&self->carEffects);
    SkidMarksFree(&self->skidMarks);
}

/* @from 0x031d90 */
Particle *CRaceEffects_EmitExhaust(CRaceEffects *self, int32_t type, const Vec4 *pos, const Vec4 *vel)
{
    return CParticles_EmitExhaust(&self->particles, type, pos, vel);
}

/* @from 0x031dac */
int32_t CRaceEffects_FeedSkidTrack(CRaceEffects *self, int32_t i, int32_t j, const Vec4 *pos, const Vec4 *ofs,
                                   float mark, float alpha)
{
    return SkidTrackFeed(&self->skidMarks.cars[i].t[j], &self->skidMarks.pool, pos, ofs, mark, alpha);
}

/* @from 0x031dfc */
void CRaceEffects_EndSkidTrack(CRaceEffects *self, int32_t i, int32_t j)
{
    SkidTrackEnd(&self->skidMarks.cars[i].t[j], &self->skidMarks.pool);
}

/* @from 0x031e44 */
void CRaceEffects_RaceEffectsNothing(CRaceEffects *self)
{
    (void)self;
}

/* @from 0x031e4c */
Leaf *CRaceEffects_BlowLeaves(CRaceEffects *self, uint8_t *count, const Vec4 *pos, const Vec4 *vel)
{
    return CLeaves_Throw(&self->leaves, pos, vel, count, pos->y - 50000.0f);
}

/* @from 0x031e8c
   The effects' textures, from the race's scene into the race's area. */
void CRaceEffects_LoadTextures(CRaceEffects *self)
{
    static const struct {
        const char *name;
        int id;
    } kTextures[] = {
        { "Spark", 0xa000001 },     { "BackFireTex", 0xa000002 }, { "NitroTex", 0xa000007 },
        { "Blackmark", 0xa000004 }, { "Smoke", 0xa000000 },       { "Leaf", 0xa000003 },
        { "Sunshine", 0xa000005 },
    };

    (void)self;
    for (int i = 0; i < RR_COUNT(kTextures); i++)
        LoadTexturesIntoArea(1, CSequence_FindNamedData(&g_sequence, kTextures[i].name), kTextures[i].id);
}
