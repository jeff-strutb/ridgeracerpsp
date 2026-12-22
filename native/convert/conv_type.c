/* conv_type.c: the menus' lettering in high resolution. The disc has the two fonts and the titles as
   pictures for a screen of 480 x 272. Here their letters are drawn anew, FONT_SCALE times as large, each
   fitted to the pixels it had (conv_font.c): the same shapes, widths and places, sharp in any window. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "conv.h"
#include "conv_font.h"
#include "system/DiscFiles.h"
#include "system/TextureManager.h"

enum { LANG_EN, LANG_FR, LANG_GE, LANG_IT, LANG_SP, LANG_AM, LANGS };

typedef enum Look {
    LOOK_PLAIN,                 /* letters of one colour on nothing */
    LOOK_GLOW,                  /* dark letters with a white glow */
    LOOK_PAINTED,               /* light letters on a picture */
    LOOK_NOTICE,                /* as LOOK_PLAIN, in the plain letters of the copyright line */
    LOOK_NOTICE_BELOW           /* that line under the two logos */
} Look;

/* A picture with words: the menu without its language, the slot, and the texts. The English one stands for a
   language that has none. */
typedef struct Words {
    const char *menu;
    int slot;
    Look look;
    int right;                  /* the picture's real width, where it is not a power of two; or 0 */
    const char *text[LANGS];
} Words;

#define OPTIONS     { "OPTIONS", "Options", "Optionen", "Opzioni", "Opciones" }
#define TOURS       { "WORLD TOURS", "Coupes", "Welt-Touren", "Tour Mondiali", "Giras Mundiales" }
#define WIRELESS    { "WIRELESS BATTLE", "Bataille Sans Fil", "Wireless-Kampf", "Battaglia Wireless", \
                      "Batalla Inalámbrica" }
#define SINGLE      { "SINGLE RACE", "Course Simple", "Einzelrennen", "Corsa Singola", "Carrera Sencilla" }
#define ATTACK      { "TIME ATTACK", "Contre la Montre", "Zeitrennen", "Sfida a Tempo", "Contrarreloj" }
#define SAVE        { "SAVE/LOAD", "Sauvegarde/Chargement", "Speichern/Laden", "Salva/Carica", "Guardar/Cargar" }
#define NEW_GAME    { "NEW GAME", "NOUVELLE PARTIE", "NEUES SPIEL", "NUOVA PARTITA", "NUEVA PARTIDA" }
#define CONTINUE    { "CONTINUE", "CONTINUER", "WEITER", "CONTINUA", "CONTINUAR" }
#define LOADING     { "NOW LOADING", "CHARGEMENT", "LÄDT", "CARICAMENTO", "CARGANDO" }
#define BASIC       { "BASIC", "DEBUTANT", "BASIS", "BASE", "BÁSICA" }
#define PRO         { "PRO", "PRO", "PROFI", "PRO", "PRO" }
#define EXPERT      { "EX", "EXPERT", "EXPERTEN", "ESPERTO", "EX" }
#define MAX_CLASS   { "MAX", "MAX", "MAX", "MAX", "MÁX" }

#define NOTICE      { "©2004 NAMCO LTD., ALL RIGHTS RESERVED.", "©2004 NAMCO LTD., TOUS DROITS RESERVES.", NULL, NULL, \
                      NULL, "TM&©2004 NAMCO LTD., ALL RIGHTS RESERVED." }

enum { SLOT_TITLE = 22 };

static const Words kWords[] = {
    { "MainMenu", SLOT_TITLE, LOOK_NOTICE, 0, NOTICE },
    { "MainMenu", 56, LOOK_NOTICE_BELOW, 0, NOTICE },
    { "MainMenu", 24, LOOK_PLAIN, 0, { "PRESS START BUTTON", "Appuyez sur la touche START",
                                       "DRÜCKE DIE START-TASTE", "PREMI IL TASTO START",
                                       "PULSA EL BOTÓN START" } },
    { "MainMenu", 25, LOOK_PLAIN, 0, NEW_GAME },
    { "MainMenu", 26, LOOK_PLAIN, 0, CONTINUE },
    { "MainMenu", 27, LOOK_PLAIN, 0, CONTINUE },
    { "MainMenu", 28, LOOK_PLAIN, 0, NEW_GAME },
    { "MainMenu", 70, LOOK_GLOW, 0, TOURS },
    { "MainMenu", 71, LOOK_GLOW, 0, SINGLE },
    { "MainMenu", 72, LOOK_GLOW, 0, ATTACK },
    { "MainMenu", 73, LOOK_GLOW, 0, WIRELESS },
    { "MainMenu", 74, LOOK_GLOW, 0, SAVE },
    { "MainMenu", 75, LOOK_GLOW, 0, OPTIONS },
    { "MainMenu", 83, LOOK_PLAIN, 0, LOADING },
    { "MainMenu", 99, LOOK_PLAIN, 0, { "DISC", "DISQUE", "DATENTRÄGER", "DISCO", "DISCO" } },
    { "MainMenu", 118, LOOK_PLAIN, 0, OPTIONS },
    { "MainMenu", 150, LOOK_PLAIN, 0, TOURS },
    { "MainMenu", 151, LOOK_PLAIN, 0, BASIC },
    { "MainMenu", 152, LOOK_PLAIN, 0, PRO },
    { "MainMenu", 153, LOOK_PLAIN, 0, EXPERT },
    { "MainMenu", 154, LOOK_PLAIN, 0, MAX_CLASS },
    { "MainMenu", 156, LOOK_PLAIN, 0, { "???" } },
    { "MainMenu", 160, LOOK_PLAIN, 0, { "PRIZE", "RECOMPENSE", "PREIS", "PREMIO", "PREMIO" } },
    { "MainMenu", 184, LOOK_PLAIN, 0, WIRELESS },
    { "MainMenu", 187, LOOK_PAINTED, 0, { "1" } },
    { "MainMenu", 188, LOOK_PAINTED, 0, { "2" } },
    { "MainMenu", 189, LOOK_PAINTED, 0, { "3" } },
    { "MainMenu", 190, LOOK_PAINTED, 0, { "4" } },
    { "MainMenu", 191, LOOK_PAINTED, 0, { "5" } },
    { "MainMenu", 192, LOOK_PAINTED, 0, { "6" } },
    { "MainMenu", 193, LOOK_PAINTED, 0, { "SPL", "SPC", "SPZ", "SPL", "ESP" } },
    { "MainMenu", 223, LOOK_PLAIN, 0, { "BATTLE", "BATAILLE", "KAMPF", "BATTAGLIA", "BATALLA" } },
    { "MainMenu", 224, LOOK_PLAIN, 0, SINGLE },
    { "MainMenu", 225, LOOK_PLAIN, 0, ATTACK },
    { "MainMenu", 230, LOOK_PLAIN, 0, SAVE },
    { "MainMenuSwg", 1, LOOK_PLAIN, 0, LOADING },
    { "PauseMenu", 1, LOOK_PLAIN, 0, { "PAUSED", "PAUSE", "UNTERBROCHEN", "IN PAUSA", "DETENIDO" } },
    { "WirelessPauseMenu", 3, LOOK_PLAIN, 0, { "WIRELESS BATTLE MENU", "MENU BATAILLE SANS FIL",
                                               "WIRELESS-KAMPF-MENÜ", "MENU BATTAGLIA WIRELESS",
                                               "MENÚ DE BATALLA INALÁMBRICA" } },
    { "ResultMenu", 32, LOOK_PLAIN, 0, BASIC },
    { "ResultMenu", 33, LOOK_PLAIN, 0, PRO },
    { "ResultMenu", 34, LOOK_PLAIN, 0, EXPERT },
    { "ResultMenu", 35, LOOK_PLAIN, 0, MAX_CLASS },
    { "ResultMenu", 40, LOOK_PLAIN, 0, TOURS },
    { "ResultMenu", 41, LOOK_PLAIN, 0, SINGLE },
    { "ResultMenu", 42, LOOK_PLAIN, 0, ATTACK },
    { "ResultMenu", 43, LOOK_PLAIN, 301, { "WIRELESS BATTLE" } },
    { "WirelessResultMenu", 38, LOOK_PLAIN, 0, WIRELESS },
};

/* The numbers of the World Tours' events: pictures of tiles, four in a row. */
static const struct { int slot, first, last; } kTiles[] = {
    { 146, 1, 9 }, { 147, 10, 23 }, { 148, 24, 39 }, { 149, 40, 46 },
};
enum { TILE_AT = 4, TILE_STEP = 39, TILE_SIZE = 35 };

static float clamp1(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }

/* ---- a texture's pixels, old and new ---- */

static GfxColor texel(const GfxTexture *t, int i)
{
    return t->format == GFX_TEX_IDX8 ? t->pal->color[((const uint8_t *)t->pixels[0])[i]]
                                     : ((const GfxColor *)t->pixels[0])[i];
}

static float alpha_of(GfxColor v) { return (float)(v >> 24) / 255.0f; }
static float light_of(GfxColor v)
{
    return ((float)(v & 255) + 2 * (float)(v >> 8 & 255) + (float)(v >> 16 & 255)) / 1020.0f;
}

/* Gives t the pixels p, 1 << scale to one of its own, with every smaller level down to the disc's size and
   three below it. A palette whose neighbours are alike lets the levels be made from the indices. */
static void set_pixels(RrConv *c, GfxTexture *t, const uint8_t *p, int scale, const GfxPalette *pal)
{
    int w = t->w << scale, h = t->h << scale, levels = 1;
    uint8_t *q = rrc_memdup(c, p, (size_t)w * (size_t)h, 4);
    GfxPalette *own = RRC_NEW(c, GfxPalette);

    memcpy(own->color, pal->color, sizeof own->color);
    memset(t->pixels, 0, sizeof t->pixels);
    RRC_SET(c, t->pixels[0], q);
    while (levels < scale + 3 && levels < GFX_MAX_LEVELS && w > 1 && h > 1) {
        uint8_t *half = rrc_alloc(c, (size_t)(w / 2) * (size_t)(h / 2), 4);
        for (int y = 0; y < h / 2; y++)
            for (int x = 0; x < w / 2; x++) {
                const uint8_t *s = q + (2 * y * w + 2 * x);
                half[y * (w / 2) + x] = (uint8_t)((s[0] + s[1] + s[w] + s[w + 1] + 2) / 4);
            }
        RRC_SET(c, t->pixels[levels++], half);
        q = half;
        w /= 2;
        h /= 2;
    }
    t->format = GFX_TEX_IDX8;
    t->levels = (uint8_t)levels;
    t->npalettes = 1;
    t->scale = (uint8_t)scale;
    t->opaque = 1;
    for (int i = 0; i < 256; i++)
        t->opaque &= own->color[i] >> 24 == 255;
    RRC_SET(c, t->pal, own);
}

/* A palette of one colour whose opacity is the index. */
static GfxPalette plain_palette(GfxColor color, float most)
{
    GfxPalette pal = { 0 };
    for (int i = 0; i < 256; i++)
        pal.color[i] = (color & 0xffffffu) | (uint32_t)((float)i * most + 0.5f) << 24;
    return pal;
}

/* ---- the fonts ---- */

static void draw_font(RrConv *c, const RrcFile *pack, int font, GfxTexture *t)
{
    static const FontFace kFace[2] = {
        { .weight = 1, .round = 3.2f, .curve = 0.58f },
        { .weight = 1, .round = 2.0f, .curve = 0.66f, .wide = 1 },
    };
    RrcFile in;
    DiscMessageFile head;
    DiscMsgFont f;
    int w = t->w, h = t->h, n = 0, low = 0;

    if (!rrc_archive_file(c, pack->package, "Text", &in))
        return;
    memcpy(&head, conv_at(c, &in, 0, sizeof head), sizeof head);
    if (font >= head.nfont)
        return;
    memcpy(&f, conv_at(c, &in, sizeof head + (size_t)font * sizeof f, sizeof f), sizeof f);
    FontCell *cell = calloc((size_t)f.map16Num + 1, sizeof *cell);
    for (int i = 0; i < f.map16Num; i++) {
        DiscMsgMap m;
        DiscMsgGlyph g;
        memcpy(&m, conv_at(c, &in, f.map16 + (uint64_t)i * sizeof m, sizeof m), sizeof m);
        if (m.glyph < 1)                /* glyphs count from 1 */
            continue;
        memcpy(&g, conv_at(c, &in, f.glyphs + (uint64_t)(m.glyph - 1) * sizeof g, sizeof g), sizeof g);
        if (g.y0 >= 1000 || g.x0 < 0 || g.y0 < 0 || g.x1 > w || g.y1 > h)       /* 1000: of the second page */
            continue;
        cell[n++] = (FontCell){ m.code, g.x0, g.y0, g.x1, g.y1 };
        low = g.y1 > low ? g.y1 : low;
    }
    float *cover = calloc((size_t)(w * h), sizeof *cover);
    for (int i = 0; i < w * h; i++) {
        cover[i] = alpha_of(texel(t, i));
        if (cover[i] > 0 && i / w >= low)
            low = i / w + 1;
    }
    while (h / 2 >= low + 1)            /* the empty half below is left out */
        h /= 2;
    uint8_t *out = calloc((size_t)(w * h), FONT_SCALE * FONT_SCALE);
    GfxPalette pal = plain_palette(GFX_RGBA(253, 253, 253, 0), 1);
    font_draw(&kFace[font], cover, w, h, cell, n, out, NULL);
    t->h = (uint16_t)h;
    set_pixels(c, t, out, FONT_SCALE_SHIFT, &pal);
    free(cell);
    free(cover);
    free(out);
}

/* ---- the words ---- */

static const FontFace kNoticeFace = { .weight = 1.2f, .round = 3.2f, .curve = 0.58f };
static const FontFace kWordFace = { .weight = 1.5f, .round = 2.6f, .curve = 0.66f, .wide = 1 };

/* The value between four of a picture at a new pixel. */
static float between(const float *v, int w, int h, int x, int y)
{
    float fx = ((float)x + 0.5f) / FONT_SCALE - 0.5f, fy = ((float)y + 0.5f) / FONT_SCALE - 0.5f;
    int x0 = (int)floorf(fx), y0 = (int)floorf(fy);
    fx -= (float)x0;
    fy -= (float)y0;
    int x1 = x0 + 1 < w ? x0 + 1 : w - 1, y1 = y0 + 1 < h ? y0 + 1 : h - 1;
    x0 = x0 < 0 ? 0 : x0;
    y0 = y0 < 0 ? 0 : y0;
    return (v[y0 * w + x0] * (1 - fx) + v[y0 * w + x1] * fx) * (1 - fy)
           + (v[y1 * w + x0] * (1 - fx) + v[y1 * w + x1] * fx) * fy;
}

static int draw_plain(RrConv *c, GfxTexture *t, const FontFace *face, int right, const char *text)
{
    int w = t->w, h = t->h, rect[4] = { 0, 0, right ? right : w, h };
    float *cover = calloc((size_t)(w * h), sizeof *cover), most = 0, sum[3] = { 0 }, all = 0;
    uint8_t *out = calloc((size_t)(w * h), FONT_SCALE * FONT_SCALE);

    for (int i = 0; i < w * h; i++) {
        GfxColor v = texel(t, i);
        if (i % w >= rect[2])
            continue;
        cover[i] = alpha_of(v);
        most = cover[i] > most ? cover[i] : most;
        all += cover[i];
        for (int k = 0; k < 3; k++)
            sum[k] += (float)(v >> k * 8 & 255) * cover[i];
    }
    int ok = most > 0;
    for (int i = 0; i < w * h && ok; i++)
        cover[i] /= most;
    if (ok && (ok = font_draw_text(face, cover, w, h, rect, text, out, NULL)) != 0) {
        GfxPalette pal = plain_palette(GFX_RGBA((uint32_t)(sum[0] / all + 0.5f), (uint32_t)(sum[1] / all + 0.5f),
                                                (uint32_t)(sum[2] / all + 0.5f), 0), most);
        set_pixels(c, t, out, FONT_SCALE_SHIFT, &pal);
    }
    free(cover);
    free(out);
    return ok;
}

/* The n words of a line: where each begins and ends, from the n - 1 widest gaps. A gap before a stop or comma is
   none. */
static int find_words(const float *column, int w, int n, float word[][2])
{
    int from[64], to[64], runs = 0, picked[64] = { 0 };

    for (int x = 0; x < w; x++)
        if (column[x] > 0.25f) {
            if (runs && x == to[runs - 1])
                to[runs - 1]++;
            else if (runs < 64)
                from[runs] = x, to[runs++] = x + 1;
        }
    for (int k = 1; k < n; k++) {
        int best = 0;
        for (int i = 1; i < runs; i++)
            if (!picked[i] && to[i] - from[i] > 2 && (!best || from[i] - to[i - 1] > from[best] - to[best - 1]))
                best = i;
        if (!best)
            return 0;
        picked[best] = 1;
    }
    int k = 0;
    for (int i = 0; i < runs; i++) {
        if (i == 0 || picked[i])
            word[k++][0] = (float)from[i];
        word[k - 1][1] = (float)to[i];
    }
    return k == n;
}

/* Lays a part of one line's picture (big, FONT_SCALE to a pixel; at: left, top, right, bottom) into a place of
   another's. Returns how far that is from the pixels there; out, unless NULL, gets it. */
static float lay_word(const uint8_t *big, int bw, int bh, const float at[4], const float place[4], const float *cover,
                      int w, int h, uint8_t *out)
{
    float off = 0;

    for (int y = 0; y < h; y++)
        for (int x = (int)place[0] - 1; x <= (int)place[2] + 1; x++) {
            float sum = 0;
            if (x < 0 || x >= w)
                continue;
            for (int i = 0; i < FONT_SCALE * FONT_SCALE; i++) {
                float px = (float)x + ((float)(i % FONT_SCALE) + 0.5f) / FONT_SCALE;
                float py = (float)y + ((float)(i / FONT_SCALE) + 0.5f) / FONT_SCALE;
                float fx = at[0] + (px - place[0]) * (at[2] - at[0]) / (place[2] - place[0]);
                float fy = at[1] + (py - place[1]) * (at[3] - at[1]) / (place[3] - place[1]);
                float bx = fx * FONT_SCALE - 0.5f, by = fy * FONT_SCALE - 0.5f, v = 0;
                int x0 = (int)floorf(bx), y0 = (int)floorf(by);
                if (fx < at[0] - 0.5f || fx > at[2] + 0.5f)
                    continue;
                for (int k = 0; k < 4; k++) {
                    int sx = x0 + k % 2, sy = y0 + k / 2;
                    if (sx >= 0 && sy >= 0 && sx < bw && sy < bh)
                        v += (float)big[sy * bw + sx] * (k % 2 ? bx - (float)x0 : 1 - bx + (float)x0)
                             * (k / 2 ? by - (float)y0 : 1 - by + (float)y0);
                }
                if (out) {
                    uint8_t *o = &out[(y * FONT_SCALE + i / FONT_SCALE) * w * FONT_SCALE + x * FONT_SCALE + i % FONT_SCALE];
                    *o = v > (float)*o ? (uint8_t)(v + 0.5f) : *o;
                }
                sum += v / 255.0f;
            }
            sum = sum / (FONT_SCALE * FONT_SCALE) - cover[y * w + x];
            off += sum * sum;
        }
    return off;
}

/* The small copyright line is the large one set tighter, so tight that its letters run together: it takes the
   large one's words, each fitted to where the small line has it. */
static int lay_line(const GfxTexture *from, const float *cover, int w, int top, int end, const char *text, uint8_t *out)
{
    enum { WORDS = 16 };
    int n = 1, h = end - top, bw = from->w << from->scale, bh = from->h << from->scale;
    const uint8_t *big = from->pixels[0];
    float *column = calloc((size_t)(w > from->w ? w : from->w), sizeof *column), at[WORDS][2], place[WORDS][2];
    float line[2] = { NAN, NAN }, to[2];

    for (const char *s = text; *s; s++)
        n += *s == ' ';
    for (int y = 0; y < bh; y++) {
        int ink = 0;
        for (int x = 0; x < bw; x++) {
            column[x / FONT_SCALE] += (float)big[y * bw + x] / (255.0f * FONT_SCALE * FONT_SCALE);
            ink += big[y * bw + x] > 127;
        }
        if (ink > bw / 40) {                    /* more than the comma's */
            line[0] = isnan(line[0]) ? (float)y / FONT_SCALE : line[0];
            line[1] = (float)(y + 1) / FONT_SCALE;
        }
    }
    int ok = n <= WORDS && from->scale == FONT_SCALE_SHIFT && !isnan(line[0]) && find_words(column, from->w, n, at);
    memset(column, 0, sizeof *column * (size_t)w);
    for (int i = 0; i < w * h; i++)
        column[i % w] += cover[top * w + i];
    ok = ok && find_words(column, w, n, place);
    free(column);
    if (!ok)
        return 0;
    to[0] = 0.5f;
    to[1] = to[0] + line[1] - line[0];
    for (int step = 0; step < 6; step++) {      /* the line's height and the words' ends in turn, ever finer */
        float by = 1.0f / (float)(1 << step);
        for (int turn = 0; turn < 3; turn++) {
            for (int e = 0; e < 2; e++) {
                float best = 1e9f, middle = to[e], chosen = middle;
                for (int k = -2; k <= 2; k++) {
                    float off = 0;
                    to[e] = middle + (float)k * by;
                    for (int i = 0; i < n && to[1] - to[0] > 3; i++)
                        off += lay_word(big, bw, bh, (float[4]){ at[i][0], line[0], at[i][1], line[1] },
                                        (float[4]){ place[i][0], to[0], place[i][1], to[1] }, cover + top * w, w, h, NULL);
                    if (to[1] - to[0] > 3 && off < best) {
                        best = off;
                        chosen = to[e];
                    }
                }
                to[e] = chosen;
            }
            for (int i = 0; i < 2 * n; i++) {
                float best = 1e9f, middle = place[i / 2][i % 2], chosen = middle;
                for (int k = -1; k <= 1; k++) {
                    place[i / 2][i % 2] = middle + (float)k * by;
                    if (fabsf((float)k * by) > 1 || place[i / 2][1] - place[i / 2][0] < 2)
                        continue;
                    float off = lay_word(big, bw, bh, (float[4]){ at[i / 2][0], line[0], at[i / 2][1], line[1] },
                                         (float[4]){ place[i / 2][0], to[0], place[i / 2][1], to[1] }, cover + top * w,
                                         w, h, NULL);
                    if (off < best) {
                        best = off;
                        chosen = place[i / 2][i % 2];
                    }
                }
                place[i / 2][i % 2] = chosen;
            }
        }
    }
    for (int i = 0; i < n; i++)
        lay_word(big, bw, bh, (float[4]){ at[i][0], line[0], at[i][1], line[1] },
                 (float[4]){ place[i][0], to[0], place[i][1], to[1] }, cover + top * w, w, h,
                 out + top * FONT_SCALE * w * FONT_SCALE);
    return 1;
}

/* The copyright line under the logos, which stay as they are, enlarged. title: the title screen's line. */
static int draw_notice(RrConv *c, GfxTexture *t, const GfxTexture *title, const char *text)
{
    enum { SCALE = FONT_SCALE_SHIFT - 1, TOP = 45, END = 55 };      /* below END the last row is repeated */
    int w = t->w, h = t->h, W = w << SCALE, H = h << SCALE, levels = 1;
    float *plane[4], *cover = calloc((size_t)(w * h), sizeof *cover), ink[3] = { 0 }, all = 0;
    uint8_t *out = calloc((size_t)(w * h), FONT_SCALE * FONT_SCALE);

    for (int k = 0; k < 4; k++)
        plane[k] = malloc(sizeof(float) * (size_t)(w * h));
    for (int i = 0; i < w * h; i++) {
        GfxColor v = texel(t, i);
        float a = alpha_of(v);
        int here = i / w >= TOP;
        for (int k = 0; k < 3; k++) {           /* the colours as they count, by their opacity */
            plane[k][i] = here ? 0 : (float)(v >> k * 8 & 255) * a;
            if (here && i / w < END)
                ink[k] += (float)(v >> k * 8 & 255) * a;
        }
        plane[3][i] = here ? 0 : a;
        if (here && i / w < END)
            all += cover[i] = a;
    }
    int ok = all > 0 && title && title->scale && lay_line(title, cover, w, TOP, END, text, out);
    if (ok) {
        GfxColor *p = rrc_alloc(c, (size_t)W * (size_t)H * 4, 4);
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                float v[4] = { 0 };
                for (int k = 0; k < 4; k++) {
                    for (int j = 0; j < 4; j++) {
                        int nx = 2 * x + j % 2, ny = 2 * y + j / 2;
                        float letter = (float)out[ny * w * FONT_SCALE + nx] / 255.0f;
                        v[k] += 0.25f * (between(plane[k], w, h, nx, ny) + letter * (k < 3 ? ink[k] / all : 1));
                    }
                }
                float a = clamp1(v[3]);
                for (int k = 0; k < 3; k++)
                    v[k] = a > 0 ? fminf(v[k] / a, 255) : 0;
                p[y * W + x] = GFX_RGBA((uint32_t)(v[0] + 0.5f), (uint32_t)(v[1] + 0.5f), (uint32_t)(v[2] + 0.5f),
                                        (uint32_t)(a * 255 + 0.5f));
            }
        memset(t->pixels, 0, sizeof t->pixels);
        RRC_SET(c, t->pixels[0], p);
        while (levels < SCALE + 3) {
            GfxColor *half = rrc_alloc(c, (size_t)(W / 2) * (size_t)(H / 2) * 4, 4);
            for (int y = 0; y < H / 2; y++)
                for (int x = 0; x < W / 2; x++) {
                    const GfxColor *s = p + 2 * y * W + 2 * x;
                    GfxColor four[4] = { s[0], s[1], s[W], s[W + 1] };
                    float v[4] = { 0 };
                    for (int j = 0; j < 4; j++) {
                        v[3] += alpha_of(four[j]);
                        for (int k = 0; k < 3; k++)
                            v[k] += (float)(four[j] >> k * 8 & 255) * alpha_of(four[j]);
                    }
                    for (int k = 0; k < 3; k++)
                        v[k] = v[3] > 0 ? v[k] / v[3] + 0.5f : 0;
                    half[y * (W / 2) + x] = GFX_RGBA((uint32_t)v[0], (uint32_t)v[1], (uint32_t)v[2],
                                                     (uint32_t)(v[3] * 63.75f + 0.5f));
                }
            RRC_SET(c, t->pixels[levels++], half);
            p = half;
            W /= 2;
            H /= 2;
        }
        t->format = GFX_TEX_RGBA8;
        t->levels = (uint8_t)levels;
        t->npalettes = 0;
        t->scale = SCALE;
        t->opaque = 0;
        RRC_SET(c, t->pal, NULL);
    }
    for (int k = 0; k < 4; k++)
        free(plane[k]);
    free(cover);
    free(out);
    return ok;
}

/* Dark letters on their glow. The palette: GLOW_STEPS opacities of the glow alone, then the letters' edges:
   for each of EDGE_GLOWS opacities of the glow behind, EDGE_STEPS from it to the letter. Indices are no scale
   here, so the smaller levels are made from the parts. */
enum { GLOW_STEPS = 112, EDGE_GLOWS = 8, EDGE_STEPS = 18 };

static int draw_glow(RrConv *c, GfxTexture *t, const char *text)
{
    int w = t->w, h = t->h, rect[4] = { 0, 0, w, h }, W = w * FONT_SCALE, H = h * FONT_SCALE;
    float *cover = calloc((size_t)(w * h), sizeof *cover), *glow = calloc((size_t)(w * h), sizeof *glow);
    float dark = 1;
    uint8_t *out = calloc((size_t)W * (size_t)H, 1);

    for (int i = 0; i < w * h; i++)
        if (texel(t, i) >> 24 == 255)
            dark = fminf(dark, light_of(texel(t, i)));
    for (int i = 0; i < w * h; i++) {
        float a = alpha_of(texel(t, i)), l = clamp1((light_of(texel(t, i)) - dark) / (1 - dark));
        cover[i] = a * (1 - l);
        glow[i] = cover[i] > 0.6f ? -1 : clamp1(a * l / (1 - cover[i]));
    }
    int ok = font_draw_text(&kWordFace, cover, w, h, rect, text, out, NULL);
    for (int turn = 0; turn < 8 && ok; turn++) {        /* the glow goes on behind the letters */
        float *was = cover;
        memcpy(was, glow, sizeof *was * (size_t)(w * h));
        for (int i = 0; i < w * h; i++) {
            float sum = 0;
            int n = 0;
            if (was[i] >= 0)
                continue;
            for (int k = 0; k < 9; k++) {
                int x = i % w + k % 3 - 1, y = i / w + k / 3 - 1;
                if (x >= 0 && y >= 0 && x < w && y < h && was[y * w + x] >= 0) {
                    sum += was[y * w + x];
                    n++;
                }
            }
            if (n)
                glow[i] = sum / (float)n;
        }
    }
    if (ok) {
        GfxPalette *pal = RRC_NEW(c, GfxPalette);
        int ink = (int)(dark * 255 + 0.5f), levels = FONT_SCALE_SHIFT + 3;
        float *g = malloc(sizeof *g * (size_t)W * (size_t)H), *k = malloc(sizeof *k * (size_t)W * (size_t)H);
        for (int i = 0; i < GLOW_STEPS; i++)
            pal->color[i] = GFX_RGBA(255, 255, 255, (uint32_t)(i * 255 / (GLOW_STEPS - 1)));
        for (int i = 0; i < EDGE_GLOWS * EDGE_STEPS; i++) {
            float behind = (float)(i / EDGE_STEPS) / (EDGE_GLOWS - 1), letter = (float)(i % EDGE_STEPS + 1) / EDGE_STEPS;
            float a = letter + behind * (1 - letter);
            uint32_t v = (uint32_t)(((float)ink * letter + 255 * behind * (1 - letter)) / a + 0.5f);
            pal->color[GLOW_STEPS + i] = GFX_RGBA(v, v, v, (uint32_t)(a * 255 + 0.5f));
        }
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++) {
                g[y * W + x] = clamp1(between(glow, w, h, x, y));
                k[y * W + x] = (float)out[y * W + x] / 255.0f;
            }
        memset(t->pixels, 0, sizeof t->pixels);
        for (int l = 0; l < levels; l++, W /= 2, H /= 2) {
            uint8_t *p = rrc_alloc(c, (size_t)W * (size_t)H, 4);
            RRC_SET(c, t->pixels[l], p);
            for (int i = 0; i < W * H; i++) {
                int step = (int)(k[i] * EDGE_STEPS + 0.5f);
                p[i] = (uint8_t)(step == 0 ? (int)(g[i] * (GLOW_STEPS - 1) + 0.5f)
                                           : GLOW_STEPS + (int)(g[i] * (EDGE_GLOWS - 1) + 0.5f) * EDGE_STEPS + step - 1);
            }
            for (int y = 0; y < H / 2; y++)
                for (int x = 0; x < W / 2; x++) {
                    int s = 2 * y * W + 2 * x, d = y * (W / 2) + x;
                    g[d] = (g[s] + g[s + 1] + g[s + W] + g[s + W + 1]) / 4;
                    k[d] = (k[s] + k[s + 1] + k[s + W] + k[s + W + 1]) / 4;
                }
        }
        t->format = GFX_TEX_IDX8;
        t->levels = (uint8_t)levels;
        t->npalettes = 1;
        t->scale = FONT_SCALE_SHIFT;
        t->opaque = 0;
        RRC_SET(c, t->pal, pal);
        free(g);
        free(k);
    }
    free(cover);
    free(glow);
    free(out);
    return ok;
}

/* ---- words in a picture ---- */

typedef struct Label { int rect[4]; char text[8]; } Label;

static int by_value(const void *a, const void *b)
{
    float d = *(const float *)a - *(const float *)b;
    return d < 0 ? -1 : d > 0;
}

/* The picture is grey all over: the new palette goes by lightness, each with the picture's own tint. */
static int draw_painted(RrConv *c, GfxTexture *t, const Label *label, int n)
{
    enum { SCALE = FONT_SCALE_SHIFT - 1 };
    int w = t->w, h = t->h, W = w * FONT_SCALE, H = h * FONT_SCALE, ok = 1;
    float *light = malloc(sizeof *light * (size_t)(w * h)), *cover = malloc(sizeof *cover * (size_t)(w * h));
    float *value = malloc(sizeof *value * (size_t)(w * h)), *back = malloc(sizeof *back * (size_t)(w * h));
    float *big = malloc(sizeof *big * (size_t)W * (size_t)H), tint[256][3] = { 0 }, count[256] = { 0 };
    uint8_t *out = malloc((size_t)W * (size_t)H);
    GfxPalette pal = { 0 };

    for (int i = 0; i < w * h; i++) {
        GfxColor v = texel(t, i);
        int l = (int)(light_of(v) * 255 + 0.5f);
        light[i] = back[i] = light_of(v);
        count[l]++;
        for (int k = 0; k < 3; k++)
            tint[l][k] += (float)(v >> k * 8 & 255);
    }
    float *ink = calloc((size_t)n, sizeof *ink);
    uint8_t **letters = calloc((size_t)n, sizeof *letters);
    for (int i = 0; i < n && ok; i++) {
        const int *r = label[i].rect;
        int m = 0;
        for (int y = r[1]; y < r[3]; y++)
            for (int x = r[0]; x < r[2]; x++)
                value[m++] = light[y * w + x];
        qsort(value, (size_t)m, sizeof *value, by_value);
        float ground = value[m / 2], most = value[m - 1 - m / 50];
        memset(cover, 0, sizeof *cover * (size_t)(w * h));
        for (int y = r[1]; y < r[3]; y++)
            for (int x = r[0]; x < r[2]; x++) {
                float v = clamp1((light[y * w + x] - ground) / (most - ground));
                cover[y * w + x] = v < 0.06f ? 0 : v;
                back[y * w + x] = ground;
            }
        ink[i] = most;
        letters[i] = calloc((size_t)W * (size_t)H, 1);
        ok = most > ground + 0.05f && font_draw_text(&kWordFace, cover, w, h, r, label[i].text, letters[i], NULL);
    }
    if (ok) {
        for (int y = 0; y < H; y++)
            for (int x = 0; x < W; x++)
                big[y * W + x] = between(back, w, h, x, y);
        for (int i = 0; i < n; i++)
            for (int y = label[i].rect[1] * FONT_SCALE; y < label[i].rect[3] * FONT_SCALE; y++)
                for (int x = label[i].rect[0] * FONT_SCALE; x < label[i].rect[2] * FONT_SCALE; x++)
                    big[y * W + x] += (ink[i] - big[y * W + x]) * (float)letters[i][y * W + x] / 255.0f;
        for (int y = 0; y < H / 2; y++)
            for (int x = 0; x < W / 2; x++) {
                const float *s = &big[2 * y * W + 2 * x];
                out[y * (W / 2) + x] = (uint8_t)((s[0] + s[1] + s[W] + s[W + 1]) * 0.25f * 255 + 0.5f);
            }
        for (int l = 0; l < 256; l++) {
            float v[3] = { 0 }, all = 0;
            for (int k = 0; k < 256; k++) {     /* the nearest lightnesses count most */
                float near = count[k] > 0 ? 1.0f / (float)(1 + (k - l) * (k - l) * (k - l) * (k - l)) : 0;
                for (int j = 0; j < 3 && near > 0; j++)
                    v[j] += (tint[k][j] / count[k] - (float)k) * near;
                all += near;
            }
            for (int j = 0; j < 3; j++)
                pal.color[l] |= (uint32_t)(clamp1(((float)l + v[j] / all) / 255) * 255 + 0.5f) << j * 8;
            pal.color[l] |= 0xff000000u;
        }
        set_pixels(c, t, out, SCALE, &pal);
    }
    for (int i = 0; i < n; i++)
        free(letters[i]);
    free(letters);
    free(ink);
    free(light);
    free(cover);
    free(value);
    free(back);
    free(big);
    free(out);
    return ok;
}

/* ---- which picture is what ---- */

/* The language at the end of a package's name; menu gets the name without it. */
static int language_of(const char *package, char menu[32])
{
    static const char kCode[][3] = { "EN", "FR", "GE", "IT", "SP", "AM" };
    size_t n = strlen(package);

    if (n < 3 || n >= 32)
        return -1;
    memcpy(menu, package, n - 2);
    menu[n - 2] = 0;
    for (int i = 0; i < (int)(sizeof kCode / sizeof *kCode); i++)
        if (strcmp(package + n - 2, kCode[i]) == 0)
            return i;
    return -1;
}

void conv_lettering(RrConv *c, const RrcFile *pack, const TexPack *done, int slot, GfxTexture *t)
{
    char menu[32];
    int language = language_of(pack->package, menu), ok = 1;
    const GfxTexture *title = NULL;

    if (language < 0 || t->levels != 1 || (t->format == GFX_TEX_IDX8 && !t->pal))
        return;
    if (strcmp(pack->name, "TextTex") == 0) {
        if (slot == 0 || slot == 1)
            draw_font(c, pack, slot, t);
        return;
    }
    if (strcmp(pack->name, "SwgTex") != 0)
        return;
    for (int i = 0; i < done->count; i++)
        if (done->entry[i].slot == SLOT_TITLE && done->entry[i].file && done->entry[i].file->count > 0)
            title = &done->entry[i].file->tex[0];
    for (size_t i = 0; i < sizeof kWords / sizeof *kWords; i++) {
        const Words *k = &kWords[i];
        if (k->slot != slot || strcmp(k->menu, menu) != 0)
            continue;
        const char *text = k->text[language] ? k->text[language] : k->text[0];
        if (k->look == LOOK_PLAIN) {
            ok = draw_plain(c, t, &kWordFace, k->right, text);
        } else if (k->look == LOOK_NOTICE) {
            ok = draw_plain(c, t, &kNoticeFace, k->right, text);
        } else if (k->look == LOOK_NOTICE_BELOW) {
            ok = draw_notice(c, t, title, text);
        } else if (k->look == LOOK_GLOW) {
            ok = draw_glow(c, t, text);
        } else {
            Label one = { { 2, text[1] ? 20 : 12, text[1] ? 158 : 100, text[1] ? 76 : 79 }, "" };
            strncpy(one.text, text, sizeof one.text - 1);
            ok = draw_painted(c, t, &one, 1);
        }
    }
    for (size_t i = 0; i < sizeof kTiles / sizeof *kTiles; i++) {
        Label label[16];
        int n = kTiles[i].last - kTiles[i].first + 1;
        if (kTiles[i].slot != slot || strcmp(menu, "MainMenu") != 0)
            continue;
        for (int k = 0; k < n; k++) {
            int x = TILE_AT + k % 4 * TILE_STEP + 2, y = TILE_AT + k / 4 * TILE_STEP + 2, number = kTiles[i].first + k;
            label[k] = (Label){ { x, y, x + TILE_SIZE - 4, y + TILE_SIZE - 4 },
                                { (char)('0' + number / 10), (char)('0' + number % 10) } };
        }
        ok = draw_painted(c, t, label, n);
    }
    if (!ok)
        fprintf(stderr, "rrconvert: %s, picture %d: its words stay as they are on the disc\n", pack->package, slot);
}
