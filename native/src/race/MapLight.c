/* The light on the cars: the colour of the light polygon a car stands on tints the course's light colours,
 * and says how much gloss and shadow it has. Also the texture coordinates of the scenery's reflection in
 * water. */
#include "race/MapLight.h"
#include "race/MapManager.h"
#include "system/Dither.h"

/* @from 0x02da28 0x02db28 0x02db48
   Both sets of polygons are empty until a course is loaded. */
MapLight g_mapLight;
Vec4 g_reflectEye;
float g_reflectTurn;

/* A smooth step from 0 at lo to 1 at hi. */
static float Smooth(float x, float lo, float hi)
{
    float t;

    if (x <= lo)
        return 0.0f;
    if (hi <= x)
        return 1.0f;
    t = (x - lo) / (hi - lo);
    return t * -2.0f * t * t + t * 3.0f * t;
}

/* @from 0x02c93c
   Turns the reflection by an angle: a full turn is the texture's width. */
void SetReflectionTurn(float angle)
{
    g_reflectTurn = angle / 3.14159f * 0.5f;
}

/* @from 0x02c960 */
void SetReflectionEye(const Vec4 *eye)
{
    g_reflectEye.x = eye->x;
    g_reflectEye.y = eye->y;
    g_reflectEye.z = eye->z;
}

/* @from 0x02c984
   For every vertex, the direction to the eye mirrored about the normal, as a place in a picture of the
   surroundings: across by its bearing, bent towards the viewer, and down by its height. */
GfxVtx *WriteReflectedMesh(const GfxMesh *src)
{
    const float half = kReflectMapConstants.y;
    GfxVtx *out = gfx_vtx((int)src->nvtx);

    for (uint32_t i = 0; i < src->nvtx; i++) {
        const GfxVtx *s = &src->vtx[i];
        float dx = g_reflectEye.x - s->x;
        float dy = g_reflectEye.y - s->y;
        float dz = g_reflectEye.z - s->z;
        float k = 1.0f / sqrtf(dx * dx + dy * dy + dz * dz);
        float dot, x, y, z;

        dx *= k;
        dy *= k;
        dz *= k;
        dot = 2.0f * (dx * s->nx + dy * s->ny + dz * s->nz);
        x = dot * s->nx - dx;
        y = dot * s->ny - dy;
        z = dot * s->nz - dz + kReflectMapConstants.x;
        k = 1.0f / sqrtf(x * x + z * z);
        x *= k;
        z = z * k + kReflectMapConstants.w;
        k = 1.0f / sqrtf(x * x + z * z);
        out[i] = *s;
        out[i].u = k * x * half + half + g_reflectTurn;
        out[i].v = -y * half + half;
    }
    return out;
}

/* @from 0x02cec4
   Takes a course's two sets of polygons; a course may have neither. */
void LoadLightPolygons(MapLight *l, const PolyTreeFile *light, const PolyTreeFile *shadow)
{
    l->hasLight = light && light->node;
    if (l->hasLight)
        PolyTreeLoad(&l->lightSet, light);
    l->hasShadow = shadow && shadow->node;
    if (l->hasShadow)
        PolyTreeLoad(&l->shadowSet, shadow);
}

static Vec4 *White(Vec4 *c)
{
    *c = v4_make(1.0f, 1.0f, 1.0f, 1.0f);
    return c;
}

/* The blend of a polygon's corner colours, channel c, 0..1. */
static float Corners(const ShadowPoly *t, const float b[3], int c)
{
    return (b[0] * (float)t->col[0][c] + b[1] * (float)t->col[1][c] + b[2] * (float)t->col[2][c])
         * (1.0f / 255.0f);
}

/* @from 0x02cf3c
   The light at a point: the colour there of the lowest light polygon the point is in, made whiter by as
   much as its alpha lacks. A point just outside an edge counts while nothing has been found. White where
   there is no polygon. */
Vec4 *LightAtPoint(MapLight *l, Vec4 *out, const Vec4 *pos, int32_t root)
{
    const void *found[32];
    const ShadowPoly *hit = NULL;
    float b[3] = { 0.0f, 0.0f, 0.0f };
    float best = 10000000.0f;
    float a;
    int32_t n;

    if (!l->hasLight)
        return White(out);
    n = PolyTreeGather(&l->lightSet, found, root, pos->x, pos->z);
    for (int32_t i = 0; i < n; i++) {
        const ShadowPoly *t = found[i];
        float e1x = t->e1x * 0.001f;
        float e1z = t->e1z * 0.001f;
        float e2x = t->e2x * 0.001f;
        float e2z = t->e2z * 0.001f;
        float dx = (pos->x - t->x) * 0.001f;
        float dz = (pos->z - t->z) * 0.001f;
        float d11 = e1x * e1x + e1z * e1z;
        float d22 = e2x * e2x + e2z * e2z;
        float d12 = e1x * e2x + e1z * e2z;
        float d1 = e1x * dx + e1z * dz;
        float d2 = e2x * dx + e2z * dz;
        float det = d11 * d22 - d12 * d12;
        float u = d22 * d1 - d12 * d2;
        float v = d11 * d2 - d12 * d1;
        int clamped = 0;

        if (det == 0.0f)
            return White(out);
        if (9999999.0f < best) {
            if (u < 0.0f && det * -0.01f < u) {
                u = 0.0f;
                clamped = 1;
            }
            if (v < 0.0f && det * -0.01f < v) {
                v = 0.0f;
                clamped = 1;
            }
        }
        if (0.0f <= u && 0.0f <= v && (((t->flags & 1) && u <= det && v <= det) || u + v <= det)
            && t->y < best) {
            if (!clamped)
                best = t->y;
            hit = t;
            b[1] = u / det;
            if (b[1] < 0.0f)
                b[1] = 0.0f;
            b[2] = v / det;
            if (b[2] < 0.0f)
                b[2] = 0.0f;
            b[0] = 1.0f - b[1] - b[2];
        }
    }
    if (!hit)
        return White(out);
    a = Corners(hit, b, 3);
    out->x = (1.0f - a) + a * Corners(hit, b, 0);
    out->y = (1.0f - a) + a * Corners(hit, b, 1);
    out->z = (1.0f - a) + a * Corners(hit, b, 2);
    out->w = 1.0f;
    return out;
}

/* @from 0x02d370 */
GfxColor PackColour3(const Vec4 *c)
{
    return (GfxColor)rr_f2i(c->x * 255.0f) | (GfxColor)rr_f2i(c->y * 255.0f) << 8
         | (GfxColor)rr_f2i(c->z * 255.0f) << 16;
}

/* @from 0x02d3bc */
GfxColor PackColour4(const Vec4 *c)
{
    return PackColour3(c) | (GfxColor)rr_f2i(c->w * 255.0f) << 24;
}

/* One of the course's colours split over the car's two lights. */
static void SplitColour(GfxColor *pair, float r, float g, float b, float rate)
{
    float rest = 1.0f - rate;
    Vec4 c = { r * rest, g * rest, b * rest, 0.0f };

    pair[0] = PackColour3(&c) & 0xffffff;
    c = v4_make(r * rate, g * rate, b * rate, 0.0f);
    pair[1] = PackColour3(&c) & 0xffffff;
}

/* @from 0x02d420
   The light on a car. The polygons are asked 3000 below its place. The colour found tints the course's
   colours; how much of it lies along the course's key colour gives the gloss and the shadow. A rate of the
   course at this distance (tunnels) moves the light from one direction to the other. */
void LightCar(MapLight *l, const Vec4 *pos, int32_t root, float dir)
{
    CMapEnv *env = &g_mapManager.env;
    Vec4 below = { pos->x, pos->y - 3000.0f, pos->z, 0.0f };
    Vec4 shade = { env->sdw[0], env->sdw[1], env->sdw[2], env->sdw[3] };
    float k = env->ambShade;
    float lit, spec, rate;
    Vec4 r;

    LightAtPoint(l, &r, &below, root);
    lit = r.x * env->key.x + r.y * env->key.y + r.z * env->key.z;
    spec = Smooth(lit, env->specMin, env->specMax);
    shade.w *= Smooth(lit, env->sdwMin, env->sdwMax);
    l->diffDir = env->diffDir;
    l->up.x = 0.0f;
    l->up.y = 1.0f;
    l->up.z = 0.0f;
    l->shadowDir = env->shadowDir;
    l->shadowColour = PackColour4(&shade);
    rate = CMapEnv_FogAt(env, dir, (float)g_mapManager.areas.n);
    SplitColour(&l->colours[0], env->cDiff.x * r.x, env->cDiff.y * r.y, env->cDiff.z * r.z, rate);
    SplitColour(&l->colours[2], env->cAmb.x * (r.x * (1.0f - k) + k), env->cAmb.y * (r.y * (1.0f - k) + k),
                env->cAmb.z * (r.z * (1.0f - k) + k), rate);
    SplitColour(&l->colours[4], env->cSpec.x * spec, env->cSpec.y * spec, env->cSpec.z * spec, rate);
    if (rate < 0.01f)
        l->activeLights = 1;
    else if (0.99f < rate)
        l->activeLights = 2;
    else
        l->activeLights = 3;
}
