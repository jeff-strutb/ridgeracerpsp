/* The base of the race panel's pieces: its sprites, sliding in at the start of the race, and the pulse
 * of what blinks. */
#include "race/Decoration2D.h"

#include <stdlib.h>

#include "race/Race2DParts.h"
#include "rr/rr_math.h"
#include "sequence/InfoBase.h"

/* @from 0x101998
   Starts the pulse again, at the race's clock when a race runs. */
void ResetBlink(Blink *b)
{
    b->clock = 0;
    b->time = 0;
    b->phase = 0;
    b->slow = 0;
    b->fast = 0;
    if (g_raceInfo && g_raceInfo->clock > 0)
        b->clock = g_raceInfo->clock;
}

/* @from 0x1019cc
   Moves the pulse on by what the race's clock has moved, 50 before the race: sines over 90 and 60 steps of
   50. */
void StepBlink(Blink *b)
{
    int32_t step = 50;
    int32_t n;

    if (g_raceInfo && g_raceInfo->clock > 0) {
        step = g_raceInfo->clock - b->clock;
        b->clock = g_raceInfo->clock;
    }
    b->time += step;
    b->phase += step;
    n = b->phase / 50;
    b->slow = rr_vsin((float)(n % 90) * 0.034906585f * 0.63661975f) * 0.6f + 0.4f;
    b->fast = rr_vsin((float)(n % 60) * 0.10471976f * 0.63661975f) * 0.6f + 0.4f;
}

void C2DDecorationBase_Init(C2DDecorationBase *self)
{
    self->race = NULL;
    self->group = NULL;
    self->on = 0;
    self->state = 0;
    self->start = 0;
}

/* @from 0x101f0c */
void C2DDecorationBase_Fini(C2DDecorationBase *self)
{
    (void)self;
}

/* @from 0x101f1c */
void C2DDecorationBase_Delete(C2DDecorationBase *self)
{
    self->vt->Fini(self);
    free(self);
}

/* @from 0x101f44 */
int32_t C2DDecorationBase_PieceKind(C2DDecorationBase *self)
{
    (void)self;
    return 0;
}

/* @from 0x101f4c */
int32_t C2DDecorationBase_SpriteCount(C2DDecorationBase *self)
{
    (void)self;
    return 0;
}

/* @from 0x101f54 */
int32_t C2DDecorationBase_SpriteHandle(C2DDecorationBase *self, int32_t i)
{
    (void)self;
    (void)i;
    return 0;
}

/* @from 0x101b1c
   Gives the piece its sprites and its race; it waits to slide in. */
int32_t C2DDecorationBase_BindPiece(C2DDecorationBase *self, SwgPlayer *group, C2DList *race)
{
    self->group = group;
    self->race = race;
    C2DDecorationBase_AllocSprites(self);
    self->start = 0;
    self->state = 0;
    return 1;
}

/* @from 0x101b54
   Waits for the overlay's start level to reach 16, then slides the piece in over 120 steps of 50 of the
   panel's clock. 0 while it waits, outside a race and in a replay. */
int32_t C2DDecorationBase_StepPiece(C2DDecorationBase *self)
{
    int32_t t;
    float f;

    if (!g_raceInfo)
        return 0;
    if (C2DList_IsReplay(self->race))
        return 0;
    switch (self->state) {
    case 0:
        if (C2DList_GetStartLevel(self->race) >= 16)
            self->state = 1;
        return 0;
    case 1:
        self->start = self->race->blink.time;
        self->state = 2;
        /* fall through */
    case 2:
        t = (self->race->blink.time - self->start) / 50;
        f = (float)t * 0.008333334f;
        if (t >= 120) {
            self->state = 3;
            f = 1.0f;
        }
        self->vt->SlideIn(self, f);
        return 1;
    default:
        return 1;
    }
}

/* @from 0x101f5c */
void C2DDecorationBase_DrawOverlay(C2DDecorationBase *self)
{
    (void)self;
}

/* @from 0x101f64 */
int32_t *C2DDecorationBase_SpriteSlot(C2DDecorationBase *self, int32_t i)
{
    (void)self;
    (void)i;
    return NULL;
}

/* @from 0x101f6c */
const char *C2DDecorationBase_SpriteSetName(C2DDecorationBase *self)
{
    (void)self;
    return NULL;
}

/* @from 0x101f74 */
void C2DDecorationBase_SlideIn(C2DDecorationBase *self, float t)
{
    (void)self;
    (void)t;
}

/* @from 0x101c70 */
void C2DDecorationBase_ShowAllSprites(C2DDecorationBase *self, uint8_t show)
{
    self->on = show;
    for (int32_t i = 0; i < self->vt->SpriteCount(self); i++)
        SpriteGroupShow(self->group, self->vt->SpriteHandle(self, i), self->on);
}

/* @from 0x101cf4
   Minutes (their last two figures), seconds and milliseconds. */
void C2DDecorationBase_SplitTime(C2DDecorationBase *self, int32_t t, int32_t *min, int32_t *sec, int32_t *ms)
{
    int32_t total = t / 3;
    int32_t s = total / 1000;
    int32_t m = s / 60;

    (void)self;
    *ms = total - s * 1000;
    *sec = s - m * 60;
    *min = m - m / 100 * 100;
}

/* @from 0x101da4
   The corners of a sprite over a rectangle, with the texture from its first texel on. */
void C2DDecorationBase_MakeCorners(C2DDecorationBase *self, SwgCorner c[4], const C2DRect *r)
{
    (void)self;
    c[0] = (SwgCorner){ r->x, r->y, 0, 0 };
    c[1] = (SwgCorner){ r->x + r->w, r->y, r->w, 0 };
    c[2] = (SwgCorner){ r->x, r->y + r->h, 0, r->h };
    c[3] = (SwgCorner){ r->x + r->w, r->y + r->h, r->w, r->h };
}

/* @from 0x101e38
   Finds the sprites of the piece's clip and notes their numbers; 0 when the piece has none. */
int32_t C2DDecorationBase_AllocSprites(C2DDecorationBase *self)
{
    int n = 0;
    int first;

    if (!self->vt->SpriteSetName(self) || !self->vt->SpriteSlot(self, 0))
        return 0;
    first = SpriteGroupAlloc(self->group, self->vt->SpriteSetName(self), &n);
    /* A clip with more sprites than the piece has room for would write behind it. */
    if (n > self->vt->SpriteCount(self))
        n = self->vt->SpriteCount(self);
    for (int32_t i = 0; i < n; i++)
        *self->vt->SpriteSlot(self, i) = first + i;
    return 1;
}

int32_t C2DDecorationBase_GetSpriteAnchor(C2DDecorationBase *self, int32_t i)
{
    return self->vt->SpriteAnchor ? self->vt->SpriteAnchor(self, i) : self->vt->anchor;
}

const void *C2DDecorationBase_GetSpriteOwner(C2DDecorationBase *self, int32_t i)
{
    return i < 32 && self->vt->moving >> i & 1 ? self->vt->SpriteSlot(self, i) : NULL;
}

/* @from 0x107724 0x107830 0x1078bc 0x107948 0x1079d4 0x107a60 0x107aec 0x107bf8 0x107c84 0x107d10
   0x107d9c 0x107e28 0x107eb4 */
int32_t C2DPiece_SpriteHandle(C2DDecorationBase *self, int32_t i)
{
    return *self->vt->SpriteSlot(self, i);
}
