/* The wireless race sequence object file (retail 0x0414b4 to 0x041a74,
   "RacePSP::CSequenceRaceNet"). The sequence that runs one race of a wireless battle: it sets
   up the chosen course, the cars and the race objects from the battle's settings, runs the race
   states and tears the race objects down at its end. */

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
    const char *raceMode;     /* the race's row in the race table */
    const char *raceCourse;   /* the course's row in the course table */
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
    int showGhost;
    int customTourMinutes;
    int customTourRace;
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
    int showGhost;
    int customTourMinutes;
    int customTourRace;
};

/* One view of the race. */
struct View {
    char m0[656];
    int m656;
    char m660[8];
    int lens;
    char m672[80];
    void Set(int a, int b)
    {
        lens = a;
        m656 = b;
    }
};

extern "C" {
void EndRaceSequence(void);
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

/* The information of a wireless race (src/sequence/InfoRaceNet.cpp). */
class CInfoRaceNet : public CInfoBase {
public:
    CInfoRaceNet();
    virtual ~CInfoRaceNet();
    void Setup(InfoSetup *s);
    char fields[164];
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
    const char *sequenceRow;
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
    int valueKeptAtEnd;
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

class CSequenceRaceNet : public CSequenceStandard {
public:
    CSequenceRaceNet();
    virtual ~CSequenceRaceNet();
    virtual void Start(SeqArgs *a);
    virtual int Step();
    virtual void End();
};
}

using namespace RacePSP;

typedef int (CSequenceBase::*Handler)();
extern Handler g_raceNetStates[];

/* @implements 0x0414b4 us _ZN7RacePSP16CSequenceRaceNetC2Ev
   WHAT IT DOES: builds the sequence on its base. */
CSequenceRaceNet::CSequenceRaceNet()
{
}

/* @implements 0x0414e4 us _ZN7RacePSP16CSequenceRaceNetC1Ev
   WHAT IT DOES: the complete-object copy of the constructor above. */

/* @implements 0x041514 us _ZN7RacePSP16CSequenceRaceNetD2Ev
   WHAT IT DOES: tears the sequence down through its base. */
CSequenceRaceNet::~CSequenceRaceNet()
{
}

/* @implements 0x04153c us _ZN7RacePSP16CSequenceRaceNetD1Ev
   WHAT IT DOES: the complete-object copy of the destructor above. */

/* @implements 0x041564 us _ZN7RacePSP16CSequenceRaceNetD0Ev
   WHAT IT DOES: the deleting destructor. */

/* @implements 0x04159c us _ZN7RacePSP16CSequenceRaceNet5StartEP7SeqArgs
   WHAT IT DOES: Starts the wireless race: the base start, then state 2, the course's record,
   the cars (with a new random seed), the wireless race information (with another seed, the
   start arguments' grid and the replay), both views' modes, the replay, the race sound, the
   music, the race effects and the camera, and the race sound mode and a 3 second sound fade
   in. */
void CSequenceRaceNet::Start(SeqArgs *a)
{
    CSequenceBase::Initialize(a);
    state = 2;
    {
        CourseRow course = g_courseDataBase.FindCourse((const char *)g_raceDataBase.Get("CourseNumber", sequenceRow, 0));
        g_sequenceCourse = course;
    }
    seed = seed * 0x19660d + 0x3c6ef35f;
    carCtrl->Init((CarSetup *)&sequenceRow, seed, (CarList *)a->cars);
    CInfoRaceNet *created = new CInfoRaceNet;
    {
        InfoSetup s;
        s.sequence = g_raceDataBase.FindSequence(sequenceRow);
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
        s.showGhost = a->showGhost;
        s.customTourMinutes = a->customTourMinutes;
        s.customTourRace = a->customTourRace;
        created->Setup(&s);
    }
    info = created;
    views[0].Set(1, 0);
    views[1].Set(0, 3);
    ReplayControlStart(camera, views, &views[1], carCtrl->GetMyCar(0), carCtrl->SortedCars(), carCtrl->CarCount(),
                       mode != 0, 0, 0, 0, 0);
    RaceSoundStart(g_raceSound, sequenceRow, carCtrl->CarCount(), carCtrl->SortedCars(), views, 0);
    {
        CourseRow course = g_courseDataBase.FindCourse((const char *)g_raceDataBase.Get("CourseNumber", sequenceRow, 0));
        RadioInterfaceSetupCourse(g_radioInterface, course.name);
        BgmSetupCourse(g_bgm, course);
    }
    DjEventCreateParts(djEvent);
    _ZN12CRaceEffects5StartEi(g_raceEffects, carCtrl->CarCount());
    StartRaceSequence(carCtrl, a->mirrored, camera);
    int overlay;
    if (mode != 2)
        overlay = mode == 1;
    else
        overlay = 2;
    _Z13SelectOverlayi(overlay);
    g_currentOverlay->Begin(a->mirrored, 0);
    _ZN2Fj11CRace2DBase13FadeFromBlackEi(g_currentOverlay, 3000);
}

/* @implements 0x041954 us _ZN7RacePSP16CSequenceRaceNet4StepEv
   WHAT IT DOES: returns to the idle state once the base reports the end, then runs the handler
   of the current state. */
int CSequenceRaceNet::Step()
{
    if (IsFinished())
        state = 0;
    return (this->*g_raceNetStates[state])();
}

/* @implements 0x0419e0 us _ZN7RacePSP16CSequenceRaceNet3EndEv
   WHAT IT DOES: ends the race: releases the race objects, the course, the music, the sound and
   the cars, then runs the base's end. */
void CSequenceRaceNet::End()
{
    EndRaceSequence();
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
