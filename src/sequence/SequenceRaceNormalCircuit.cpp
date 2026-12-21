/* The normal circuit race sequence object file (retail 0x0397b4 to 0x039de0,
   "RacePSP::CSequenceRaceNormalCircuit"). The sequence that runs one normal circuit race: it
   sets up the course, the cars, the race information, the views, the replay and the sound from
   the start arguments, runs the race states and tears the race objects down at its end. */

namespace DB {
class CDataBase {
public:
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int add, int *names, unsigned int n);
};
}

extern "C" {
void EndRaceSequence(void);
void _ZN12CRaceEffects4StopEv(void *);
void RadioInterfaceResetPlayer(void *);
void RaceSoundStopEngines(void *);
void DjEventDestroyParts(void *);
void ReplayControlReset(void *);
extern "C" void _ZN14CCarJobCtrlPSP8ShutdownEv(void *);
void f_08d764(void *);
void f_031b98(void *, int);
void f_0eaca0(void *, int, void *);
extern "C" void _Z13SelectOverlayi(int);
extern "C" void _ZN2Fj11CRace2DBase11StartFadeInEi(void *snd, int ms);
void f_0941c8(void *, char *);
int f_07df70(void *);
void f_07dff0(void *rp, void *v0, void *v1, void *car, int a, int b, int net, int c, int d, int e, int f);
void f_01d17c(void *snd, char *course, int b, int c, void *views, int d);
extern "C" int _ZN14CCarJobCtrlPSP8GetMyCarEi(void *ctrl, int i);
}
extern char g_raceEffects[];
extern char g_radioInterface[];
extern char g_bgm[];
extern char g_raceSound[];

/* A record found in a database table. */
struct Rec {
    char *rec;
    int m4;
};
extern "C" void SetupCourse(void *bgm, Rec r);
extern Rec D_27ecd0;

/* A table of the game database: records found by index or by name. */
struct CTable;
extern "C" char *_ZN2DB9CDataBase6LookupEPKciPij(CTable *t, char *name, int i, int *index, int count);
struct CTable {
    int m0;
    int m4;
    int count;
    int m12[3];
    int *index;
    int m28[2];
    char *base;
};
extern CTable g_courseDataBase;
extern CTable g_raceDataBase;

/* Finds a record by name in a table (none for no name). */
static inline Rec Find(CTable *t, char *name)
{
    Rec r;
    if (name)
        r.rec = _ZN2DB9CDataBase6LookupEPKciPij(t, name, 0, t->index, t->count);
    else
        r.rec = 0;
    return r;
}

/* The sound system. */
class CSound {
public:
    virtual void v0();
    virtual void v1();
    virtual void v2(int a, int b);
    virtual void v3(int a);
    virtual void v4();
    virtual void v5();
};
extern CSound *g_currentOverlay;

/* Three words of the start arguments copied as a block. */
struct Tri {
    int v[3];
};

/* The start arguments of a race. */
struct SeqArgs {
    char m0[12];
    int m12;
    char m16[12];
    int m28;
    char m32[548];
    int m580;
    int m584;
    int m588;
    int m592;
    char m596[4];
    Tri m600[3];
    int m636;
    int m640;
    int m644;
    int m648;
};

/* A race sequence's row of the race table: a record type of its own, so the compiler does not
   give it the stack slot of a course record. */
struct SeqRec {
    char *rec;
    int m4;
};

/* The race information's start parameters. */
struct InfoParams {
    SeqRec course;
    int seed;
    int m12;
    int mode;
    int m20;
    int m24;
    int m28;
    int m32;
    int m36[2];
    int m44;
    int m48;
    int replay;
    Tri m56[3];
    int m92;
    int m96;
    int m100;
    int m104;
};

/* The race's car controller. */
struct CarCtrl {
    char m0[12];
    int m12;
    int m16;
    char m20[12];
    void *m32;
};

/* One view of the race. */
struct View {
    char m0[656];
    int m656;
    char m660[8];
    int m668;
    char m672[80];
    void Set(int a, int b)
    {
        m668 = a;
        m656 = b;
    }
};

/* The race information of a normal circuit race (made elsewhere). */
class f_03e3b8_t {
public:
    f_03e3b8_t();
    virtual ~f_03e3b8_t();
    virtual int v2();
    virtual void v3();
    virtual void v4();
    char m4[140];
};
extern "C" void f_03e51c(f_03e3b8_t *info, InfoParams *p);
extern "C" void _ZN14CCarJobCtrlPSP4InitEP8CarSetupiP7CarList(CarCtrl *ctrl, char **setup, int seed, char *list);

namespace RacePSP {
class CSequenceBase;
typedef int (CSequenceBase::*Handler)();

/* The base of every sequence (made by its own object file). */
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
    CarCtrl *carCtrl;
    View *views;
    f_03e3b8_t *info;
    int m44;
    void *djEvent;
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

class CSequenceRaceNormalCircuit : public CSequenceStandard {
public:
    CSequenceRaceNormalCircuit();
    virtual ~CSequenceRaceNormalCircuit();
    virtual void Start(SeqArgs *a);
    virtual int Step();
    virtual void End();
};
}

using namespace RacePSP;

extern Handler g_circuitStates[];

/* @implements 0x0397b4 us _ZN7RacePSP26CSequenceRaceNormalCircuitC2Ev
   WHAT IT DOES: Builds the sequence on its base. */
CSequenceRaceNormalCircuit::CSequenceRaceNormalCircuit()
{
}

/* @implements 0x0397e4 us _ZN7RacePSP26CSequenceRaceNormalCircuitC1Ev
   WHAT IT DOES: The complete-object copy of the constructor above. */

/* @implements 0x039814 us _ZN7RacePSP26CSequenceRaceNormalCircuitD2Ev
   WHAT IT DOES: Tears the sequence down through its base. */
CSequenceRaceNormalCircuit::~CSequenceRaceNormalCircuit()
{
}

/* @implements 0x03983c us _ZN7RacePSP26CSequenceRaceNormalCircuitD1Ev
   WHAT IT DOES: The complete-object copy of the destructor above. */

/* @implements 0x039864 us _ZN7RacePSP26CSequenceRaceNormalCircuitD0Ev
   WHAT IT DOES: The deleting destructor. */

/* @draft 0x03989c us _ZN7RacePSP26CSequenceRaceNormalCircuit5StartEP7SeqArgs
   WHAT IT DOES: Starts the race: the base start, then the first state (2 in a replay, else
   1), the course's record, the cars (with a new random seed), the race information (with
   another seed, the start arguments' grid and the replay), both views' modes, the replay, the
   race sound, the music, the race effects and the camera, and the race sound mode and a 3
   second sound fade in.
   Draft: the course records are found through an inline returning the record by value
   (memory temporaries as in retail for the first and last lookups); remaining differences:
   retail keeps the information's course record in its own frame slot (sp+160, frame 208)
   where this source shares sp+32, and the course table's address is kept in a saved register
   (s5) instead of being rebuilt for the last lookup. The state select (if/else stores) now
   matches; with the first record at function scope the frame is 208 as retail, but c still
   lands at sp+32 and the last lookup at sp+160 (retail: 160 and 16). */
void CSequenceRaceNormalCircuit::Start(SeqArgs *a)
{
    CSequenceBase::Initialize(a);
    if (mode)
        state = 2;
    else
        state = 1;
    D_27ecd0 = Find(&g_courseDataBase, ((DB::CDataBase *)&g_raceDataBase)->Get("CourseNumber", courseRecord, 0, 0));
    seed = seed * 0x19660d + 0x3c6ef35f;
    _ZN14CCarJobCtrlPSP4InitEP8CarSetupiP7CarList(carCtrl, &courseRecord, seed, a->m32);
    f_03e3b8_t *created = new f_03e3b8_t;
    {
        InfoParams p;
        SeqRec c;
        char *name = courseRecord;
        if (name)
            c.rec = _ZN2DB9CDataBase6LookupEPKciPij(&g_raceDataBase, name, 0, g_raceDataBase.index, g_raceDataBase.count);
        else
            c.rec = 0;
        seed = seed * 0x19660d + 0x3c6ef35f;
        p.course = c;
        p.seed = seed;
        p.m12 = a->m12;
        p.mode = mode;
        p.m20 = a->m28;
        p.m24 = (int)carCtrl;
        p.m28 = a->m580;
        p.m32 = a->m584;
        p.m44 = a->m588;
        p.m48 = a->m592;
        for (int i = 0; i < 3; i++) {
            p.m56[i].v[0] = a->m600[i].v[0];
            p.m56[i].v[1] = a->m600[i].v[1];
            p.m56[i].v[2] = a->m600[i].v[2];
        }
        p.replay = f_07df70(camera);
        p.m92 = a->m636;
        p.m96 = a->m640;
        p.m100 = a->m644;
        p.m104 = a->m648;
        f_03e51c(created, &p);
    }
    info = created;
    views[0].Set(1, 0);
    views[1].Set(0, 3);
    f_07dff0(camera, views, &views[1], (void *)_ZN14CCarJobCtrlPSP8GetMyCarEi(carCtrl, 0), (int)carCtrl->m32, carCtrl->m12 + carCtrl->m16, mode != 0, 0, 0, 0, 0);
    f_01d17c(g_raceSound, courseRecord, carCtrl->m12 + carCtrl->m16, (int)carCtrl->m32, views, 0);
    {
        Rec r = Find(&g_courseDataBase, ((DB::CDataBase *)&g_raceDataBase)->Get("CourseNumber", courseRecord, 0, 0));
        f_0941c8(g_radioInterface, r.rec);
        SetupCourse(g_bgm, r);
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

/* @implements 0x039c60 us _ZN7RacePSP26CSequenceRaceNormalCircuit4StepEv
   WHAT IT DOES: Returns to the idle state once the base reports the end, then runs the
   handler of the current state. */
int CSequenceRaceNormalCircuit::Step()
{
    if (IsFinished())
        state = 0;
    return (this->*g_circuitStates[state])();
}

/* @implements 0x039cec us _ZN7RacePSP26CSequenceRaceNormalCircuit3EndEv
   WHAT IT DOES: Ends the race: releases the race objects, the course, the music, the sound,
   the race information, the replay and the cars, then runs the base's end. */
void CSequenceRaceNormalCircuit::End()
{
    EndRaceSequence();
    _ZN12CRaceEffects4StopEv(g_raceEffects);
    RadioInterfaceResetPlayer(g_radioInterface);
    RaceSoundStopEngines(g_raceSound);
    DjEventDestroyParts(djEvent);
    g_currentOverlay->v3(0);
    info->v4();
    ReplayControlReset(camera);
    _ZN14CCarJobCtrlPSP8ShutdownEv(carCtrl);
    CSequenceBase::End();
}

/* @implements 0x039d80 us _ZN7RacePSP17CSequenceStandardD0Ev
   (the compiler emits it outside .text, in a link once section)
   WHAT IT DOES: The standard sequence's deleting destructor. */

/* @implements 0x039db8 us _ZN7RacePSP17CSequenceStandardD1Ev
   (the compiler emits it outside .text, in a link once section)
   WHAT IT DOES: The standard sequence's destructor. */
