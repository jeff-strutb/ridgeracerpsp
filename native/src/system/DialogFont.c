/* DialogFont.c: the system's dialogs in the game's menu font. */
#include "system/DialogFont.h"

#include "rr/rr_gfx.h"
#include "rr/rr_os.h"
#include "system/Language.h"

/* Both fonts' capitals begin 2 pixels below the top of a glyph; the menu font's are 9 high. */
enum { MENU_FONT, WIDE_FONT, FONTS };
enum { CAPITAL_TOP = 2 };
static const float kCapital[FONTS] = { 9.0f, 7.0f };

static struct {
    const DiscMessageFile *text;
    const GfxTexture *page[FONTS];
} s_dialog;

static uint32_t next_char(const char **s)
{
    const uint8_t *p = (const uint8_t *)*s;
    uint32_t c = *p;
    int more = c >= 0xf0 ? 3 : c >= 0xe0 ? 2 : c >= 0xc0 ? 1 : 0;

    if (!c)
        return 0;
    p++;
    if (more)
        c &= 0x3fu >> more;
    for (; more && (*p & 0xc0) == 0x80; more--)
        c = c << 6 | (*p++ & 0x3fu);
    *s = (const char *)p;
    return c;
}

static const DiscMsgGlyph *glyph_in(int font, uint32_t c)
{
    const uint8_t *file = (const uint8_t *)s_dialog.text;
    const DiscMsgFont *f = &s_dialog.text->font[font];
    const DiscMsgMap *map = (const DiscMsgMap *)(file + f->map16);
    const DiscMsgGlyph *glyph = (const DiscMsgGlyph *)(file + f->glyphs);

    for (int i = 0; i < f->map16Num; i++)
        if (map[i].code == c && map[i].glyph >= 1 && glyph[map[i].glyph - 1].y0 < 1000)
            return &glyph[map[i].glyph - 1];
    return NULL;
}

/* In the font first or, when that has none, in the other: the pad's buttons are in the wide font only. */
static const DiscMsgGlyph *find_glyph(uint32_t c, int first, int *font)
{
    static const uint16_t button[4] = { 0x2573, 0x25cb, 0x25a1, 0x25b3 };      /* cross circle square triangle */
    const DiscMsgGlyph *g;

    if (c >= 0xe000 && c < 0xe004)
        c = button[c - 0xe000];
    for (int i = 0; i < FONTS; i++)
        if ((g = glyph_in(*font = (first + i) % FONTS, c)) != NULL)
            return g;
    *font = MENU_FONT;
    return glyph_in(MENU_FONT, '?');
}

/* The dialogs' own font has capitals of 7/12 of a line, from 2/12 on. */
static float scale_of(int font, float size) { return size * (7.0f / 12.0f) / kCapital[font]; }

static float text_width(const char *text, int first, float size)
{
    float w = 0;
    uint32_t c;
    int font;

    while ((c = next_char(&text)) != 0 && c != '\n') {
        const DiscMsgGlyph *g = find_glyph(c, first, &font);
        if (g)
            w += (float)(g->x1 - g->x0) * scale_of(font, size);
    }
    return w;
}

static void draw_text(GfxList *l, float x, float y, int first, float size, GfxColor color, const char *text)
{
    float left = x;
    int now = -1, font;
    uint32_t c;

    gfx_enable(l, GFX_TEXTURE);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_tex_filter(l, GFX_LINEAR_MIP_LINEAR, GFX_LINEAR);
    gfx_tex_wrap(l, 1, 1);
    while ((c = next_char(&text)) != 0) {
        const DiscMsgGlyph *g;
        float k, top;
        GfxVtx *v;
        if (c == '\n') {
            x = left;
            y += size;
            continue;
        }
        if ((g = find_glyph(c, first, &font)) == NULL)
            continue;
        if (font != now)
            gfx_texture(l, s_dialog.page[now = font]);
        k = scale_of(font, size);
        top = y + size * (2.0f / 12.0f) - CAPITAL_TOP * k;
        v = gfx_vtx(2);
        v[0] = (GfxVtx){ .x = x, .y = top, .u = (float)g->x0, .v = (float)g->y0, .color = color };
        x += (float)(g->x1 - g->x0) * k;
        v[1] = (GfxVtx){ .x = x, .y = top + (float)(g->y1 - g->y0) * k, .u = (float)g->x1, .v = (float)g->y1,
                         .color = color };
        gfx_draw_2d(l, GFX_SPRITES, GFX_V_COLOR | GFX_V_UV, v, 2);
    }
}

static float dialog_width(void *user, const char *text, float size)
{
    (void)user;
    return text_width(text, MENU_FONT, size);
}

static void dialog_draw(void *user, GfxList *l, float x, float y, float size, GfxColor color, const char *text)
{
    (void)user;
    draw_text(l, x, y, MENU_FONT, size, color, text);
}

static float wide_width(void *user, const char *text, float size)
{
    (void)user;
    return text_width(text, WIDE_FONT, size);
}

static void wide_draw(void *user, GfxList *l, float x, float y, float size, float lean, GfxColor color, const char *text)
{
    static const uint8_t corner[6] = { 0, 1, 2, 1, 3, 2 };
    GfxVtx *v = NULL;
    int now = -1, n = 0, font;
    uint32_t c;

    (void)user;
    gfx_enable(l, GFX_TEXTURE);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_tex_filter(l, GFX_LINEAR_MIP_LINEAR, GFX_LINEAR);
    gfx_tex_wrap(l, 1, 1);
    while ((c = next_char(&text)) != 0 && c != '\n') {
        const DiscMsgGlyph *g = find_glyph(c, WIDE_FONT, &font);
        float k, top;

        if (!g)
            continue;
        if (font != now) {
            if (n)
                gfx_draw_2d(l, GFX_TRIANGLES, GFX_V_COLOR | GFX_V_UV, v, n);
            gfx_texture(l, s_dialog.page[now = font]);
            v = gfx_vtx(((int)strlen(text) + 1) * 6);
            n = 0;
        }
        k = scale_of(font, size);
        top = y + size * (2.0f / 12.0f) - CAPITAL_TOP * k;
        for (int i = 0; i < 6; i++) {
            float right = (float)((corner[i] & 1) * (g->x1 - g->x0)), down = (float)((corner[i] >> 1) * (g->y1 - g->y0));
            float at = top + down * k;
            v[n++] = (GfxVtx){ .x = x + right * k - lean * (at - y - size * (5.5f / 12.0f)), .y = at,
                               .u = (float)g->x0 + right, .v = (float)g->y0 + down, .color = color };
        }
        x += (float)(g->x1 - g->x0) * k;
    }
    if (n)
        gfx_draw_2d(l, GFX_TRIANGLES, GFX_V_COLOR | GFX_V_UV, v, n);
}

/* ---- the title's words ---- */
static struct {
    const TexFile *picture;
    float left, top, right, bottom;     /* what the letters fill of it, in the disc's pixels */
} s_start;

void SetStartPicture(const TexFile *picture)
{
    const GfxTexture *t = picture && picture->count > 0 ? &picture->tex[0] : NULL;
    int x0 = 1 << 16, x1 = 0, y0 = -1, y1 = 0, w, h, most = 0;
    float k;

    if (picture && picture == s_start.picture)
        return;
    s_start.picture = NULL;
    if (!t || t->format != GFX_TEX_IDX8 || !t->pal)
        return;
    w = t->w << t->scale;
    h = t->h << t->scale;
    for (int pass = 0; pass < 2; pass++)        /* a row of a few points only is of an accent, or below the line */
        for (int y = 0; y < h; y++) {
            const uint8_t *row = (const uint8_t *)t->pixels[0] + y * w;
            int ink = 0;

            for (int x = 0; x < w; x++)
                if (t->pal->color[row[x]] >> 24 > 127) {
                    x0 = x < x0 ? x : x0;
                    x1 = x >= x1 ? x + 1 : x1;
                    ink++;
                }
            if (!pass)
                most = ink > most ? ink : most;
            else if (ink * 4 > most) {
                y0 = y0 < 0 ? y : y0;
                y1 = y + 1;
            }
        }
    if (x1 <= x0)
        return;
    k = 1.0f / (float)(1 << t->scale);
    s_start.left = (float)x0 * k;
    s_start.right = (float)x1 * k;
    s_start.top = (float)y0 * k;
    s_start.bottom = (float)y1 * k;
    s_start.picture = picture;
}

int DrawStartWords(GfxList *l, const void *picture, float x0, float y0, float kx, float ky, GfxColor color)
{
    const char *text;
    float size, x, y;

    if (!s_start.picture || picture != s_start.picture || !os_touch_active()
        || !s_dialog.page[MENU_FONT] || !s_dialog.page[WIDE_FONT])
        return 0;
    switch (GetLanguage()) {
    case LANG_FRENCH:  text = "TOUCHEZ POUR JOUER"; break;
    case LANG_SPANISH: text = "TOCA PARA EMPEZAR"; break;
    case LANG_GERMAN:  text = "TIPPE ZUM STARTEN"; break;
    case LANG_ITALIAN: text = "TOCCA PER INIZIARE"; break;
    default:           text = "TAP TO START"; break;
    }
    size = ky * (s_start.bottom - s_start.top) * (12.0f / 7.0f);
    x = x0 + kx * (s_start.left + s_start.right) * 0.5f;
    y = y0 + ky * s_start.top - size * (2.0f / 12.0f);
    draw_text(l, x - text_width(text, WIDE_FONT, size) * 0.5f, y, WIDE_FONT, size, color, text);
    return 1;
}

/* ---- the network battle's name ---- */
static const TexFile *s_entry, *s_title;

const char *NetworkBattleName(void)
{
    switch (GetLanguage()) {
    case LANG_FRENCH:  return "Bataille en Réseau";
    case LANG_SPANISH: return "Batalla en Red";
    case LANG_GERMAN:  return "Netzwerk-Kampf";
    case LANG_ITALIAN: return "Battaglia in Rete";
    default:           return "NETWORK BATTLE";
    }
}

void SetNetworkPictures(const TexFile *entry, const TexFile *title)
{
    s_entry = entry;
    s_title = title;
}

/* The color with its opacity times k. */
static GfxColor thinner(GfxColor color, float k)
{
    return (color & 0xffffffu) | (GfxColor)((float)(color >> 24) * k + 0.5f) << 24;
}

int DrawNetworkWords(GfxList *l, const void *picture, float x0, float y0, float kx, float ky, GfxColor color)
{
    static const float around[8][2] = { { 1, 0 }, { 0.7f, 0.7f }, { 0, 1 }, { -0.7f, 0.7f },
                                        { -1, 0 }, { -0.7f, -0.7f }, { 0, -1 }, { 0.7f, -0.7f } };
    const char *text = NetworkBattleName();
    const int entry = picture == s_entry, capitals = text[1] == 'E';
    /* where the old name stands in its picture, in the disc's pixels: its right end, line and capitals */
    const float right = entry ? 354.0f : 300.0f, line = entry ? 28.0f : 19.5f;
    float high = entry ? capitals ? 20.0f : 18.5f : capitals ? 17.0f : 15.5f, size, x, y;

    if (!picture || (!entry && picture != s_title) || !s_dialog.page[MENU_FONT] || !s_dialog.page[WIDE_FONT])
        return 0;
    size = ky * high * (12.0f / 7.0f);
    x = x0 + kx * right - text_width(text, WIDE_FONT, size);
    y = y0 + ky * (line - high) - size * (2.0f / 12.0f);
    if (!entry) {
        draw_text(l, x, y, WIDE_FONT, size, thinner(color, 0.2f), text);
        return 1;
    }
    for (int ring = 1; ring <= 2; ring++)       /* dark letters on a white glow */
        for (int i = 0; i < 8; i++)
            draw_text(l, x + kx * around[i][0] * 1.5f * (float)ring, y + ky * around[i][1] * 1.5f * (float)ring,
                      WIDE_FONT, size, thinner(color, ring == 1 ? 0.22f : 0.1f), text);
    draw_text(l, x, y, WIDE_FONT, size, (color & 0xff000000u) | (capitals ? 0x202020u : 0), text);
    return 1;
}

void SetDialogFont(const DiscMessageFile *text, const TexPack *textures)
{
    static const OsFont font = { dialog_width, dialog_draw, NULL, wide_width, wide_draw };

    s_dialog.text = text;
    s_dialog.page[MENU_FONT] = s_dialog.page[WIDE_FONT] = NULL;
    for (int i = 0; textures && i < textures->count; i++)
        if (textures->entry[i].slot >= 0 && textures->entry[i].slot < FONTS && textures->entry[i].file->count > 0)
            s_dialog.page[textures->entry[i].slot] = &textures->entry[i].file->tex[0];
    os_overlay_font(text && text->nfont >= FONTS && s_dialog.page[MENU_FONT] && s_dialog.page[WIDE_FONT] ? &font
                                                                                                         : NULL);
}
