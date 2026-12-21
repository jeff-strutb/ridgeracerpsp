/* The time attack sequence object file (retail 0x03dd70 to 0x03e344,
   "RacePSP::CSequenceTimeAttack"). The sequence of a time attack race: it starts the race
   (the car job controller, the race job, the views, the course and the sound), steps it through
   its state table each frame and takes it down at the end. */

extern "C" {
extern "C" void _ZN7RacePSP15CInfoTimeAttackC1Ev(void *);
void f_0eefd8(void *, void *);
int f_07df70(void *);
void f_07dff0(void *cam, void *view0, void *view1, void *car, void *table, int count, int replay, int a7,
              int a8, int a9, int a10);
void f_01d17c(void *, char *course, int count, void *table, void *views, int a5);
void f_0941c8(void *, int);
void SetupCourse(void *, struct Name);
int _ZN14CCarJobCtrlPSP4InitEP8CarSetupiP7CarList(void *ctrl, char **setup, int seed, struct CarList *list);
void *_ZN14CCarJobCtrlPSP8GetMyCarEi(void *ctrl, int i);
void f_08d764(char *);
void f_031b98(void *, int);
void f_0eaca0(void *, int, void *);
extern "C" void _Z13SelectOverlayi(int);
extern "C" void _ZN2Fj11CRace2DBase11StartFadeInEi(void *, int);
void EndRaceSequence(void *);
void _ZN12CRaceEffects4StopEv(void *);
void RadioInterfaceResetPlayer(void *);
void RaceSoundStopEngines(void *);
void DjEventDestroyParts(char *);
void ReplayControlReset(void *);
}

/* A row of a table named by its interned name. */
struct Name {
    int a;
    int b;
};

/* A race sequence's row of the race table: a record type of its own, so the compiler does not
   give it the stack slot of a course record. */
struct SeqRec {
    char *rec;
    int m4;
};

/* A table of the game database. */
namespace DB {
struct CDataBase {
    int m0;
    int nCols;
    int nRows;
    int m12;
    int m16;
    int *colNames;
    int *rowNames;
    const char *Lookup(const char *name, int add, int *names, unsigned int count);
    void *Get(const char *col, const char *row, int colAdd, int rowAdd);
    Name Find(const char *name)
    {
        Name r;
        if (name)
            r.a = (int)Lookup(name, 0, rowNames, nRows);
        else
            r.a = 0;
        return r;
    }
};
}
typedef DB::CDataBase CTable;
extern CTable g_raceDataBase;
extern CTable g_courseDataBase;

/* The course the race runs on, as the course code reads it. */
extern Name D_27ecd0;

extern char g_radioInterface[];
extern char g_bgm[];
extern char g_raceSound[];
extern char g_raceEffects[];

/* The sound player. */
class CSound {
public:
    virtual void v0();
    virtual void v1();
    virtual void v2(int, int);
    virtual void v3(int);
};
extern CSound *g_currentOverlay;

/* Three option words. */
struct Tri {
    int v[3];
};

/* The cars to make, as the car job controller reads them. */
struct CarList {
    int m[38];
};

/* The arguments of a sequence's start. */
struct SeqArgs {
    char *course;
    int m4;
    int seed;
    int m12;
    int m16;
    int m20;
    int mode;
    int m28;
    CarList list;
    char m184[388];
    int m572;
    int m576;
    int m580;
    int m584;
    int m588;
    int m592;
    int m596;
    Tri m600[3];
    int m636;
    int m640;
    int m644;
    int m648;
};

/* What the race job is made from. */
struct RaceJobArgs {
    SeqRec course;
    int seed;
    int m12;
    int mode;
    int m20;
    void *cars;
    int m28;
    int m32;
    int m36;
    int m40;
    int m44;
    int m48;
    int m52;
    Tri m56[3];
    int m92;
    int m96;
    int m100;
    int m104;
};

/* The car job controller (its own object file). */
struct CCarJobCtrlPSP {
    char *m0;
    int m4;
    int m8;
    int m12;
    int m16;
    void *m20;
    void *m24;
    void **m28;
    void **m32;
    int m36;
    int m40;
    int m44;
    int m48;
    void Shutdown();
};

/* One view of the race (752 bytes). */
struct View {
    char m0[656];
    int m656;
    int m660;
    int m664;
    int m668;
    char m672[80];
    void Set(int a, int b)
    {
        m668 = a;
        m656 = b;
    }
};

/* The race's job (made here). */
class RaceJob {
public:
    virtual ~RaceJob();
    virtual void v2();
    virtual void v3();
    virtual void v4();
};

/* The race job's block as it is built. */
struct RaceJobBlock {
    RaceJobBlock() { _ZN7RacePSP15CInfoTimeAttackC1Ev(this); }
    char m[164];
};

typedef int (*StateFn)();

namespace RacePSP {
class CSequenceBase {
public:
    CSequenceBase();
    virtual ~CSequenceBase();
    virtual void Start(SeqArgs *a);
    virtual int Step();
    virtual void End();
    void Initialize(SeqArgs *a);
    int IsFinished();

    char *courseRecord;
    int m8;
    int sequenceNumber;
    int seed;
    int mode;
    int finished;
    int sent;
    CCarJobCtrlPSP *carCtrl;
    View *views;
    RaceJob *info;
    int m44;
    char *djEvent;
    void *camera;
    int state;
    int m60;
    int infoResult;
    int result;
    int m72;
    int m76;
};

class CSequenceStandard : public CSequenceBase {
public:
    CSequenceStandard() {}
    virtual ~CSequenceStandard() {}
};

class CSequenceTimeAttack : public CSequenceStandard {
public:
    CSequenceTimeAttack();
    virtual ~CSequenceTimeAttack();
    virtual void Start(SeqArgs *a);
    virtual int Step();
    virtual void End();
};
}

using namespace RacePSP;

typedef int (CSequenceTimeAttack::*SeqHandler)();
extern SeqHandler g_timeAttackSequenceStates[];

/* @implements 0x03dd70 us _ZN7RacePSP19CSequenceTimeAttackC2Ev
   WHAT IT DOES: Builds the time attack sequence on the sequence base. */
CSequenceTimeAttack::CSequenceTimeAttack()
{
}

/* @implements 0x03dda0 us _ZN7RacePSP19CSequenceTimeAttackC1Ev
   WHAT IT DOES: The complete-object copy of the constructor above. */

/* @implements 0x03ddd0 us _ZN7RacePSP19CSequenceTimeAttackD2Ev
   WHAT IT DOES: Destroys the sequence (the sequence base's destructor). */
CSequenceTimeAttack::~CSequenceTimeAttack()
{
}

/* @implements 0x03ddf8 us _ZN7RacePSP19CSequenceTimeAttackD1Ev
   WHAT IT DOES: The complete-object copy of the destructor above. */

/* @implements 0x03de20 us _ZN7RacePSP19CSequenceTimeAttackD0Ev
   WHAT IT DOES: The deleting destructor. */

/* @draft 0x03de58 us CSequenceTimeAttack5Start
   WHAT IT DOES: Starts a time attack race: starts the sequence base, picks the first state
   (2 in a replay), selects the course, sets the car job controller up with the next random
   seed, makes the race job from the race's settings, sets up the two views, the camera, the
   course's map, the ghost record and the sound.
   Draft: the calls and the race job's argument block follow retail; the stack slots of the
   course lookups differ (retail keeps the last lookup's result at +16 and its copy at +32, this
   source the reverse, and retail's lookup of the course row lands at +160), and the two
   string and table bases swap s3 and s4. The m600 -> state loop copies the three fields (a
   plain struct copy forces &a->m600[k] and &r.m56[k] into registers, +1 word); retail keeps
   each word's load next to its store, here the three loads come first; r.m40's load of m572
   comes last here, first in retail. */
void CSequenceTimeAttack::Start(SeqArgs *a)
{
    Initialize(a);
    if (mode)
        state = 2;
    else
        state = 1;
    D_27ecd0 = g_courseDataBase.Find((const char *)g_raceDataBase.Get("CourseNumber", courseRecord, 0, 0));
    seed = seed * 0x19660d + 0x3c6ef35f;
    _ZN14CCarJobCtrlPSP4InitEP8CarSetupiP7CarList(carCtrl, &courseRecord, seed, &a->list);
    RaceJob *job = (RaceJob *)new RaceJobBlock;
    {
        RaceJobArgs r;
        SeqRec c;
        char *name = courseRecord;
        if (name)
            c.rec = (char *)g_raceDataBase.Lookup(name, 0, g_raceDataBase.rowNames, g_raceDataBase.nRows);
        else
            c.rec = 0;
        seed = seed * 0x19660d + 0x3c6ef35f;
        r.course = c;
        r.seed = seed;
        r.m12 = a->m12;
        r.mode = mode;
        r.m20 = a->m28;
        r.cars = carCtrl;
        r.m28 = a->m580;
        r.m32 = a->m584;
        r.m44 = a->m588;
        r.m48 = a->m592;
        for (int i = 0; i < 3; i++) {
            r.m56[i].v[0] = a->m600[i].v[0];
            r.m56[i].v[1] = a->m600[i].v[1];
            r.m56[i].v[2] = a->m600[i].v[2];
        }
        r.m52 = f_07df70(camera);
        r.m92 = a->m636;
        r.m40 = a->m572;
        r.m96 = a->m640;
        r.m100 = a->m644;
        r.m104 = a->m648;
        f_0eefd8(job, &r);
    }
    info = job;
    views[0].Set(1, 0);
    views[1].Set(0, 3);
    f_07dff0(camera, views, &views[1], _ZN14CCarJobCtrlPSP8GetMyCarEi(carCtrl, 0), carCtrl->m32, carCtrl->m12 + carCtrl->m16, mode != 0, 0, 0, 0, 0);
    f_01d17c(g_raceSound, courseRecord, carCtrl->m12 + carCtrl->m16, carCtrl->m32, views, 0);
    {
        Name c = g_courseDataBase.Find((const char *)g_raceDataBase.Get("CourseNumber", courseRecord, 0, 0));
        f_0941c8(g_radioInterface, c.a);
        SetupCourse(g_bgm, c);
    }
    f_08d764(djEvent);
    f_031b98(g_raceEffects, carCtrl->m12 + carCtrl->m16);
    f_0eaca0(carCtrl, a->m636, camera);
    int k;
    if (mode == 2)
        k = 2;
    else
        k = mode == 1;
    _Z13SelectOverlayi(k);
    g_currentOverlay->v2(a->m636, 0);
    _ZN2Fj11CRace2DBase11StartFadeInEi(g_currentOverlay, 3000);
}

/* @implements 0x03e224 us _ZN7RacePSP19CSequenceTimeAttack4StepEv
   WHAT IT DOES: The frame step: back to the first state once the sequence's flag is set, then
   runs the current state's handler and returns its result. */
int CSequenceTimeAttack::Step()
{
    if (IsFinished())
        state = 0;
    return (this->*g_timeAttackSequenceStates[state])();
}

/* @implements 0x03e2b0 us _ZN7RacePSP19CSequenceTimeAttack3EndEv
   WHAT IT DOES: Ends the race: takes down the sequence's course side, the ghost record, the
   map and the settings, stops the sound and the race job, frees the camera's race data and the
   cars, then ends the sequence base. */
void CSequenceTimeAttack::End()
{
    EndRaceSequence(this);
    _ZN12CRaceEffects4StopEv(g_raceEffects);
    RadioInterfaceResetPlayer(g_radioInterface);
    RaceSoundStopEngines(g_raceSound);
    DjEventDestroyParts(djEvent);
    g_currentOverlay->v3(0);
    info->v4();
    ReplayControlReset(camera);
    carCtrl->Shutdown();
    CSequenceBase::End();
}
