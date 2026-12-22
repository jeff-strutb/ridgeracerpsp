/* What the race's two overlays share, and the mask that fades the screen. */
#include "race/Race2DBase.h"

#include <stdlib.h>

#include "race/Race2DAvPlayer.h"
#include "race/Race2DNormal.h"
#include "rr/rr_math.h"
#include "system/Graphics.h"
#include "system/GraphicsDraw.h"

/* As the original's static constructors leave them. */
CRace2DAvPlayer g_race2DAvPlayer = { .base = { .vt = &CRace2DAvPlayer_vtbl } };
CRace2DNormal g_race2DNormal = { .base = { .vt = &CRace2DNormal_vtbl } };
CFadeMask g_fadeMask = { .vt = &CFadeMask_vtbl, .color = 0xff000000u, .alpha = 0xff000000u };
CRace2DBase *g_currentOverlay;

const CFadeMaskVtbl CFadeMask_vtbl = { .Fini = CFadeMask_Fini, .Delete = CFadeMask_Delete };

/* @from 0x089438
   Picks the overlay: the race's own, or the one for a replay and a movie. */
void SelectOverlay(int32_t mode)
{
    if (!mode)
        g_currentOverlay = &g_race2DNormal.base;
    else
        g_currentOverlay = &g_race2DAvPlayer.base;
    g_currentOverlay->mode = mode;
}

/* The table is the class's own to set. */
void CRace2DBase_Init(CRace2DBase *self)
{
    self->mode = 0;
    self->startLevel = 0;
    self->panelType = 0;
    self->recordsShown = 0;
    self->panelFile = NULL;
    self->movie = NULL;
    self->fade = NULL;
}

/* @from 0x08977c */
void CRace2DBase_Fini(CRace2DBase *self)
{
    (void)self;
}

/* @from 0x08978c */
void CRace2DBase_Delete(CRace2DBase *self)
{
    self->vt->Fini(self);
    free(self);
}

/* @from 0x089464 */
int32_t CRace2DBase_Begin(CRace2DBase *self, int32_t a, int32_t b)
{
    (void)a;
    (void)b;
    self->fade = &g_fadeMask;
    return 1;
}

/* @from 0x089478 */
void CRace2DBase_ShowPieceKind(CRace2DBase *self, int32_t kind, int32_t on)
{
    C2DList_ShowPieceKind(self->pieceList, kind, (uint8_t)on);
}

/* @from 0x089498
   Black at once, or nothing. */
void CRace2DBase_SetFadeVisible(CRace2DBase *self, bool on)
{
    CFadeMask *f = self->fade;

    f->on = on;
    f->color = 0xff000000u;
    f->alpha = 0;
}

/* @from 0x0894b0
   The mask goes away when the fade is done. */
void CRace2DBase_FadeFromBlack(CRace2DBase *self, int32_t frames)
{
    float n = (float)frames;
    CFadeMask *f = self->fade;

    f->on = 1;
    f->color = 0xff000000u;
    f->hold = 0;
    f->frames = n;
    f->frame = 0;
    f->alpha = 0;
    f->rate = -(1.0f / n) * 255.0f;
}

/* @from 0x089500
   The mask stays. */
void CRace2DBase_FadeToBlack(CRace2DBase *self, int32_t frames)
{
    float n = (float)frames;
    CFadeMask *f = self->fade;

    f->hold = 1;
    f->on = 1;
    f->frames = n;
    f->frame = 0;
    f->color = 0;
    f->alpha = 0;
    f->rate = (1.0f / n) * 255.0f;
}

void CFadeMask_Init(CFadeMask *self)
{
    self->vt = &CFadeMask_vtbl;
    self->on = 0;
    self->hold = 0;
    self->color = 0xff000000u;
    self->frames = 0;
    self->rate = 0;
    self->alpha = 0xff000000u;
    self->frame = 0;
}

/* @from 0x0897b4 */
void CFadeMask_Fini(CFadeMask *self)
{
    (void)self;
}

/* @from 0x0897c4 */
void CFadeMask_Delete(CFadeMask *self)
{
    self->vt->Fini(self);
    free(self);
}

/* @from 0x089548
   A frame counts 50. The alpha of a fade from black counts down from 256 and is added to the opaque
   colour, where it wraps round. */
int32_t CFadeMask_Step(CFadeMask *self)
{
    if (self->frames != 0.0f) {
        if (self->frame < self->frames) {
            float t = self->frame + 50.0f;
            int32_t a = rr_f2i(self->rate * t);

            self->frame = t;
            if (a > 255)
                a = 255;
            self->alpha = (uint32_t)a << 24;
        } else {
            self->frames = 0.0f;
            if (!self->hold) {
                self->color = 0xff000000u;
                self->alpha = 0;
                self->on = 0;
            }
        }
    }
    return 1;
}

/* @from 0x0895cc
   A rectangle of the whole screen reaches the window's edges (DrawRect2D). */
void CFadeMask_Draw(CFadeMask *self)
{
    if (self->on) {
        Pos16 r[2] = { { 0, 0, 0xffff }, { 480, 272, 0xffff } };

        gfx_object(BeginCallList(), NULL, 0);
        DrawRect2D(r, self->color + self->alpha);
        EndCallList();
    }
}
