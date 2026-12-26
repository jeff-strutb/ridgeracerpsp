/* PadRumble.c: the vibration of a race. The PSP has no motor and the game no signal for one, so this reads what the game
 * works out for the eye: a hit and a landing by what shakes the camera (race/CamShake.c), a slide by what makes the tyres
 * smoke, rough ground by where they raise dust (race/CarWheelEffects.c), and the nitro and the start's wheel spin.
 *
 * The heavy motor takes what moves the car, the light one what sings in it. Of several things at once each motor has the
 * strongest. It only looks: nothing here changes the race. */
#include "race/PadRumble.h"

#include <math.h>
#include <string.h>

#include "race/CamShake.h"
#include "race/CarWheelEffects.h"
#include "race/NetSim.h"
#include "race/PlayerInputProxy.h"
#include "race/RidgeCarBase.h"
#include "rr/rr_os.h"
#include "sequence/InfoBase.h"

#define TICKS(s)    (1.0f / ((s) * 60.0f))      /* a tick's share of s seconds */

enum { SCRAPE_TICKS = 5 };                      /* a car that rubs along a wall leaves it and is back within these */

static struct {
    float hit, hitFrom;         /* a hit fading away, and how hard it was */
    float land;                 /* a landing */
    float kick;                 /* the nitro setting in */
    int scrape;
    int boosting;
    uint8_t noise;              /* the next of g_shakeNoise */
} s_feel;

static float Clamp01(float x) { return x < 0.0f ? 0.0f : 1.0f < x ? 1.0f : x; }

static float Length(const Vec4 *v) { return sqrtf(v->x * v->x + v->y * v->y + v->z * v->z); }

/* A hit of this tick, 0 none, else 0.6 to 1: from the speed at which the camera starts to shake, up to where it
   shakes most. */
static float HitStrength(const CCarBufferPSP *c)
{
    float wall = c->hitKind ? Length(&c->wallPush) : 0.0f;
    float car = c->carHit ? Length(&c->pushSum) : 0.0f;
    float speed = (wall < car ? car : wall) * 0.06f;

    if (speed <= 1.111112f)
        return 0.0f;
    return 0.6f + 0.4f * Clamp01((speed - 1.111112f) / 5.55556011f);
}

/* How much the rear tyres slide, 0 to 1 from where they begin to smoke. */
static float SlideShare(const CCarBufferPSP *c)
{
    float slide = 0.0f;
    int i;

    if (c->speed < g_wheelEffectMinSpeed)
        return 0.0f;
    for (i = 2; i < 4; i++) {
        float s = c->wheelSlip[i] * c->wheelTravel[i];

        if (slide < s)
            slide = s;
    }
    return slide <= g_smokeMinSlide ? 0.0f : Clamp01((slide - g_smokeMinSlide) / (1.0f - g_smokeMinSlide));
}

static int OnRoughGround(const CCarBufferPSP *c)
{
    int i;

    for (i = 0; i < 4; i++)
        if (g_surfaceEffects[c->course.wheelSurface[i]].dust && c->wheelTravel[i] != 0.0f)
            return 1;
    return 0;
}

static void Feel(float *heavy, float *light, float h, float l)
{
    if (*heavy < h)
        *heavy = h;
    if (*light < l)
        *light = l;
}

void StepPadRumble(void)
{
    const RaceInfo *r = g_raceInfoOwner;
    const CRidgeCar *car;
    const CCarBufferPSP *c;
    float heavy = 0.0f, light = 0.0f, x;
    int boosting;

    if (!PlayerDrives() || NetSim_Waiting()) {
        memset(&s_feel, 0, sizeof s_feel);
        return;
    }
    car = r->playerCar;
    c = &car->base;

    /* A hit runs out before the next one counts, unless that is a good deal harder. */
    x = HitStrength(c);
    if (s_feel.hit <= 0.0f || s_feel.hitFrom + 0.15f < x)
        s_feel.hit = s_feel.hitFrom = x;
    Feel(&heavy, &light, s_feel.hit, s_feel.hit * 0.7f);
    s_feel.hit = s_feel.hit - s_feel.hitFrom * TICKS(0.4f);

    if (c->hitKind)
        s_feel.scrape = SCRAPE_TICKS;
    if (0 < s_feel.scrape) {
        s_feel.scrape--;
        Feel(&heavy, &light, 0.15f, 0.35f);
    }

    if (car->jumpScore != 0.0f)
        s_feel.land = 0.4f + 0.5f * car->jumpScore;
    if (0.0f < s_feel.land) {
        Feel(&heavy, &light, s_feel.land, s_feel.land * 0.4f);
        s_feel.land -= TICKS(0.4f);
    }

    boosting = c->boostState == 1 || c->boostState == 2;        /* rising, full */
    if (boosting && !s_feel.boosting)
        s_feel.kick = 0.7f;
    s_feel.boosting = boosting;
    if (0.0f < s_feel.kick) {
        Feel(&heavy, &light, s_feel.kick, 0.0f);
        s_feel.kick -= TICKS(0.7f);
    }
    x = Clamp01(c->boostShare);
    Feel(&heavy, &light, x * 0.2f, x * 0.35f);

    x = SlideShare(c);
    if (0.0f < x)
        Feel(&heavy, &light, 0.1f + 0.2f * x, 0.15f + 0.3f * x);

    if (0.0f < car->engine.spinLeft && 0.0f < car->engine.spinTime) {
        x = Clamp01(car->engine.spinLeft / car->engine.spinTime);
        Feel(&heavy, &light, 0.15f * x, 0.4f * x);
    }

    if (OnRoughGround(c)) {
        x = Clamp01((c->speed - 10.0f) / 200.0f);               /* as the dust thickens */
        if (0.0f < x)
            Feel(&heavy, &light, (0.15f + 0.35f * x) * (0.5f + fabsf((float)g_shakeNoise[s_feel.noise++]) / 256.0f), 0.0f);
    }
    os_rumble(heavy, light);
}
