/* What is heard of one car: one CEngineSound for each car on the grid. It owns two rows of sounds, a
   voice each: row 0 the engine's own, row 1 the tyres, walls and wind that every car shares. For the
   player's own car, seen from the car or close behind, they play flat; else they stand in the world at
   the car, with the speed of its last step. At most four voices start in a frame. */
#include "race/RidgeCarBase.h"
#include "sequence/InfoBase.h"
#include "sequence/RaceView.h"
#include "sound/EngineSound.h"
#include "sound/RaceSound.h"
#include "sound/Sound.h"
#include "sound/Sound3D.h"
#include "sound/SoundBus.h"
#include "sound/SoundMath.h"
#include "system/DataBase.h"

/* The engine sound of each car on the grid. */
CEngineSound g_engineSounds[12];

/* A level kept within 0 to 127. */
static int ClampLevel(int v)
{
    return v < 0 ? 0 : v > 127 ? 127 : v;
}

/* A point of the course in metres, where the sounds are placed. */
static Vec4 Metres(const Vec4 *p)
{
    return v4_make(p->x / 1000.0f, p->y / 1000.0f, p->z / 1000.0f, 1.0f);
}

static float ListenerDistance(const Vec4 *p)
{
    Vec3 a = v3_from4(Metres(p)), b = v3_from4(g_raceSound.listener);

    return Vec3_Distance(&a, &b);
}

/* An entry of one of the course's tables. They follow each other in one file, so a place just past
   the end of one reads the next. */
static int Wall(int table, int at)
{
    int i = table * g_raceSound.wallSize + at;

    return i < 0 || i >= WALL_TABLES * g_raceSound.wallSize ? 0 : g_raceSound.wall[0][i];
}

/* A step of an idling sound. The six follow each other in one file: the step after a sound's last is
   the next one's first. */
static const IdlingStep *Idle(int sound, int step)
{
    int i = sound * 160 + step;

    return &g_raceSound.idling[0]->step[0] + (i > 959 ? 959 : i);
}

/* Follows the camera's view, keeping the last one. */
static void SetView(CEngineSound *self, int v)
{
    self->lastView = self->view;
    self->view = v & 0xff;
}

/* Lets the sounds wait from nothing again and marks the engine running. */
static void Run(CEngineSound *self)
{
    int i;

    for (i = 0; i < 16; i++) {
        self->slot[0][i].wait = 0;
        self->slot[1][i].wait = 0;
    }
    self->run = ENGINE_RUNNING;
}

/* The speed of the last step. */
static Vec4 StepVelocity(const CEngineSound *self)
{
    return v4_make(self->pos.x - self->last.x, self->pos.y - self->last.y, self->pos.z - self->last.z, 0.0f);
}

/* @from 0x0c80a8
   Starts voice [i][j] if it is free and fewer than four voices started this frame: flat in the near
   views of the player's car, else at the car. Returns 1 when it started; a sound that its own chance
   held back counts as started. */
int CEngineSound_StartVoice(CEngineSound *self, float vol, uint16_t name, uint8_t tone, int16_t pan, int16_t pitch, int i, int j)
{
    Slot *s = &self->slot[i][j];
    int r;

    if (self->started++ >= 4)
        return 0;
    if (s->state != SLOT_FREE)
        return 0;
    if ((self->view < 2 || self->view == 3) && (self->flags & 1)) {
        r = SoundKeyOnBus(name, tone, 0, pan, pitch, &s->req, vol);
        if (r == 0 || r == NUSOUND_CHANCE) {
            s->state = SLOT_2D;
            return 1;
        }
    } else {
        Vec4 vel = StepVelocity(self);
        Vec4 x = v4_make(0.0f, 0.0f, 0.0f, 0.0f);

        r = Sound3DKeyOnBus(name, tone, 0, 0, pitch, vol, &self->pos, &vel, &x, &s->req);
        if (r == 0 || r == NUSOUND_CHANCE) {
            s->state = SLOT_3D;
            return 1;
        }
    }
    return 0;
}

/* @from 0x0c827c
   Starts voice [i][j] flat, on bus 1 for row 0 and bus 0 for row 1, or bus 3 for a car other than the
   player's. Returns 1 when it started, -1 when four voices already started this frame, 0 when the
   voice is busy, else the library's error. */
int CEngineSound_StartFlatVoice(CEngineSound *self, float vol, uint16_t name, uint8_t tone, int16_t pan, int16_t pitch, int i, int j)
{
    Slot *s = &self->slot[i][j];
    int r = 0;
    int bus;

    if (self->started++ >= 4)
        return -1;
    if (self->flags & 1)
        bus = i == 0;
    else
        bus = 3;
    if (s->state == SLOT_FREE) {
        r = SoundKeyOnBus(name, tone, bus, pan, pitch, &s->req, vol);
        if (r == 0 || r == NUSOUND_CHANCE) {
            s->state = SLOT_2D;
            return 1;
        }
    }
    return r;
}

/* @from 0x0c8360
   Stops voice [i][j]; one placed at the player's car while its sound is held is first moved far away,
   so that its end is not heard. Returns 1 when one was stopped. */
int CEngineSound_StopVoice(CEngineSound *self, int i, int j)
{
    Slot *s = &self->slot[i][j];

    switch (s->state) {
    case SLOT_2D:
        nuSoundKeyOff(&s->req);
        s->state = SLOT_FREE;
        return 1;
    case SLOT_3D:
        if (self->hold != 0 && (self->flags & 1)) {
            Vec4 p = v4_make(-30000.0f, -30000.0f, -30000.0f, 0.0f);
            Vec4 none = v4_make(0.0f, 0.0f, 0.0f, 0.0f);

            Sound3DMove(&p, &none, &none, &s->req);
        }
        Sound3DKeyOff(&s->req);
        s->state = SLOT_FREE;
        return 1;
    }
    return 0;
}

/* @from 0x0c84a4
   Updates voice [i][j]: pan, pitch and volume of a flat one; the pitch alone of one in the world far
   from the listener, else its place, speed (none when the camera cuts), pitch and volume. Returns 1
   when it plays. */
int CEngineSound_UpdateVoice(CEngineSound *self, float vol, int16_t pan, int16_t pitch, int i, int j, int force)
{
    Slot *s = &self->slot[i][j];
    int cut = g_raceSound.camera->cameraCut;

    switch (s->state) {
    case SLOT_3D:
        if (force || self->distance < 20.0f || cut) {
            Vec4 x = v4_make(0.0f, 0.0f, 0.0f, 0.0f);
            Vec4 vel = cut ? x : StepVelocity(self);

            Sound3DUpdate(0, pitch, vol, &self->pos, &vel, &x, &s->req);
        } else {
            nuSoundSetPitch(pitch, &s->req);
        }
        return 1;
    case SLOT_2D:
        nuSoundSetVolPanPitch(&s->req, pan, pitch, vol);
        return 1;
    }
    return 0;
}

/* @from 0x0c8618
   Frees voice [i][j] if it has ended and returns 1 then, else -1. */
int CEngineSound_ReapVoice(CEngineSound *self, int i, int j)
{
    Slot *s = &self->slot[i][j];

    if (s->state != SLOT_FREE && SoundHasEnded(&s->req) == 1) {
        s->state = SLOT_FREE;
        return 1;
    }
    return -1;
}

/* @from 0x0c8694
   The volume of a sound for the view (views 3 and 5 use the far one) times the sound's own. sel 11
   goes by the last view. */
float CEngineSound_ViewVolume(CEngineSound *self, int sel, const Sample *s)
{
    int mode = sel == 11 ? self->lastView : (int)self->view;
    float v;

    if (mode == 3 || mode == 5)
        v = s->farVolume / 100.0f;
    else
        v = s->nearVolume / 100.0f;
    return v * (s->volume / 100.0f);
}

/* How far level is between two limits, 0 to 1. */
static float Ramp(int level, int from, int to)
{
    if (level <= from)
        return 0;
    if (level < to)
        return (float)(level - from) / (float)(to - from);
    return 1.0f;
}

/* @from 0x0c8704
   How strongly sound i of a row sounds, 0 to 1, by its kind (ended: 1 when its voice has just ended,
   else -1; the tests for 0 are the original's and never hold): 1 and 2 follow the gas up and down between the sound's two limits, 3 the
   brake; 6 and 7 sound on a gear change up or down; 8 is the pair of tyre noises; 9 and 12 to 18
   sound in one gear each (reverse, then 1 to 7); 10 is the wall beside the car and 11 its echo, each
   from the wall's side (*pan); 19 sounds as the gas falls below the limit; 20 is the turbo blowing
   off; 21 the nitro. */
float CEngineSound_SampleStrength(CEngineSound *self, int ended, const Sample *s, int i, int16_t *pan)
{
    CCarBufferPSP *car = &self->car->base;
    float r = 0;

    *pan = 0;
    switch (s->kind) {
    case 0:
        r = 1.0f;
        break;
    case 1:
        r = Ramp(self->gasLevel, s->from, s->to);
        break;
    case 2:
        if (self->gasLevel <= s->from)
            r = 1.0f;
        else if (self->gasLevel < s->to)
            r = 1.0f - (float)(self->gasLevel - s->from) / (float)(s->to - s->from);
        else
            r = 0;
        break;
    case 3:
        r = Ramp(self->brakeLevel, s->from, s->to);
        break;
    case 6:
        if (self->gear == self->lastGear + 1 || ended == 0)
            r = 1.0f;
        break;
    case 7:
        if (self->gear == self->lastGear - 1 || ended == 0)
            r = 1.0f;
        break;
    case 8:
        /* the surface under the car decides which tone the two are */
        if (i == 3) {
            r = 1.0 - self->toneMix;
            if (car->jumpEvent)
                r = 0;
            g_mapEmitter.set->samples[3].tone = (uint8_t)self->surfaceTone[0].tone;
        } else if (i == 5) {
            r = self->toneMix;
            if (car->jumpEvent)
                r = 0;
            g_mapEmitter.set->samples[5].tone = (uint8_t)self->surfaceTone[1].tone;
        }
        break;
    case 9:
        if (self->gear == -1)
            r = 1.0f;
        break;
    case 10:
        if (self->wallSide == 1) {
            r = self->wallVolume * Wall(WALL_RIGHT, self->wallIndex) / 75.0f;
            *pan = self->wallPan + 64;
        }
        if (self->wallSide == 2) {
            r = self->wallVolume * Wall(WALL_LEFT, self->wallIndex) / 75.0f;
            *pan = self->wallPan - 64;
        }
        break;
    case 11: {
        int left = Wall(WALL_ECHO_LEFT, self->wallIndex);
        int right = Wall(WALL_ECHO_RIGHT, self->wallIndex);

        if (right >= 80 && left >= 80) {        /* a tunnel */
            r = right / 80.0f;
        } else {
            if (self->wallSide == 1) {
                r = self->wallVolume * right / 60.0f;
                *pan = self->wallPan + 64;
            }
            if (self->wallSide == 2) {
                r = self->wallVolume * left / 60.0f;
                *pan = self->wallPan - 64;
            }
        }
        break;
    }
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
        if (self->gear == s->kind - 11)
            r = 1.0f;
        break;
    case 19:
        if ((s->from >= self->gasLevel && s->from < self->lastGasLevel) || ended == 0)
            r = 1.0f;
        break;
    case 20:
        if (ended == 0) {
            r = self->boostBlowLevel;
            if (-car->boostPressure > self->lastBoost + 0.05f)
                self->boostBlowLevel = 0;
        } else if (self->lastBoost - 0.2f > -car->boostPressure && self->lastBoost > 0.8f) {
            r = self->boostBlowLevel = self->lastBoost > 1.0f ? 1.0f : self->lastBoost;
        } else {
            self->boostBlowLevel = 0;
        }
        self->lastBoost = -car->boostPressure;
        break;
    case 21:
        r = car->boostShare;
        break;
    }
    return r;
}

/* @from 0x0c8bf4
   Steps a row of the sounds (add: the time a silent one has waited; start lets new voices start).
   Each sound this car uses gets its strength, scaled by the view's volume and its volume curve, and
   the pitch of its pitch curve, both over the revs or the speed. It starts when it is free, loud
   enough and has waited long enough, stops when it has gone quiet, else its voice is updated. A
   sound too quiet to work out keeps the pitch of the one before it. After row 0 the state is kept for
   the next frame. */
void CEngineSound_StepRow(CEngineSound *self, int row, int add, int start)
{
    SampleSet *set = row ? g_mapEmitter.set : g_carEmitters[self->id].set;
    int16_t pan = 0, pitch = 0;
    int i;

    for (i = 0; i < set->count; i++) {
        const Sample *s = &set->samples[i];
        Slot *slot = &self->slot[row][i];
        float vol = 0;

        if ((self->flags & 2) && row && i != 5 && i != 9)
            continue;
        if ((self->flags & 1) && row && i == 9)
            continue;
        if (self->run != ENGINE_STOPPING) {
            int ended = slot->req.key ? CEngineSound_ReapVoice(self, row, i) : -1;
            float strength = CEngineSound_SampleStrength(self, ended, s, i, &pan);
            float viewed = strength < 0.001f ? 0 : CEngineSound_ViewVolume(self, self->view, s);

            if (!(strength < 0.001f) && !(viewed < 0.001f)) {
                int x = s->bySpeed ? self->speedIndex : self->revIndex;
                float curve = EngineTableLerp(x, slot->volumeCurve);

                pitch = (int)EngineTableLerp(x, slot->pitchCurve) + s->basePitch;
                if (s->kind == 21) {
                    if (slot->state != SLOT_FREE) {
                        pitch = pitch + self->pitchRise;
                        self->pitchRise++;
                    } else {
                        self->pitchRise = 0;
                    }
                }
                vol = curve * strength * viewed * self->nearScale;
            }
        }
        if (slot->state == SLOT_FREE) {
            if (0.1f < vol) {
                if (slot->wait >= s->restartWait && start
                    && CEngineSound_StartVoice(self, vol, s->name, s->tone, pan, pitch, row, i))
                    slot->wait = 0;
            } else {
                slot->wait += add;
            }
        } else {
            if (vol < 0.001f)
                CEngineSound_StopVoice(self, row, i);
            else
                CEngineSound_UpdateVoice(self, vol, pan, pitch, row, i, start);
        }
    }
    if (row == 0) {
        self->lastGasLevel = self->gasLevel;
        self->lastGear = self->gear;
        self->last = self->pos;
    }
}

/* @from 0x0c8fec
   Sets the sound up for a car, id being set: takes the curves of its engine's sounds and of the
   shared ones, frees every voice, places it at the car and scales its revs so that the car's highest
   come out at 10000. The player's car follows the camera's view, others use view 1. */
void CEngineSound_Setup(CEngineSound *self, CRidgeCar *car)
{
    const CEmitter *own = &g_carEmitters[self->id];
    int i;

    self->car = car;
    for (i = 0; i < own->set->count; i++) {
        self->slot[0][i].volumeCurve = own->slot[i].volumeCurve;
        self->slot[0][i].pitchCurve = own->slot[i].pitchCurve;
    }
    for (i = 0; i < g_mapEmitter.set->count; i++) {
        self->slot[1][i].volumeCurve = g_mapEmitter.slot[i].volumeCurve;
        self->slot[1][i].pitchCurve = g_mapEmitter.slot[i].pitchCurve;
    }
    Run(self);
    self->flags = car->base.carType;
    self->gasLevel = 0;
    self->brakeLevel = 0;
    self->gear = 0;
    self->revIndex = 0;
    self->speedIndex = 0;
    SetView(self, self->flags & 1 ? g_raceSound.camera->cameraMode : 1);
    self->wallIndex = 0;
    self->pos = Metres(&car->base.pos);
    for (i = 0; i < 16; i++) {
        self->slot[0][i].state = self->slot[1][i].state = SLOT_FREE;
        self->slot[0][i].wait = self->slot[1][i].wait = 0;
        CSound_ClearBankInfo(&g_sound, &self->slot[0][i].req);
        CSound_ClearBankInfo(&g_sound, &self->slot[1][i].req);
    }
    for (i = 0; i < 4; i++)
        self->revHist[i] = 0;
    self->distance = 0;
    self->idling = SoundRandom() % 6;
    self->lastView = 1;
    self->clearedOnSetup160 = 0;
    self->wallPan = 0;
    self->wallSide = 0;
    self->surface[0] = self->surface[1] = 0;
    self->lastGear = 0;
    self->lastGasLevel = 0;
    self->last = self->pos;
    self->wallVolume = 0;
    self->boostBlowLevel = 0;
    self->lastBoost = 0;
    self->revScale = 10000.0f / (float)DbShort(CDataBase_Get(&g_carDataBase, "MaxRev", car->base.name.name, 0, 0));
}

/* @from 0x0c9310
   The step of a frame (start: bit 0 lets the engine's sounds start, bit 1 the shared ones). The gas
   and the revs are means over the last frames, so that the sound follows the car smoothly. The
   player's car also has the wall and side noises and sets the wind's volume; in a replay, and among
   the others always, a car near the listener is louder. Before the start the others idle: a step of
   their idling sound every three frames. */
void CEngineSound_Step(CEngineSound *self, int start)
{
    CRaceSound *g = &g_raceSound;
    CCarBufferPSP *car = &self->car->base;

    if (car->active == 0 || car->carType == 0x8001)
        return;
    if (g_raceInfo->sequenceNumber != 3 || g->count < 4)
        CEngineSound_SetMute(self, car->hidden ? 1 : 0);
    CEngineSound_StepHold(self);
    if (self->run != ENGINE_STOPPING) {
        int sum = 0;
        int k;

        for (k = 3; k > 0; k--)
            self->revHist[k] = self->revHist[k - 1];
        for (k = 7; k > 0; k--) {
            self->gasHist[k] = self->gasHist[k - 1];
            sum += self->gasHist[k];
        }
        self->revHist[0] = rr_f2i(car->rpm * self->revScale);
        self->gasHist[0] = rr_f2i(car->gas * 127.0f);
        self->revIndex = (self->revHist[0] + self->revHist[1] + self->revHist[2] + self->revHist[3]) / 4 / 10;
        self->gasLevel = ClampLevel((self->gasHist[0] + sum + self->gasLevel * 8 + 10) / 16);
        self->brakeLevel = ClampLevel(rr_f2i(car->brake * 127.0f));
        self->gear = car->gear;
        self->speedIndex = rr_f2i(car->speed * 0.216f);
        self->wallIndex = rr_f2i(car->course.courseT) / 2;
    }
    if (self->flags & 1) {
        if (g_raceInfo->replay)
            self->wallIndex = rr_f2i(g->camera->followDistance) / 2;
        self->started = 0;
        self->pos = Metres(&car->pos);
        CEngineSound_StepSurfaceTones(self);
        CEngineSound_StepWall(self);
        CEngineSound_StepSideNoise(self);
        SetBusPanVolume(1, 64, Wall(WALL_COURSE_NOISE, self->wallIndex) / 50.0f);
        if (g->camera->cameraCut)
            SetView(self, g->camera->cameraMode);
        self->distance = ListenerDistance(&car->pos);
        self->nearScale = 1.0f;
        if (g_raceInfo->replay && self->view != 0 && self->view != 3 && g_raceInfo->clock > 0 && self->distance < 20.0f)
            self->nearScale = (20.0f - self->distance) / 20.0f + 1.0f;
    } else {
        self->pos = Metres(&car->pos);
        if (self->run != ENGINE_STOPPING) {
            int left;

            self->started = 2;
            CEngineSound_StepSurfaceTones(self);
            self->distance = ListenerDistance(&car->pos);
            self->nearScale = 1.0f;
            if (g_raceInfo->phase != RACE_COUNTDOWN && self->distance < 20.0f) {
                if (g_raceInfo->replay)
                    self->nearScale = (20.0f - self->distance) / 20.0f + 1.0f;
                else
                    self->nearScale = (20.0f - self->distance) * 0.6f / 20.0f + 1.0f;
            }
            left = -g_raceInfo->clock / 50;
            if (left > 0 && g_raceInfo->sequenceNumber != 3) {
                const IdlingStep *now, *next;

                left = 481 - left;
                if (left < 0)
                    left = 0;
                now = Idle(self->idling, left / 3);
                next = Idle(self->idling, left / 3 + 1);
                self->gasLevel = ClampLevel(now->level);
                self->revIndex = rr_f2i((float)((now->revs * (3 - left % 3) + next->revs * (left % 3)) * 100)
                                        / 3.0f * self->revScale) / 10;
            }
        }
    }
    if (self->hold == 1)
        self->run = ENGINE_STOPPING;
    else if (self->hold == 2)
        Run(self);
    CEngineSound_StepRow(self, 0, 17, start & 1);
    CEngineSound_StepRow(self, 1, 17, start & 2);
}

/* @from 0x0c9a80
   Steps the hold: the player's car is held while the camera cuts and released after it, unless the
   race's sound is held; others follow the race's hold or their own mute. */
void CEngineSound_StepHold(CEngineSound *self)
{
    int all = g_raceSound.hold;

    if (self->flags & 1) {
        int cut = g_raceSound.camera->cameraCut;

        switch (self->hold) {
        case 0:
            if (cut)
                self->hold = 1;
            break;
        case 1:
            if (!cut)
                self->hold = 2;
            break;
        case 2:
            self->hold = 0;
            break;
        }
        if (all)
            self->hold = all;
    } else {
        self->hold = all ? all : self->mute;
    }
}

/* @from 0x0c9b24
   Mutes the car or not; the call after a mute releases it. */
void CEngineSound_SetMute(CEngineSound *self, int16_t on)
{
    if (self->mute == 1 && on == 0)
        self->mute = 2;
    else
        self->mute = on;
}

/* @from 0x0c9b54
   Stops everything the car makes heard. */
void CEngineSound_Stop(CEngineSound *self)
{
    self->run = ENGINE_STOPPING;
    CEngineSound_StepRow(self, 0, 17, 1);
    CEngineSound_StepRow(self, 1, 17, 1);
    if (self->flags & 1) {
        CEngineSound_StopVoice(self, 1, 10);
        CEngineSound_StopVoice(self, 1, 11);
    }
}

/* @from 0x0c9bd8
   Takes the surfaces under the rear wheels and how much they slip, the mix of the two tyre noises.
   When the surface has other tones than the noises that play, they stop and take the new ones. */
void CEngineSound_StepSurfaceTones(CEngineSound *self)
{
    CCarBufferPSP *car = &self->car->base;
    int i, top;

    for (i = 0; i < 2; i++)
        self->surface[i] = car->course.wheelSurface[2 + i];
    self->toneMix = car->slip[0];
    car->slip[0] = 0;
    top = self->surface[0] > self->surface[1] ? self->surface[0] : self->surface[1];
    if (self->surfaceTone[0].tone != g_surfaceToneR[top]) {
        CEngineSound_StopVoice(self, 1, 3);
        self->surfaceTone[0].tone = g_surfaceToneR[top];
    }
    if (self->surfaceTone[1].tone != g_surfaceToneS[top]) {
        CEngineSound_StopVoice(self, 1, 5);
        self->surfaceTone[1].tone = g_surfaceToneS[top];
    }
}

/* @from 0x0c9d2c
   The wall beside the car: the road's heading seen from the camera gives the pan, the distance to the
   wall the volume (full within 2 metres, silent beyond 6), the car's side of the road the wall's
   side. */
void CEngineSound_StepWall(CEngineSound *self)
{
    const CCarBufferPSP *car = &self->car->base;
    float x = car->wallOffset[0], z = car->wallOffset[2];
    float d2 = x * x + z * z;
    Angle a = { car->course.roadHeading - g_raceSound.camera->angleY };

    self->wallPan = rr_f2i(WrapAngleSplitTurn(&a)->a * 40.44f);
    if (d2 > 36000000.0f)
        self->wallVolume = 0;
    else if (d2 < 4000000.0f)
        self->wallVolume = 1.0f;
    else
        self->wallVolume = (36000000.0f - d2) / 32000000.0f;
    self->wallSide = 0;
    if (self->wallVolume > 0)
        self->wallSide = car->course.lateral > 0 ? 1 : 2;
}

/* @from 0x0c9e6c
   What sounds beside the road (sounds 10 and 11 of row 1, one a side): the course's tables give each
   side's tone, 0 or 1, and its volume. */
void CEngineSound_StepSideNoise(CEngineSound *self)
{
    int i;

    for (i = 0; i < 2; i++) {
        float vol = Wall(WALL_SIDE_VOLUME + i, self->wallIndex) / 100.0f;
        int kind = Wall(WALL_SIDE_TONE + i, self->wallIndex);
        int16_t pan = i ? self->wallPan + 64 : self->wallPan - 64;
        int j = 10 + i;

        if (kind >= 2 || kind < 0)      /* below 0 the original read before its list of tones */
            continue;
        if (0.1f < vol) {
            if (g_raceSound.hold == 0) {
                CEngineSound_ReapVoice(self, 1, j);
                if (self->slot[1][j].state != SLOT_FREE) {
                    CEngineSound_UpdateVoice(self, vol, pan, 0, 1, j, 1);
                    continue;
                }
            } else if (g_raceSound.hold == 1) {
                CEngineSound_StopVoice(self, 1, j);
                continue;
            }
            CEngineSound_StartFlatVoice(self, vol, 562, g_sideNoiseTone[kind], pan, 0, 1, j);
        } else if (self->slot[1][j].state != SLOT_FREE) {
            CEngineSound_StopVoice(self, 1, j);
        }
    }
}
