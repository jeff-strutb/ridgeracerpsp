/* What the wheels and the exhaust of a race car throw up: smoke, dust, skid marks, sparks and flames. */
#include "race/CarWheelEffects.h"
#include "race/MapManager.h"
#include "race/RaceEffects.h"
#include "race/RidgeCarBase.h"

/* CCarBufferPSP.effectFlags */
enum { EFFECT_PUFFS_IN_BOOST = 1, EFFECT_NO_BACKFIRE = 2 };
enum { BOOST_RISING = 1, BOOST_FULL = 2, BOOST_FALLING = 3 };   /* boostState */
enum { NO_PUFF = 0xff };                                        /* puff */

Col3 g_smokeTint;

/* The nitro's flames as the boost goes: full while it rises and holds, then as large as what is left. */
static void BoostFlames(const CCarBufferPSP *c, int idx)
{
    CCarEffects *fx = &g_raceEffects.carEffects;

    if (c->boostState == BOOST_RISING || c->boostState == BOOST_FULL)
        CarEffectsNitroOn(fx, idx);
    else if (c->boostState == BOOST_FALLING)
        CarEffectsSetNitroSize(fx, idx, c->boostShare);
    else
        CarEffectsNitroOff(fx, idx);
}

/* A part of a colour times the same part of a tint, over 256. */
static uint32_t TintedPart(uint32_t c, uint32_t tint)
{
    uint32_t v = c * (tint & 0xff) >> 8;

    return v > 255 ? 255 : v;
}

/* A colour, without alpha, times a tint. */
static GfxColor Tinted(uint32_t r, uint32_t g, uint32_t b, uint32_t tint)
{
    return TintedPart(r, tint) | TintedPart(g, tint >> 8) << 8 | TintedPart(b, tint >> 16) << 16;
}

/* @from 0x100ef8
   No smoke, marks or sparks yet; the smoke takes the colour the course gives it. */
void ResetWheelEffects(CRidgeCar *car)
{
    CCarBufferPSP *c = &car->base;
    int i;

    ResetSmokeState(car);
    for (i = 0; i < 4; i++) {
        c->skid[i] = 0;
        c->skidWait[i] = 0;
    }
    c->dustWheel = 0;
    g_smokeTint.r = g_mapManager.env.smoke[0];
    g_smokeTint.g = g_mapManager.env.smoke[1];
    g_smokeTint.b = g_mapManager.env.smoke[2];
    c->flameWait = c->flameOn = 0;
}

/* @from 0x100f78
   A tick of one car's effects. A ghost shows only its nitro. A wheel slides as much as it slips and is
   pressed down. */
void StepWheelEffects(CRidgeCar *car, int idx, uint32_t colour, int all)
{
    CCarBufferPSP *c = &car->base;
    int i;

    if (c->carType == CAR_GHOST) {
        BoostFlames(c, idx);
        return;
    }
    if (!c->hidden) {
        for (i = 0; i < 4; i++)
            c->slide[i] = c->wheelSlip[i] * c->wheelTravel[i];
        RearWheelSmoke(car, colour);
        PuffBoostExhaust(car, colour);
        SkidMarks(car, idx, all);
        Flames(car, idx);
    } else {
        SkidMarks(car, idx, all);
        PuffBoostExhaust(car, colour);
    }
}

/* @from 0x1010ac */
void ResetSmokeState(CRidgeCar *car)
{
    CCarBufferPSP *c = &car->base;
    int i;

    for (i = 2; i < 4; i++) {
        c->puff[i] = NO_PUFF;
        c->dist[i] = 0;
    }
    c->clearedWithSmoke28 = 0;
    c->exhaustDist = 0;
    c->dustDist = 0;
}

/* @from 0x1010e4
   Some cars leave clouds behind while the nitro burns: a puff every so far, behind the car and low. */
void PuffBoostExhaust(CRidgeCar *car, uint32_t colour)
{
    CCarBufferPSP *c = &car->base;
    const Vec4 behind = { 0.0f, -200.0f, 2500.0f, 0.0f };
    Matrix place;
    Vec4 p = { 0, 0, 0, 0 };

    if (c->effectFlags != EFFECT_PUFFS_IN_BOOST)
        return;
    if (c->boostState != BOOST_RISING && c->boostState != BOOST_FULL)
        return;
    c->exhaustDist += c->speed;
    if (!(g_exhaustPuffDistance <= c->exhaustDist))
        return;
    c->exhaustDist = 0;
    place = c->world[0];
    LoadTransform(&place);
    Vec3TransformPoint(&p, &behind);
    CParticles_EmitSmoke(&g_raceEffects.particles, &p, Tinted(255, 255, 255, colour));
}

/* @from 0x1011fc
   The rear wheels' smoke on the road and dust beside it. A sliding wheel smokes every so far the car drives, in
   the course's colour; on dusty ground the two wheels take turns, and the dust thickens with the
   speed. */
void RearWheelSmoke(CRidgeCar *car, uint32_t colour)
{
    CCarBufferPSP *c = &car->base;
    int i;

    for (i = 2; i < 4; i++) {
        const SurfaceEffect *s = &g_surfaceEffects[c->course.wheelSurface[i]];
        int idle = 0;

        if (s->smoke) {
            if (c->speed < g_wheelEffectMinSpeed || c->slide[i] < g_smokeMinSlide) {
                idle = 1;
            } else if (g_smokePuffDistance <= c->dist[i]) {
                Particle *p;

                c->puff[i] = 0;
                p = CRaceEffects_EmitExhaust(&g_raceEffects, 0, &c->wheelWorld[i], &c->vel);
                p->color = (p->color & 0xff000000) | Tinted((uint32_t)g_smokeTint.r, (uint32_t)g_smokeTint.g,
                                                            (uint32_t)g_smokeTint.b, colour);
                p->scale = 0xaf;
                c->dist[i] = 0;
            }
        } else if (s->dust) {
            if (c->wheelTravel[i] == 0.0f) {
                idle = 1;
            } else {
                if (g_dustPuffDistance <= c->dustDist) {
                    float f = (c->speed - 10.0f) / 200.0f;
                    Particle *p;

                    c->puff[i] = 1;
                    p = CRaceEffects_EmitExhaust(&g_raceEffects, 0, &c->wheelWorld[2 + c->dustWheel], &c->vel);
                    p->color = (p->color & 0xff000000) | Tinted(p->color & 0xff, p->color >> 8 & 0xff,
                                                                p->color >> 16 & 0xff, colour);
                    if (f < 0.0f)
                        f = 0.0f;
                    else if (1.0f < f)
                        f = 1.0f;
                    p->scale = (uint8_t)rr_f2i(f * 255.0f);
                    c->dustDist = 0;
                    c->dustWheel = (c->dustWheel + 1) & 1;
                }
                c->dustDist += c->speed;
            }
        }
        c->puff[i] = NO_PUFF;
        if (idle)
            c->dist[i] = 0;
        else
            c->dist[i] += c->speed;
    }
}

/* @from 0x10156c
   The skid marks: a wheel that slides on ground that takes marks draws one, the stronger the more it slides.
   Where a mark ends, the wheel leaves no other for 255 ticks. all: the front wheels too. */
void SkidMarks(CRidgeCar *car, int idx, int all)
{
    CCarBufferPSP *c = &car->base;
    int i;

    for (i = 0; i < 4; i++) {
        int surface = c->course.wheelSurface[i];
        float s = c->slide[i];

        if (--c->skidWait[i] < 0)
            c->skidWait[i] = 0;
        if (g_skidMinSlide < s && g_wheelEffectMinSpeed < c->speed && !c->hidden && g_surfaceEffects[surface].skid &&
            (all || i >= 2) && c->skidWait[i] == 0) {
            const Vec4 up = v4_make(c->course.normal.x, c->course.normal.y, c->course.normal.z, 0.0f);

            s = (s - g_skidMinSlide) / (1.0f - g_skidMinSlide) * 0.7f;
            if (CRaceEffects_FeedSkidTrack(&g_raceEffects, idx, i, &c->wheelWorld[i], &up, c->course.course[i], s)) {
                c->skid[i] = 1;
            } else {
                c->skid[i] = 0;
                c->skidWait[i] = 255;
            }
        } else {
            if (c->skid[i]) {
                CRaceEffects_EndSkidTrack(&g_raceEffects, idx, i);
                c->skidWait[i] = 255;
            }
            c->skid[i] = 0;
        }
    }
}

/* Whether the car scrapes the road: fast and level, with both rear wheels on hard ground and their springs
   pressed down. share: how much of the load is on the right one. */
static int Scrapes(const CCarBufferPSP *c, float *share)
{
    float left = c->wheelTravel[2], right = c->wheelTravel[3], sum;

    if (!g_surfaceEffects[c->course.wheelSurface[2]].flame || !g_surfaceEffects[c->course.wheelSurface[3]].flame)
        return 0;
    if (right < 0.8f && left < 0.8f)
        return 0;
    if (c->speed < g_wheelEffectMinSpeed)
        return 0;
    if (c->world[0].m[1][1] < 0.998f)
        return 0;
    sum = right + left;
    if (sum == 0.0f)
        return 0;
    *share = right / sum;
    return 0.8f < sum * 0.5f;
}

/* @from 0x10177c
   The backfire at a change of gear, the nitro's flames and the sparks. Sparks fly for up to 50 ticks, and then only
   after 60 ticks without. */
void Flames(CRidgeCar *car, int idx)
{
    CCarBufferPSP *c = &car->base;
    float share = 0.0f;

    if (c->shiftState && !(c->effectFlags & EFFECT_NO_BACKFIRE))
        CarEffectsBackfire(&g_raceEffects.carEffects, idx);
    BoostFlames(c, idx);
    if (Scrapes(c, &share) && c->flameOn < 50 && c->flameWait >= 60) {
        CarEffectsThrowSparks(&g_raceEffects.carEffects, idx, share);
        c->flameOn++;
        return;
    }
    if (c->flameOn)
        c->flameWait = 0;
    c->flameOn = 0;
    if (c->flameWait < 60)
        c->flameWait++;
}
