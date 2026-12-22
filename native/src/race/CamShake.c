/* How the eye shakes with the car: a rumble read from a noise table, a damped spring set off by hits
 * and a second one set off by landings. */
#include "race/CamShake.h"

#include "race/RidgeCarBase.h"

const int8_t g_shakeNoise[256] = {
    -4, -82, 85, 91, 107, -35, 61, 120, -53, 124, 94, 88, 97, 125, 1, 117, 78, 23, 40, -124,
    62, 118, 82, 92, -1, -118, 105, 50, 84, 48, 106, 104, -113, 38, 111, -122, 14, 37, 72,
    -47, -86, -123, -79, 47, 7, 87, 76, -105, -37, -85, -114, 11, 41, 24, 59, 103, -68, -18,
    -116, 115, 74, 45, 56, -115, -77, -39, -66, 17, -106, 35, -89, -80, -127, 52, -125,
    -101, 121, 66, -107, -69, -103, 81, 73, -111, -74, -128, 77, 109, -26, -46, -96, 28,
    -72, 126, -83, -60, 79, 93, -71, 70, 100, 98, 36, 0, 42, 53, -30, -76, 65, 86, -70, -29,
    8, 10, 119, -62, -67, 26, -34, -73, 5, 27, -11, -75, 16, -100, 58, -44, 69, -21, -97,
    -120, 99, -24, -41, 43, 71, 80, -20, 114, 127, -121, -13, 68, 39, 30, -38, 116, 75, 20,
    -8, 21, 44, -3, -12, 4, 15, -56, -19, -92, -15, 31, -10, -95, -42, -31, -5, -36, 89,
    -126, -6, 67, -65, -59, 29, -33, 57, -112, 46, 83, 22, -45, 6, -87, -117, -57, 108,
    -109, -91, -84, -88, -78, -40, 33, 96, -102, -51, 51, 19, 123, -98, 2, -119, 64, -94,
    102, 55, -50, -28, 25, -14, -55, 60, 34, 90, -2, -90, -9, 12, -52, 49, 112, 32, -58, -7,
    -22, 9, -93, 101, -16, 54, 3, 110, 122, -27, 95, -63, 113, 13, 63, -25, -43, -104, -32,
    -108, -99, -64, 18, -17, -23, -49, -54, -48, -61, -81, -110
};

/* @from 0x082970
   Stops the rumble. */
void CCamShake_Reset1(CCamShake *self)
{
    self->noise = 0;
    self->rumble = 0;
    self->rumbleX = 0;
    self->rumbleY = 0;
}

/* @from 0x082984
   The rumble: none up to 27.8 metres a second (forward is negative), full 38.9 later, times the next two
   samples of the noise, which goes round at 256. */
void CCamShake_Update1(CCamShake *self)
{
    float t = -27.7777996f - self->car->base.dynamics.localVel.z;
    uint8_t n = self->noise;
    float a, b;

    if (t < 0) {
        t = 0;
    } else {
        t = t / 38.8889198f;
        if (1.0f < t)
            t = 1.0f;
    }
    a = (float)g_shakeNoise[n++] * 0.0608999953f;
    b = (float)g_shakeNoise[n++] * 0.0548099987f;
    self->rumble = t;
    self->rumbleX = a * t;
    self->rumbleY = b * t;
    self->noise = n;
}

/* @from 0x082a48 */
void CCamShake_Clear3(CCamShake *self)
{
    self->landKick = 0;
    self->landTime = 0;
    self->landVel = 0;
}

/* @from 0x082a58 */
void CCamShake_Reset3(CCamShake *self)
{
    CCamShake_Clear3(self);
}

/* How much a spring is damped at the scaled speed x: by its size, or above 1 by the root of it. */
static float Damping(float x)
{
    if (x < 0)
        x = -x;
    if (1.0f < x)
        x = sqrtf(x);
    return x;
}

/* @from 0x082a74
   A landing starts 0.4 seconds of bounce, kicked by its strength. */
void CCamShake_Update3(CCamShake *self)
{
    const CRidgeCar *car = self->car;

    if (car->jumpScore != 0 && self->landTime <= 0) {
        self->landPos = 0;
        self->landTime = 0.4f;
        self->landVel = (car->jumpScore * 0.8f + 0.2f) * 50.0f;
    }
    if (0 < self->landTime) {
        self->landTime = self->landTime - 1.0f / 60;
        if (self->landTime < 0)
            self->landTime = 0;
        self->landPos = self->landPos + self->landVel;
        self->landVel = self->landVel - self->landPos * 0.3f;
        self->landVel = self->landVel - self->landVel * 0.22f * Damping(self->landVel * 0.05f);
    } else {
        self->landPos = 0;
    }
}

/* @from 0x082bd4 */
void CCamShake_Clear2(CCamShake *self)
{
    self->hitTime = 0;
    self->hitVel = 0;
}

/* @from 0x082be0 */
void CCamShake_Reset2(CCamShake *self)
{
    CCamShake_Clear2(self);
}

/* @from 0x082bfc
   A hit harder than 1.11 starts half a second of shaking, kicked sideways by its strength. The car's hit
   is cleared as it is read; the original compares against the cleared value, which is always 0. */
void CCamShake_Update2(CCamShake *self)
{
    CRidgeCar *c = self->car;
    float v = c->peakHitSpeed;

    c->peakHitSpeed = 0;
    if (1.111112f < v || v < -1.111112f) {
        if (self->hitTime <= 0) {
            float x;

            self->hitPos = 0;
            self->hitTime = 0.5f;
            x = (v < 0 ? -v : v) - 1.111112f;
            x = x / 5.55556011f;
            if (1.0f < x)
                x = 1.0f;
            x = x * 0.4f + 0.6f;
            if (0 < v)
                self->hitVel = x * 50.0f;
            else
                self->hitVel = x * -50.0f;
        }
    }
    if (0 < self->hitTime) {
        self->hitTime = self->hitTime - 1.0f / 60;
        if (self->hitTime < 0)
            self->hitTime = 0;
        self->hitPos = self->hitPos + self->hitVel;
        self->hitVel = self->hitVel - self->hitPos * 0.3f;
        self->hitVel = self->hitVel - self->hitVel * 0.2f * Damping(self->hitVel / 20.0f);
    } else {
        self->hitPos = 0;
    }
}

/* @from 0x082dc0
   Puts the shake on a car, at rest. */
void CCamShake_Init(CCamShake *self, CRidgeCar *car)
{
    self->car = car;
    CCamShake_Reset1(self);
    CCamShake_Reset2(self);
    CCamShake_Reset3(self);
}

/* @from 0x082df8 */
void CCamShake_Reset(CCamShake *self)
{
    (void)self;
}

/* @from 0x082e00 */
void CCamShake_Update(CCamShake *self)
{
    CCamShake_Update1(self);
    CCamShake_Update2(self);
    CCamShake_Update3(self);
}
