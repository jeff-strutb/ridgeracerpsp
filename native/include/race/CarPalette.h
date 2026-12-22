/* CarPalette.h: a car's paint. The car's palette file holds, for each texture of the body, a palette
 * without paint and a mask that says how much of the body colour each entry takes. Every car keeps
 * painted palettes of its own, since two cars of a race can share a body and differ in colour.
 */
#ifndef RACE_CARPALETTE_H
#define RACE_CARPALETTE_H

#include "race/CarLights.h"
#include "rr/rr_gfx.h"
#include "rr/rr_types.h"

/* The pixel formats of the palettes. The paint is worked out in the palette's own format (a component
   times the colour, divided by 255, with the fraction dropped, added to the base), so the colours stay
   as the disc has them and are widened to 8 bits only once painted. Red is in the low bits. */
enum { PAL_FMT_5650 = 0, PAL_FMT_5551 = 1, PAL_FMT_4444 = 2, PAL_FMT_8888 = 3 };

typedef struct PalEntry {
    uint32_t texId;             /* the body texture it is for, */
    GfxTexture *tex;            /* and that texture, once SetupPalettes looked it up */
    uint32_t n;                 /* colours, at most 256 */
    uint32_t fmt;               /* PAL_FMT_* */
    const uint32_t *base;       /* n colours in the format's own bits, */
    const uint32_t *mask;       /* and n masks */
} PalEntry;

/* The car's "clut" file as converted: the root of a file of kind RR_KIND_PALETTES. (On the disc: a word,
   a byte, a byte whose top bit says it was set up, a halfword count, then count offsets of entries: the
   texture's id, n, fmt, a spare word, n base colours and n mask colours.) */
typedef struct PalFile {
    int32_t count;
    PalEntry *entry;
} PalFile;

typedef struct CPalette {
    PalFile *file;              /* NULL: the car has no paint */
    GfxPalette *painted;        /* file->count of them, this car's own */
} CPalette;
RR_SIZE32(CPalette, 0x8);

/* Takes the file, looks its textures up and makes room for the painted palettes. area says which
   part of texture memory they went to on the PSP. Returns 1. */
int SetupPalettes(CPalette *p, int area, PalFile *f);
void PaintBody(CPalette *p, int r, int g, int b);
/* Points the body's textures at this car's palettes: before the car is drawn. */
void ApplyPalettes(CPalette *p);
void ReleasePalettes(CPalette *p);

#endif
