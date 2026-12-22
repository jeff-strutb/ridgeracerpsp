/* The fireworks: sixteen shells that burst again and again over the course. A shell waits a random time,
 * then its light grows and fades along four curves, facing the viewer; the sum of the shells' colours
 * lights the course objects that are marked for it. */
#include "race/Fireworks.h"

#include <math.h>
#include <stdlib.h>

#include "race/MapManager.h"
#include "system/CameraView.h"
#include "system/TextureManager.h"

Fireworks g_effectMgr;

static inline float Range(float lo, float hi)
{
    return MapManager_Rand01(&g_mapManager) * (hi - lo) + lo;
}

/* @from 0x0e4c74 */
const BurstCurve *ResponseCurveAddress(Fireworks *m, int32_t i)
{
    (void)m;
    return &g_burstCurves[i];
}

/* @from 0x0e43ec */
void FreeCurveTables(Fireworks *m, void *owner)
{
    (void)owner;
    for (int i = 0; i < 4; i++) {
        free(m->cfg.table[i]);
        m->cfg.table[i] = NULL;
    }
}

/* @from 0x0e5394
   The quad: 126 wide, its height one unit about the given offset. */
void SetSparkQuadCorners(Fireworks *m, float v)
{
    float a = (float)(int8_t)rr_f2i((v + -0.5f) * 127.0f);
    float b = (float)(int8_t)rr_f2i((v + 0.5f) * 127.0f);

    for (int i = 0; i < 4; i++) {
        m->vtx[i] = (GfxVtx){
            .x = (i & 2 ? 63.0f : -63.0f) / 128.0f,
            .y = (i & 1 ? b : a) / 128.0f,
            .u = (i & 2 ? 127.0f : 0.0f) / 128.0f,
            .v = (i & 1 ? 127.0f : 0.0f) / 128.0f,
            .color = 0xffffffff
        };
    }
}

/* @from 0x0e4c88
   The light of the fireworks: the first light, a point high above the course in the shells' colour, over
   grey ambient light. */
void WriteSparkRenderState(Fireworks *m, GfxList *l)
{
    const float pos[3] = { rr_bits2f(0x490ba600), rr_bits2f(0x48910500), rr_bits2f(0x4972eb00) };

    gfx_material(l, 0, 0xffffff, 0xffffff, 0xffffff);
    gfx_light_color(l, 0, 0, m->cfg.glow, 0);
    gfx_enable(l, GFX_LIGHT0);
    gfx_light(l, 0, GFX_LIGHT_POINT, GFX_LC_DIFFUSE, pos);
    gfx_ambient(l, 0xff808080);
}

/* @from 0x0e49dc
   A curve's value at a place along its length, from its table when the tables are in use. */
float CurveValueAt(Fireworks *m, int32_t i, float x)
{
    if (m->cfg.useTable) {
        if (x < 0.0f)
            x = 0.0f;
        if (m->cfg.tableLen - 1.0f < x)
            x = m->cfg.tableLen - 1.0f;
        return (float)m->cfg.table[i][rr_f2i(x)] / 255.0f;
    }
    return m->cfg.curve[i](x / m->cfg.tableLen);
}

/* @from 0x0e4a9c
   The four curves, each tabulated in bytes and ended by a zero. */
void MakeCurveTables(Fireworks *m)
{
    int32_t n = rr_f2i(m->cfg.tableLen);

    m->cfg.curve[0] = LookupSizeCurve;
    m->cfg.curve[1] = LookupUnusedBurstCurve;
    m->cfg.curve[2] = LookupColorMixCurve;
    m->cfg.curve[3] = LookupDimCurve;
    for (int k = 0; k < 4; k++) {
        m->cfg.table[k] = malloc((size_t)n + 1);
        for (int i = 0; i < n; i++)
            m->cfg.table[k][i] = (uint8_t)rr_f2i(m->cfg.curve[k]((float)i / m->cfg.tableLen) * 255.0f);
        m->cfg.table[k][n] = 0;
    }
}

/* @from 0x0e428c */
void FireworksSetup(Fireworks *m, CourseModel *model)
{
    FireworkSetup *c = &m->cfg;

    c->unused80 = 1001.0f;
    c->unused88 = 1250.0f;
    m->texture = model->piece[0]->group[0]->mesh[0]->texture;
    c->sphereScale = 1200.0f;
    c->tableLen = 130.0f;
    c->speed = 270.0f;
    c->maxDelay = 740;
    c->cols = FIREWORK_COLS;
    c->rings = FIREWORK_RINGS;
    c->unused24 = 400.0f;
    c->rangeY = 25.0f;
    c->rangeXZ = 170.0f;
    c->unused48 = 0.9f;
    c->unused44 = 4.0f;
    c->unused84 = 0;
    c->visible = 1;
    c->frozen = 0;
    c->lowest = -0.2f;
    c->bigChance = 0.0f;
    c->useTable = 1;
    c->fadeRate = 0.2f;
    c->infoIndex = 0;
    SetSparkQuadCorners(m, c->lowest);
    for (int i = 0; i < FIREWORK_SHELLS; i++)
        ReadyShell(m, &m->shell[i]);
    MakeCurveTables(m);
    SetSparkQuadCorners(m, c->lowest);
    c->glow = 0;
}

/* @from 0x0e444c
   Makes a shell ready at random: when it bursts, where, in which colours, how large and how long, and the
   velocities of its sparks, spread over a sphere. */
void ReadyShell(Fireworks *m, FireworkShell *b)
{
    const FireworkSetup *c = &m->cfg;

    b->life = MapManager_Rand(&g_mapManager) % c->maxDelay;
    b->age = 0.0f;
    b->pos.x = Range(-c->rangeXZ, c->rangeXZ);
    b->pos.y = Range(-c->rangeY, c->rangeY);
    b->pos.z = Range(-c->rangeXZ, c->rangeXZ);
    b->palette = MapManager_Rand(&g_mapManager) % 4;
    b->pos.x *= 1000.0f;
    b->pos.y *= 1000.0f;
    b->pos.z *= 1000.0f;
    MapManager_Rand(&g_mapManager);         /* drawn and not used */
    b->size = c->speed * 1000.0f * Range(0.7f, 1.0f);
    b->duration = c->tableLen * Range(0.7f, 1.0f);
    if (MapManager_Rand01(&g_mapManager) + b->age < c->bigChance)
        b->size = c->speed * 1000.0f * 1.3f;
    for (int ring = 0; ring < c->rings; ring++) {
        for (int col = 0; col < c->cols; col++) {
            FireworkSpark *sp = &b->spark[ring][col];
            float round = (float)col / (float)c->cols * 3.14159f * 2.0f;
            float down = (float)ring / (float)c->rings * 3.14159f;

            sp->pos.x = sp->pos.y = sp->pos.z = 0.0f;
            sp->vel.x = rr_sinf(down) * rr_cosf(round) * c->speed * 1000.0f;
            sp->vel.z = rr_cosf(down) * c->speed * 1000.0f;
            sp->vel.y = rr_sinf(down) * rr_sinf(round) * c->speed * 1000.0f;
        }
    }
    if (c->useTable)
        SetSparkQuadCorners(m, c->lowest);
}

/* @from 0x0e486c
   A shell's colour at this moment: its pair of colours mixed by the third curve and dimmed by the
   fourth. The blending adds the quad in that colour to what is behind it. */
void WriteShellColour(Fireworks *m, FireworkShell *b, GfxList *l)
{
    static const float kPalettes[4][2][3] = {
        { { 1.0f, 0.4f, 0.4f }, { 0.4f, 0.4f, 1.0f } },
        { { 0.4f, 1.0f, 0.4f }, { 1.0f, 0.4f, 0.4f } },
        { { 1.0f, 1.0f, 0.4f }, { 0.4f, 1.0f, 1.0f } },
        { { 1.0f, 0.4f, 1.0f }, { 0.4f, 0.4f, 1.0f } },
    };
    float mix = CurveValueAt(m, 2, b->age);
    float dim = CurveValueAt(m, 3, b->age);
    const float *from = kPalettes[b->palette][0], *to = kPalettes[b->palette][1];

    for (int i = 0; i < 3; i++)
        b->col[i] = (mix * to[i] + (1.0f - mix) * from[i]) * dim;
    GfxColor col = (uint32_t)rr_f2i(b->col[0] * 255.0f) | (uint32_t)rr_f2i(b->col[1] * 255.0f) << 8 |
                   (uint32_t)rr_f2i(b->col[2] * 255.0f) << 16;
    gfx_blend(l, GFX_OP_ADD, GFX_F_FIX, GFX_F_FIX, col, 0xffffffff);
}

/* @from 0x0e4d28
   Draws every shell that has burst, at its place about (x, y, z), facing the viewer and as large as its age
   has made it; counts the shells on, and starts one over when its burst is done. The sum of their colours,
   scaled and kept to 1, is left as the light of the fireworks. */
void FireworksDraw(Fireworks *m, GfxList *l, CView *view, float x, float y, float z)
{
    FireworkSetup *c = &m->cfg;
    float r = 0.0f, g = 0.0f, b = 0.0f;
    Matrix facing;

    if (!c->visible)
        return;
    gfx_depth_write(l, 0);
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_FOG);
    gfx_disable(l, GFX_LIGHTING);
    gfx_enable(l, GFX_BLEND);
    gfx_alpha_func(l, GFX_GREATER, 3, 0xff);
    gfx_disable(l, GFX_ALPHA_TEST);
    if (m->texture)
        WriteTextureSelect(m->texture, l);
    gfx_enable(l, GFX_TEXTURE);
    gfx_color(l, 0xffffffff);
    WriteRotationTranspose(&view->view, &facing);
    for (int i = 0; i < FIREWORK_SHELLS; i++) {
        FireworkShell *sh = &m->shell[i];
        Matrix world;

        if (!c->frozen)
            sh->life--;
        if (sh->life > 0)
            continue;
        if (sh->age == 0.0f)
            gfx_object_cut(sh);
        float size = CurveValueAt(m, 0, sh->age) * sh->size;
        PushTransform();
        SetIdentityTransform();
        Translate(x + sh->pos.x, y + sh->pos.y, z + sh->pos.z);
        MultiplyTransform(&facing);
        Scale(size, size, size);
        StoreTransform(&world);
        PopTransform();
        WriteShellColour(m, sh, l);
        r += sh->col[0];
        g += sh->col[1];
        b += sh->col[2];
        if (!c->frozen)
            sh->age += 1.0f;
        if (sh->age >= c->tableLen)
            ReadyShell(m, sh);
        gfx_object(l, sh, 0);
        gfx_matrix(l, GFX_WORLD, world.f);
        gfx_draw(l, GFX_TRIANGLE_STRIP, GFX_V_UV, m->vtx, 4);
    }
    gfx_object(l, NULL, 0);
    gfx_depth_write(l, 1);
    r = rr_minf(r * c->fadeRate, 1.0f) * 255.0f;
    g = rr_minf(g * c->fadeRate, 1.0f) * 255.0f;
    b = rr_minf(b * c->fadeRate, 1.0f) * 255.0f;
    c->glow = (uint32_t)rr_f2i(r) | (uint32_t)rr_f2i(g) << 8 | (uint32_t)rr_f2i(b) << 16;
    CView_Put(view, l);
    gfx_enable(l, GFX_ALPHA_TEST);
}
