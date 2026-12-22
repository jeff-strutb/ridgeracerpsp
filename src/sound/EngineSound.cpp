/* A car's engine sound (retail 0x0c80a8 to 0x0ca044): one object per car on the grid
   (g_engineSounds, 1904 bytes each). It owns two rows of sound slots, each slot one playing
   voice: row 0 holds the engine samples, row 1 the tyre, wall and other surface noises.
   A slot is started as a plain 2D voice for the player's own car in the near camera
   views, and as a 3D voice placed at the car (with a velocity from its last position)
   otherwise. At most four voices start in one frame. */

/* A voice handle of the sound library (see NuSound.c). */
struct SoundReq {
    int ch;
    unsigned short idx;
    unsigned short bank;
    int key;
    int m12;
    float vol;
};

extern "C" {
int SoundKeyOnBus(unsigned short name, unsigned short tone, int bus, short a, short b, SoundReq *voice, float vol);
int nuSoundKeyOff(SoundReq *r);
int nuSoundSetVolPanPitch(SoundReq *r, short pan, short pitch, float vol);
int nuSoundSetPitch(short pitch, SoundReq *r);
int SoundHasEnded(SoundReq *r);
int Sound3DKeyOnBus(unsigned short name, unsigned short idx, signed char bus, short a, short b, float vol, void *pos, void *vel, void *x, SoundReq *r);
int Sound3DMove(void *pos, void *vel, void *x, SoundReq *r);
int SetBusPanVolume(int, int, float);
int Sound3DUpdate(int unused, short a, void *pos, void *vel, void *x, SoundReq *r, float vol);
int Sound3DKeyOff(SoundReq *r);
}

/* A vector of three floats. */
struct Vec3 {
    Vec3() {}
    Vec3(float a, float b, float c)
    {
        x = a;
        y = b;
        z = c;
    }
    explicit Vec3(float v) { x = y = z = v; }
    void Set(float a, float b, float c)
    {
        x = a;
        y = b;
        z = c;
    }
    void Set(float v) { x = y = z = v; }
    float x, y, z;
};

/* Vectors as stored in an object (no constructor, so the engine sounds need no
   construction at startup). */
struct Pos3 {
    float x, y, z;
};
struct Pos4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

/* A vector of four floats, on 16 bytes: retail splits the offsets of a slot at a multiple of 16. */
struct Vec4 {
    Vec4() {}
    Vec4(float a, float b, float c, float d)
    {
        x = a;
        y = b;
        z = c;
        w = d;
    }
    float x, y, z, w;
    float Distance(const Vec4 &b) const __asm__("_ZNK4Vec38DistanceERKS_");
} __attribute__((aligned(16)));

/* A pair of words. */
struct Pair {
    int a;
    int b;
};

/* One sound slot (52 bytes): the frames it has waited, its voice, and the pitch and volume
   curves of its sample over the revs (CEmitter::BuildCurves makes them). */
struct Slot {
    int wait;
    int state;      /* 0 free, 1 playing 2D, 2 playing 3D */
    SoundReq req;
    int m28[4];
    float *pitchCurve;
    float *volumeCurve;
};

/* An engine sample's settings (the course sound data). */
struct Sample {
    unsigned short name;
    unsigned char kind;         /* what drives its strength, see SampleStrength */
    unsigned char nearVolume;   /* per cent, by view */
    unsigned char farVolume;
    char m5;
    unsigned char from;         /* the limits of its ramp */
    unsigned char to;
    char points[80];
    unsigned short restartWait; /* the wait before the voice may start again */
    unsigned char bySpeed;      /* its curves go by the speed instead of the revs */
    char m91;
    unsigned char volume;       /* per cent */
    unsigned char tone;
    unsigned short basePitch;
};

/* The sample table of a car or of the common sounds: a count, then the samples. */
struct SampleSet {
    short count;
    char m2[14];
    Sample s[1];
};

/* A sound table record (836 bytes): the sample set, then a slot per sample with its curves. */
struct EmitRec {
    SampleSet *set;
    Slot slot[16];
};

extern EmitRec g_carEmitters[];
extern EmitRec g_mapEmitter;

/* The sound system, as far as the voices go. */
struct CBankInfo;
struct CSound {
    void ClearBankInfo(CBankInfo *r);
};
extern CSound g_sound;

/* The game database table of the car settings. */
namespace DB {
struct CDataBase {
    char *Get(const char *field, const char *rec, int a, int i);
};
}
extern DB::CDataBase g_carDataBase;
extern int g_cellValue;
extern const int s_cellSize[];
extern "C" {
int SoundRandom();
void *memcpy(void *d, const void *s, unsigned int n);
}

/* The camera the listener follows. */
struct CCamera {
    char m0[612];
    float yaw;
    char m616[44];
    int view;
    int cut;
    char m668[76];
    float coursePos;
};

/* A step of an idling sound: the revs (in hundreds) and the level. */
struct IdlingStep {
    signed char revs;
    signed char level;
};

/* The race sound (CRaceSound, RaceSound.cpp), as read here: the wall sound tables give a
   value per two course units. */
struct CRaceView {
    int m0;
    int count;
    char m8[8];
    short hold;
    char m18[70];
    signed char *wallLeft;
    signed char *wallRight;
    signed char *courseNoise;
    char m100[4];
    signed char *echoLeft;
    signed char *echoRight;
    char m112[8];
    signed char *sideTone[2];
    signed char *sideVolume[2];
    CCamera *cam;
    Vec4 listener;
    char m160[392];
    IdlingStep *idling[6];

    Vec4 Listener() const { return listener; }
};

/* The race settings this file reads. */
struct CRaceInfo {
    int m0[4];
    int mode;
    int replay;
    char m24[24];
    int clock;
    char m52[4];
    int phase;
};
extern CRaceInfo *g_raceInfo;

/* A car, as far as its engine sound reads it. */
struct EngCar {
    char m0[76];
    int active;
    int flags;
    char m84[8];
    Pair name;
    char m100[28];
    int hidden;
    char m132[12];
    Vec4 pos;
    char m160[32];
    float speed;
    char m196[1548];
    float m1744;
    float m1748;
    int gear;
    float rpm;
    char m1760[4];
    Pos3 m1764;
    float m1776;
    char m1780[12];
    float boostStrength;
    int jumpState;
    char m1800[32];
    float m1832;
    char m1836[308];
    float coursePos;
    float m2148;
    char m2152[8];
    float m2160;
    char m2164[468];
    int surface[2];
};

/* An angle, wrapped by WrapAngleSplitTurn. */
union Angle {
    float f;
};

extern CRaceView g_raceSound;

extern "C" {
float *WrapAngleSplitTurn(float *a);
int DebugTextPrint(char *buf, int line, const char *fmt, ...);
}
extern char g_debugText[];
extern unsigned char g_surfaceToneR[];
extern unsigned char g_surfaceToneS[];
extern unsigned char g_sideNoiseTone[];

/* A level kept within 0 to 127. */
static inline int ClampLevel(int v)
{
    return v < 0 ? 0 : v > 127 ? 127 : v;
}

/* The tone picked for a surface noise. */
struct SurfaceTone {
    short tone;
    short m2;
};

class CEngineSound {
public:
    EngCar *car;
    int id;
    int flags;              /* the car's: 1 the player's car */
    unsigned int view;
    int m16[8];
    int m48;
    int m52;
    int gear;
    int revHist[4];
    int revIndex;
    int speedIndex;
    SurfaceTone surfaceTone[2];
    int surface[2];
    char m100[8];
    float toneMix;
    int wallIndex;
    char m116[12];
    Pos4 pos;
    float distance;
    float nearScale;
    int started;
    short idling;
    short m158;
    int m160;
    short hold;             /* 0 running, 1 held, 2 just released */
    short mute;
    int m168;
    float m172;
    float m176;
    float m180;
    int wallPan;
    int wallSide;
    float wallVolume;
    short run;              /* 1 running, 2 stopping */
    short m198;
    Slot slot[2][16];
    int lastGear;
    int m1868;
    int lastView;
    char m1876[12];
    Pos4 last;

    int StartVoice(float vol, unsigned short name, unsigned char tone, short a, short b, int i, int j);
    int StartFlatVoice(float vol, unsigned short name, unsigned char tone, short a, short b, int i, int j);
    int StopVoice(int i, int j);
    int UpdateVoice(float vol, short pan, short pitch, int i, int j, int force);
    int ReapVoice(int i, int j);
    float ViewVolume(int sel, Sample *s);
    void StepRow(int row, int add, int start);
    void StepHold();
    void SetMute(short on);
    void Stop();
    float CurveAt(int x, float *tab) __asm__("f_0c801c");
    float SampleStrength(int ended, Sample *s, int i, short *pan);
    void Setup(int c);
    void Step(int start);
    void StepSurfaceTones();
    void StepWall();
    void StepSideNoise();
    ~CEngineSound() {}

    EmitRec *Emitter() { return &g_carEmitters[id]; }
    short GetTone(int k) { return surfaceTone[k].tone; }
    void SetTone(int k, short t) { surfaceTone[k].tone = t; }

    /* Follows the camera's view, keeping the last one. */
    void SetView(int v)
    {
        lastView = view;
        view = v & 0xff;
    }

    /* Lets the slots wait from nothing again and marks the engine running. */
    void Run()
    {
        for (int i = 0; i < 16; i++) {
            slot[0][i].wait = 0;
            slot[1][i].wait = 0;
        }
        run = 1;
    }

    /* Places the sound at a point of the course, in the sound library's units. */
    void PlaceAt(const Vec4 *p)
    {
        Vec4 t = *p;
        Vec4 q(t.x / 1000.0f, t.y / 1000.0f, t.z / 1000.0f, 1.0f);

        *(Vec4 *)&pos = q;
    }
};

/* The echo of the walls on the two sides at a place on the course. */
static inline int eng01EchoRight(const CRaceView *g, int k)
{
    return g->echoRight[k];
}

static inline int eng01EchoLeft(const CRaceView *g, int k)
{
    return g->echoLeft[k];
}

/* The distance from the car to the listener, in the sound library's units. */
static inline float eng01ListenerDistance(const Vec4 *p, const CRaceView *g)
{
    Vec4 b;

    b = Vec4(p->x / 1000.0f, p->y / 1000.0f, p->z / 1000.0f, 1.0f);
    return b.Distance(g->Listener());
}

/* @implements 0x0c80a8 us _ZN12CEngineSound10StartVoiceEfthssii
   WHAT IT DOES: Starts a voice in slot [i][j] if the slot is free and fewer than four
   voices started this frame: 2D in the near views of the player's car, 3D at the car
   otherwise. Returns 1 when it started.
   HOW: the 3D voice's velocity is the car's step since the last frame; the library's 0x80000018
   counts as started.
   WAITS: no
   entry: started counts this frame's voices; exit: started is one up, the slot plays if 1. */
int CEngineSound::StartVoice(float vol, unsigned short name, unsigned char tone, short a, short b, int i, int j)
{
    int r;

    if (started++ >= 4)
        return 0;

    int own = flags;
    unsigned int v = view;

    if (slot[i][j].state == 0) {
        if ((v < 2 || v == 3) && (own & 1)) {
            r = SoundKeyOnBus(name, tone, 0, a, b, &slot[i][j].req, vol);
            if (r == 0 || r == (int)0x80000018) {
                slot[i][j].state = 1;
                return 1;
            }
        } else {
            Vec3 p;

            p.x = pos.x;
            p.y = pos.y;
            p.z = pos.z;
            Vec3 vel(pos.x - last.x, pos.y - last.y, pos.z - last.z);
            Vec3 x(0.0f);

            r = Sound3DKeyOnBus(name, tone, 0, 0, b, vol, &p, &vel, &x, &slot[i][j].req);
            if (r == 0 || r == (int)0x80000018) {
                slot[i][j].state = 2;
                return 1;
            }
        }
    }
    return 0;
}

/* @implements 0x0c827c us _ZN12CEngineSound14StartFlatVoiceEfthssii
   WHAT IT DOES: Starts a 2D voice in slot [i][j] on bus 1 (row 0) or 0, or bus 3 for a
   car other than the player's. Returns 1 when it started, -1 when four voices already
   started this frame, 0 when the slot is busy, else the library's error.
   HOW: the bus is picked before the slot is tested; 0x80000018 counts as started.
   WAITS: no
   entry: started counts this frame's voices; exit: started is one up, the slot plays if 1. */
int CEngineSound::StartFlatVoice(float vol, unsigned short name, unsigned char tone, short a, short b, int i, int j)
{
    int r = 0;
    int bus;

    if (started++ >= 4)
        return -1;
    if (flags & 1)
        bus = i == 0;
    else
        bus = 3;
    if (slot[i][j].state == 0) {
        r = SoundKeyOnBus(name, tone, bus, a, b, &slot[i][j].req, vol);
        if (r == 0 || r == (int)0x80000018) {
            slot[i][j].state = 1;
            return 1;
        }
    }
    return r;
}

/* @draft 0x0c8360 us _ZN12CEngineSound9StopVoiceEii
   WHAT IT DOES: Stops the voice in slot [i][j]; a 3D voice of the player's car that is held
   is first moved far away. Returns 1 when one was stopped.
   HOW: by the slot's state, 2 a 3D voice and 1 a 2D one.
   WAITS: no
   entry: any slot; exit: the slot is free.
   DRAFT: 7 words. After Sound3DKeyOff retail has the slot's address ready before the call and
   stores the state ahead of the result; in the 2D arm the result goes first. Order of
   the scheduler, cause not found. */
int CEngineSound::StopVoice(int i, int j)
{
    int stopped = 0;

    switch (slot[i][j].state) {
    case 2:
        if (hold != 0 && (flags & 1)) {
            Vec3 p(-30000.0f);
            Vec3 v(0.0f);
            Vec3 x(0.0f);

            Sound3DMove(&p, &v, &x, &slot[i][j].req);
        }
        Sound3DKeyOff(&slot[i][j].req);
        slot[i][j].state = 0;
        stopped = 1;
        break;
    case 1:
        nuSoundKeyOff(&slot[i][j].req);
        slot[i][j].state = 0;
        stopped = 1;
        break;
    }
    return stopped;
}

/* @draft 0x0c84a4 us _ZN12CEngineSound11UpdateVoiceEfssiii
   WHAT IT DOES: Updates the voice in slot [i][j]: pan, pitch and volume of a 2D voice;
   the pitch alone of a 3D voice far from the listener between camera cuts, otherwise
   the 3D voice's position, velocity (none on a cut), pitch and volume. Returns 1 when the
   slot plays.
   HOW: the camera is read again for the second test of the cut.
   DRAFT: 2 words: retail sets the address of the velocity one instruction later. */
int CEngineSound::UpdateVoice(float vol, short pan, short pitch, int i, int j, int force)
{
    CRaceView *g = &g_raceSound;

    switch (slot[i][j].state) {
    case 2: {
        if (force || distance < 20.0f || g->cam->cut) {
            Vec3 p;
            Vec3 v;

            if (g->cam->cut) {
                v.x = v.y = v.z = 0.0f;
            } else {
                v.x = pos.x - last.x;
                v.y = pos.y - last.y;
                v.z = pos.z - last.z;
            }
            p.Set(pos.x, pos.y, pos.z);
            Vec3 x(0.0f);
            Sound3DUpdate(0, pitch, &p, &v, &x, &slot[i][j].req, vol);
        } else {
            nuSoundSetPitch(pitch, &slot[i][j].req);
        }
        return 1;
    }
    case 1:
        nuSoundSetVolPanPitch(&slot[i][j].req, pan, pitch, vol);
        return 1;
    }
    return 0;
}

/* @implements 0x0c8618 us _ZN12CEngineSound9ReapVoiceEii
   WHAT IT DOES: Tests whether the voice in slot [i][j] has ended; frees the slot and
   returns 1 if so, else -1.
   HOW: each outcome is a return of its own, so none is held across the call.
   WAITS: no
   entry: any slot; exit: the slot is free if 1. */
int CEngineSound::ReapVoice(int i, int j)
{
    if (slot[i][j].state) {
        if (SoundHasEnded(&slot[i][j].req) == 1) {
            slot[i][j].state = 0;
            return 1;
        }
        return -1;
    }
    return -1;
}

/* @implements 0x0c8694 us _ZN12CEngineSound10ViewVolumeEiP6Sample
   WHAT IT DOES: The volume of a sample for the view (views 3 and 5 use the far volume):
   the view's percentage times the sample's own percentage. Selector 11 goes by the last
   view. */
float CEngineSound::ViewVolume(int sel, Sample *s)
{
    int mode;
    float v;

    if (sel == 11)
        mode = lastView;
    else
        mode = view;
    if (mode == 3)
        v = s->farVolume / 100.0f;
    else if (mode == 5)
        v = s->farVolume / 100.0f;
    else
        v = s->nearVolume / 100.0f;
    return v * (s->volume / 100.0f);
}

/* @implements 0x0c8704 us _ZN12CEngineSound14SampleStrengthEiP6SampleiPs
   WHAT IT DOES: The strength (0 to 1) of slot i's sound by its sample's kind and the engine
   state (ended is nonzero once its voice has ended). Kinds 1 to 3 ramp between the sample's
   two limits (up and down on the first engine level, up on the second); 6 and 7 sound on a
   gear change up or down; 8 is the pair of surface noises; 9 and 12 to 18 sound in one gear
   each (-1 to 7); 10 is the wall scrape and 11 the wall echo, each by the side of the wall
   (pan offset written to *pan); 19 sounds as the first level falls below the limit; 20
   follows the car's +1832 up to a peak; 21 is the car's boost strength.
   HOW: two switches, kinds 0 to 8 and 9 to 22. In the second the order of retail's constants
   puts kind 20 before the walls.
   WAITS: no
   entry: s is slot i's sample; exit: *pan is 0 but for a wall on one side; m176, m180 and the
   tones of the surface noises are kept up. */
float CEngineSound::SampleStrength(int ended, Sample *s, int i, short *pan)
{
    float r = 0;
    int kind;

    *pan = 0;
    kind = s->kind;
    switch (kind) {
    case 0:
        r = 1.0f;
        break;
    case 1:
        if (m48 <= s->from)
            r = 0;
        else if (m48 < s->to)
            r = (float)(m48 - s->from) / (float)(s->to - s->from);
        else
            r = 1.0f;
        break;
    case 2:
        if (m48 <= s->from)
            r = 1.0f;
        else if (m48 < s->to)
            r = 1.0f - (float)(m48 - s->from) / (float)(s->to - s->from);
        else
            r = 0;
        break;
    case 3:
        if (m52 <= s->from)
            r = 0;
        else if (m52 < s->to)
            r = (float)(m52 - s->from) / (float)(s->to - s->from);
        else
            r = 1.0f;
        break;
    case 4:
    case 5:
        break;
    case 6:
        if (gear == lastGear + 1 || ended == 0)
            r = 1.0f;
        break;
    case 7:
        if (gear == lastGear - 1 || ended == 0)
            r = 1.0f;
        break;
    case 8:
        switch (i) {
        case 3: {
            r = 1.0 - toneMix;
            if (car->jumpState)
                r = 0;
            int tone = GetTone(0);

            g_mapEmitter.set->s[3].tone = tone;
            break;
        }
        case 5: {
            r = toneMix;
            if (car->jumpState)
                r = 0;
            int tone = GetTone(1);

            g_mapEmitter.set->s[5].tone = tone;
            break;
        }
        case 7:
            r = 0;
            break;
        default:
            r = 0;
            break;
        }
        break;
    default:
        switch (kind) {
        case 19:
            if ((s->from >= m48 && s->from < m1868) || ended == 0)
                r = 1.0f;
            break;
        case 20:
            if (ended == 0) {
                r = m180;
                if (-car->m1832 > m176 + 0.05f)
                    m180 = 0;
            } else if (m176 - 0.2f > -car->m1832 && m176 > 0.8f) {
                r = m180 = m176 > 1.0f ? 1.0f : m176;
            } else {
                m180 = 0;
            }
            m176 = -car->m1832;
            break;
        case 21:
            r = car->boostStrength;
            break;
        case 9:
            if (gear == -1)
                r = 1.0f;
            break;
        case 10:
            if (wallSide == 1) {
                r = wallVolume * g_raceSound.wallRight[wallIndex] / 75.0f;
                *pan = wallPan + 64;
            }
            if (wallSide == 2) {
                r = wallVolume * g_raceSound.wallLeft[wallIndex] / 75.0f;
                *pan = wallPan - 64;
            }
            break;
        case 11: {
            int k = wallIndex;

            if (eng01EchoRight(&g_raceSound, k) >= 80 && eng01EchoLeft(&g_raceSound, k) >= 80) {
                r = eng01EchoRight(&g_raceSound, k) / 80.0f;
            } else {
                if (wallSide == 1) {
                    r = wallVolume * eng01EchoRight(&g_raceSound, k) / 60.0f;
                    *pan = wallPan + 64;
                }
                if (wallSide == 2) {
                    r = wallVolume * eng01EchoLeft(&g_raceSound, k) / 60.0f;
                    *pan = wallPan - 64;
                }
            }
            break;
        }
        case 12:
            if (gear == 1)
                r = 1.0f;
            break;
        case 13:
            if (gear == 2)
                r = 1.0f;
            break;
        case 14:
            if (gear == 3)
                r = 1.0f;
            break;
        case 15:
            if (gear == 4)
                r = 1.0f;
            break;
        case 16:
            if (gear == 5)
                r = 1.0f;
            break;
        case 17:
            if (gear == 6)
                r = 1.0f;
            break;
        case 18:
            if (gear == 7)
                r = 1.0f;
            break;
        case 22:
            break;
        }
        break;
    }
    return r;
}

/* @draft 0x0c8bf4 us _ZN12CEngineSound7StepRowEiii
   WHAT IT DOES: Steps a row of the sound slots (row 0 the engine samples, row 1 the common
   ones; add counts the time a slot waited, start allows new voices). For every sample it
   skips the ones this car does not use, and unless the engine is stopping gets the sample's
   strength, scales it by the view's volume and the sample's volume curve and takes the pitch
   from its pitch curve (over the revs, or the speed). Then it starts the voice when the slot
   is free and has waited long enough, stops it when it has gone quiet, or updates it. For
   row 0 it ends by saving the state and the position for the next frame.
   HOW: a volume below a thousandth is silence and one above a tenth starts a voice; the pitch
   of the last sounding sample stands where none is worked out.
   WAITS: no
   entry: Step has placed the sound; exit: every slot of the row is stepped.
   DRAFT: 34 words, register numbers only: retail gives the pitch and the curve index s1 and the
   slot pointer s3, and the volume the last of f21 to f23; allocation priority, cause not found. */
void CEngineSound::StepRow(int row, int add, int start)
{
    short pan = 0;
    short pitch = 0;
    int n;

    if (row)
        n = g_mapEmitter.set->count;
    else
        n = Emitter()->set->count;
    for (int i = 0; i < n; i++) {
        float vol = 0;
        int kinds = flags;
        int rival = kinds & 2;
        Sample *s;

        if (rival && row && i != 5 && i != 9)
            continue;
        if ((kinds & 1) && (row && i == 9))
            continue;
        if (row)
            s = &g_mapEmitter.set->s[i];
        else
            s = &Emitter()->set->s[i];
        if (run != 2) {
            int ended = -1;

            if (slot[row][i].req.key)
                ended = ReapVoice(row, i);
            float strength = SampleStrength(ended, s, i, &pan);

            if (!(strength < 0.001f)) {
                float viewed = ViewVolume(view, s);

                if (!(viewed < 0.001f)) {
                    int x;

                    if (!s->bySpeed)
                        x = revIndex;
                    else
                        x = speedIndex;
                    float curve = CurveAt(x, slot[row][i].volumeCurve);

                    int level = (int)CurveAt(x, slot[row][i].pitchCurve) + s->basePitch;

                    pitch = level;
                    if (s->kind == 21) {
                        if (slot[row][i].state) {
                            int raised = pitch + m168;

                            pitch = raised;
                            m168++;
                        } else {
                            m168 = 0;
                        }
                    }
                    vol = curve * strength * viewed * nearScale;
                }
            }
        } else {
            vol = 0;
        }
        if (slot[row][i].state == 0) {
            if (0.1f < vol) {
                if (slot[row][i].wait >= s->restartWait && start) {
                    if (StartVoice(vol, s->name, s->tone, pan, pitch, row, i))
                        slot[row][i].wait = 0;
                }
            } else {
                slot[row][i].wait += add;
            }
        } else {
            if (vol < 0.001f)
                StopVoice(row, i);
            else
                UpdateVoice(vol, pan, pitch, row, i, start);
        }
    }
    if (row == 0) {
        m1868 = m48;
        lastGear = gear;
        *(Vec4 *)&last = *(Vec4 *)&pos;
    }
}

/* A car setting from the car table, as a whole number. */
static inline short CarNumber(const char *field, Pair car)
{
    char *cell = g_carDataBase.Get(field, (char *)car.a, 0, 0);

    memcpy(&g_cellValue, cell, s_cellSize[2]);
    return *(short *)&g_cellValue;
}

/* @implements 0x0c8fec us _ZN12CEngineSound5SetupEi
   WHAT IT DOES: Sets the engine sound up for a car: takes the curves of the car's engine
   samples and of the common samples into the slots, clears the slots and the voices, takes
   the view (the player's car follows the camera's, others use 1), places the sound at the
   car, resets the state, and reads the car's maximum revolutions from the car table to set the
   rev scale.
   HOW: the rev scale makes the maximum come out at 10000.
   WAITS: no
   entry: id is set, c is the car; exit: the sound is reset and stands at the car. */
void CEngineSound::Setup(int c)
{
    int i;

    car = (EngCar *)c;
    int own = Emitter()->set->count;

    for (i = 0; i < own; i++) {
        slot[0][i].volumeCurve = Emitter()->slot[i].volumeCurve;
        slot[0][i].pitchCurve = Emitter()->slot[i].pitchCurve;
    }
    int common = g_mapEmitter.set->count;

    for (i = 0; i < common; i++) {
        slot[1][i].volumeCurve = g_mapEmitter.slot[i].volumeCurve;
        slot[1][i].pitchCurve = g_mapEmitter.slot[i].pitchCurve;
    }
    Run();
    flags = car->flags;
    m48 = 0;
    m52 = 0;
    gear = 0;
    revIndex = 0;
    speedIndex = 0;
    if (flags & 1)
        SetView(g_raceSound.cam->view);
    else
        SetView(1);
    wallIndex = 0;
    PlaceAt(&car->pos);
    for (i = 0; i < 16; i++) {
        slot[0][i].state = slot[1][i].state = 0;
        slot[0][i].wait = slot[1][i].wait = 0;
        g_sound.ClearBankInfo((CBankInfo *)&slot[0][i].req);
        g_sound.ClearBankInfo((CBankInfo *)&slot[1][i].req);
    }
    for (i = 0; i < 4; i++)
        revHist[i] = 0;
    distance = 0;
    idling = SoundRandom() % 6;
    lastView = 1;
    m160 = 0;
    wallPan = 0;
    wallSide = 0;
    surface[0] = surface[1] = 0;
    lastGear = 0;
    m1868 = 0;
    *(Vec4 *)&last = *(Vec4 *)&pos;
    wallVolume = 0;
    m180 = 0;
    m176 = 0;
    m172 = 10000.0f / (float)CarNumber("MaxRev", car->name);
}

/* @draft 0x0c9310 us _ZN12CEngineSound4StepEi
   WHAT IT DOES: The per frame step of a car's engine sound (start: 1 lets row 0 start new
   voices, 2 row 1). Unless the car is not active or its flags are 0x8001, it mutes
   with the hidden car, steps the hold state, and (unless the engine is stopping) shifts the
   histories and works out the levels, the gear, the rev, speed and wall indices from the
   car. For the player's car it places the sound at the car, steps the surface, wall and side
   noises, sets the volume of the course noise, follows the camera's view on a cut and takes
   the distance to the listener; in a replay a near car is louder. For the others the same
   without the noises, and before the start the engine follows one of the six idling sounds,
   a step every three frames. Then it stops or restarts the engine with the hold state and
   steps both rows of slots.
   HOW: the levels and the revs are means over the histories, so they follow the car smoothly.
   WAITS: no
   entry: once a frame per car; exit: both rows are stepped.
   DRAFT: 38 words: at both distances to the listener retail loads the listener's words before
   it scales the car's position, ours after; and v0/v1 swapped in the halving of wallIndex. */
void CEngineSound::Step(int start)
{
    CRaceView *g = &g_raceSound;

    if (car->active == 0)
        return;
    if (car->flags == 0x8001)
        return;
    if (g_raceInfo->mode != 3 || g->count < 4) {
        if (car->hidden)
            SetMute(1);
        else
            SetMute(0);
    }
    StepHold();
    if (run != 2) {
        int sum = 0;
        int k;

        for (k = 3; k > 0; k--)
            revHist[k] = revHist[k - 1];
        for (k = 7; k > 0; k--) {
            m16[k] = m16[k - 1];
            sum += m16[k];
        }
        revHist[0] = (int)(car->rpm * m172);
        m16[0] = (int)(car->m1744 * 127.0f);
        int revs = (revHist[0] + revHist[1] + revHist[2] + revHist[3]) / 4;

        revIndex = revs / 10;
        m48 = ClampLevel((m16[0] + sum + m48 * 8 + 10) / 16);
        m52 = ClampLevel((int)(car->m1748 * 127.0f));
        gear = car->gear;
        wallIndex = (int)car->coursePos / 2;
        speedIndex = (int)(car->speed * 0.216f);
    }
    if (flags & 1) {
        if (g_raceInfo->replay)
            wallIndex = (int)g->cam->coursePos / 2;
        started = 0;
        PlaceAt(&car->pos);
        StepSurfaceTones();
        StepWall();
        StepSideNoise();
        SetBusPanVolume(1, 64, g->courseNoise[wallIndex] / 50.0f);
        if (g->cam->cut)
            SetView(g->cam->view);
        distance = eng01ListenerDistance(&car->pos, g);
        if (g_raceInfo->replay && view != 0 && view != 3 && g_raceInfo->clock > 0) {
            if (distance < 20.0f)
                nearScale = (20.0f - distance) / 20.0f + 1.0f;
            else
                nearScale = 1.0f;
        } else {
            nearScale = 1.0f;
        }
    } else {
        PlaceAt(&car->pos);
        if (run != 2) {
            started = 2;
            StepSurfaceTones();
            distance = eng01ListenerDistance(&car->pos, g);
            if (g_raceInfo->phase) {
                if (g_raceInfo->replay) {
                    if (distance < 20.0f)
                        nearScale = (20.0f - distance) / 20.0f + 1.0f;
                    else
                        nearScale = 1.0f;
                } else {
                    if (distance < 20.0f)
                        nearScale = (20.0f - distance) * 0.6f / 20.0f + 1.0f;
                    else
                        nearScale = 1.0f;
                }
            } else {
                nearScale = 1.0f;
            }
            int left = -g_raceInfo->clock / 50;

            if (left > 0 && g_raceInfo->mode != 3) {
                left = 481 - left;
                if (left < 0)
                    left = 0;
                m48 = ClampLevel(g->idling[idling][left / 3].level);
                revIndex = (int)((float)((g->idling[idling][left / 3].revs * (3 - left % 3)
                                          + g->idling[idling][left / 3 + 1].revs * (left % 3)) * 100)
                                 / 3.0f * m172) / 10;
            }
        }
    }
    if (hold == 1)
        run = 2;
    else if (hold == 2)
        Run();
    StepRow(0, 17, start & 1);
    StepRow(1, 17, start & 2);
}

/* @implements 0x0c9a80 us _ZN12CEngineSound8StepHoldEv
   WHAT IT DOES: Steps the player's car's hold state with the camera's cut flag
   (1 held on a cut, 2 released after it, then 0 running), then takes the race sound's hold
   state if one is set; other cars take the race sound's or their own mute. */
void CEngineSound::StepHold()
{
    CRaceView *g = &g_raceSound;

    if (flags & 1) {
        switch (hold) {
        case 0:
            if (g->cam->cut)
                hold = 1;
            break;
        case 1:
            if (!g->cam->cut)
                hold = 2;
            break;
        case 2:
            hold = 0;
            break;
        }
        int v = g->hold;

        if (v)
            hold = v;
    } else {
        int v = g->hold;

        hold = v;
        if (v == 0) {
            int w = mute;
            hold = w;
        }
    }
}

/* @implements 0x0c9b24 us _ZN12CEngineSound7SetMuteEs
   WHAT IT DOES: Sets the mute state; unmuting a muted engine marks it 2 (resuming). */
void CEngineSound::SetMute(short on)
{
    if (mute == 1 && on == 0)
        mute = 2;
    else
        mute = on;
}

/* @implements 0x0c9b54 us _ZN12CEngineSound4StopEv
   WHAT IT DOES: Stops the engine: marks it stopping, runs both rows down, and for the
   player's car stops the two side noise slots. */
void CEngineSound::Stop()
{
    run = 2;
    StepRow(0, 17, 1);
    StepRow(1, 17, 1);
    if (flags & 1) {
        StopVoice(1, 10);
        StopVoice(1, 11);
    }
}

/* @draft 0x0c9bd8 us _ZN12CEngineSound16StepSurfaceTonesEv
   WHAT IT DOES: Takes the car's two surface numbers and its +1776 (the mix of the two surface
   noises, which it clears), prints them as debug text, and when the higher surface number
   picks another tone for one of the two surface noises stops its voice (row 1, slot 3 and
   slot 5) and takes the tone.
   DRAFT: 19 words, right size: the first loop comes out reversed (bgez) where retail counts up,
   with a stepped pointer or an index alike; the two tone tables are then read in the other order. */
void CEngineSound::StepSurfaceTones()
{
    int i;
    int *carSurface = car->surface;

    for (i = 0; i < 2; i++)
        surface[i] = *carSurface++;
    toneMix = car->m1776;
    car->m1776 = 0;
    for (i = 0; i < 2; i++)
        DebugTextPrint(g_debugText, 128, "%d(R%d S%d) J%d", surface[i], g_surfaceToneR[surface[i]], g_surfaceToneS[surface[i]], car->jumpState);
    int top = surface[0] > surface[1] ? surface[0] : surface[1];

    if (GetTone(0) != g_surfaceToneR[top]) {
        StopVoice(1, 3);
        SetTone(0, g_surfaceToneR[top]);
    }
    if (GetTone(1) != g_surfaceToneS[top]) {
        StopVoice(1, 5);
        SetTone(1, g_surfaceToneS[top]);
    }
}

/* @draft 0x0c9d2c us _ZN12CEngineSound8StepWallEv
   WHAT IT DOES: The wall scrape sound: the car's +2160 angle against the camera's gives the
   pan, and the length of its +1764 vector a volume that is silent above one limit, full
   below a lower one and a ramp between; while it sounds, the car's +2148 picks the side;
   prints the three values as debug text.
   DRAFT: only the register numbering differs (8 of 80 words): retail keeps the car in v1, the vector copy's source in a1 and the first copied word in a0.
   Cycle 2026-11-16: ours ties pp to the car's pseudo (a1, car dies at pp); retail keeps car live
   past pp (h loaded after it). Tried reading h after the struct copy: car and pp split but car
   lands in a1, the h/cam loads sink below the copy, 16 words; reverted. Untried: keep h first but
   use car again after the copy (e.g. read m2160 via a second car use).
   w81 (22.sched, -fsched-verbose=7): at t=4 the ready list is 12 (pp = car+1764, prio 35),
   20 (h load, prio 37) and 28 (copy word 0 via car+1764, prio 40). h's 37 comes from its
   anti-dependence on the copy's first store (29, prio 37): a float load may alias the Pos3
   stores. So 28, 20, 12 issue in that order, car dies at 12 and pp takes its register. Retail
   needs 12 before 20, i.e. h's chain below 35 or pp's above 37. */
void CEngineSound::StepWall()
{
    Pos3 *pp = &car->m1764;
    Angle a;
    float h = car->m2160;
    Pos3 v = *pp;
    a.f = h - g_raceSound.cam->yaw;
    float *r = WrapAngleSplitTurn(&a.f);
    float d2 = v.x * v.x + v.z * v.z;

    wallPan = (int)(*r * 40.44f);
    if (d2 > 36000000.0f)
        wallVolume = 0;
    else if (d2 < 4000000.0f)
        wallVolume = 1.0f;
    else
        wallVolume = (36000000.0f - d2) / 32000000.0f;
    wallSide = 0;
    if (wallVolume > 0) {
        if (car->m2148 > 0)
            wallSide = 1;
        else
            wallSide = 2;
    }
    DebugTextPrint(g_debugText, 128, "Wall  :%d %1.2f %d", wallSide, (double)wallVolume, wallPan);
}

/* @implements 0x0c9e6c us _ZN12CEngineSound13StepSideNoiseEv
   WHAT IT DOES: Runs the two side noise slots (row 1, slots 10 and 11, one per side with the
   pan offset by 64) from the course's tables: when the side's tone number is below 2 and its
   volume is above a tenth, the voice is started (released from a hold), updated if it plays
   (race sound running) or stopped (race sound held); a faint one is stopped. */
void CEngineSound::StepSideNoise()
{
    CRaceView *g = &g_raceSound;
    int i;

    for (i = 0; i < 2; i++) {
        int k = wallIndex;
        float vol = g->sideVolume[i][k] / 100.0f;
        int st = g->sideTone[i][k];
        int j = (short)(i + 10);

        if (st < 2) {
            int tone = g_sideNoiseTone[st];
            int b = wallPan;
            short pan = b - 64;

            if (i)
                pan = b + 64;
            if (0.1f < vol) {
                int v = g->hold;

                if (v == 0) {
                    ReapVoice(1, j);
                    if (slot[1][j].state) {
                        UpdateVoice(vol, pan, 0, 1, j, 1);
                        continue;
                    }
                } else if (v == 1) {
                    StopVoice(1, j);
                    continue;
                }
                StartFlatVoice(vol, 562, tone, pan, 0, 1, j);
            } else {
                if (slot[1][j].state)
                    StopVoice(1, j);
            }
        }
    }
}

/* The engine sound of each car on the grid. */
CEngineSound g_engineSounds[12];

/* @implements 0x0ca044 us __static_initialization_and_destruction_0
   WHAT IT DOES: At shutdown, runs the (empty) destructor over the twelve engine sounds, last
   first; nothing is built at startup. */

/* @implements 0x0ca07c us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x0ca09c us _GLOBAL__D_
   WHAT IT DOES: The shutdown entry for this file's static data. */
