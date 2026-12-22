/* The 3D sound object: the listener's place, speed and orientation, the banks' tables of distances,
   and the 32 voices with their places. Each step turns every placed voice into a pan angle, a volume
   by its distance and a Doppler pitch, and stops voices that cannot be heard any more. The volume is
   1 inside a sound's near distance and falls linearly to its far one. */
#include <math.h>

#include "sound/SasVoice.h"
#include "sound/SasVoiceTable.h"
#include "sound/Sound3D.h"
#include "sound/SoundBus.h"
#include "sound/SoundMath.h"

static inline Vec4 At(Vec3 v) { return v4_make(v.x, v.y, v.z, 1.0f); }

/* @from 0x114234
   Takes the 3D settings from the mixer configuration and clears the listener,
   the bank tables and the voices. */
int C3DSound_SetUp(C3DSound *self)
{
    const Sound3DConfig *cfg = GetSound3DParams();
    int i;

    self->distanceRange = cfg->distanceRange;
    self->dopplerScale = cfg->dopplerRange;
    self->doppler = cfg->dopplerLimit;
    self->lmove.z = 0;
    self->lmove.y = 0;
    self->lmove.x = 0;
    self->lup.z = 0;
    self->lup.y = 0;
    self->lup.x = 0;
    self->lvel.z = 0;
    self->lvel.y = 0;
    self->lvel.x = 0;
    self->lpos.z = 0;
    self->lpos.y = 0;
    self->lpos.x = 0;
    for (i = 0; i < 64; i++)
        self->bank[i] = NULL;
    for (i = 0; i < 32; i++) {
        self->v[i].active = 0;
        self->v[i].params = 0;
        self->v[i].req = 0;
        self->v[i].x.z = 0;
        self->v[i].x.y = 0;
        self->v[i].x.x = 0;
        self->v[i].vel.z = 0;
        self->v[i].vel.y = 0;
        self->v[i].vel.x = 0;
        self->v[i].pos.z = 0;
        self->v[i].pos.y = 0;
        self->v[i].pos.x = 0;
    }
    return 0;
}

/* @from 0x114300
   The 3D update. When the listener moves, rebuilds the listener's view
   and, for every voice registered since the last update, sets its pan from the
   angle to the listener, its attenuation from the distance, and its pitch from the Doppler
   shift of the relative velocity (clamped to the configured limit), stopping voices that
   become inaudible. flags >> 4 is the frame time. */
int C3DSound_Step(C3DSound *self, int flags)
{
    Vec4 t;
    Vec4 rel;
    Vec4 a;
    Vec4 b;
    Vec4 na;
    Vec4 nb;
    int i;

    if (self->lmove.x == 0.0f && self->lmove.y == 0.0f && self->lmove.z == 0.0f)
        return 0;
    t.x = self->lpos.x + self->lmove.x;
    t.y = self->lpos.y + self->lmove.y;
    t.z = self->lpos.z + self->lmove.z;
    Sound3DLoadViewMatrix(&self->lpos, &t, &self->lup);
    for (i = 0; i < 32; i++) {
        if (self->v[i].active == 1) {
            SasVoice *sv = GetSasVoice(0, i);
            Sound3DParams *p;
            float ang, dist, f;

            Vec4 pos = At(self->v[i].pos), vel = At(self->v[i].vel);

            self->v[i].active = 0;
            Sound3DTransformPoint(&rel, &pos);
            if (0.0f < rel.z) {
                if (0.0f < rel.x)
                    ang = 3.14159274f - Sound3DAtan(rel.x / rel.z);
                else
                    ang = -3.14159274f - Sound3DAtan(rel.x / rel.z);
            } else if (rel.z == 0.0f) {
                if (rel.x < 0.0f)
                    ang = 1.57079637f;
                else
                    ang = 0.0f;
            } else {
                ang = -Sound3DAtan(rel.x / rel.z);
            }
            sv->setPan = (int16_t)rr_f2i(ang / 0.0247f);
            dist = sqrtf(rel.x * rel.x + rel.y * rel.y + rel.z * rel.z);
            p = self->v[i].params;
            if (dist < p->nearDist)
                sv->gain = 1.0f;
            else if (dist < p->midDist)
                sv->gain = 1.0f - (dist - p->nearDist) / (p->farDist - p->nearDist);
            else if (dist < p->farDist)
                sv->gain = 1.0f - (p->midDist - p->nearDist) / (p->farDist - p->nearDist);
            else
                sv->gain = 0.0f;
            Sound3DVecSub(&a, &vel, &self->lvel);
            Sound3DVecSub(&b, &pos, &self->lpos);
            if ((a.x == 0.0f && a.y == 0.0f && a.z == 0.0f) || (b.x == 0.0f && b.y == 0.0f && b.z == 0.0f)) {
                f = 1.0f;
            } else {
                float c, ang2, len, dt;

                Sound3DVecNormalize(&na, &a);
                Sound3DVecNormalize(&nb, &b);
                c = Sound3DVecDot(&na, &nb);
                if (!(-1.0f <= c))
                    continue;
                if (!(c <= 1.0f))
                    continue;

                ang2 = Sound3DAcos(c);
                len = Sound3DVecLength(&a);
                dt = (float)((uint32_t)flags >> 4);
                f = 1.0f - self->dopplerScale * len * Sound3DCos(ang2) * 60.0f / dt / 340.0f;
            }
            if (self->doppler < f)
                f = self->doppler;
            if (f < 1.0f / self->doppler)
                f = 1.0f / self->doppler;
            SetVoicePitchScale(i, f);
            if (1.5f < sv->gain)
                sv->gain = 1.5f;
            if (sv->gain <= 0.001f)
                Sound3DKeyOff(self->v[i].req);
        }
    }
    return 0;
}

/* @from 0x1147a0
   Gives voice ch the 3D parameters of sound idx of bank b. */
void C3DSound_SetToneParams(C3DSound *self, int ch, uint16_t b, uint16_t idx)
{
    if ((uint32_t)ch < 32)
        self->v[ch].params = &self->bank[b][idx];
}

/* @from 0x1147dc
   Registers sound r's voice for this update at a position with a velocity. */
void C3DSound_PlaceVoice(C3DSound *self, SoundReq *r, const Vec4 *pos, const Vec4 *vel, const Vec4 *x)
{
    int ch = r->ch;

    if ((uint32_t)ch >= 32)     /* the tone did not start: the original writes past the voices */
        return;

    self->v[ch].active = 1;
    self->v[ch].pos.x = pos->x;
    self->v[ch].pos.y = pos->y;
    self->v[ch].pos.z = pos->z;
    self->v[ch].vel.x = vel->x;
    self->v[ch].vel.y = vel->y;
    self->v[ch].vel.z = vel->z;
    self->v[ch].x.x = x->x;
    self->v[ch].x.y = x->y;
    self->v[ch].x.z = x->z;
    self->v[ch].req = r;
}

/* @from 0x114854
   Sets voice ch's pitch offset in its request and on the voice. */
void C3DSound_SetPitch(C3DSound *self, int ch, int16_t pitch)
{
    self->v[ch].req->pitch = pitch;
    SetVoicePitch(ch, pitch);
}

/* @from 0x114890
   Sets the listener's position, velocity, movement and up vectors. */
void C3DSound_SetListener(C3DSound *self, const Vec4 *pos, const Vec4 *vel, const Vec4 *move, const Vec4 *up)
{
    self->lpos.x = pos->x;
    self->lpos.y = pos->y;
    self->lpos.z = pos->z;
    self->lvel.x = vel->x;
    self->lvel.y = vel->y;
    self->lvel.z = vel->z;
    self->lmove.x = move->x;
    self->lmove.y = move->y;
    self->lmove.z = move->z;
    self->lup.x = up->x;
    self->lup.y = up->y;
    self->lup.z = up->z;
}

/* @from 0x1148f4
   Sets bank b's 3D parameter table. */
int C3DSound_SetBankParams(C3DSound *self, int n, uint16_t b, Sound3DParams *p)
{
    self->bank[b] = p;
    return 0;
}

/* @from 0x11490c
   Forgets the last bank's 3D parameters, which are part of its file. */
int C3DSound_FreeLastParams(C3DSound *self)
{
    int i;

    for (i = 63; i >= 0; i--) {
        if (self->bank[i]) {
            self->bank[i] = NULL;
            break;
        }
    }
    return 0;
}

/* @from 0x114958
   The distance attenuation of sound idx of bank b at a position: 1 inside its
   near distance, falling linearly towards its far distance, 0 beyond. */
float C3DSound_Attenuation(C3DSound *self, const Vec4 *pos, uint16_t b, uint16_t idx)
{
    Vec3 d;
    float dist;

    d = v3_make(self->lpos.x - pos->x, self->lpos.y - pos->y, self->lpos.z - pos->z);
    dist = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (dist < self->bank[b][idx].nearDist)
        return 1.0f;
    if (dist < self->bank[b][idx].midDist)
        return 1.0f - (dist - self->bank[b][idx].nearDist) / (self->bank[b][idx].farDist - self->bank[b][idx].nearDist);
    if (dist < self->bank[b][idx].farDist)
        return 1.0f - (self->bank[b][idx].midDist - self->bank[b][idx].nearDist) / (self->bank[b][idx].farDist - self->bank[b][idx].nearDist);
    return 0.0f;
}
