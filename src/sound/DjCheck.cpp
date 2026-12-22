/* The race sound checks object file (retail 0x08e06c to 0x08f608). Each frame the checks
   look at the player's car and the other cars and start one-shot sounds: wall and car hits
   (louder the harder the hit, panned by the angle), the cars' sound 3 and sound 4 states, the
   boost start and full boost gauges, the course's ambient sounds (helicopter, jet, fireworks, plane)
   and the final lap. Sounds play in 3D during a replay. Debug lines show the
   hit damage and the ambient sound states. */

extern "C" {
float sqrtf(float);
void DebugPrint(void *buf, int size, int x, int y, int color, const char *fmt, ...);
int FindLiveEmitter(void *list, int i);
void nuSoundKeySetOnID(int bank, int snd, short pan, int a, float vol, void *h);
int SoundHasEnded(void *h);
int Sound3DKeyOn(int bank, int snd, int a, int b, float vol, void *pos, void *vel, void *dir, void *h);
int Sound3DMove(void *pos, void *vel, void *dir, void *h);
void Sound3DKeyOff(void *h);
}

struct Vec3 {
    float x, y, z;
};

struct Vec4 {
    float x, y, z, w;
};

/* A sound voice handle. */
struct CSndHandle {
    int data[9];
};

struct CCar {
    char pad0[76];
    int active;
    char pad80[48];
    int hidden;
    char pad132[12];
    Vec4 pos;
    char pad160[1636];
    int jumpState;
    char pad1800[36];
    float boostGauge[3];
    char pad1848[40];
    int wallHit;
    char pad1892[4];
    float wallHitAngle;
    float wallHitDamage;
    char pad1904[48];
    int carHit;
    char pad1956[4];
    float carHitAngle;
    float carHitDamage;
    char pad1968[140];
    int boostState;
    char pad2112[8];
    int shiftState;
};

struct CRaceInfo {
    int pad0[4];
    int mode;
    int replay;
    int pad24[8];
    int phase;
    char pad60[136];
    CCar *player;
    int pad200;
    CCar **cars;
    int pad208[2];
    int count;
};
extern CRaceInfo *g_raceInfo;

struct CSystemFlags {
    int pad0;
    int seed;
    char pad8[3];
    unsigned char pauseMenuOpen;
    unsigned char paused;
};
extern CSystemFlags *g_mainLoopJob;

struct CCourseFlags {
    int pad0[10];
    int finalLap;
};
extern CCourseFlags *g_currentOverlay;

extern char g_debugText[];
extern char g_courseEmitters[];
extern float g_djWallHitPan;
extern float g_djWallHitDamage;
extern float g_djCarHitPan;
extern float g_djCarHitDamage;
extern CSndHandle g_djBoostSound;

static inline CCar *RaceCar(int i)
{
    return g_raceInfo->cars[i];
}

class CDjCheck {
public:
    CDjCheck();
    ~CDjCheck();
    void DjClearCheckState();
    void DjCheckStep();
    void DjCheckWallHit();
    void DjCheckCarHit();
    void DjCheckCarSound3();
    void DjCheckCarSound4();
    void DjCheckBoostStart();
    void DjCheckAmbient();
    void DjCheckBoostGauges();
    void DjCheckFinalLap();
    CCar *DjGetPlayerCar();
    int DjCountRaceCars();
    CCar *DjGetCar(int i);
    CCar *DjGetNthRaceCar(int n);
    float DjDistanceToPlayer(CCar *c);
    int DjIsRaceState0();
    int DjIsRaceState5();
    int DjIsRacing();
    int DjIsRaceMode2();
    int DjIsRaceMode3();
    int DjRandomPositive();
    void DjPlayFlatCheckSound(int id, float vol, float pan, float c, CSndHandle *h);
    void DjPlayCheckSound3D(int id, float vol, float b, float c, Vec3 pos, Vec3 vel, CSndHandle *h);
    void DjMoveSound3D(Vec3 pos, Vec3 vel, CSndHandle *h);
    void DjStopSound(CSndHandle *h);
    int DjIsSoundPlaying(CSndHandle *h);
    int DjCheckSoundNumber(int id);

    CSndHandle ambient[4];
    int boostStarted;
    int fullGauges;
    int wallWait;
    int carWait;
};

/* @implements 0x08e06c us _ZN8CDjCheckC2Ev
   WHAT IT DOES: Builds the checks with every state cleared. */
CDjCheck::CDjCheck()
{
    DjClearCheckState();
}

/* @implements 0x08e088 us _ZN8CDjCheckC1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x08e0a4 us _ZN8CDjCheckD2Ev
   WHAT IT DOES: Nothing to release. */
CDjCheck::~CDjCheck()
{
}

/* @implements 0x08e0ac us _ZN8CDjCheckD1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x08e0b4 us DjClearCheckState
   WHAT IT DOES: Clears the boost start flag, the full gauge count and the two hit timers. */
void CDjCheck::DjClearCheckState()
{
    boostStarted = 0;
    fullGauges = 0;
    wallWait = 0;
    carWait = 0;
}

/* @implements 0x08e0c8 us DjCheckStep
   WHAT IT DOES: One frame of the race sound checks. Unless the pause menu is open or the game
   is paused it checks wall hits, car hits, the sound 3 and sound 4 states and the boost start,
   and, outside a replay, the full boost gauges and the final lap. The course's ambient sounds are
   checked every frame. */
void CDjCheck::DjCheckStep()
{
    CSystemFlags *g = g_mainLoopJob;

    if (!g->pauseMenuOpen && !g->paused) {
        DjCheckWallHit();
        DjCheckCarHit();
        DjCheckCarSound3();
        DjCheckCarSound4();
        DjCheckBoostStart();
        if (!g_raceInfo->replay) {
            DjCheckBoostGauges();
            DjCheckFinalLap();
        }
    }
    DjCheckAmbient();
}

/* @implements 0x08e160 us DjCheckWallHit
   WHAT IT DOES: Wall hits. While the wait timer runs it only counts down. When the player's
   car has hit a wall, the timer restarts at 10 frames, the hit angle is folded into -pi/2 to
   pi/2 and turned into a pan, and the damage picks the sound: a light knock under 0.8, a
   harder one up to 1.0, a crash from 1.0. Shows the damage on screen. */
void CDjCheck::DjCheckWallHit()
{
    float lo = 0.8f;
    float hi = 1.0f;
    if (wallWait > 0) {
        wallWait--;
        return;
    }
    if (DjGetPlayerCar()->wallHit != 0) {
        CSndHandle h;
        wallWait = 10;
        float a = DjGetPlayerCar()->wallHitAngle;
        g_djWallHitPan = a;
        if (a > 1.5707964f)
            g_djWallHitPan = 3.1415927f - a;
        else if (a < -1.5707964f)
            g_djWallHitPan = -3.1415927f - a;
        float pan = -(g_djWallHitPan + g_djWallHitPan) / 3.1415927f;
        g_djWallHitPan = pan;
        g_djWallHitDamage = DjGetPlayerCar()->wallHitDamage;
        if (g_djWallHitDamage < lo)
            {
                float v = 0.9f;
                if (g_raceInfo->replay)
                    v = 1.0f;
                DjPlayFlatCheckSound(0, v, pan, 0.0f, &h);
            }
        if (lo < g_djWallHitDamage && g_djWallHitDamage < hi)
            {
                float v = 1.2f;
                if (g_raceInfo->replay)
                    v = 1.0f;
                DjPlayFlatCheckSound(0, v, pan, 0.0f, &h);
            }
        if (hi <= g_djWallHitDamage)
            {
                float v = 1.5f;
                if (g_raceInfo->replay)
                    v = 1.0f;
                DjPlayFlatCheckSound(1, v, pan, 0.0f, &h);
            }
    }
    DebugPrint(g_debugText, 0x800000, 1, 15, 0xffffff, "WallHitDamage = %f", g_djWallHitDamage);
}

/* @implements 0x08e388 us DjCheckCarHit
   WHAT IT DOES: Car hits, like the wall hits: a 10-frame wait, the hit angle as the pan, and
   the damage picking the volume (0.5 to 1.5, 1.5 to 3.0, from 3.0). Shows the damage. */
void CDjCheck::DjCheckCarHit()
{
    float lo = 0.5f;
    float mid = 1.5f;
    float hi = 3.0f;
    if (carWait > 0) {
        carWait--;
        return;
    }
    if (DjGetPlayerCar()->carHit != 0) {
        CSndHandle h;
        carWait = 10;
        float a = DjGetPlayerCar()->carHitAngle;
        g_djCarHitPan = a;
        if (a > 1.5707964f)
            g_djCarHitPan = 3.1415927f - a;
        else if (a < -1.5707964f)
            g_djCarHitPan = -3.1415927f - a;
        float pan = -(g_djCarHitPan + g_djCarHitPan) / 3.1415927f;
        g_djCarHitPan = pan;
        g_djCarHitDamage = DjGetPlayerCar()->carHitDamage;
        if (lo < g_djCarHitDamage && g_djCarHitDamage < mid)
            {
                float v = 0.9f;
                if (g_raceInfo->replay)
                    v = 1.0f;
                DjPlayFlatCheckSound(2, v, pan, 0.0f, &h);
            }
        if (mid < g_djCarHitDamage && g_djCarHitDamage < hi)
            {
                float v = 1.2f;
                if (g_raceInfo->replay)
                    v = 1.0f;
                DjPlayFlatCheckSound(2, v, pan, 0.0f, &h);
            }
        if (hi <= g_djCarHitDamage)
            {
                float v = 1.5f;
                if (g_raceInfo->replay)
                    v = 1.0f;
                DjPlayFlatCheckSound(2, v, pan, 0.0f, &h);
            }
    }
    DebugPrint(g_debugText, 0x800000, 1, 16, 0xffffff, "CarHitDamage = %f", g_djCarHitDamage);
}

/* @implements 0x08e5d4 us DjCheckCarSound3
   WHAT IT DOES: Check sound 3 (bank sound 16): plays it flat when the player's car's jumpState
   word is 3, then, unless the race is in mode 2, plays it at the position of every other shown
   car whose word is 3 (in mode 3 with five or more cars only half the time). */
void CDjCheck::DjCheckCarSound3()
{
    if (DjGetPlayerCar()->jumpState == 3) {
        CSndHandle s;
        DjPlayFlatCheckSound(3, 1.5f, 0.0f, 0.0f, &s);
    }
    if (DjIsRaceMode2())
        return;
    for (int i = 0; i < DjCountRaceCars(); i++) {
        if (DjGetNthRaceCar(i)->jumpState != 3)
            continue;
        if (DjGetNthRaceCar(i) == DjGetPlayerCar())
            continue;
        if (!DjIsRaceMode3() || DjCountRaceCars() < 5 || DjRandomPositive() % 100 < 50) {
            if (DjGetNthRaceCar(i)->hidden == 0) {
                Vec3 pos;
                Vec3 vel;
                pos.x = DjGetNthRaceCar(i)->pos.x;
                pos.y = DjGetNthRaceCar(i)->pos.y;
                pos.z = DjGetNthRaceCar(i)->pos.z;
                vel.x = 0.0f;
                vel.z = vel.y = vel.x;
                CSndHandle h;
                DjPlayCheckSound3D(3, 1.4f, vel.x, vel.x, pos, vel, &h);
            }
        }
    }
}

/* @implements 0x08e7a8 us DjCheckCarSound4
   WHAT IT DOES: Check sound 4 (bank sound 33), the same way for the cars' +2120 word
   being 1 (set from the network packet's sixth flag). */
void CDjCheck::DjCheckCarSound4()
{
    if (DjGetPlayerCar()->shiftState == 1) {
        CSndHandle s;
        DjPlayFlatCheckSound(4, 1.3f, 0.0f, 0.0f, &s);
    }
    if (DjIsRaceMode2())
        return;
    for (int i = 0; i < DjCountRaceCars(); i++) {
        if (DjGetNthRaceCar(i)->shiftState != 1)
            continue;
        if (DjGetNthRaceCar(i) == DjGetPlayerCar())
            continue;
        if (!DjIsRaceMode3() || DjCountRaceCars() < 5 || DjRandomPositive() % 100 < 50) {
            if (DjGetNthRaceCar(i)->hidden == 0) {
                Vec3 pos;
                Vec3 vel;
                pos.x = DjGetNthRaceCar(i)->pos.x;
                pos.y = DjGetNthRaceCar(i)->pos.y;
                pos.z = DjGetNthRaceCar(i)->pos.z;
                vel.x = 0.0f;
                vel.z = vel.y = vel.x;
                CSndHandle h;
                DjPlayCheckSound3D(4, 1.3f, vel.x, vel.x, pos, vel, &h);
            }
        }
    }
}

/* @implements 0x08e97c us DjCheckBoostStart
   WHAT IT DOES: The boost start: plays check sound 5 once when the player's car's boost
   state (0 idle, 1 rising, 2 holding, 3 falling) becomes rising, and forgets it when the boost
   is idle or falling. */
void CDjCheck::DjCheckBoostStart()
{
    if (DjGetPlayerCar()->boostState == 0)
        boostStarted = 0;
    else if (DjGetPlayerCar()->boostState == 3)
        boostStarted = 0;
    int s = DjGetPlayerCar()->boostState;
    if (s == 1 && boostStarted == 0) {
        float v = 1.2f;
        if (g_raceInfo->replay)
            v = 1.0f;
        DjPlayFlatCheckSound(5, v, 0.0f, 0.0f, &g_djBoostSound);
        boostStarted = s;
    }
}

/* A course object as the ambient sounds read it: its position and velocity. */
struct CCourseObj {
    int pad0[8];
    float pos[3];
    int pad44;
    float vel[3];
};

/* @implements 0x08ea3c us DjCheckAmbient
   WHAT IT DOES: The course's four ambient sounds (helicopter, jet, fireworks, plane). For
   each one whose object exists: a free voice starts the sound at the object (the fireworks
   at a fixed spot), louder for the fireworks, unless the system is busy; a playing one is
   moved with the object, or stopped while the system is busy. When the object is gone a
   free voice is stopped. Each step is shown on screen.
   HOW: the object positions are float arrays: the copy into the locals then loads and stores in turn.
   WAITS: no
   entry: this; exit: none */
void CDjCheck::DjCheckAmbient()
{
    for (int i = 0; i < 4; i++) {
        CCourseObj *o = (CCourseObj *)FindLiveEmitter(g_courseEmitters, i);
        if (o) {
            SoundHasEnded(&ambient[i]);
            Vec3 pos;
            Vec3 vel;
            pos.x = o->pos[0];
            pos.y = o->pos[1];
            pos.z = o->pos[2];
            vel.x = o->vel[0];
            vel.y = o->vel[1];
            vel.z = o->vel[2];
            if (DjIsSoundPlaying(&ambient[i]) == 1) {
                if (!g_mainLoopJob->pauseMenuOpen && !g_mainLoopJob->paused) {
                    if (i == 0) {
                        DjPlayCheckSound3D(10, 1.2f, 0.0f, 0.0f, pos, vel, &ambient[0]);
                    } else if (i == 1) {
                        DjPlayCheckSound3D(11, 1.2f, 0.0f, 0.0f, pos, vel, &ambient[1]);
                    } else if (i == 2) {
                        pos.x = 630200.0f;
                        pos.y = 172600.0f;
                        pos.z = 1040600.0f;
                        DjPlayCheckSound3D(12, 5.0f, 0.0f, 0.0f, pos, vel, &ambient[2]);
                    } else if (i == 3) {
                        DjPlayCheckSound3D(13, 1.2f, 0.0f, 0.0f, pos, vel, &ambient[3]);
                    }
                }
                if (i == 0) {
                    DebugPrint(g_debugText, 0x800000, 1, 10, 0xffffff, "Heli Sound KeyOn");
                } else if (i == 1) {
                    DebugPrint(g_debugText, 0x800000, 1, 10, 0xffffff, "Jet Sound KeyOn");
                } else if (i == 2) {
                    DebugPrint(g_debugText, 0x800000, 1, 10, 0xffffff, "Hanabi Sound KeyOn");
                } else if (i == 3) {
                    DebugPrint(g_debugText, 0x800000, 1, 10, 0xffffff, "Cessna Sound KeyOn");
                }
            } else {
                if (!g_mainLoopJob->pauseMenuOpen && !g_mainLoopJob->paused) {
                    if (i == 2) {
                        pos.x = 630200.0f;
                        pos.y = 172600.0f;
                        pos.z = 1040600.0f;
                    }
                    DjMoveSound3D(pos, vel, &ambient[i]);
                } else {
                    DjStopSound(&ambient[i]);
                }
                if (i == 0) {
                    DebugPrint(g_debugText, 0x800000, 1, 11, 0xffffff, "Heli Sound is On the Air");
                } else if (i == 1) {
                    DebugPrint(g_debugText, 0x800000, 1, 12, 0xffffff, "Jet Sound is On the Air");
                } else if (i == 2) {
                    DebugPrint(g_debugText, 0x800000, 1, 13, 0xffffff, "Hanabi Sound is On the Air");
                } else if (i == 3) {
                    DebugPrint(g_debugText, 0x800000, 1, 14, 0xffffff, "Cessna Sound is On the Air");
                }
            }
        } else if (!DjIsSoundPlaying(&ambient[i])) {
            DjStopSound(&ambient[i]);
            if (i == 0) {
                DebugPrint(g_debugText, 0x800000, 1, 10, 0xffffff, "Heli Sound KeyOff");
            } else if (i == 1) {
                DebugPrint(g_debugText, 0x800000, 1, 10, 0xffffff, "Jet Sound KeyOff");
            } else if (i == 2) {
                DebugPrint(g_debugText, 0x800000, 1, 10, 0xffffff, "Hanabi Sound KeyOff");
            } else if (i == 3) {
                DebugPrint(g_debugText, 0x800000, 1, 10, 0xffffff, "Cessna Sound KeyOff");
            }
        }
    }
}

/* @implements 0x08ee48 us DjCheckBoostGauges
   WHAT IT DOES: Counts the player's full boost gauges (100 of the three); when the count
   rises while racing, plays the sound for one, two or three full gauges. */
void CDjCheck::DjCheckBoostGauges()
{
    float full = 100.0f;
    int n = 0;
    for (int i = 0; i < 3; i++)
        if (DjGetPlayerCar()->boostGauge[i] == full)
            n++;
    if (fullGauges < n) {
        CSndHandle h;
        full = 1.0f;
        if (DjIsRacing()) {
            if (n == 1)
                DjPlayFlatCheckSound(6, full, 0.0f, 0.0f, &h);
            if (n == 2)
                DjPlayFlatCheckSound(7, full, 0.0f, 0.0f, &h);
            if (n == 3)
                DjPlayFlatCheckSound(8, full, 0.0f, 0.0f, &h);
        }
    }
    fullGauges = n;
}

/* @implements 0x08ef74 us DjCheckFinalLap
   WHAT IT DOES: Plays the final lap sound once when the course flags it. */
void CDjCheck::DjCheckFinalLap()
{
    CSndHandle h;
    if (g_currentOverlay->finalLap) {
        DjPlayFlatCheckSound(9, 1.0f, 0.0f, 0.0f, &h);
        g_currentOverlay->finalLap = 0;
    }
}

/* @implements 0x08efc8 us DjGetPlayerCar
   WHAT IT DOES: Returns the player's car. */
CCar *CDjCheck::DjGetPlayerCar()
{
    return g_raceInfo->player;
}

/* @implements 0x08efd8 us DjCountRaceCars
   WHAT IT DOES: Counts the cars that are in the race. */
int CDjCheck::DjCountRaceCars()
{
    int n = 0;
    for (int i = 0; i < g_raceInfo->count; i++)
        if (RaceCar(i)->active)
            n++;
    return n;
}

/* @implements 0x08f02c us DjGetCar
   WHAT IT DOES: Returns car i of the race's car table. */
CCar *CDjCheck::DjGetCar(int i)
{
    return g_raceInfo->cars[i];
}

/* @implements 0x08f048 us DjGetNthRaceCar
   WHAT IT DOES: Returns the n-th car that is in the race, or null. */
CCar *CDjCheck::DjGetNthRaceCar(int n)
{
    int k = -1;
    for (int i = 0; i < g_raceInfo->count; i++) {
        CCar *c = g_raceInfo->cars[i];
        k += c->active != 0;
        if (k == n)
            return c;
    }
    return 0;
}

/* @implements 0x08f0a8 us DjDistanceToPlayer
   WHAT IT DOES: Returns the distance from the player's car to another car. */
float CDjCheck::DjDistanceToPlayer(CCar *c)
{
    Vec4 *pp = &DjGetPlayerCar()->pos;
    Vec4 *qq = &c->pos;
    Vec4 p = *pp;
    Vec4 q = *qq;
    Vec4 d;
    d.x = q.x - p.x;
    d.y = q.y - p.y;
    d.z = q.z - p.z;
    d.w = 1.0f;
    return sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
}

/* @implements 0x08f188 us DjIsRaceState0
   WHAT IT DOES: Whether the race state is 0. */
int CDjCheck::DjIsRaceState0()
{
    return g_raceInfo->phase == 0;
}

/* @implements 0x08f19c us DjIsRaceState5
   WHAT IT DOES: Whether the race state is 5. */
int CDjCheck::DjIsRaceState5()
{
    return g_raceInfo->phase == 5;
}

/* @implements 0x08f1b4 us DjIsRacing
   WHAT IT DOES: Whether the race state is 1 (racing). */
int CDjCheck::DjIsRacing()
{
    return g_raceInfo->phase == 1;
}

/* @implements 0x08f1cc us DjIsRaceMode2
   WHAT IT DOES: Whether the race mode is 2. */
int CDjCheck::DjIsRaceMode2()
{
    return g_raceInfo->mode == 2;
}

/* @implements 0x08f1e4 us DjIsRaceMode3
   WHAT IT DOES: Whether the race mode is 3. */
int CDjCheck::DjIsRaceMode3()
{
    return g_raceInfo->mode == 3;
}

/* @implements 0x08f1fc us DjRandomPositive
   WHAT IT DOES: A pseudo-random number from the system seed (one linear congruential step),
   made positive. */
int CDjCheck::DjRandomPositive()
{
    int r = g_mainLoopJob->seed * 0x19660d + 0x3c6ef35f;
    if (r < 0)
        r = -r;
    return r;
}

/* @implements 0x08f234 us DjPlayFlatCheckSound
   WHAT IT DOES: Plays a check sound: looks up its sound number (37 means none), then plays it
   flat with the pan, or in 3D at the player's car (scaled by 1/1000) during a
   replay. */
void CDjCheck::DjPlayFlatCheckSound(int id, float vol, float pan, float c, CSndHandle *h)
{
    unsigned short snd = DjCheckSoundNumber(id);
    pan *= 64.0f;
    short p = (short)pan;
    if (snd == 37)
        return;
    if (g_raceInfo->replay != 0) {
        Vec3 pos;
        pos.x = DjGetPlayerCar()->pos.x / 1000.0f;
        pos.y = DjGetPlayerCar()->pos.y / 1000.0f;
        pos.z = DjGetPlayerCar()->pos.z / 1000.0f;
        Vec3 vel;
        vel.z = 0.0f;
        vel.y = 0.0f;
        vel.x = 0.0f;
        Vec3 dir;
        dir.z = 0.0f;
        dir.y = 0.0f;
        dir.x = 0.0f;
        Sound3DKeyOn(562, snd, 0, 0, vol, &pos, &vel, &dir, h);
    } else {
        nuSoundKeySetOnID(562, snd, p, 0, vol, h);
    }
}

/* @implements 0x08f360 us DjPlayCheckSound3D
   WHAT IT DOES: Plays a check sound in 3D at a given position and velocity (scaled by
   1/1000), and shows the result. */
void CDjCheck::DjPlayCheckSound3D(int id, float vol, float b, float c, Vec3 p, Vec3 v, CSndHandle *h)
{
    unsigned short snd = DjCheckSoundNumber(id);
    if (snd == 37)
        return;
    Vec3 sp, sv;
    sp.x = p.x / 1000.0f;
    sp.y = p.y / 1000.0f;
    sp.z = p.z / 1000.0f;
    sv.x = v.x / 1000.0f;
    sv.y = v.y / 1000.0f;
    sv.z = v.z / 1000.0f;
    Vec3 dir;
    dir.z = 0.0f;
    dir.y = 0.0f;
    dir.x = 0.0f;
    int r = Sound3DKeyOn(562, snd, 0, 0, vol, &sp, &sv, &dir, h);
    DebugPrint(g_debugText, 0x800000, 1, 8, 0xffffff, "KeyOn3D result = %x", r);
}

/* @implements 0x08f47c us DjMoveSound3D
   WHAT IT DOES: Moves a playing 3D sound to a new position and velocity (scaled by 1/1000). */
void CDjCheck::DjMoveSound3D(Vec3 p, Vec3 v, CSndHandle *h)
{
    Vec3 sp, sv, dir;
    dir.x = dir.y = dir.z = 0.0f;
    sp.x = p.x / 1000.0f;
    sp.y = p.y / 1000.0f;
    sp.z = p.z / 1000.0f;
    sv.x = v.x / 1000.0f;
    sv.y = v.y / 1000.0f;
    sv.z = v.z / 1000.0f;
    Sound3DMove(&sp, &sv, &dir, h);
}

/* @implements 0x08f530 us DjStopSound
   WHAT IT DOES: Stops a sound. */
void CDjCheck::DjStopSound(CSndHandle *h)
{
    Sound3DKeyOff(h);
}

/* @implements 0x08f54c us DjIsSoundPlaying
   WHAT IT DOES: Whether a sound is playing. */
int CDjCheck::DjIsSoundPlaying(CSndHandle *h)
{
    return SoundHasEnded(h) != 0;
}

/* @implements 0x08f56c us DjCheckSoundNumber
   WHAT IT DOES: Maps a check sound (0 to 13) to its number in the sound bank; 37 for none. */
int CDjCheck::DjCheckSoundNumber(int id)
{
    int s = 37;
    switch (id) {
    case 0: s = 13; break;
    case 1: s = 12; break;
    case 2: s = 15; break;
    case 3: s = 16; break;
    case 4: s = 33; break;
    case 5: s = 31; break;
    case 6: s = 26; break;
    case 7: s = 27; break;
    case 8: s = 28; break;
    case 9: s = 0; break;
    case 10: s = 24; break;
    case 11: s = 23; break;
    case 12: s = 21; break;
    case 13: s = 22; break;
    }
    return s;
}
