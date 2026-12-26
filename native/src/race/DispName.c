/* A player's name over his car: a row of letters of the race's font that stands at a point of the course,
 * upright and facing the screen, as large as its distance makes it. */
#include "race/DispName.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "sequence/SwgOverlay.h"
#include "system/CameraView.h"
#include "system/FontText.h"
#include "system/TextureManager.h"

enum { NAME_LETTERS = 16 };

uint32_t g_nameFontId;
CInfo *g_nameFontTexture;
int32_t g_dispNameReady;

/* @from 0x0e6854
   Loads the page of the font that has the letters, once the movie over the race is there with its font. */
void LoadNameFont(void)
{
    CPauseMenu *overlay = GetSwgOverlay();
    TextStyle style;
    Glyph g[NAME_LETTERS];

    if (!overlay->base.player.movie)
        return;
    ResetStyle(&style);
    StringToGlyphs(&style, "a", g);
    g_nameFontId = 0x0a000280;
    EnterTextureFile(overlay->base.textures[g[0].page], (int)g_nameFontId);
    g_nameFontTexture = FindTextureInfo(g_nameFontId);
    g_dispNameReady = 1;
}

/* @from 0x0e68f8 */
int32_t ReleaseNameFont(void)
{
    int32_t r = ReleaseTexture((int)g_nameFontId);

    g_dispNameReady = 0;
    return r;
}

/* @from 0x0e6920 */
void WriteNameState(GfxList *l)
{
    if (!g_dispNameReady)
        return;
    if (g_nameFontTexture)
        WriteTextureSelect(g_nameFontTexture, l);
    gfx_enable(l, GFX_TEXTURE);
    gfx_enable(l, GFX_BLEND);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0, 0);
}

/* @from 0x0e698c */
void EndNames(GfxList *l)
{
    (void)l;
}

/* @from 0x0e6994 0x0e69a0 */
void CDispName_Init(CDispName *self)
{
    self->buf[0] = self->buf[1] = NULL;
}

/* @from 0x0e69ac 0x0e69c8 */
void CDispName_Fini(CDispName *self)
{
    CDispName_FreeSprites(self);
}

/* @from 0x0e69e4
   Takes a name of up to 16 letters: two corners per letter with its rectangle in the font, and the length of
   the row. */
void CDispName_Regist(CDispName *self, const char *name)
{
    TextStyle style;
    Glyph g[NAME_LETTERS];
    char text[NAME_LETTERS + 1];

    if (!name || !g_dispNameReady)
        return;
    CDispName_FreeSprites(self);
    ResetStyle(&style);
    strncpy(text, name, NAME_LETTERS);
    text[NAME_LETTERS] = 0;
    self->n = StringToGlyphs(&style, text, g);
    self->nv = self->n * 2;
    self->width = 0.0f;
    for (int j = 0; j < 2; j++) {
        self->buf[j] = calloc((size_t)self->nv + 1, sizeof *self->buf[j]);
        for (int i = 0; i < self->n; i++) {
            GfxVtx *v = &self->buf[j][i * 2];

            v[0].u = g[i].u;
            v[0].v = g[i].v;
            v[1].u = (float)(g[i].u + g[i].width);
            v[1].v = (float)(g[i].v + g[i].height);
            v[0].color = v[1].color = 0xffffffff;
            if (j == 0)
                self->width += g[i].width;
        }
    }
    self->frame = 0;
}

/* @from 0x0e6b1c */
void CDispName_FreeSprites(CDispName *self)
{
    if (!g_dispNameReady)
        return;
    free(self->buf[0]);
    free(self->buf[1]);
    self->buf[0] = self->buf[1] = NULL;
}

/* @from 0x0e6b88
   Draws the name over pos, which is raised to where it stands. Two corners of an upright rectangle there, seen
   by the camera, give the place on the screen and the size of a letter; the size is kept within its limits,
   and a name too small or too large is not drawn. The projection reaches from edge to edge of the window,
   which shows rr_view()->w by h game pixels about the middle of the original's 480 by 272. */
void CDispName_Render(CDispName *self, CView *view, Vec4 *pos, GfxList *l)
{
    static const Vec4 corner[2] = { { -1.2f, 0.0f, 0.0f, 1.0f }, { 1.2f, 230.0f, 0.0f, 1.0f } };
    const RrView *win = rr_view();
    Matrix m;
    Vec4 a, b;
    GfxVtx *v;

    if (!g_dispNameReady || !self->buf[0])
        return;
    v = self->buf[self->frame++ & 1];
    pos->y = pos->y + g_nameHeight;
    WriteRotationTranspose(&view->view, &m);
    m.tx = pos->x;
    m.ty = pos->y;
    m.tz = pos->z;
    PushTransform();
    SetIdentityTransform();
    MultiplyTransform(&view->viewProj);
    MultiplyTransform(&m);
    Vec3TransformPoint(&a, &corner[0]);
    Vec3TransformPoint(&b, &corner[1]);
    PopTransform();
    if (a.w <= 0.0f)
        return;
    Vec3Scale(&a, &a, 1.0f / a.w);
    Vec3Scale(&b, &b, 1.0f / b.w);
    float x = (a.x + b.x) * 0.5f * (win->w * 0.5f) + 240.0f;
    float y = (a.y + b.y) * 0.5f * (win->h * -0.5f) + 136.0f;
    float z = (a.z + b.z) * 0.5f * -32768.0f + 32767.0f;
    float w = (float)(fabs((double)(a.x - b.x)) * 2710.027099609375) * (win->w / 480.0f) * g_nameWidthScale;
    float h = (float)fabs((double)(a.y - b.y)) * win->h * g_nameHeightScale;
    if (w < g_nameDrawMin || g_nameDrawMax < w)
        return;
    float k = w;
    if (w < g_nameMinSize)
        k = g_nameMinSize;
    if (g_nameMaxSize < w)
        k = g_nameMaxSize;
    k = k / w * win->edge_k * win->race_k;  /* larger where the window's 480 pixels are few points, smaller where many */
    w = w * k;
    h = h * k;
    x -= self->width * 0.5f * w;
    for (int i = 0; i < self->n; i++) {
        GfxVtx *q = &v[i * 2];

        q[0].x = x;
        q[0].y = y - h;
        q[0].z = z;
        x += (q[1].u - q[0].u) * w;
        q[1].x = x;
        q[1].y = y;
        q[1].z = z;
    }
    gfx_enable(l, GFX_DEPTH_TEST);
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_ALPHA_TEST);
    gfx_disable(l, GFX_LIGHTING);
    gfx_color(l, GFX_RGBA(g_nameRed, g_nameGreen, g_nameBlue, 0xff));
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    gfx_object(l, self, 0);
    gfx_draw_2d(l, GFX_SPRITES, GFX_V_UV, v, self->nv);
    gfx_object(l, NULL, 0);
}
