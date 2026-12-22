/* A car's paint and the fading of its light trails.
 *
 * The palette file gives each body texture a palette without paint and a mask. Painting adds the mask
 * times the body's colour, in the palette's own pixel format, and every car keeps the result for itself:
 * two cars can share a body and differ in colour. */
#include <stdlib.h>

#include "race/CarPalette.h"
#include "system/TextureManager.h"

/* Room for the painted palettes of one car. The frame being recorded may still point at a car's palettes
   when the car goes, so a block is kept for the next car instead of being given back. */
typedef struct PaintBlock {
    struct PaintBlock *next;
    int32_t count;
    RR_ALIGN(16) GfxPalette pal[];
} PaintBlock;

static PaintBlock *s_freeBlocks;
static uint32_t s_paintVersion;         /* never the same twice, whichever car or block it is */

static GfxPalette *TakePalettes(int count)
{
    PaintBlock **at, *b;

    for (at = &s_freeBlocks; (b = *at); at = &b->next) {
        if (b->count >= count) {
            *at = b->next;
            b->next = NULL;
            return b->pal;
        }
    }
    b = calloc(1, sizeof *b + (size_t)count * sizeof b->pal[0]);
    if (!b)
        return NULL;
    b->count = count;
    return b->pal;
}

static void GiveBackPalettes(GfxPalette *pal)
{
    PaintBlock *b, *f;

    if (!pal)
        return;
    b = (PaintBlock *)((char *)pal - offsetof(PaintBlock, pal));
    for (f = s_freeBlocks; f; f = f->next)
        if (f == b)                     /* a copy of the car has given it back before */
            return;
    b->next = s_freeBlocks;
    s_freeBlocks = b;
}

/* @from 0x026ab0
   Takes a car's palette file: looks up the body texture of every entry and makes room for the painted
   palettes. A car without paint has no file. The textures are looked up each time, since they may have been
   loaded again since the last car that used the file. */
int SetupPalettes(CPalette *p, int area, PalFile *f)
{
    int i;

    (void)area;
    GiveBackPalettes(p->painted);
    p->painted = NULL;
    p->file = f;
    if (!f || f->count <= 0)
        return 1;
    p->painted = TakePalettes(f->count);
    if (!p->painted) {
        p->file = NULL;
        return 0;
    }
    for (i = 0; i < f->count; i++) {
        PalEntry *e = &f->entry[i];
        CInfo *info = FindTextureInfo(e->texId);

        e->tex = info ? info->tex : NULL;
    }
    return 1;
}

/* @from 0x026bc8
   Paints the car: every colour becomes the base colour plus the mask's, its red, green and blue scaled by
   the body colour (0 to 255). */
void PaintBody(CPalette *p, int r, int g, int b)
{
    int i;

    if (!p->file || !p->painted)
        return;
    for (i = 0; i < p->file->count; i++) {
        const PalEntry *e = &p->file->entry[i];
        GfxPalette *out = &p->painted[i];
        uint32_t k;

        for (k = 0; k < e->n && k < 256; k++) {
            uint32_t mask = e->mask[k], c = e->base[k];
            uint32_t cr, cg, cb;

            switch (e->fmt) {
            case PAL_FMT_5650:
                cr = mask & 0x1f;
                cg = mask >> 5 & 0x3f;
                cb = mask >> 11 & 0x1f;
                break;
            case PAL_FMT_5551:
                cr = mask & 0x1f;
                cg = mask >> 5 & 0x1f;
                cb = mask >> 10 & 0x1f;
                break;
            case PAL_FMT_4444:
                cr = mask & 0xf;
                cg = mask >> 4 & 0xf;
                cb = mask >> 8 & 0xf;
                break;
            default:
                cr = mask & 0xff;
                cg = mask >> 8 & 0xff;
                cb = mask >> 16 & 0xff;
                break;
            }
            cr = cr * (uint32_t)r / 255;
            cg = cg * (uint32_t)g / 255;
            cb = cb * (uint32_t)b / 255;
            switch (e->fmt) {
            case PAL_FMT_5650:
                c = (c + (cr | cg << 5 | cb << 11)) & 0xffff;
                break;
            case PAL_FMT_5551:
                c = (c + (cr | cg << 5 | cb << 10)) & 0xffff;
                break;
            case PAL_FMT_4444:
                c = (c + (cr | cg << 4 | cb << 8)) & 0xffff;
                break;
            default:
                c += cr | cg << 8 | cb << 16;
                break;
            }
            out->color[k] = TexColor(e->fmt, c);
        }
        out->version = ++s_paintVersion;
    }
}

/* @from 0x026e5c
   Points every body texture of the car at its painted palette. */
void ApplyPalettes(CPalette *p)
{
    int i;

    if (!p->file || !p->painted)
        return;
    for (i = 0; i < p->file->count; i++) {
        GfxTexture *tex = p->file->entry[i].tex;

        if (tex)
            tex->pal = &p->painted[i];
    }
}

/* @from 0x026ed8
   Lets go of a car's palettes. */
void ReleasePalettes(CPalette *p)
{
    GiveBackPalettes(p->painted);
    p->painted = NULL;
    p->file = NULL;
}

/* @from 0x026efc
   Puts the light trails out: no lamp has a level at any step, and every step ends the trail. */
void ResetLights(LightTable *t)
{
    int i, j;

    if (!t->lamps)
        return;
    for (i = 0; i < CAR_LAMPS; i++) {
        t->done[i] = 1;
        for (j = 0; j < LIGHT_TRAIL_STEPS; j++)
            t->step[j].level[i] = 0;
    }
    for (j = 0; j < LIGHT_TRAIL_STEPS; j++)
        t->step[j].empty = 1;
    t->phase = 0;
}

/* @from 0x026f70
   Fades the trails by one tick: every level drops by 21 and stops at zero. A lamp whose eight levels are
   all zero is marked as done. */
void FadeLights(LightTable *t)
{
    int i, j;

    if (!t->lamps)
        return;
    for (i = 0; i < CAR_LAMPS; i++) {
        t->done[i] = 1;
        for (j = 0; j < LIGHT_TRAIL_STEPS; j++) {
            int16_t *level = &t->step[j].level[i];

            *level = (int16_t)(*level - 21);
            if (*level <= 0)
                *level = 0;
            else
                t->done[i] = 0;
        }
    }
    if (++t->phase >= 2 * LIGHT_TRAIL_STEPS)
        t->phase = 0;
}
