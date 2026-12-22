/* The single sounds of a race, checked for each frame: the player's hits with walls and cars (louder
   the harder, panned by the angle), landings and gear changes of every car, the nitro, the filled
   tanks and the last lap, and what flies about the course. In a replay the player's own are placed at
   his car. They are all tones of the race's bank, 562. */
#include <math.h>

#include "race/CourseEmitter.h"
#include "race/Race2DBase.h"
#include "race/RidgeCarBase.h"
#include "sequence/InfoBase.h"
#include "sound/DjCheck.h"
#include "sound/Sound.h"
#include "sound/Sound3D.h"
#include "system/MainLoopJob.h"

/* The last hits. */
float g_djWallHitPan;
float g_djWallHitDamage;
float g_djCarHitPan;
float g_djCarHitDamage;
SoundReq g_djBoostSound;

static int Paused(void)
{
    return g_mainLoopJob->pauseMenuOpen || g_mainLoopJob->paused;
}

/* The volume of one of the player's sounds; a replay plays them all alike. */
static float Volume(float v)
{
    return g_raceInfo->replay ? 1.0f : v;
}

/* The pan of a hit from its angle: -1 right to 1 left; a hit from behind pans like one from ahead. */
static float HitPan(float angle)
{
    if (angle > 1.5707964f)
        angle = 3.1415927f - angle;
    else if (angle < -1.5707964f)
        angle = -3.1415927f - angle;
    return -(angle + angle) / 3.1415927f;
}

/* @from 0x08e06c 0x08e088
   Makes the checks with nothing heard. */
void CDjCheck_Init(CDjCheck *self)
{
    int i;

    for (i = 0; i < 4; i++)     /* the original leaves these as the memory was */
        CSound_ClearBankInfo(&g_sound, &self->ambient[i]);
    DjClearCheckState(self);
}

/* @from 0x08e0b4 */
void DjClearCheckState(CDjCheck *self)
{
    self->boostStarted = 0;
    self->fullGauges = 0;
    self->wallWait = 0;
    self->carWait = 0;
}

/* @from 0x08e0c8
   The step of a frame. While the race is paused only what flies about is looked at, to silence it. */
void DjCheckStep(CDjCheck *self)
{
    if (!Paused()) {
        DjCheckWallHit(self);
        DjCheckCarHit(self);
        DjCheckCarSound3(self);
        DjCheckCarSound4(self);
        DjCheckBoostStart(self);
        if (!g_raceInfo->replay) {
            DjCheckBoostGauges(self);
            DjCheckFinalLap(self);
        }
    }
    DjCheckAmbient(self);
}

/* @from 0x08e160
   A hit with a wall: a knock below a damage of 0.8 and a louder one below 1, else a crash. The next is
   not heard for ten frames. */
void DjCheckWallHit(CDjCheck *self)
{
    const CCarBufferPSP *car = &DjGetPlayerCar(self)->base;
    SoundReq h;

    if (self->wallWait > 0) {
        self->wallWait--;
        return;
    }
    if (car->hitKind == 0)
        return;
    self->wallWait = 10;
    g_djWallHitPan = HitPan(car->wallHitAngle.a);
    g_djWallHitDamage = car->wallHitDamage;
    if (g_djWallHitDamage < 0.8f)
        DjPlayFlatCheckSound(self, 0, Volume(0.9f), g_djWallHitPan, &h);
    if (0.8f < g_djWallHitDamage && g_djWallHitDamage < 1.0f)
        DjPlayFlatCheckSound(self, 0, Volume(1.2f), g_djWallHitPan, &h);
    if (1.0f <= g_djWallHitDamage)
        DjPlayFlatCheckSound(self, 1, Volume(1.5f), g_djWallHitPan, &h);
}

/* @from 0x08e388
   A hit with a car, the same way: one sound, louder from a damage of 0.5, 1.5 and 3. */
void DjCheckCarHit(CDjCheck *self)
{
    const CCarBufferPSP *car = &DjGetPlayerCar(self)->base;
    SoundReq h;

    if (self->carWait > 0) {
        self->carWait--;
        return;
    }
    if (car->carHit == 0)
        return;
    self->carWait = 10;
    g_djCarHitPan = HitPan(car->hitTurn.a);
    g_djCarHitDamage = car->hitStrength;
    if (0.5f < g_djCarHitDamage && g_djCarHitDamage < 1.5f)
        DjPlayFlatCheckSound(self, 2, Volume(0.9f), g_djCarHitPan, &h);
    if (1.5f < g_djCarHitDamage && g_djCarHitDamage < 3.0f)
        DjPlayFlatCheckSound(self, 2, Volume(1.2f), g_djCarHitPan, &h);
    if (3.0f <= g_djCarHitDamage)
        DjPlayFlatCheckSound(self, 2, Volume(1.5f), g_djCarHitPan, &h);
}

/* Plays a sound at another car; of the five and more of a wireless battle only half are heard. */
static void PlayAtCar(CDjCheck *self, const CRidgeCar *car, int id, float vol)
{
    SoundReq h;

    if (DjIsRaceMode3(self) && DjCountRaceCars(self) >= 5 && DjRandomPositive(self) % 100 >= 50)
        return;
    if (car->base.hidden == 0)
        DjPlayCheckSound3D(self, id, vol, v3_from4(car->base.pos), v3_make(0.0f, 0.0f, 0.0f), &h);
}

/* @from 0x08e5d4
   Cars landing after a jump: the player's flat, the others' at their place (none in time attack). */
void DjCheckCarSound3(CDjCheck *self)
{
    int i;

    if (DjGetPlayerCar(self)->base.jumpEvent == 3) {
        SoundReq h;

        DjPlayFlatCheckSound(self, 3, 1.5f, 0.0f, &h);
    }
    if (DjIsRaceMode2(self))
        return;
    for (i = 0; i < DjCountRaceCars(self); i++) {
        const CRidgeCar *car = DjGetNthRaceCar(self, i);

        if (car->base.jumpEvent == 3 && car != DjGetPlayerCar(self))
            PlayAtCar(self, car, 3, 1.4f);
    }
}

/* @from 0x08e7a8
   Gear changes, the same way. */
void DjCheckCarSound4(CDjCheck *self)
{
    int i;

    if (DjGetPlayerCar(self)->base.shiftState == 1) {
        SoundReq h;

        DjPlayFlatCheckSound(self, 4, 1.3f, 0.0f, &h);
    }
    if (DjIsRaceMode2(self))
        return;
    for (i = 0; i < DjCountRaceCars(self); i++) {
        const CRidgeCar *car = DjGetNthRaceCar(self, i);

        if (car->base.shiftState == 1 && car != DjGetPlayerCar(self))
            PlayAtCar(self, car, 4, 1.3f);
    }
}

/* @from 0x08e97c
   The nitro, once as it lights. */
void DjCheckBoostStart(CDjCheck *self)
{
    int state = DjGetPlayerCar(self)->base.boostState;

    if (state == 0 || state == 3)
        self->boostStarted = 0;
    if (state == 1 && self->boostStarted == 0) {
        DjPlayFlatCheckSound(self, 5, Volume(1.2f), 0.0f, &g_djBoostSound);
        self->boostStarted = 1;
    }
}

/* @from 0x08ea3c
   What flies about the course: the helicopter, the jet, the fireworks (heard from one place) and the
   plane. Each sounds and is moved while its emitter lives, and is silent while the race is paused. */
void DjCheckAmbient(CDjCheck *self)
{
    static const float volume[4] = {1.2f, 1.2f, 5.0f, 1.2f};
    int i;

    for (i = 0; i < 4; i++) {
        const Emitter *o = FindLiveEmitter(g_courseEmitters, i);
        SoundReq *h = &self->ambient[i];
        Vec3 pos;

        if (!o) {
            if (!DjIsSoundPlaying(self, h))
                DjStopSound(self, h);
            continue;
        }
        pos = i == 2 ? v3_make(630200.0f, 172600.0f, 1040600.0f) : v3_from4(o->cur);
        if (DjIsSoundPlaying(self, h) == 1) {
            if (!Paused())
                DjPlayCheckSound3D(self, 10 + i, volume[i], pos, v3_from4(o->step), h);
        } else {
            if (!Paused())
                DjMoveSound3D(self, pos, v3_from4(o->step), h);
            else
                DjStopSound(self, h);
        }
    }
}

/* @from 0x08ee48
   A nitro tank filled up, until the last lap: a sound for one, two or three full ones. */
void DjCheckBoostGauges(CDjCheck *self)
{
    int n = 0, i;

    for (i = 0; i < 3; i++)
        if (DjGetPlayerCar(self)->base.boostGauge[i] == 100.0f)
            n++;
    if (self->fullGauges < n && DjIsRacing(self)) {
        SoundReq h;

        DjPlayFlatCheckSound(self, 5 + n, 1.0f, 0.0f, &h);
    }
    self->fullGauges = n;
}

/* @from 0x08ef74
   The sound that goes with a record shown on the race's display. */
void DjCheckFinalLap(CDjCheck *self)
{
    if (g_currentOverlay->recordsShown) {
        SoundReq h;

        DjPlayFlatCheckSound(self, 9, 1.0f, 0.0f, &h);
        g_currentOverlay->recordsShown = 0;
    }
}

/* @from 0x08efc8 */
CRidgeCar *DjGetPlayerCar(CDjCheck *self)
{
    return g_raceInfo->playerCar;
}

/* @from 0x08efd8
   The cars that take part. */
int DjCountRaceCars(CDjCheck *self)
{
    int n = 0, i;

    for (i = 0; i < g_raceInfo->carCount; i++)
        if (g_raceInfo->sortedCars[i]->base.active)
            n++;
    return n;
}

/* @from 0x08f02c */
CRidgeCar *DjGetCar(CDjCheck *self, int i)
{
    return g_raceInfo->sortedCars[i];
}

/* @from 0x08f048
   The n-th car that takes part, or NULL. */
CRidgeCar *DjGetNthRaceCar(CDjCheck *self, int n)
{
    int k = -1, i;

    for (i = 0; i < g_raceInfo->carCount; i++) {
        CRidgeCar *c = g_raceInfo->sortedCars[i];

        k += c->base.active != 0;
        if (k == n)
            return c;
    }
    return NULL;
}

/* @from 0x08f0a8
   The distance from the player's car, in the course's units. */
float DjDistanceToPlayer(CDjCheck *self, CRidgeCar *c)
{
    Vec3 d = v3_sub(v3_from4(c->base.pos), v3_from4(DjGetPlayerCar(self)->base.pos));

    return sqrtf(v3_dot(d, d));
}

/* @from 0x08f188 */
int DjIsRaceState0(CDjCheck *self) { return g_raceInfo->phase == RACE_COUNTDOWN; }
/* @from 0x08f19c */
int DjIsRaceState5(CDjCheck *self) { return g_raceInfo->phase == RACE_STARTED; }
/* @from 0x08f1b4 */
int DjIsRacing(CDjCheck *self) { return g_raceInfo->phase == RACE_LAPS_LEFT; }
/* @from 0x08f1cc
   Time attack. */
int DjIsRaceMode2(CDjCheck *self) { return g_raceInfo->sequenceNumber == 2; }
/* @from 0x08f1e4
   The wireless battle. */
int DjIsRaceMode3(CDjCheck *self) { return g_raceInfo->sequenceNumber == 3; }

/* @from 0x08f1fc
   A random number made from the frame's number: the same all through a frame. */
int DjRandomPositive(CDjCheck *self)
{
    int32_t r = (int32_t)((uint32_t)g_mainLoopJob->frame * 0x19660d + 0x3c6ef35f);

    return r < 0 ? (int32_t)-(uint32_t)r : r;
}

/* @from 0x08f234
   Plays one of the player's own sounds: flat, or at his car in a replay. */
void DjPlayFlatCheckSound(CDjCheck *self, int id, float vol, float pan, SoundReq *h)
{
    int tone = DjCheckSoundNumber(self, id);
    Vec4 none = v4_make(0.0f, 0.0f, 0.0f, 0.0f);

    if (tone == 37)
        return;
    if (g_raceInfo->replay != 0) {
        const Vec4 *p = &DjGetPlayerCar(self)->base.pos;
        Vec4 pos = v4_make(p->x / 1000.0f, p->y / 1000.0f, p->z / 1000.0f, 0.0f);

        Sound3DKeyOn(562, tone, 0, 0, vol, &pos, &none, &none, h);
    } else {
        nuSoundKeySetOnID(562, tone, (int16_t)(pan * 64.0f), 0, h, vol);
    }
}

/* @from 0x08f360
   Plays a sound at a place, with a speed. */
void DjPlayCheckSound3D(CDjCheck *self, int id, float vol, Vec3 p, Vec3 v, SoundReq *h)
{
    int tone = DjCheckSoundNumber(self, id);
    Vec4 pos = v4_make(p.x / 1000.0f, p.y / 1000.0f, p.z / 1000.0f, 0.0f);
    Vec4 vel = v4_make(v.x / 1000.0f, v.y / 1000.0f, v.z / 1000.0f, 0.0f);
    Vec4 none = v4_make(0.0f, 0.0f, 0.0f, 0.0f);

    if (tone != 37)
        Sound3DKeyOn(562, tone, 0, 0, vol, &pos, &vel, &none, h);
}

/* @from 0x08f47c
   Moves a sound that plays. */
void DjMoveSound3D(CDjCheck *self, Vec3 p, Vec3 v, SoundReq *h)
{
    Vec4 pos = v4_make(p.x / 1000.0f, p.y / 1000.0f, p.z / 1000.0f, 0.0f);
    Vec4 vel = v4_make(v.x / 1000.0f, v.y / 1000.0f, v.z / 1000.0f, 0.0f);
    Vec4 none = v4_make(0.0f, 0.0f, 0.0f, 0.0f);

    Sound3DMove(&pos, &vel, &none, h);
}

/* @from 0x08f530 */
void DjStopSound(CDjCheck *self, SoundReq *h)
{
    Sound3DKeyOff(h);
}

/* @from 0x08f54c */
int DjIsSoundPlaying(CDjCheck *self, SoundReq *h)
{
    return SoundHasEnded(h) != 0;
}

/* @from 0x08f56c
   A sound's tone in the race's bank; 37 for none. */
int DjCheckSoundNumber(CDjCheck *self, int id)
{
    static const uint8_t tone[14] = {
        13, 12, 15,             /* a wall touched, hit; a car hit */
        16, 33, 31,             /* landing, gear change, nitro */
        26, 27, 28,             /* one, two, three full tanks */
        0,
        24, 23, 21, 22          /* helicopter, jet, fireworks, plane */
    };

    return id >= 0 && id < 14 ? tone[id] : 37;
}
