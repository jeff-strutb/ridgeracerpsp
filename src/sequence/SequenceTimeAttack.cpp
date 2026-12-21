/* The time attack sequence object file (retail 0x03dd70 to 0x03e344,
   "RacePSP::CSequenceTimeAttack"). The sequence of a time attack race: it starts the race
   (the car job controller, the race job, the views, the course and the sound), steps it through
   its state table each frame and takes it down at the end. */

/* A record of the race table (a race sequence), as the lookups return it. */
struct SequenceRow {
    const char *name;
    int row;
    SequenceRow() {}
    SequenceRow(const SequenceRow &o)
    {
        name = o.name;
        row = o.row;
    }
};

/* A record of the course table. A type of its own: the compiler gives records of different
   types different stack slots, as in retail. */
struct CourseRow {
    const char *name;
    int row;
};

/* A table of the game database (src/system/DataBase.cpp): named columns and named rows. */
namespace DB {
struct CDataBase {
    int version;
    int nCols;
    int nRows;
    int unused12[2];
    int *colNames;
    int *rowNames;

    const char *Lookup(const char *name, int add, int *names, unsigned int count);
    void *Get(const char *col, const char *row, int colAdd, int rowAdd);

    void *Get(const char *col, const char *row, int i) { return Get(col, row, i, 0); }
    SequenceRow FindSequence(const char *name)
    {
        SequenceRow r;
        if (name)
            r.name = Lookup(name, 0, rowNames, nRows);
        else
            r.name = 0;
        return r;
    }
    CourseRow FindCourse(const char *name)
    {
        CourseRow r;
        if (name)
            r.name = Lookup(name, 0, rowNames, nRows);
        else
            r.name = 0;
        return r;
    }
};
}
typedef DB::CDataBase CTable;
extern CTable g_courseDataBase;
extern CTable g_raceDataBase;
extern CourseRow g_sequenceCourse;

/* The overlay in use on the race screen (src/race/Race2DBase.cpp). */
class COverlay {
public:
    virtual ~COverlay();
    virtual int Begin(int mirrored, int b);
    virtual void Finish(int a);
};
extern COverlay *g_currentOverlay;

/* What the cars are made from: the race and the course (kept in the sequence). */
struct CarSetup;
struct CarList;
struct InfoCar;
struct CPlayerInputProxy;

/* The race's car controller (src/race/CarJobCtrl.cpp). */
struct CCarJobCtrlPSP {
    int raceMode;
    int raceCourse;
    int stepFlags;
    int myCarCount;
    int otherCarCount;
    void *myCars;
    void *otherCars;
    int **allCars;
    int **sortedCars;

    void Init(CarSetup *s, int seed, CarList *l);
    InfoCar *GetMyCar(int i);
    int CarCount() { return myCarCount + otherCarCount; }
    int **SortedCars() { return sortedCars; }
};

/* One lap's three target sector times. */
struct SectorTimes {
    int v[3];
};

/* The start arguments of a race: the race setup record (src/sequence/RaceSetup.cpp). */
struct SeqArgs {
    SequenceRow sequence;
    int seed;
    int laps;
    int carLevel;
    int rivalSeed;
    int replay;
    int endFrame;
    char cars[540];
    int ghostTime;
    int newGhost;
    CPlayerInputProxy *playerInput;
    CPlayerInputProxy *ghostInput;
    int recordTime;
    int recordLapTime;
    int useMiles;
    SectorTimes recordSplits[3];
    int mirrored;
    int m640;
    int m644;
    int m648;
};

/* What the race information is made from (src/sequence/InfoRaceNormalCircuit.cpp). */
struct InfoSetup {
    SequenceRow sequence;
    int seed;
    int laps;
    int replay;
    int endFrame;
    CCarJobCtrlPSP *cars;
    CPlayerInputProxy *playerInput;
    CPlayerInputProxy *ghostInput;
    int unused36;
    int ghostTime;
    int recordTime;
    int recordLapTime;
    int replayLength;
    SectorTimes targetTimes[3];
    int mirrored;
    int m96;
    int m100;
    int m104;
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

extern "C" {
void EndRaceSequence(void *);
void _ZN12CRaceEffects5StartEi(void *effects, int cars);
void _ZN12CRaceEffects4StopEv(void *effects);
void RadioInterfaceSetupCourse(void *radio, const char *course);
void RadioInterfaceResetPlayer(void *radio);
void BgmSetupCourse(void *bgm, CourseRow course);
void RaceSoundStart(void *sound, const char *sequence, int cars, int **sortedCars, View *views, int a);
void RaceSoundStopEngines(void *sound);
void DjEventCreateParts(void *event);
void DjEventDestroyParts(void *event);
int FindRecordedReplay(void *camera);
void ReplayControlStart(void *camera, View *view, View *second, InfoCar *car, int **sortedCars, int cars,
                        int replay, int a, int b, int c, void *info);
void ReplayControlReset(void *camera);
void StartRaceSequence(CCarJobCtrlPSP *cars, int mirrored, void *camera);
void _Z13SelectOverlayi(int mode);
void _ZN2Fj11CRace2DBase13FadeFromBlackEi(COverlay *overlay, int ms);
void _ZN14CCarJobCtrlPSP8ShutdownEv(CCarJobCtrlPSP *cars);
}
extern char g_raceEffects[];
extern char g_radioInterface[];
extern char g_bgm[];
extern char g_raceSound[];

namespace RacePSP {
/* The race information base (src/sequence/InfoBase.cpp). */
class CInfoBase {
public:
    CInfoBase();
    virtual ~CInfoBase();
    virtual int Step();
    virtual void Update();
    virtual void Finish();
    virtual void StepInputProxy();
};

/* The information of a time attack race (src/sequence/InfoTimeAttack.cpp). */
class CInfoTimeAttack : public CInfoBase {
public:
    CInfoTimeAttack();
    virtual ~CInfoTimeAttack();
    void Setup(InfoSetup *s);
    char fields[160];
};

/* The base of every sequence (src/sequence/SequenceBase.cpp). */
class CSequenceBase {
public:
    CSequenceBase();
    virtual ~CSequenceBase();
    virtual void Start(SeqArgs *a);
    virtual int Step();
    virtual void End();
    void Initialize(SeqArgs *a);
    int IsFinished();
    const char *courseRecord;
    int m8;
    int sequenceNumber;
    int seed;
    int mode;
    int finished;
    int sent;
    CCarJobCtrlPSP *carCtrl;
    View *views;
    CInfoBase *info;
    int m44;
    void *djEvent;
    void *camera;
    int state;
    int m60;
    int finishFrame;
    int result;
    int ghostTime;
    int newGhost;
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

/* The overlay of a race mode: the movie player's in a replay (2) or a demo (1), else the
   normal one (0). */
static inline int OverlayMode(int mode)
{
    if (mode == 2)
        return 2;
    return mode == 1;
}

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

/* @draft 0x03de58 us _ZN7RacePSP19CSequenceTimeAttack5StartEP7SeqArgs
   WHAT IT DOES: Starts a time attack race: starts the sequence base, picks the first state
   (2 in a replay), selects the course, sets the car job controller up with the next random
   seed, makes the race job from the race's settings, sets up the two views, the camera, the
   course's map, the ghost record and the sound.
   Remaining difference: 36 of 243 words differ (968 bytes against 972). Only the choice of
   the overlay's argument: retail computes mode == 1 before it tests mode == 2 and sets 2 in
   a block of its own; this build sets 2 first and overwrites it. */
void CSequenceTimeAttack::Start(SeqArgs *a)
{
    CSequenceBase::Initialize(a);
    if (mode)
        state = 2;
    else
        state = 1;
    {
        CourseRow course = g_courseDataBase.FindCourse((const char *)g_raceDataBase.Get("CourseNumber", courseRecord, 0));
        g_sequenceCourse = course;
    }
    seed = seed * 0x19660d + 0x3c6ef35f;
    carCtrl->Init((CarSetup *)&courseRecord, seed, (CarList *)a->cars);
    CInfoTimeAttack *created = new CInfoTimeAttack;
    {
        InfoSetup s;
        s.sequence = g_raceDataBase.FindSequence(courseRecord);
        seed = seed * 0x19660d + 0x3c6ef35f;
        s.seed = seed;
        s.laps = a->laps;
        s.replay = mode;
        s.endFrame = a->endFrame;
        s.cars = carCtrl;
        s.playerInput = a->playerInput;
        s.ghostInput = a->ghostInput;
        s.recordTime = a->recordTime;
        s.recordLapTime = a->recordLapTime;
        for (int i = 0; i < 3; i++) {
            s.targetTimes[i].v[0] = a->recordSplits[i].v[0];
            s.targetTimes[i].v[1] = a->recordSplits[i].v[1];
            s.targetTimes[i].v[2] = a->recordSplits[i].v[2];
        }
        s.replayLength = FindRecordedReplay(camera);
        s.mirrored = a->mirrored;
        s.ghostTime = a->ghostTime;
        s.m96 = a->m640;
        s.m100 = a->m644;
        s.m104 = a->m648;
        created->Setup(&s);
    }
    info = created;
    views[0].Set(1, 0);
    views[1].Set(0, 3);
    ReplayControlStart(camera, views, &views[1], carCtrl->GetMyCar(0), carCtrl->SortedCars(), carCtrl->CarCount(),
                       mode != 0, 0, 0, 0, 0);
    RaceSoundStart(g_raceSound, courseRecord, carCtrl->CarCount(), carCtrl->SortedCars(), views, 0);
    {
        CourseRow course = g_courseDataBase.FindCourse((const char *)g_raceDataBase.Get("CourseNumber", courseRecord, 0));
        RadioInterfaceSetupCourse(g_radioInterface, course.name);
        BgmSetupCourse(g_bgm, course);
    }
    DjEventCreateParts(djEvent);
    _ZN12CRaceEffects5StartEi(g_raceEffects, carCtrl->CarCount());
    StartRaceSequence(carCtrl, a->mirrored, camera);
    _Z13SelectOverlayi(OverlayMode(mode));
    g_currentOverlay->Begin(a->mirrored, 0);
    _ZN2Fj11CRace2DBase13FadeFromBlackEi(g_currentOverlay, 3000);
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
    g_currentOverlay->Finish(0);
    info->Finish();
    ReplayControlReset(camera);
    _ZN14CCarJobCtrlPSP8ShutdownEv(carCtrl);
    CSequenceBase::End();
}
