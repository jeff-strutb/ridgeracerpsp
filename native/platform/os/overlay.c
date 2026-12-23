/* overlay.c: draws the system's dialogs over the game's picture, in the game's 480 x 272 screen,
 * which lies in the middle of a window of any shape.
 *
 * The built-in font is a small dot-matrix one, kept here as its dots. When it is first needed the
 * dots are enlarged eight times with their corners rounded and softened, into one texture, so the
 * text stays smooth at the window's resolution. The game can put its own font in its place. */
#include <math.h>
#include <stdlib.h>

#include "os/os_int.h"
#include "rr/rr_view.h"

/* ---- the dots: five columns per character, the lowest bit on top, bit 7 below the line ---- */
static const uint8_t k_ascii[95][5] = {
    { 0x00,0x00,0x00,0x00,0x00 }, { 0x00,0x00,0x5F,0x00,0x00 }, { 0x00,0x07,0x00,0x07,0x00 }, { 0x14,0x7F,0x14,0x7F,0x14 },
    { 0x24,0x2A,0x7F,0x2A,0x12 }, { 0x23,0x13,0x08,0x64,0x62 }, { 0x36,0x49,0x56,0x20,0x50 }, { 0x00,0x00,0x07,0x00,0x00 },
    { 0x00,0x1C,0x22,0x41,0x00 }, { 0x00,0x41,0x22,0x1C,0x00 }, { 0x2A,0x1C,0x7F,0x1C,0x2A }, { 0x08,0x08,0x3E,0x08,0x08 },
    { 0x00,0x80,0x60,0x00,0x00 }, { 0x08,0x08,0x08,0x08,0x08 }, { 0x00,0x60,0x60,0x00,0x00 }, { 0x20,0x10,0x08,0x04,0x02 },
    { 0x3E,0x51,0x49,0x45,0x3E }, { 0x00,0x42,0x7F,0x40,0x00 }, { 0x72,0x49,0x49,0x49,0x46 }, { 0x21,0x41,0x49,0x4D,0x33 },
    { 0x18,0x14,0x12,0x7F,0x10 }, { 0x27,0x45,0x45,0x45,0x39 }, { 0x3C,0x4A,0x49,0x49,0x31 }, { 0x41,0x21,0x11,0x09,0x07 },
    { 0x36,0x49,0x49,0x49,0x36 }, { 0x46,0x49,0x49,0x29,0x1E }, { 0x00,0x36,0x36,0x00,0x00 }, { 0x00,0x80,0x68,0x00,0x00 },
    { 0x00,0x08,0x14,0x22,0x41 }, { 0x14,0x14,0x14,0x14,0x14 }, { 0x41,0x22,0x14,0x08,0x00 }, { 0x02,0x01,0x59,0x09,0x06 },
    { 0x3E,0x41,0x5D,0x59,0x4E }, { 0x7C,0x12,0x11,0x12,0x7C }, { 0x7F,0x49,0x49,0x49,0x36 }, { 0x3E,0x41,0x41,0x41,0x22 },
    { 0x7F,0x41,0x41,0x41,0x3E }, { 0x7F,0x49,0x49,0x49,0x41 }, { 0x7F,0x09,0x09,0x09,0x01 }, { 0x3E,0x41,0x41,0x51,0x73 },
    { 0x7F,0x08,0x08,0x08,0x7F }, { 0x00,0x41,0x7F,0x41,0x00 }, { 0x20,0x40,0x41,0x3F,0x01 }, { 0x7F,0x08,0x14,0x22,0x41 },
    { 0x7F,0x40,0x40,0x40,0x40 }, { 0x7F,0x02,0x1C,0x02,0x7F }, { 0x7F,0x04,0x08,0x10,0x7F }, { 0x3E,0x41,0x41,0x41,0x3E },
    { 0x7F,0x09,0x09,0x09,0x06 }, { 0x3E,0x41,0x51,0x21,0x5E }, { 0x7F,0x09,0x19,0x29,0x46 }, { 0x26,0x49,0x49,0x49,0x32 },
    { 0x01,0x01,0x7F,0x01,0x01 }, { 0x3F,0x40,0x40,0x40,0x3F }, { 0x1F,0x20,0x40,0x20,0x1F }, { 0x3F,0x40,0x38,0x40,0x3F },
    { 0x63,0x14,0x08,0x14,0x63 }, { 0x03,0x04,0x78,0x04,0x03 }, { 0x61,0x51,0x49,0x45,0x43 }, { 0x00,0x7F,0x41,0x41,0x00 },
    { 0x02,0x04,0x08,0x10,0x20 }, { 0x00,0x41,0x41,0x7F,0x00 }, { 0x04,0x02,0x01,0x02,0x04 }, { 0x80,0x80,0x80,0x80,0x80 },
    { 0x00,0x01,0x02,0x04,0x00 }, { 0x20,0x54,0x54,0x54,0x78 }, { 0x7F,0x48,0x44,0x44,0x38 }, { 0x38,0x44,0x44,0x44,0x28 },
    { 0x38,0x44,0x44,0x48,0x7F }, { 0x38,0x54,0x54,0x54,0x18 }, { 0x00,0x08,0x7E,0x09,0x02 }, { 0x18,0xA4,0xA4,0xA4,0x7C },
    { 0x7F,0x08,0x04,0x04,0x78 }, { 0x00,0x44,0x7D,0x40,0x00 }, { 0x40,0x80,0x84,0x7D,0x00 }, { 0x7F,0x10,0x28,0x44,0x00 },
    { 0x00,0x41,0x7F,0x40,0x00 }, { 0x7C,0x04,0x78,0x04,0x78 }, { 0x7C,0x08,0x04,0x04,0x78 }, { 0x38,0x44,0x44,0x44,0x38 },
    { 0xFC,0x24,0x24,0x24,0x18 }, { 0x18,0x24,0x24,0x24,0xFC }, { 0x7C,0x08,0x04,0x04,0x08 }, { 0x48,0x54,0x54,0x54,0x24 },
    { 0x04,0x3F,0x44,0x40,0x20 }, { 0x3C,0x40,0x40,0x20,0x7C }, { 0x1C,0x20,0x40,0x20,0x1C }, { 0x3C,0x40,0x30,0x40,0x3C },
    { 0x44,0x28,0x10,0x28,0x44 }, { 0x1C,0xA0,0xA0,0xA0,0x7C }, { 0x44,0x64,0x54,0x4C,0x44 }, { 0x00,0x08,0x36,0x41,0x00 },
    { 0x00,0x00,0x7F,0x00,0x00 }, { 0x00,0x41,0x36,0x08,0x00 }, { 0x08,0x04,0x08,0x10,0x08 },
};

/* characters with dots of their own beyond ASCII */
static const struct { uint16_t ch; uint8_t col[5]; } k_extra[] = {
    { 0xA0, { 0 } }, { 0xA1, { 0x00,0x00,0x7D,0x00,0x00 } }, { 0xBF, { 0x30,0x48,0x4D,0x40,0x20 } },
    { 0xAB, { 0x08,0x14,0x08,0x14,0x00 } }, { 0xBB, { 0x14,0x08,0x14,0x08,0x00 } }, { 0xB0, { 0x02,0x05,0x02,0x00,0x00 } },
    { 0xAA, { 0x02,0x15,0x17,0x00,0x00 } }, { 0xBA, { 0x02,0x15,0x12,0x00,0x00 } }, { 0xB7, { 0x00,0x18,0x18,0x00,0x00 } },
    { 0xA9, { 0x3E,0x49,0x55,0x55,0x3E } }, { 0xC6, { 0x7E,0x09,0x7F,0x49,0x49 } }, { 0xE6, { 0x34,0x54,0x38,0x54,0x58 } },
    { 0xD0, { 0x08,0x7F,0x49,0x41,0x3E } }, { 0xF0, { 0x30,0x4A,0x4C,0x4A,0x3C } }, { 0xD7, { 0x00,0x28,0x10,0x28,0x00 } },
    { 0xF7, { 0x08,0x08,0x2A,0x08,0x08 } }, { 0xD8, { 0x5E,0x31,0x49,0x46,0x3D } }, { 0xF8, { 0x58,0x24,0x54,0x48,0x34 } },
    { 0xDE, { 0x7F,0x22,0x22,0x22,0x1C } }, { 0xFE, { 0xFF,0x24,0x24,0x24,0x18 } }, { 0xDF, { 0x7E,0x01,0x49,0x4E,0x30 } },
    { 0x131, { 0x00,0x44,0x7C,0x40,0x00 } }, { 0x2019, { 0x00,0x04,0x03,0x00,0x00 } }, { 0x2026, { 0x40,0x00,0x40,0x00,0x40 } },
    { 0x2190, { 0x08,0x1C,0x2A,0x08,0x08 } }, { 0x2191, { 0x04,0x02,0x7F,0x02,0x04 } }, { 0x2192, { 0x08,0x08,0x2A,0x1C,0x08 } },
    { 0x2193, { 0x10,0x20,0x7F,0x20,0x10 } }, { 0xE000, { 0x63,0x14,0x08,0x14,0x63 } }, { 0xE001, { 0x3E,0x41,0x41,0x41,0x3E } },
    { 0xE002, { 0x7F,0x41,0x41,0x41,0x7F } }, { 0xE003, { 0x60,0x5C,0x43,0x5C,0x60 } },
};

/* a letter and a mark on it: U+00C0 .. U+00FF */
enum { M_NONE, M_GRAVE, M_ACUTE, M_CIRC, M_TILDE, M_DIAER, M_RING, M_CEDIL };
static const char k_base[65] = "AAAAAA CEEEEIIII NOOOOO  UUUUY  aaaaaa ceeeeiiii nooooo  uuuuy y";
static const char k_mark[65] = "1234560712351235041234500123520012345607123512350412345001235205";
static const uint8_t k_marks[8][3] = {  /* rows of three dots */
    { 0, 0, 0 }, { 1, 2, 0 }, { 4, 2, 0 }, { 2, 5, 0 }, { 6, 3, 0 }, { 0, 5, 0 }, { 2, 5, 2 }, { 2, 3, 0 }
};

/* ---- the texture ---- */
enum { GW = 7, GH = 14, UP = 8, CW = GW * UP, CH = GH * UP, TW = 2048, TH = 1024, PERROW = TW / CW,
       NGLYPH = 95 + 64 + 40, LEVELS = 4 };
/* a character's cell: a margin, the marks of capitals, seven rows of dots from TOP on, one below
   the line, one more for cedillas, a margin */
enum { TOP = 4 };

static uint8_t *s_tex_px[LEVELS];
static GfxPalette s_pal;
static GfxTexture s_tex;
static int s_ready;
static uint8_t s_left[NGLYPH], s_wide[NGLYPH];
static OsFont s_font;

static int glyph_of(uint32_t c)
{
    int i;
    if (c >= 32 && c < 127)
        return (int)c - 32;
    if (c >= 0xC0 && c <= 0xFF && k_base[c - 0xC0] != ' ')
        return 95 + (int)(c - 0xC0);
    for (i = 0; i < RR_COUNT(k_extra); i++)
        if (k_extra[i].ch == c)
            return 95 + 64 + i;
    return '?' - 32;
}

static void put_mark(uint8_t g[GH][GW], int mark, int lower)
{
    int y, i, top = mark == M_CEDIL ? TOP + 7 : lower ? TOP - 1 : TOP - 3;
    for (y = 0; y < 3; y++)
        for (i = 0; i < 3; i++)
            if (k_marks[mark][y] >> i & 1)
                g[top + y][2 + i] = 1;
}

static void dots(uint8_t g[GH][GW], const uint8_t col[5])
{
    int x, y;
    memset(g, 0, (size_t)GH * GW);
    for (x = 0; x < 5; x++)
        for (y = 0; y < 8; y++)
            g[TOP + y][1 + x] = col[x] >> y & 1;
}

/* twice the size, corners rounded (the Scale2x rule) */
static void twice(const uint8_t *in, int w, int h, uint8_t *out)
{
    int x, y;
    for (y = 0; y < h; y++)
        for (x = 0; x < w; x++) {
            int e = in[y * w + x], b = y ? in[(y - 1) * w + x] : 0, d = x ? in[y * w + x - 1] : 0;
            int f = x < w - 1 ? in[y * w + x + 1] : 0, n = y < h - 1 ? in[(y + 1) * w + x] : 0;
            uint8_t *o = out + y * 2 * w * 2 + x * 2;
            o[0] = (uint8_t)(d == b && b != f && d != n ? d : e);
            o[1] = (uint8_t)(b == f && b != d && f != n ? f : e);
            o[w * 2] = (uint8_t)(d == n && d != b && n != f ? d : e);
            o[w * 2 + 1] = (uint8_t)(n == f && d != n && b != f ? f : e);
        }
}

static void bake(int n, uint8_t g[GH][GW])
{
    static uint8_t a[CH * CW], b[CH * CW];
    uint8_t *dst = s_tex_px[0] + (n / PERROW) * CH * TW + (n % PERROW) * CW;
    int x, y, i, l = GW, r = -1;
    for (y = 0; y < GH; y++)
        for (x = 0; x < GW; x++)
            if (g[y][x]) {
                l = x < l ? x : l;
                r = x > r ? x : r;
            }
    s_left[n] = (uint8_t)(r < 0 ? 1 : l);
    s_wide[n] = (uint8_t)(r < 0 ? 3 : r - l + 1);
    twice(&g[0][0], GW, GH, a);
    twice(a, GW * 2, GH * 2, b);
    twice(b, GW * 4, GH * 4, a);
    for (i = 0; i < CH * CW; i++)
        a[i] = a[i] ? 255 : 0;
    for (i = 0; i < 2; i++) {           /* soft edges */
        const uint8_t *s = i ? b : a;
        uint8_t *d = i ? a : b;
        for (y = 0; y < CH; y++)
            for (x = 0; x < CW; x++) {
                int sum = 0, u, v;
                for (v = -1; v <= 1; v++)
                    for (u = -1; u <= 1; u++)
                        if (y + v >= 0 && y + v < CH && x + u >= 0 && x + u < CW)
                            sum += s[(y + v) * CW + x + u];
                d[y * CW + x] = (uint8_t)((sum + 4) / 9);
            }
    }
    for (y = 0; y < CH; y++)
        memcpy(dst + y * TW, a + y * CW, CW);
}

static int font_ready(void)
{
    uint8_t g[GH][GW];
    int i, l, x, y;
    if (s_ready)
        return s_ready > 0;
    s_ready = -1;
    for (l = 0; l < LEVELS; l++)
        if (!(s_tex_px[l] = calloc(1, (size_t)(TW >> l) * (size_t)(TH >> l))))
            return 0;
    for (i = 0; i < 95; i++) {
        dots(g, k_ascii[i]);
        bake(i, g);
    }
    for (i = 0; i < 64; i++) {
        char c = k_base[i];
        if (c == ' ')
            continue;
        dots(g, k_ascii[c - 32]);
        if (c == 'i')                   /* its mark replaces the dot */
            g[TOP][3] = 0;
        put_mark(g, k_mark[i] - '0', i >= 32);
        bake(95 + i, g);
    }
    for (i = 0; i < RR_COUNT(k_extra); i++) {
        dots(g, k_extra[i].col);
        bake(95 + 64 + i, g);
    }
    for (l = 1; l < LEVELS; l++) {
        const uint8_t *s = s_tex_px[l - 1];
        int w = TW >> l, h = TH >> l, sw = w * 2;
        for (y = 0; y < h; y++)
            for (x = 0; x < w; x++) {
                const uint8_t *p = s + y * 2 * sw + x * 2;
                s_tex_px[l][y * w + x] = (uint8_t)((p[0] + p[1] + p[sw] + p[sw + 1] + 2) / 4);
            }
    }
    for (i = 0; i < 256; i++)
        s_pal.color[i] = GFX_RGBA(255, 255, 255, i);
    s_tex.id = 0xFFFFFF01u;
    s_tex.w = TW;
    s_tex.h = TH;
    s_tex.format = GFX_TEX_IDX8;
    s_tex.levels = LEVELS;
    s_tex.npalettes = 1;
    for (l = 0; l < LEVELS; l++)
        s_tex.pixels[l] = s_tex_px[l];
    s_tex.pal = &s_pal;
    s_ready = 1;
    return 1;
}

/* ---- text ---- */
/* a line of text is LINE dots high, its capitals seven */
#define LINE 12.0f
#define OWN_WIDE 1.42f                  /* the race's display has wide letters */

static float own_width(const char *text, float size)
{
    float w = 0;
    uint32_t c;
    while ((c = os_utf8_next(&text)) != 0 && c != '\n')
        w += (float)(s_wide[glyph_of(c)] + 1);
    return w > 0 ? (w - 1) * size / LINE : 0;
}

static void own_draw(GfxList *l, float x, float y, float size, GfxColor color, const char *text)
{
    float k = size / LINE, x0 = x;
    int n = (int)strlen(text), i = 0;
    GfxVtx *v;
    uint32_t c;
    if (!n)
        return;
    v = gfx_vtx(n * 2);
    memset(v, 0, sizeof *v * (size_t)n * 2);
    while ((c = os_utf8_next(&text)) != 0) {
        int g;
        if (c == '\n') {
            x = x0;
            y += size;
            continue;
        }
        g = glyph_of(c);
        if (c != ' ' && c != 0xA0) {
            v[i].x = x - (float)s_left[g] * k;
            v[i].y = y + 2 * k - (float)TOP * k;        /* (accents reach into the space between lines) */
            v[i].u = (float)((g % PERROW) * CW);
            v[i].v = (float)((g / PERROW) * CH);
            v[i + 1].x = v[i].x + (float)GW * k;
            v[i + 1].y = v[i].y + (float)GH * k;
            v[i + 1].u = v[i].u + CW;
            v[i + 1].v = v[i].v + CH;
            v[i].color = v[i + 1].color = color;
            i += 2;
        }
        x += (float)(s_wide[g] + 1) * k;
    }
    if (!i)
        return;
    gfx_enable(l, GFX_TEXTURE);
    gfx_texture(l, &s_tex);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_tex_filter(l, GFX_LINEAR_MIP_LINEAR, GFX_LINEAR);
    gfx_tex_wrap(l, 1, 1);
    gfx_draw_2d(l, GFX_SPRITES, GFX_V_COLOR | GFX_V_UV, v, i);
}

void os_overlay_font(const OsFont *f)
{
    if (f)
        s_font = *f;
    else
        memset(&s_font, 0, sizeof s_font);
}

float os_ui_width(const char *text, float size)
{
    if (s_font.width)
        return s_font.width(s_font.user, text, size);
    return font_ready() ? own_width(text, size) : 0;
}

void os_ui_text(GfxList *l, float x, float y, float size, GfxColor c, const char *text)
{
    if (s_font.draw)
        s_font.draw(s_font.user, l, x, y, size, c, text);
    else if (font_ready())
        own_draw(l, x, y, size, c, text);
}

/* own_draw for one line, wider and leaning */
static void own_lean(GfxList *l, float x, float y, float size, float wide, GfxColor color, const char *text)
{
    const float k = size / LINE, lean = 0.26f;
    GfxVtx *v;
    uint32_t c;
    int n = (int)strlen(text), i = 0, j;
    if (!n)
        return;
    v = gfx_vtx(n * 6);
    memset(v, 0, sizeof *v * (size_t)n * 6);
    while ((c = os_utf8_next(&text)) != 0) {
        static const int corner[6] = { 0, 1, 2, 1, 3, 2 };
        int g = glyph_of(c);
        float x0 = x - (float)s_left[g] * k * wide, y0 = y + 2 * k - (float)TOP * k;
        for (j = 0; j < 6 && c != ' '; j++, i++) {
            float right = (float)(corner[j] & 1), down = (float)(corner[j] >> 1);
            v[i].y = y0 + down * (float)GH * k;
            v[i].x = x0 + right * (float)GW * k * wide - lean * (v[i].y - y - size * 0.5f);
            v[i].u = ((float)(g % PERROW) + right) * CW;
            v[i].v = ((float)(g / PERROW) + down) * CH;
            v[i].color = color;
        }
        x += (float)(s_wide[g] + 1) * k * wide;
    }
    if (!i)
        return;
    gfx_enable(l, GFX_TEXTURE);
    gfx_texture(l, &s_tex);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_tex_filter(l, GFX_LINEAR_MIP_LINEAR, GFX_LINEAR);
    gfx_tex_wrap(l, 1, 1);
    gfx_draw_2d(l, GFX_TRIANGLES, GFX_V_COLOR | GFX_V_UV, v, i);
}

static float neon_width(const char *text, float size)
{
    return s_font.wide_width ? s_font.wide_width(s_font.user, text, size) : own_width(text, size) * OWN_WIDE;
}

static void neon_draw(GfxList *l, float x, float y, float size, GfxColor color, const char *text)
{
    if (s_font.wide_draw)
        s_font.wide_draw(s_font.user, l, x, y, size, 0.26f, color, text);
    else
        own_lean(l, x, y, size, OWN_WIDE, color, text);
}

float os_ui_neon_width(const char *text, float size) { return s_font.wide_width || font_ready() ? neon_width(text, size) : 0; }

void os_ui_neon(GfxList *l, float x, float y, float size, GfxColor core, GfxColor glow, const char *text)
{
    static const struct { float r, a; } ring[3] = { { 0.17f, 0.07f }, { 0.11f, 0.12f }, { 0.06f, 0.3f } };
    static const float heavy[5][2] = { { -0.02f, 0 }, { 0.02f, 0 }, { 0, -0.012f }, { 0, 0.012f }, { 0, 0 } };
    float a = (float)(glow >> 24);
    int i, k;
    if (!s_font.wide_draw && !font_ready())
        return;
    x -= neon_width(text, size) / 2;
    for (k = 0; k < 3; k++)
        for (i = 0; i < 12; i++) {
            float t = (float)i * 0.5235988f;
            neon_draw(l, x + ring[k].r * size * cosf(t), y + ring[k].r * size * sinf(t), size,
                      (glow & 0xFFFFFF) | (GfxColor)(a * ring[k].a) << 24, text);
        }
    for (i = 0; i < 5; i++)
        neon_draw(l, x + heavy[i][0] * size, y + heavy[i][1] * size, size, core, text);
}

/* every line centred on x */
void os_ui_center(GfxList *l, float x, float y, float size, GfxColor c, const char *text)
{
    char line[512];
    while (*text) {
        size_t n = strcspn(text, "\n");
        snprintf(line, sizeof line, "%.*s", (int)n, text);
        os_ui_text(l, x - os_ui_width(line, size) / 2, y, size, c, line);
        y += size;
        text += n + (text[n] == '\n');
    }
}

int os_ui_wrap(const char *text, float width, float size, char *out, size_t cap)
{
    char line[512];
    size_t o = 0, start = 0;            /* start: where the present line begins in out */
    int lines = 1;
    if (!cap)
        return 0;
    while (*text && o + 2 < cap) {
        size_t n, k;
        if (*text == '\n') {
            out[o++] = '\n';
            start = o;
            lines++;
            text++;
            continue;
        }
        n = strspn(text, " ");
        k = n + strcspn(text + n, " \n");
        if (o - start + k >= sizeof line || o + k + 1 >= cap)
            break;
        memcpy(line, out + start, o - start);
        memcpy(line + (o - start), text, k);
        line[o - start + k] = 0;
        if (o > start && os_ui_width(line, size) > width) {
            out[o++] = '\n';
            start = o;
            lines++;
            text += n;
            k -= n;
        }
        memcpy(out + o, text, k);
        o += k;
        text += k;
    }
    out[o] = 0;
    return lines;
}

/* ---- shapes ---- */
void os_ui_rect(GfxList *l, float x, float y, float w, float h, GfxColor c)
{
    GfxVtx *v = gfx_vtx(2);
    memset(v, 0, sizeof *v * 2);
    v[0].x = x;
    v[0].y = y;
    v[1].x = x + w;
    v[1].y = y + h;
    v[0].color = v[1].color = c;
    gfx_disable(l, GFX_TEXTURE);
    gfx_draw_2d(l, GFX_SPRITES, GFX_V_COLOR, v, 2);
}

void os_ui_panel(GfxList *l, float x, float y, float w, float h)
{
    os_ui_rect(l, x, y, w, h, GFX_RGBA(10, 14, 28, 215));
    os_ui_rect(l, x, y, w, 1, GFX_RGBA(255, 255, 255, 150));
    os_ui_rect(l, x, y + h - 1, w, 1, GFX_RGBA(255, 255, 255, 150));
}

/* A line of text in which the pad's buttons are shown as what the player presses for them: a name on a small key.
   draw 0: only its width. */
float os_ui_hint_line(GfxList *l, float x, float y, float size, const char *text, int draw)
{
    static const uint32_t bit[6] = { OS_PAD_CROSS, OS_PAD_CIRCLE, OS_PAD_SQUARE, OS_PAD_TRIANGLE, OS_PAD_START,
                                     OS_PAD_SELECT };
    const GfxColor pale = GFX_RGBA(230, 230, 230, 255), dark = GFX_RGBA(16, 20, 36, 255);
    float from = x;
    char run[256];

    while (*text) {
        const char *next = text, *name;
        uint32_t c = os_utf8_next(&next);
        size_t n = 0;
        if (c >= 0xE000 && c < 0xE006) {
            const char *p = name = os_pad_prompt(bit[c - 0xE000]);
            float w = os_ui_width(name, size);
            int sign = (c = os_utf8_next(&p)) >= 0xE000 && c < 0xE004;     /* a sign needs no key around it */
            if (draw && !sign)
                os_ui_rect(l, x, y - 0.5f, w + 6, size, pale);
            if (draw)
                os_ui_text(l, sign ? x : x + 3, y, size, sign ? pale : dark, name);
            x += sign ? w : w + 6;
            text = next;
            continue;
        }
        while (*text && (uint8_t)*text != 0xEE && n + 1 < sizeof run)
            run[n++] = *text++;
        if (!n)
            run[n++] = *text++;
        run[n] = 0;
        if (draw)
            os_ui_text(l, x, y, size, pale, run);
        x += os_ui_width(run, size);
    }
    return x - from;
}

void os_ui_hints_below(GfxList *l, const char *text, float y)
{
    float k = rr_view()->tall ? os_ui_page_scale() : 1;

    if (os_touch_active()) {            /* buttons as large as a finger, whatever the page's size */
        gfx_place(l, 1, 0, 1, 0);
        os_touch_hints(l, text, rr_view()->tall ? 136 + (y + 24 - 136) * k : y + 13);
        return;
    }
    os_ui_hint_line(l, 240 - os_ui_hint_line(l, 0, 0, 13, text, 0) / 2, y + 5, 13, text, 1);
}

void os_ui_hints(GfxList *l, const char *text) { os_ui_hints_below(l, text, 244); }

/* ---- larger pages in an upright window ---- */
float os_ui_page_scale(void) { return 1 + (rr_view()->edge_k - 1) * 0.6f; }

void os_ui_page(GfxList *l, float k, float mid_y) { gfx_place(l, k, 240 * (1 - k), k, mid_y * (1 - k)); }

void os_ui_on_page(float k, float mid_y, float *x, float *y)
{
    *x = 240 + (*x - 240) / k;
    *y = mid_y + (*y - mid_y) / k;
}

/* The controller that came, or what is left once it went, in the window's corner for a moment. */
static void draw_banner(GfxList *l)
{
    char name[96];
    float w;

    if (!os_pad_banner(name, sizeof name))
        return;
    os_ui_begin(l);
    gfx_anchor(l, rr_view()->tall ? GFX_ANCHOR_LEFT | GFX_ANCHOR_TOP : GFX_ANCHOR_LEFT);
    w = os_ui_width(name, 13);
    os_ui_rect(l, 0, 8, w + 16, 18, GFX_RGBA(0, 0, 0, 200));
    os_ui_text(l, 8, 10, 13, GFX_RGBA(255, 255, 255, 255), name);
    gfx_reset_state(l);
}

void os_ui_begin(GfxList *l)
{
    gfx_reset_state(l);
    gfx_target(l, NULL);
    gfx_place(l, 1, 0, 1, 0);
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_disable(l, GFX_ALPHA_TEST);
    gfx_disable(l, GFX_STENCIL_TEST);
    gfx_disable(l, GFX_COLOR_TEST);
    gfx_disable(l, GFX_SCISSOR);
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_FOG);
    gfx_disable(l, GFX_LIGHTING);
    gfx_depth_write(l, 0);
    gfx_enable(l, GFX_BLEND);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0, 0);
    gfx_object(l, NULL, 0);              /* it stands still between ticks */
}

/* The pictures a second, as the race's display writes: at the lower left, above the menus' line of help; between the
   pedals and the wheel for fingers. */
static void draw_fps(GfxList *l)
{
    const GfxColor core = GFX_RGBA(232, 246, 255, 255), glow = GFX_RGBA(40, 140, 255, 255);
    const RrView *v = rr_view();
    int fps = os_fps();
    char text[24];

    if (!os_view_fps() || !fps)
        return;
    snprintf(text, sizeof text, "%d FPS", fps);
    os_ui_begin(l);
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    if (os_touch_active())
        os_ui_neon(l, (v->x0 + v->x1) / 2, v->safe_y1 - 40, 11, core, glow, text);
    else
        os_ui_neon(l, v->safe_x0 + 34, v->safe_y1 - 40, 11, core, glow, text);
    gfx_reset_state(l);
}

void os_overlay_draw(GfxList *l)
{
    draw_banner(l);
    draw_fps(l);
    os_touch_draw(l);
    if (!os_dialog_open())
        return;
    os_ui_begin(l);
    gfx_anchor(l, GFX_ANCHOR_FILL);     /* the whole window goes dim */
    os_ui_rect(l, 0, 0, 480, 272, GFX_RGBA(0, 0, 0, 120));
    gfx_anchor(l, GFX_ANCHOR_CENTRE);   /* and the dialog sits in its middle */
    if (os_dialog_shown(OS_DLG_MSG))
        os_msg_draw(l);
    else if (os_dialog_shown(OS_DLG_TEXT))
        os_text_draw(l);
    else if (os_dialog_shown(OS_DLG_SAVE))
        os_save_draw(l);
    gfx_place(l, 1, 0, 1, 0);
    gfx_reset_state(l);
}
