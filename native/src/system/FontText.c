/* FontText.c: text in the race's bitmap font: which glyph a character is, how wide a text is, and drawing it
 * glyph by glyph as textured rectangles. */
#include "system/FontText.h"
#include "system/GraphicsDraw.h"

/* @from 0x07ac1c */
void ResetStyle(TextStyle *t)
{
    t->textures = NULL;
    t->set = 0;
    t->sx = 1.0f;
    t->sy = 1.0f;
}

/* @from 0x07ac38 */
void SetTextures(TextStyle *t, TexFile **v)
{
    t->textures = v;
}

/* @from 0x07ac40 */
void SelectFirstGlyphSet(TextStyle *t)
{
    t->set = 0;
}

/* Glyph i of the style's set; NULL past the end of the table. */
static const Glyph *glyph_at(const TextStyle *t, int i)
{
    i += t->set;
    return i >= 0 && i < GLYPH_COUNT ? &g_glyphTable[i] : NULL;
}

static const Glyph *alphanumeric_glyph(const TextStyle *t, uint8_t c)
{
    if ((uint8_t)(c - '0') < 10)
        return glyph_at(t, c - '0');
    if ((uint8_t)(c - 'A') < 26)
        return glyph_at(t, c - 'A' + 10);
    if ((uint8_t)(c - 'a') < 26)
        return glyph_at(t, c - 'a' + 36);
    return NULL;
}

/* The character at s[*i], which may take the next byte with it: 0x83 before a katakana, 0x81 before the long
   vowel mark. */
static const Glyph *ascii_glyph(const TextStyle *t, const char *s, size_t *i)
{
    uint8_t c = (uint8_t)s[*i];

    if (c == 0x83) {
        ++*i;
        return s[*i] ? glyph_at(t, (uint8_t)s[*i] - 2) : NULL;
    }
    if (c == 0x81) {
        ++*i;
        return glyph_at(t, 149);
    }
    return alphanumeric_glyph(t, c);
}

/* The larger set: letters with accents, punctuation and symbols too, a byte each. */
static const Glyph *kana_glyph(const TextStyle *t, uint8_t c)
{
    if ((uint8_t)(c - '0') < 10 || (uint8_t)(c - 'A') < 26 || (uint8_t)(c - 'a') < 26)
        return alphanumeric_glyph(t, c);
    if ((uint8_t)(c - 0xc0) < 32)
        return glyph_at(t, c - 0xc0 + 62);
    if (c == 0x80)
        return glyph_at(t, 94);
    if (c >= 0xe0)
        return glyph_at(t, c - 0xe0 + 95);
    if (c == 0x81)
        return glyph_at(t, 127);
    if ((uint8_t)(c - '!') < 15)
        return glyph_at(t, c - '!' + 128);
    if ((uint8_t)(c - ':') < 7)
        return glyph_at(t, c - ':' + 143);
    if ((uint8_t)(c - '[') < 6)
        return glyph_at(t, c - '[' + 150);
    if ((uint8_t)(c - '{') < 4)
        return glyph_at(t, c - '{' + 156);
    if ((uint8_t)(c - 0xa1) < 3)
        return glyph_at(t, c - 0xa1 + 160);
    switch (c) {
    case 0xa5: return glyph_at(t, 163);
    case 0xb1: return glyph_at(t, 164);
    case 0xb2: return glyph_at(t, 165);
    case 0xb7: return glyph_at(t, 166);
    case 0xbf: return glyph_at(t, 167);
    case 0x82: return glyph_at(t, 168);
    default: return NULL;
    }
}

/* A string of glyph numbers: ends at 0, at most n long. */
static uint32_t codes_length(uint32_t n, const char *s)
{
    uint32_t len = 0;

    while (len < n && s[len] != 0)
        len++;
    return len;
}

/* @from 0x07ac48 */
int StringToGlyphs(TextStyle *t, const char *s, Glyph *out)
{
    int n = 0;

    for (; *s; s++) {
        const Glyph *g = kana_glyph(t, (uint8_t)*s);

        if (g)
            out[n++] = *g;
    }
    return n;
}

/* @from 0x07ba68 */
int GetAsciiWidth(TextStyle *t, const char *s)
{
    size_t len = strlen(s);
    int w = 0;

    for (size_t i = 0; i < len; i++) {
        const Glyph *g = ascii_glyph(t, s, &i);

        if (g)
            w += g->width;
    }
    return w;
}

/* @from 0x07bbcc */
int GetKanaWidth(TextStyle *t, const char *s)
{
    int w = 0;

    for (; *s; s++) {
        const Glyph *g = kana_glyph(t, (uint8_t)*s);

        if (g)
            w += g->width;
        else if (*s == ' ')
            w += 9;
    }
    return w;
}

/* @from 0x07bf78 */
int GetCodesWidth(TextStyle *t, uint32_t n, const char *s)
{
    uint32_t len = codes_length(n, s);
    int w = 0;

    for (uint32_t i = 0; i < len; i++) {
        uint8_t c = (uint8_t)s[i];
        const Glyph *g = c != 0xff ? glyph_at(t, c) : NULL;

        if (c == 0xff)
            w += 16;
        else if (g)
            w += g->width;
    }
    return w;
}

/* Where a text of a width begins. */
static int aligned_x(int x, int align, int width)
{
    if (align == 2)
        return x - width;
    if (align == 3)
        return x - rr_f2i((float)width * 0.5f);
    return x;
}

typedef struct TextColor {
    float r, g, b, a;
} TextColor;

/* A glyph with its top left corner at x, y. */
static void draw_glyph(TextStyle *t, const Glyph *g, int x, int y, TextColor c)
{
    DrawTexturedRect(t, x, y, -1, g->u, g->v, x + rr_f2i((float)g->width * t->sx),
                     y + rr_f2i((float)g->height * t->sy), -1, g->u + g->width, g->v + g->height,
                     t->textures[g->page], c.r, c.g, c.b, c.a);
}

/* The same in the middle of a cell of a width. */
static void draw_glyph_in_cell(TextStyle *t, const Glyph *g, int x, int y, int cell, TextColor c)
{
    float w = (float)g->width * t->sx;

    draw_glyph(t, g, x + rr_f2i(((float)cell - w) * 0.5f), y, c);
}

/* @from 0x07b018
   Each glyph's own width; a space is 5 wide. */
int DrawKanaProportionalNoAlign(TextStyle *t, int x, int y, int align, const char *s,
                                float r, float g, float b, float a)
{
    TextColor color = { r, g, b, a };

    (void)align;
    if (!t->textures || !*s)
        return 0;
    for (; *s; s++) {
        const Glyph *gl = kana_glyph(t, (uint8_t)*s);

        if (gl) {
            draw_glyph(t, gl, x, y, color);
            x += rr_f2i((float)gl->width * t->sx);
        } else if (*s == ' ') {
            x += 5;
        }
    }
    return 1;
}

/* @from 0x07b4c8
   A fixed pitch, but the punctuation from '!' to '/' keeps its own width and a space takes half the
   pitch. */
int DrawKanaPitchTightPunct(TextStyle *t, int x, int y, int pitch, float r, float g, float b, float a,
                            int align, const char *s)
{
    TextColor color = { r, g, b, a };

    if (!t->textures || !*s)
        return 0;
    x = aligned_x(x, align, rr_f2i((float)((uint32_t)pitch * (uint32_t)strlen(s)) * t->sx));
    for (; *s; s++) {
        uint8_t c = (uint8_t)*s;
        const Glyph *gl = kana_glyph(t, c);

        if (gl) {
            int advance = (uint8_t)(c - '!') < 15 ? gl->width : pitch;

            draw_glyph(t, gl, x, y, color);
            x += rr_f2i((float)advance * t->sx);
        } else if (c == ' ') {
            x += rr_f2i((float)pitch * 0.5f * t->sx);
        }
    }
    return 1;
}

/* @from 0x07c03c */
int DrawAsciiPitch(TextStyle *t, int x, int y, int pitch, float r, float g, float b, float a,
                   int align, const char *s)
{
    TextColor color = { r, g, b, a };
    size_t len;

    if (!t->textures || !*s)
        return 0;
    len = strlen(s);
    x = aligned_x(x, align, pitch * (int)len);
    for (size_t i = 0; i < len; i++) {
        const Glyph *gl = ascii_glyph(t, s, &i);

        if (gl) {
            draw_glyph_in_cell(t, gl, x, y, pitch, color);
            x += pitch;
        }
    }
    return 1;
}

/* @from 0x07c344
   Draws only digits and letters, though GetAsciiWidth counts the two-byte characters too. */
int DrawAsciiProportional(TextStyle *t, int x, int y, float r, float g, float b, float a,
                          int align, const char *s)
{
    TextColor color = { r, g, b, a };

    if (!t->textures || !*s)
        return 0;
    x = aligned_x(x, align, rr_f2i((float)GetAsciiWidth(t, s) * t->sx));
    for (; *s; s++) {
        const Glyph *gl = alphanumeric_glyph(t, (uint8_t)*s);

        if (gl) {
            draw_glyph(t, gl, x, y, color);
            x += rr_f2i((float)gl->width * t->sx);
        }
    }
    return 1;
}

/* @from 0x07c610 */
int DrawKanaPitch(TextStyle *t, int x, int y, int pitch, float r, float g, float b, float a,
                  int align, const char *s)
{
    TextColor color = { r, g, b, a };

    if (!t->textures || !*s)
        return 0;
    x = aligned_x(x, align, pitch * (int)strlen(s));
    for (; *s; s++) {
        const Glyph *gl = kana_glyph(t, (uint8_t)*s);

        if (gl)
            draw_glyph_in_cell(t, gl, x, y, pitch, color);
        if (gl || *s == ' ')
            x += pitch;
    }
    return 1;
}

/* @from 0x07cb24 */
int DrawKanaProportional(TextStyle *t, int x, int y, float r, float g, float b, float a,
                         int align, const char *s)
{
    TextColor color = { r, g, b, a };

    if (!t->textures || !*s)
        return 0;
    x = aligned_x(x, align, rr_f2i((float)GetKanaWidth(t, s) * t->sx));
    for (; *s; s++) {
        const Glyph *gl = kana_glyph(t, (uint8_t)*s);

        if (gl) {
            draw_glyph(t, gl, x, y, color);
            x += rr_f2i((float)gl->width * t->sx);
        } else if (*s == ' ') {
            x += 9;
        }
    }
    return 1;
}

/* @from 0x07d060
   255 is an empty cell. */
int DrawCodesPitch(TextStyle *t, int x, int y, int pitch, float r, float g, float b, float a,
                   int align, uint32_t n, const char *s)
{
    TextColor color = { r, g, b, a };
    uint32_t len;

    if (!t->textures)
        return 0;
    len = codes_length(n, s);
    if (len == 0)
        return 0;
    x = aligned_x(x, align, pitch * (int)len);
    for (uint32_t i = 0; i < len; i++) {
        uint8_t c = (uint8_t)s[i];
        const Glyph *gl = c != 0xff ? glyph_at(t, c) : NULL;

        if (gl)
            draw_glyph_in_cell(t, gl, x, y, pitch, color);
        if (gl || c == 0xff)
            x += pitch;
    }
    return 1;
}

/* @from 0x07d2d8
   255 is a space, 16 wide. */
int DrawCodesProportional(TextStyle *t, int x, int y, float r, float g, float b, float a,
                          int align, uint32_t n, const char *s)
{
    TextColor color = { r, g, b, a };
    uint32_t len;

    if (!t->textures)
        return 0;
    len = codes_length(n, s);
    if (len == 0)
        return 0;
    x = aligned_x(x, align, rr_f2i((float)GetCodesWidth(t, n, s) * t->sx));
    for (uint32_t i = 0; i < len; i++) {
        uint8_t c = (uint8_t)s[i];
        const Glyph *gl = c != 0xff ? glyph_at(t, c) : NULL;

        if (gl) {
            draw_glyph(t, gl, x, y, color);
            x += rr_f2i((float)gl->width * t->sx);
        } else if (c == 0xff) {
            x += 16;
        }
    }
    return 1;
}

static uint32_t color_byte(float f)
{
    return (uint32_t)rr_f2i(f * 255.0f) & 0xff;
}

/* @from 0x07d574 */
int DrawTexturedRect(TextStyle *t, int x0, int y0, int z0, int u0, int v0,
                     int x1, int y1, int z1, int u1, int v1, TexFile *tex,
                     float r, float g, float b, float a)
{
    Pos16 p[2] = { { (uint16_t)x0, (uint16_t)y0, (uint16_t)z0 }, { (uint16_t)x1, (uint16_t)y1, (uint16_t)z1 } };
    UV16 uv[2] = { { (uint16_t)u0, (uint16_t)v0 }, { (uint16_t)u1, (uint16_t)v1 } };

    (void)t;
    SendTextureToGe(tex, 0);
    DrawTexturedRect2D(p, uv, GFX_RGBA(color_byte(r), color_byte(g), color_byte(b), color_byte(a)));
    return 1;
}
