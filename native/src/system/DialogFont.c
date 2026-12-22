/* DialogFont.c: the system's dialogs in the game's menu font. */
#include "system/DialogFont.h"

#include "rr/rr_gfx.h"
#include "rr/rr_os.h"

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

/* The pad's buttons are in the wide font only. */
static const DiscMsgGlyph *find_glyph(uint32_t c, int *font)
{
    static const uint16_t button[4] = { 0x2573, 0x25cb, 0x25a1, 0x25b3 };      /* cross circle square triangle */
    const DiscMsgGlyph *g;

    if (c >= 0xe000 && c < 0xe004)
        c = button[c - 0xe000];
    for (*font = 0; *font < FONTS; ++*font)
        if ((g = glyph_in(*font, c)) != NULL)
            return g;
    *font = MENU_FONT;
    return glyph_in(MENU_FONT, '?');
}

/* The dialogs' own font has capitals of 7/12 of a line, from 2/12 on. */
static float scale_of(int font, float size) { return size * (7.0f / 12.0f) / kCapital[font]; }

static float dialog_width(void *user, const char *text, float size)
{
    float w = 0;
    uint32_t c;
    int font;

    (void)user;
    while ((c = next_char(&text)) != 0 && c != '\n') {
        const DiscMsgGlyph *g = find_glyph(c, &font);
        if (g)
            w += (float)(g->x1 - g->x0) * scale_of(font, size);
    }
    return w;
}

static void dialog_draw(void *user, GfxList *l, float x, float y, float size, GfxColor color, const char *text)
{
    float left = x;
    int now = -1, font;
    uint32_t c;

    (void)user;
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
        if ((g = find_glyph(c, &font)) == NULL)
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

void SetDialogFont(const DiscMessageFile *text, const TexPack *textures)
{
    static const OsFont font = { dialog_width, dialog_draw, NULL };

    s_dialog.text = text;
    s_dialog.page[MENU_FONT] = s_dialog.page[WIDE_FONT] = NULL;
    for (int i = 0; textures && i < textures->count; i++)
        if (textures->entry[i].slot >= 0 && textures->entry[i].slot < FONTS && textures->entry[i].file->count > 0)
            s_dialog.page[textures->entry[i].slot] = &textures->entry[i].file->tex[0];
    os_overlay_font(text && text->nfont >= FONTS && s_dialog.page[MENU_FONT] && s_dialog.page[WIDE_FONT] ? &font
                                                                                                         : NULL);
}
