/* conv_tex.c: textures. On the disc the pixels are swizzled: a picture is stored as blocks of 16
   bytes by 8 rows, its rows filled up to whole blocks, and each smaller mip level follows. Here every
   level is laid out in plain rows and filled up to a power of two, which is the size the game's
   coordinates count in. */
#include "conv.h"
#include "race/CarPalette.h"
#include "system/TextureManager.h"

GfxColor conv_color(int format, const uint8_t *p, int i)
{
    uint32_t v;
    if (format == 3)
        return rrc_u32(p + 4 * i);
    v = rrc_u16(p + 2 * i);
    switch (format) {
    case 0: {
        uint32_t r = v & 31, g = (v >> 5) & 63, b = v >> 11;
        return GFX_RGBA(r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2, 255);
    }
    case 1: {
        uint32_t r = v & 31, g = (v >> 5) & 31, b = (v >> 10) & 31;
        return GFX_RGBA(r << 3 | r >> 2, g << 3 | g >> 2, b << 3 | b >> 2, v >> 15 ? 255 : 0);
    }
    default:
        return GFX_RGBA((v & 15) * 17, ((v >> 4) & 15) * 17, ((v >> 8) & 15) * 17, (v >> 12) * 17);
    }
}

/* The smallest power of two that holds n. */
static int power_of_two(int n)
{
    int p = 1;
    while (p < n)
        p *= 2;
    return p;
}

void conv_texture(RrConv *c, const RrcFile *in, uint32_t offset, GfxTexture *out)
{
    static const int bits_of[6] = { 16, 16, 16, 32, 4, 8 };
    DiscTexture h;
    int bits, per_block, w, height, tw, th, levels, indexed, merged, painted = 0;
    uint64_t at;
    GfxColor colors[256 * GFX_MAX_LEVELS];
    int ncolors = 0;

    memcpy(&h, conv_at(c, in, offset, sizeof h), sizeof h);
    memset(out, 0, sizeof *out);
    out->id = h.id;
    if (h.format > 5 || h.paletteFormat > 3 || h.levels >= GFX_MAX_LEVELS || !h.width || !h.height || !h.image)
        rrc_fail(c, "texture 0x%x: format %d, %d x %d, %d levels", h.id, h.format, h.width, h.height, h.levels);
    levels = h.levels + 1;
    indexed = h.format >= 4;
    if (indexed) {
        int step = h.format == 4 ? 16 : 256, parts = h.levelPalettes ? levels : 1;
        const uint8_t *p;
        ncolors = h.ncolors;
        if (!h.palette || ncolors == 0 || ncolors > step * parts)
            rrc_fail(c, "texture 0x%x has %d colours", h.id, ncolors);
        memset(colors, 0, sizeof colors);
        /* A car body's own palette is left out: the file ends where it would begin. The texture is
           shown with the car's painted palette instead (race/CarPalette.h). */
        painted = (uint64_t)offset + h.palette == in->size;
        p = painted ? NULL : conv_at(c, in, (uint64_t)offset + h.palette,
                                     (uint64_t)ncolors * (h.paletteFormat == 3 ? 4 : 2));
        for (int i = 0; i < ncolors && !painted; i++)
            colors[i] = conv_color(h.paletteFormat, p, i);
    }
    /* Levels with palettes of their own share one palette when it holds them all: a level's indices
       then count from its part. When it does not, the picture becomes plain colours. */
    merged = indexed && ncolors <= 256;
    out->format = merged ? GFX_TEX_IDX8 : GFX_TEX_RGBA8;
    out->levels = (uint8_t)levels;
    out->opaque = !painted;
    if (merged) {
        GfxPalette *pal = RRC_NEW(c, GfxPalette);
        memcpy(pal->color, colors, sizeof pal->color);
        out->npalettes = 1;
        RRC_SET(c, out->pal, pal);
    }

    bits = bits_of[h.format];
    per_block = 128 / bits;                     /* texels in a block's row */
    w = h.width;
    height = h.height;
    tw = power_of_two(w);
    th = power_of_two(height);
    out->w = (uint16_t)tw;
    out->h = (uint16_t)th;
    at = (uint64_t)offset + h.image;
    for (int l = 0; l < levels; l++) {
        int across = (w + per_block - 1) / per_block, down = (height + 7) / 8;
        int base = 0;
        const uint8_t *p = conv_at(c, in, at, (uint64_t)across * (uint64_t)down * 128);
        size_t texel = merged ? 1 : 4;
        uint8_t *q;
        if (h.levelPalettes && indexed)
            base = l * (h.format == 4 ? 16 : 256);
        q = rrc_alloc(c, (size_t)tw * (size_t)th * texel, 4);
        RRC_SET(c, out->pixels[l], q);
        for (int y = 0; y < th; y++) {
            int sy = y < height ? y : height - 1;           /* the filling repeats the edge */
            for (int x = 0; x < tw; x++) {
                int sx = x < w ? x : w - 1;
                const uint8_t *row;
                GfxColor color;
                int index = 0;
                row = p + ((sy / 8) * across + sx / per_block) * 128 + (sy & 7) * 16;
                if (indexed) {
                    int k = sx % per_block;
                    index = h.format == 4 ? (row[k / 2] >> (k & 1) * 4) & 15 : row[k];
                    index += base;
                    color = colors[index];
                } else {
                    color = conv_color(h.format, row, sx % per_block);
                }
                if (color >> 24 != 255)
                    out->opaque = 0;
                if (merged)
                    q[y * tw + x] = (uint8_t)index;
                else
                    memcpy(q + (y * tw + x) * 4, &color, 4);
            }
        }
        at += (uint64_t)across * (uint64_t)down * 128;
        w /= 2;
        height /= 2;
        tw /= 2;
        th /= 2;
        if (l + 1 < levels && (w == 0 || height == 0))
            rrc_fail(c, "texture 0x%x has too many levels", h.id);
    }
    if (merged && out->opaque)
        for (int i = 0; i < ncolors; i++)
            if (colors[i] >> 24 != 255)
                out->opaque = 0;
}

/* ---- texture files ---- */

static int texture_count(RrConv *c, const RrcFile *in)
{
    DiscTexFile h;
    memcpy(&h, conv_at(c, in, 0, sizeof h), sizeof h);
    if (memcmp(h.tag, ".RTS", 4) != 0)
        rrc_fail(c, "not a texture file");
    conv_at(c, in, sizeof h, (uint64_t)h.count * sizeof(DiscTexture));
    return h.count;
}

static void textures(RrConv *c, const RrcFile *in, GfxTexture *out)
{
    int n = texture_count(c, in);
    for (int i = 0; i < n; i++)
        conv_texture(c, in, (uint32_t)(sizeof(DiscTexFile) + (size_t)i * sizeof(DiscTexture)), &out[i]);
}

static TexFile *texture_file(RrConv *c, const RrcFile *in)
{
    TexFile *f = RRC_NEW(c, TexFile);
    f->count = texture_count(c, in);
    RRC_SET(c, f->tex, RRC_ARRAY(c, GfxTexture, f->count));
    textures(c, in, f->tex);
    return f;
}

/* TexVram and TexMem: a pack of texture files, as one file. */
static TexFile *texture_pack(RrConv *c, const RrcFile *in)
{
    TexFile *f = RRC_NEW(c, TexFile);
    int n = conv_pack_count(c, in), at = 0;
    for (int i = 0; i < n; i++) {
        RrcFile e = conv_pack_entry(c, in, i);
        f->count += texture_count(c, &e);
    }
    RRC_SET(c, f->tex, RRC_ARRAY(c, GfxTexture, f->count));
    for (int i = 0; i < n; i++) {
        RrcFile e = conv_pack_entry(c, in, i);
        textures(c, &e, f->tex + at);
        at += texture_count(c, &e);
    }
    return f;
}

/* SwgTex and TextTex: "PACK", a count, then from the next multiple of 16 less the odd entry (8 when the
   count is odd, 16 when even) an offset and a slot each. */
static TexPack *movie_textures(RrConv *c, const RrcFile *in)
{
    TexPack *f = RRC_NEW(c, TexPack);
    uint32_t n = rrc_u32(conv_at(c, in, 4, 4)), table = n & 1 ? 8 : 16;

    conv_at(c, in, table, (uint64_t)n * 8);
    f->count = (int32_t)n;
    RRC_SET(c, f->entry, RRC_ARRAY(c, TexPackEntry, n));
    for (uint32_t i = 0; i < n; i++) {
        const uint8_t *e = conv_at(c, in, table + (uint64_t)i * 8, 8);
        uint32_t at = rrc_u32(e);
        RrcFile part;
        if (at > in->size)
            rrc_fail(c, "a texture file at 0x%x", at);
        part = conv_sub(c, in, at, in->size - at);
        f->entry[i].slot = rrc_s32(e + 4);
        TexFile *file = texture_file(c, &part);
        if (file->count > 0)
            conv_lettering(c, in, f, f->entry[i].slot, &file->tex[0]);
        RRC_SET(c, f->entry[i].file, file);
    }
    return f;
}

void *rrc_conv_textures(RrConv *c, const RrcFile *in)
{
    if (in->size >= 4 && memcmp(in->data, ".RTS", 4) == 0)
        return texture_file(c, in);
    if (in->size >= 4 && memcmp(in->data, "PACK", 4) == 0)
        return movie_textures(c, in);
    return texture_pack(c, in);
}

/* ---- car paint: the Clut files (.RCS) ---- */

void *rrc_conv_palettes(RrConv *c, const RrcFile *in)
{
    PalFile *f = RRC_NEW(c, PalFile);
    DiscPaletteFile h;
    int n;

    memcpy(&h, conv_at(c, in, 0, sizeof h), sizeof h);
    n = h.count;
    f->count = n;
    RRC_SET(c, f->entry, RRC_ARRAY(c, PalEntry, n));
    for (int i = 0; i < n; i++) {
        PalEntry *e = &f->entry[i];
        uint32_t at = rrc_u32(conv_at(c, in, sizeof h + 4 * (uint64_t)i, 4)), size, *colors;
        DiscPalette d;
        const uint8_t *p;
        memcpy(&d, conv_at(c, in, at, sizeof d), sizeof d);
        e->texId = d.texture;
        e->n = d.n;
        e->fmt = d.format;
        if (e->n > 256 || e->fmt > PAL_FMT_8888)
            rrc_fail(c, "a palette of %u colours in format %u", e->n, e->fmt);
        size = e->fmt == PAL_FMT_8888 ? 4 : 2;
        p = conv_at(c, in, (uint64_t)at + sizeof d, (uint64_t)e->n * 2 * size);
        colors = RRC_ARRAY(c, uint32_t, e->n * 2);
        for (uint32_t k = 0; k < e->n * 2; k++)
            colors[k] = size == 4 ? rrc_u32(p + 4 * k) : rrc_u16(p + 2 * k);
        RRC_SET(c, e->base, colors);
        RRC_SET(c, e->mask, colors + e->n);
    }
    return f;
}
