/* The sun and its glare: a picture of eight sprites round the sun's place on the screen, as bright as the
 * part of the sun that no scenery covers. */
#include "race/MapManager.h"
#include "race/SunFlare.h"
#include "rr/rr_view.h"
#include "system/CameraView.h"
#include "system/TextureManager.h"

enum { SUN_TEXTURE = 0x0a000005 };

CInfo *g_sunTextureInfo;
Vec4 g_sunPosition;
float g_sunVisible;

/* @from 0x0ffb1c
   Takes the course's sun: its texture, its place a million units away, its colour and its size. */
void SunFlareStart(void)
{
    const CMapEnv *env = &g_mapManager.env;

    g_sunTextureInfo = TextureInfoFind(SUN_TEXTURE);
    Vec3Scale(&g_sunPosition, &env->sun, 1000000.0f);
    g_sunColor = GFX_RGBA(env->sunR, env->sunG, env->sunB, 0);
    g_sunAlpha = env->sunA;
    g_sunWidth = (uint16_t)env->sunW;
    g_sunHeight = (uint16_t)env->sunH;
    g_sunVisible = 0.0f;
}

/* @from 0x0ffc40 */
void SunFlareStep(void)
{
}

static GfxVtx Corner(float u, float v, float x, float y)
{
    GfxVtx r = { 0 };

    r.u = u;
    r.v = v;
    r.x = x;
    r.y = y;
    return r;
}

/* @from 0x0ffc48
   Draws the sun when the course has one and it is on the screen. */
void SunFlareDraw(CView *cam, GfxList *l)
{
    const RrView *w = rr_view();
    Vec4 p = { cam->pos.x + g_sunPosition.x, g_sunPosition.y, cam->pos.z + g_sunPosition.z, 1.0f };
    Vec4 c;
    ViewPos at;
    float depth, x, y, hw, h, k;
    GfxColor col;
    GfxVtx *q;

    if (!g_mapManager.env.sunType || !g_sunTextureInfo)
        return;
    if (!CView_Project(cam, &at.x, &at.y, &depth, &p))
        return;
    at.z = 0;
    if ((float)at.x < w->x0 || (float)at.x > w->x1 || (float)at.y < w->y0 || (float)at.y > w->y1)
        return;
    WriteSunVisibilityTest(&at, 2, l);
    /* The same place without the rounding to whole game pixels. */
    c = mat44_vec4(&cam->viewProj, p);
    x = cam->halfW + c.x / c.w * w->w * 0.5f * (float)cam->widthSign;
    y = cam->halfH - c.y / c.w * w->h * 0.5f;

    gfx_object(l, &g_sunPosition, 0);
    WriteTextureSelect(g_sunTextureInfo, l);
    gfx_enable(l, GFX_TEXTURE);
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_disable(l, GFX_FOG);
    gfx_depth_write(l, 0);
    gfx_disable(l, GFX_ALPHA_TEST);
    gfx_enable(l, GFX_BLEND);
    gfx_blend(l, GFX_OP_ADD, GFX_F_2SRC_ALPHA, GFX_F_FIX, 0x000000, 0xffffff);
    gfx_tex_filter(l, GFX_LINEAR, GFX_LINEAR);
    gfx_tex_wrap(l, 1, 1);
    /* The original counts the 64 points of the test that are clear and writes twice that number, of 255,
       as the colour of the whole palette, whose alpha holds the picture. Here the picture's colours are
       passed over by mixing the same colour with itself, and that colour is what the count makes it. */
    k = 2.0f * (float)rr_f2i(g_sunVisible * 64.0f + 0.5f) / 255.0f;
    col = GFX_RGBA(rr_f2i((float)(g_sunColor & 0xff) * k), rr_f2i((float)(g_sunColor >> 8 & 0xff) * k),
                   rr_f2i((float)(g_sunColor >> 16 & 0xff) * k), g_sunAlpha);
    gfx_tex_func(l, GFX_TF_BLEND, 1);
    gfx_tex_env_color(l, col);
    gfx_color(l, col);

    hw = (float)(g_sunWidth / 2);
    h = (float)g_sunHeight;
    k = (float)g_sunWidth;
    q = gfx_vtx(16);
    q[0] = Corner(63, 255, x, y);
    q[1] = Corner(1, 129, x - hw, y - h);
    q[2] = Corner(1, 255, x - hw, y);
    q[3] = Corner(63, 129, x, y + h);
    q[4] = Corner(63, 129, x, y - h);
    q[5] = Corner(1, 255, x + hw, y);
    q[6] = Corner(63, 255, x, y);
    q[7] = Corner(1, 129, x + hw, y + h);
    q[8] = Corner(63, 127, x - hw, y);
    q[9] = Corner(1, 1, x - k, y - h);
    q[10] = Corner(1, 127, x - k, y);
    q[11] = Corner(63, 1, x - hw, y + h);
    q[12] = Corner(63, 1, x + hw, y - h);
    q[13] = Corner(1, 127, x + k, y);
    q[14] = Corner(63, 127, x + hw, y);
    q[15] = Corner(1, 1, x + k, y + h);
    gfx_draw_2d(l, GFX_SPRITES, GFX_V_UV, q, 16);

    gfx_object(l, NULL, 0);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
    gfx_enable(l, GFX_DEPTH_TEST);
    gfx_enable(l, GFX_ALPHA_TEST);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_ONE_MINUS_SRC_ALPHA, 0x000000, 0xffffff);
    gfx_depth_write(l, 1);
}

/* @from 0x100390 */
void SunFlareEnd(void)
{
    g_sunTextureInfo = NULL;
}

/* @from 0x10039c
   Asks for the share of a square that nothing stands before, and leaves the state the original's test
   ends with. */
void WriteSunVisibilityTest(const ViewPos *pos, int32_t mode, GfxList *l)
{
    static const int size[3] = { 4, 8, 16 };

    if (mode >= 0 && mode <= 2)
        gfx_visibility(l, (float)pos->x, (float)pos->y, pos->z, size[mode], &g_sunVisible);
    gfx_disable(l, GFX_STENCIL_TEST);
    gfx_enable(l, GFX_DEPTH_TEST);
    gfx_enable(l, GFX_ALPHA_TEST);
    gfx_alpha_func(l, GFX_GREATER, 0, 0xff);
    gfx_enable(l, GFX_BLEND);
    gfx_enable(l, GFX_DITHER);
    gfx_depth_write(l, 1);
    gfx_tex_func(l, GFX_TF_MODULATE, 1);
}
