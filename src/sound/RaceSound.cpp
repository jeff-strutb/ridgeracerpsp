/* The race sound (retail 0x01ca78 to 0x01dbc4): the sounds of a race. It works out which engine
   samples the cars on the grid use, loads their sound banks, starts each car's engine sound
   and every frame moves the listener with the camera, picks the three loudest rival engines
   to play when there are more cars than voices, and fades the race out at the end. One global
   object holds it; its startup code (0x01db58 to 0x01dbc4) builds it. */

#include <stdio.h>
#include <string.h>

extern "C" {
void Printf(char *buf, int size, const char *fmt, ...);
void ResetSasVoices(void);
void nuSoundKeyAllOff(void);
int BusLevel2(signed char);
int BusLevel1(signed char);
void SetBusPanVolume(int, float, int);
}

/* A pair of values the settings hand back by value. */
struct Pair {
    int a;
    int b;
};

/* A data package or scene player: its entries are found by name. */
struct CPackage {
    void *FindFile(const char *name);
    int m0[70];
};

/* The sequence manager, as far as its settings and scene players are concerned. */
struct CSequence {
    Pair GetCourse();
    Pair GetRival(int i);
    Pair GetPlayerCar(int i);
    CPackage *FindScenePlayer(const char *name);
    void RequestScene(const char *name);
};

/* A table of the game database. */
namespace DB {
struct CDataBase {
    char *Get(const char *field, const char *rec, int a, int i);
    int m0[7];
};
}
typedef DB::CDataBase CTable;

/* The sound system. */
struct CSound {
    int PushBank(void *hd, void *bd, int is3d, unsigned short *out);
    void PopBank();
    void SetVolumePercent(int which, int percent);
};

/* A car's engine sound (1904 bytes). */
struct CEngineSound {
    int m0;
    int id;
    char m8[136];
    float level;        /* its distance to the listener */
    char m148[1904 - 148];
    void Setup(int car);
    void Step(int start);
    void SetMute(short mute);
    void Stop();
};

/* A sound emitter placed on the course (836 bytes). */
struct CEmitter {
    void BuildCurves(int kind, void *data);
    void FreeCurves();
    char m0[836];
};

/* A point of the vector unit's four words. */
struct Point4 {
    Point4() {}
    float v[4];
    void SetPoint(float a, float b, float c)
    {
        v[0] = a;
        v[1] = b;
        v[2] = c;
        v[3] = 1.0f;
    }
} __attribute__((aligned(16)));

/* A car of the race: its engine sound is set up from it. */
struct CCar;

/* The camera the listener follows. */
struct CCamera {
    float pos[3];
    char m12[600];
    float angleY;
    char m616[48];
    int cameraCut;
};

/* The race settings this file reads. */
struct CRaceInfo {
    int m0[4];
    int mode;
    int replay;
};

/* The part of the main loop job read here: two flags that keep the race sound held. */
struct CMainLoopView {
    char m0[11];
    unsigned char a;
    unsigned char b;
};

/* One idling sound's data (320 bytes). */
struct CIdling {
    char m0[320];
};

/* A vector of three floats. */
struct Vec3 {
    Vec3() {}
    Vec3(float a, float b, float c)
    {
        x = a;
        y = b;
        z = c;
    }
    void Set(float a, float b, float c)
    {
        x = a;
        y = b;
        z = c;
    }
    float x, y, z;
};

/* A vector of four floats; its default constructor does nothing. */
struct Vec4 {
    Vec4() {}
    Vec4(float a, float b, float c, float d)
    {
        x = a;
        y = b;
        z = c;
        w = d;
    }
    void Set(const Vec3 &v, float d)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        w = d;
    }
    void Set(float a, float b, float c, float d)
    {
        x = a;
        y = b;
        z = c;
        w = d;
    }
    /* Takes a point (w 1). */
    void SetPoint(float a, float b, float c)
    {
        x = a;
        y = b;
        z = c;
        w = 1.0f;
    }
    float x, y, z, w;
};

/* An angle, passed by value in an integer register. */
union Angle {
    float f;
    int i;
};

extern "C" {
void WrapAngleSplitTurn(Angle *);
int Sound3DSetListener(Vec3 *pos, Vec3 *vel, Vec3 *front, Vec3 *up);
}
void RotatePair(Angle a, float &x, float &y);

/* An engine sample list: the samples a car can use. */
struct CSampleEntry {
    unsigned short id;
    char m2[94];
};
struct CSampleList {
    short count;
    char m2[14];
    CSampleEntry e[1];
};

extern CSequence g_sequence;
extern CPackage g_soundCommonPackage;
extern CPackage g_engineSoundPackage;
extern CTable g_carDataBase;
extern unsigned char g_cellValue[];
extern const int s_cellSize[];
/* The computer cars of the race (a field of a larger record). */
extern struct ComCarCount {
    int n;
} g_comCarCount;
extern char g_logBuffer[];
extern CSound g_sound;
extern CEngineSound g_engineSounds[];
extern CEmitter g_carEmitters[];
extern CEmitter g_mapEmitter;
extern CMainLoopView *g_mainLoopJob;
extern CRaceInfo *g_raceInfo;
extern int g_courseLength;

class CRaceSound {
public:
    void UnusedSoundHook();
    void PlanEngineSamples();
    void RequestFreeScenes();
    void RequestScenes();
    void LoadBanks();
    int IsReady();
    void Start(int a, int b, int *samples, CCamera *camera, int c);
    void Update(int flags);
    void StopEngines();
    void End();
    void StepHold(int f);
    bool Busy() { return g_mainLoopJob->a || g_mainLoopJob->b; }

    int m0;
    int count;
    int m8[2];
    short hold;
    int wallSize;       /* the bytes of one wall sound table */
    char m24[60];
    int frames;
    char *wall[12];
    CCamera *camera;
    int m140;
    Point4 listener;
    char m160[96];
    int sample[64];
    int nSample;
    int nEmitter;
    int busRoom[4];
    int busRoomTotal;
    int m540;
    int m544;
    float fade;
    CIdling *idling[6];
};

CRaceSound g_raceSound;

/* @implements 0x01ca78 us _ZN10CRaceSound15UnusedSoundHookEv
   WHAT IT DOES: Does nothing. */
void CRaceSound::UnusedSoundHook()
{
}

/* A text cell of the car table's record rec. */
static inline char *CarText(const char *field, int rec)
{
    return g_carDataBase.Get(field, (char *)rec, 0, 0);
}

/* A number cell of the car table's record rec, of the database's column type (2: 16 bits). */
static inline short CarNumber(const char *field, int rec, int type)
{
    const char *cell = g_carDataBase.Get(field, (char *)rec, 0, 0);
    memcpy(g_cellValue, cell, s_cellSize[type]);
    return *(short *)g_cellValue;
}

/* @draft 0x01ca80 us _ZN10CRaceSound17PlanEngineSamplesEv
   WHAT IT DOES: Works out the engine samples the race needs. For the player's car and then
   each rival it looks up the car's name and maximum revs in the car table (reporting both),
   reads the car's engine sample list from the engine sound package and adds every sample not
   yet listed. It then sorts the list and reports it.
   DRAFT: 25 words: retail keeps the engine package's address high half in a saved register over
   the loop and forms the cell size table's in place, ours the other way, which shifts the three
   text addresses by one register. The optimiser takes them in an order made from the symbols' names. */
void CRaceSound::PlanEngineSamples()
{
    char name[48];
    int i, j, k;

    nSample = 0;
    count = g_comCarCount.n + 1;
    for (i = 0; i < count; i++) {
        Pair p;
        if (i == 0) {
            p = g_sequence.GetPlayerCar(0);
            sprintf(name, "%s", CarText("CarName", p.a));
        } else {
            p = g_sequence.GetRival(i - 1);
            sprintf(name, "com_%s", CarText("CarName", p.a));
        }
        Printf(g_logBuffer, 128, "%s %.1f\n", name, (float)CarNumber("MaxRev", p.a, 2));
        CSampleList *list = (CSampleList *)g_engineSoundPackage.FindFile(name);
        for (j = 0; j < list->count; j++) {
            for (k = 0; k < nSample; k++)
                if (sample[k] == list->e[j].id)
                    break;
            if (k == nSample)
                sample[nSample++] = list->e[j].id;
        }
    }
    for (i = 0; i < nSample; i++) {
        for (j = 0; j < nSample; j++) {
            int mine, other;
            other = sample[j];
            mine = sample[i];
            if (other > mine) {
                sample[i] = other;
                sample[j] = mine;
            }
        }
    }
    Printf(g_logBuffer, 128, "Use EngineSample List\n");
    for (i = 0; i < nSample; i++)
        Printf(g_logBuffer, 128, "E%03d\n", sample[i] + 1);
}

/* @implements 0x01cd54 us _ZN10CRaceSound17RequestFreeScenesEv
   WHAT IT DOES: Releases the race's sound scenes: the common race sounds and each engine
   sample's sample data. */
void CRaceSound::RequestFreeScenes()
{
    char name[48];
    int i;

    g_sequence.RequestScene("Sound_Race_Free");
    for (i = 0; i < nSample; i++) {
        sprintf(name, "EngineSampleE%03d_Free", sample[i] + 1);
        g_sequence.RequestScene(name);
    }
}

/* @implements 0x01cdf4 us _ZN10CRaceSound13RequestScenesEv
   WHAT IT DOES: Shows the race's sound scenes: the course's wall sounds, the idling sounds and
   each engine sample's header. */
void CRaceSound::RequestScenes()
{
    char name[48];
    int i;

    Pair p = g_sequence.GetCourse();
    sprintf(name, "WallSound_%s", (char *)p.a);
    g_sequence.RequestScene(name);
    g_sequence.RequestScene("Idling");
    for (i = 0; i < nSample; i++) {
        sprintf(name, "EngineSampleE%03d", sample[i] + 1);
        g_sequence.RequestScene(name);
    }
}

/* @implements 0x01cec4 us _ZN10CRaceSound9LoadBanksEv
   WHAT IT DOES: Loads the race's sound banks (the common race bank and one bank per engine
   sample) into the sound processor, then starts an engine sound emitter for the player's car
   and each rival, using the car's engine data, and the course's map sound emitter. */
void CRaceSound::LoadBanks()
{
    char name[48];
    int i;

    void *hd = g_soundCommonPackage.FindFile("Race");
    g_sound.PushBank(hd, g_sequence.FindScenePlayer("Sound_Race_Free")->FindFile("RaceBd"), 1, 0);
    for (i = 0; i < nSample; i++) {
        sprintf(name, "EngineSampleE%03d", sample[i] + 1);
        hd = g_sequence.FindScenePlayer(name)->FindFile("Hd");
        sprintf(name, "EngineSampleE%03d_Free", sample[i] + 1);
        g_sound.PushBank(hd, g_sequence.FindScenePlayer(name)->FindFile("Bd"), 1, 0);
    }
    Pair p;
    p = g_sequence.GetPlayerCar(0);
    g_carEmitters[0].BuildCurves(0, g_engineSoundPackage.FindFile(CarText("CarName", p.a)));
    nEmitter++;
    for (i = 1; i < count; i++) {
        p = g_sequence.GetRival(i - 1);
        sprintf(name, "com_%s", CarText("CarName", p.a));
        g_carEmitters[i].BuildCurves(0, g_engineSoundPackage.FindFile(name));
        nEmitter++;
    }
    g_mapEmitter.BuildCurves(1, g_soundCommonPackage.FindFile("MapDat"));
    ResetSasVoices();
}

/* @implements 0x01d174 us _ZN10CRaceSound7IsReadyEv
   WHAT IT DOES: Reports that the race sound is ready. */
int CRaceSound::IsReady()
{
    return 1;
}

/* @implements 0x01d17c us _ZN10CRaceSound5StartEiiPiP7CCamerai
   WHAT IT DOES: Starts the race sound: records the camera to follow (reporting a fatal error
   if there is none), gives each car its engine sample, holds the sound while the game is
   held, finds the idling and wall sound data, measures the sound processor's free voices and
   sets the four effect volumes (lower in one race mode).
   HOW: the samples are the race's cars, by pointer: as ints the engine's id store held their
   load back. The three loops share one counter. */
void CRaceSound::Start(int a, int b, int *samples, CCamera *cam, int c)
{
    int i;

    m0 = a;
    if (cam)
        camera = cam;
    else
        Printf(g_logBuffer, 128, "No Camera!!!!! Fatal Error\n");
    m544 = c;
    frames = 0;
    fade = 1.0f;
    CEngineSound *e = g_engineSounds;
    CCar **cars = (CCar **)samples;
    e->id = 0;
    e->Setup((int)cars[0]);
    for (i = 1; i < count; i++) {
        e = &g_engineSounds[i];
        e->id = i;
        e->Setup((int)cars[i]);
    }
    hold = Busy();
    for (i = 0; i < 6; i++) {
        CIdling *data = (CIdling *)g_sequence.FindScenePlayer("Idling")->FindFile("Data");
        idling[i] = data + i;
    }
    for (i = 0; i < 4; i++)
        busRoom[i] = BusLevel2(i) - BusLevel1(i);
    busRoomTotal = busRoom[0] + busRoom[1] + busRoom[2] + busRoom[3];
    Pair p = g_sequence.GetCourse();
    wallSize = (g_courseLength / 2 + 15) / 16 * 16;
    char *w = (char *)g_sequence.FindScenePlayer("WallSound_")->FindFile("Dat");
    wall[0] = w;
    wall[1] = wall[0] + wallSize;
    wall[2] = wall[1] + wallSize;
    wall[3] = wall[2] + wallSize;
    wall[4] = wall[3] + wallSize;
    wall[5] = wall[4] + wallSize;
    wall[6] = wall[5] + wallSize;
    wall[7] = wall[6] + wallSize;
    wall[8] = wall[7] + wallSize;
    wall[9] = wall[8] + wallSize;
    wall[10] = wall[9] + wallSize;
    wall[11] = wall[10] + wallSize;
    if (g_raceInfo->replay == 2) {
        g_sound.SetVolumePercent(4, 70);
        g_sound.SetVolumePercent(5, 70);
        g_sound.SetVolumePercent(6, 70);
        g_sound.SetVolumePercent(7, 70);
    } else {
        g_sound.SetVolumePercent(4, 100);
        g_sound.SetVolumePercent(5, 100);
        g_sound.SetVolumePercent(6, 100);
        g_sound.SetVolumePercent(7, 100);
    }
    SetBusPanVolume(1, 0.0f, 64);
}

/* @implements 0x01d4b8 us _ZN10CRaceSound6UpdateEi
   WHAT IT DOES: Called every frame of the race. It places the listener at the camera (and
   its velocity from the last frame), with the camera's facing. At the end of a race it fades
   the race volume out over a hundred frames and then holds the sound; otherwise it updates
   the hold state. With more than four cars it keeps only the three loudest rivals' engines
   playing. It then steps every car's engine sound and measures the free voices again.
   HOW: the listener is an array of four floats, which keeps its first store ahead of the last
   load of 1.0. */
void CRaceSound::Update(int flags)
{
    int i, k;
    CCamera *cam = camera;

    Vec3 pos;
    pos.x = cam->pos[0] / 1000.0f;
    pos.y = cam->pos[1] / 1000.0f;
    pos.z = cam->pos[2] / 1000.0f;
    Vec3 vel;
    Vec3 front;
    Vec3 up;
    if (cam->cameraCut) {
        vel.x = 0;
        vel.y = 0;
        vel.z = 0;
    } else {
        vel.x = pos.x - listener.v[0];
        vel.y = pos.y - listener.v[1];
        vel.z = pos.z - listener.v[2];
    }
    Vec4 v(0.0f, 0.0f, -1.0f, 1.0f);
    Angle ang;
    ang.f = cam->angleY;
    WrapAngleSplitTurn(&ang);
    RotatePair(ang, v.z, v.x);
    front.Set(v.x, v.y, v.z);
    v.Set(0.0f, 1.0f, 0.0f, 1.0f);
    up.Set(v.x, v.y, v.z);
    Sound3DSetListener(&pos, &vel, &front, &up);
    if (g_raceInfo->mode == 3) {
        if (fade < 1.0f && 0.0f <= fade) {
            g_sound.SetVolumePercent(3, (int)(fade * 100.0f));
            SetBusPanVolume(1, fade, 64);
            fade = fade - 0.01f;
        } else if (fade <= 0.0f) {
            StepHold(1);
        }
        if (count >= 4) {
            int sel[3] = { 1, 2, 3 };
            float max = 0.0f;
            int best = 0;
            for (i = 1; i < 4; i++) {
                if (max < g_engineSounds[i].level) {
                    max = g_engineSounds[i].level;
                    best = i;
                }
            }
            for (i = 4; i < count; i++) {
                if (max < g_engineSounds[i].level)
                    continue;
                {
                    for (k = 0; k < 3; k++)
                        if (best == sel[k])
                            sel[k] = i;
                    max = 0.0f;
                    best = 0;
                    for (k = 0; k < 3; k++) {
                        CEngineSound *c = &g_engineSounds[sel[k]];
                        if (max < c->level) {
                            max = c->level;
                            best = sel[k];
                        }
                    }
                }
            }
            for (i = 1; i < count; i++)
                g_engineSounds[i].SetMute(1);
            for (i = 0; i < 3; i++)
                g_engineSounds[sel[i]].SetMute(0);
        }
    } else {
        StepHold(flags & 1);
    }
    g_engineSounds[0].Step(3);
    for (i = 1; i < count; i++)
        g_engineSounds[i].Step(3);
    frames++;
    for (i = 0; i < 4; i++)
        busRoom[i] = BusLevel2(i) - BusLevel1(i);
    busRoomTotal = busRoom[0] + busRoom[1] + busRoom[2] + busRoom[3];
    listener.SetPoint(pos.x, pos.y, pos.z);
}

/* @implements 0x01d934 us _ZN10CRaceSound11StopEnginesEv
   WHAT IT DOES: Stops every car's engine sound. */
void CRaceSound::StopEngines()
{
    int i;
    for (i = 0; i < count; i++)
        g_engineSounds[i].Stop();
}

/* @implements 0x01d994 us _ZN10CRaceSound3EndEv
   WHAT IT DOES: Ends the race sound: stops every emitter, pops the engine banks and the race
   bank, forgets the idling data, stops the map emitter, silences the effect volumes and
   restores the race volume and the output level. */
void CRaceSound::End()
{
    int i;

    while (nEmitter > 0) {
        nEmitter--;
        g_carEmitters[nEmitter].FreeCurves();
    }
    while (nSample > 0) {
        nSample--;
        g_sound.PopBank();
    }
    for (i = 0; i < 6; i++)
        idling[i] = 0;
    g_mapEmitter.FreeCurves();
    g_sound.PopBank();
    g_sound.SetVolumePercent(4, 0);
    g_sound.SetVolumePercent(5, 0);
    g_sound.SetVolumePercent(6, 0);
    g_sound.SetVolumePercent(7, 0);
    g_sound.SetVolumePercent(3, 100);
    SetBusPanVolume(1, 0.8f, 64);
    nuSoundKeyAllOff();
}

/* @implements 0x01dac0 us _ZN10CRaceSound8StepHoldEi
   WHAT IT DOES: Updates the hold state: holds the race sound while the game is held or when
   asked, marks it released (2) the frame the hold ends, and keeps it held before the first
   frame has run. */
void CRaceSound::StepHold(int f)
{
    if (hold == 0) {
        hold = Busy() | f;
    } else if (hold == 1) {
        hold = Busy() | f;
        if (hold == 0)
            hold = 2;
    } else {
        hold = 0;
    }
    if (frames == 0)
        hold = 1;
}

/* @implements 0x01db58 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, builds the race sound object. */

/* @implements 0x01db9c us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x01dbbc us CRaceSoundC1Ev
   (the compiler emits it outside .text, in a link once section)
   WHAT IT DOES: The race sound object's constructor, which has nothing to set. */
