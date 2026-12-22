/* The light trails of the cars: strips of light through the places where each lamp was. Every other tick
 * the car's light table records the car's matrix in the view and how bright its lamps look from there. */
#include "race/CarLights.h"
#include "race/CarModel.h"
#include "system/Dither.h"

/* @from 0x026ffc
   Draws the trails and records this tick's step.

   For every lamp that has not faded out a strip goes back through the recorded steps, newest first, up to
   an empty one. The strip starts clear and its alpha rises by 128 a step, but never above the lamp's level
   at that step. The matrices are those of the views the car was seen in, so the trail smears with the
   picture, camera turns and all.

   Then the step is recorded: the lamps' brightness, scaled by which way the car faces (the first four are
   seen from behind it, the last two from the front) and by its distance (full up to 10000, gone at 100000). */
void DrawLightTrails(LightTable *t, const Mat44 *m, int visible, const void *instance, int pass, GfxList *l)
{
    LightStep *s;
    uint32_t i;
    float k = 0.0f;

    if (!t->lamps)
        return;
    for (i = 0; i < t->lamps->count; i++) {
        const LampDesc *d = &t->lamps->lamp[i];
        GfxVtx *v, *buf;
        uint32_t alpha = 0;
        int n = 0, j;

        if (t->done[d->lamp])
            continue;
        s = t->phase ? &t->step[(t->phase - 1) / 2] : &t->step[LIGHT_TRAIL_STEPS - 1];
        buf = v = gfx_vtx(2 * LIGHT_TRAIL_STEPS);
        for (j = 0; j < LIGHT_TRAIL_STEPS; j++) {
            uint32_t level;
            Vec3 p;

            if (s->empty)
                break;
            level = (uint32_t)(int32_t)s->level[d->lamp];
            if (level < alpha)
                alpha = level;
            memset(v, 0, 2 * sizeof *v);
            p = mat44_point(&s->m, v3_make(d->a[0], d->a[1], d->a[2]));
            v[0].x = p.x, v[0].y = p.y, v[0].z = p.z;
            v[0].color = d->colourA | alpha << 24;
            p = mat44_point(&s->m, v3_make(d->b[0], d->b[1], d->b[2]));
            v[1].x = p.x, v[1].y = p.y, v[1].z = p.z;
            v[1].color = d->colourB | alpha << 24;
            n++;
            alpha += 128;
            v += 2;
            s = s == &t->step[0] ? &t->step[LIGHT_TRAIL_STEPS - 1] : s - 1;
        }
        if (n >= 2) {
            /* several lamps of the file can share a level: the strip goes by its place in the file */
            gfx_object(l, instance, ModelObjectPart(pass, CAR_OBJ_TRAIL + (int)(i % 16)));
            gfx_draw(l, GFX_TRIANGLE_STRIP, GFX_V_COLOR, buf, n * 2);
        }
    }

    s = &t->step[t->phase / 2];
    if (!m) {
        for (i = 0; i < CAR_LAMPS; i++)
            s->level[i] = 0;
        s->empty = 1;
        return;
    }
    if (visible) {
        float z = m->m[3][2];

        if (!(0.0f < z)) {
            if (-10000.0f < z)
                k = 1.0f;
            else if (-100000.0f < z)
                k = (z + 100000.0f) / 90000.0f;
        }
    }
    if (0.0f < k && k <= 1.0f) {
        float facing = m->m[2][2];
        float front = 0.0f, back = 0.0f;

        if (0.0f < facing)
            front = facing;
        else
            back = -facing;
        front *= k;
        back *= k;
        for (i = 0; i < 4; i++)
            s->level[i] = (int16_t)(rr_f2i(t->bright[i] * front) & 0xff);
        for (; i < CAR_LAMPS; i++)
            s->level[i] = (int16_t)(rr_f2i(t->bright[i] * back) & 0xff);
    } else {
        for (i = 0; i < CAR_LAMPS; i++)
            s->level[i] = 0;
    }
    s->m = *m;
    s->empty = 0;
}

/* @from 0x027524
   The state for the trails, whose points are already in the view: added to the picture by their alpha,
   without culling, texture, fog or light, and leaving the depth alone. */
void BeginLightTrails(GfxList *l)
{
    const Mat44 identity = mat44_identity();

    gfx_matrix(l, GFX_VIEW, &identity.m[0][0]);
    gfx_matrix(l, GFX_WORLD, &identity.m[0][0]);
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_FOG);
    gfx_disable(l, GFX_TEXTURE);
    gfx_disable(l, GFX_LIGHTING);
    gfx_depth_write(l, 0);
    gfx_blend(l, GFX_OP_ADD, GFX_F_SRC_ALPHA, GFX_F_FIX, 0, 0xffffff);
    gfx_enable(l, GFX_BLEND);
    WriteDitherAlternating(l);
}

/* @from 0x02769c
   Puts the view matrix back, if one is given, and lets the depth be written again. */
void EndLightTrails(GfxList *l, const Mat44 *view)
{
    if (view)
        gfx_matrix(l, GFX_VIEW, &view->m[0][0]);
    gfx_object(l, NULL, 0);
    gfx_depth_write(l, 1);
    WriteDither(l);
}
