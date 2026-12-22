/* The DJ event detector object file (retail 0x08f608 to 0x09232c). Each frame the detector
   looks at the race (the player's position, the lap, the gaps to the cars ahead and behind,
   the time, the corners) and raises flags for the DJ events it sees; the event monitor
   queues the raised ones. The cornering judge keeps a record per lap and per corner of the course.
   The file's last function, 0x09232c, is in DjSound.cpp. */

struct Pair {
    char *a;
    int b;
};

/* The sequence manager, as far as its car settings are concerned. */
struct CSequence {
    Pair GetPlayerCar(int i);
};
extern CSequence g_sequence;

/* The car database. */
namespace DB {
class CDataBase {
public:
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
};
}
extern DB::CDataBase g_carDataBase;
extern DB::CDataBase g_raceDataBase;

extern "C" void *memcpy(void *, const void *, unsigned int);

extern unsigned char g_cellCopy[];
extern const int s_cellSize[];

/* The course's talking points for the DJ (RadioDrive.cpp): its corners, by car class, and its
   jumps. */
class RadioDrive {
public:
    int GetPointCount();
    int GetCornerStart(int point, int cls);
    int GetCornerEnd(int point, int cls);
    int GetCornerLimitTime(int point, int cls);
    float GetLastCornerPos();
    float GetLastStraightPos();
    int TalksAboutJump(int i);
    int IsLargeJump(int i);
    int TalksAboutCorner(int i);
    int TalksAboutDrift(int i);
};

/* The radio interface (RadioInterface.cpp). */
struct CRadioInterface {
    int player;
    int table;
    RadioDrive *drive;
};
extern CRadioInterface g_radioInterface;

extern "C" void QuatToEulerDup(float *out, const void *rot, int order);
/* A race car, as far as the detector reads it. */
struct CCar {
    char pad0[76];
    int active;
    char pad80[112];
    float speed;
    char pad196[12];
    int rot[4];             /* its orientation, a quaternion */
    char pad224[1520];
    float brake;
    float throttle;
    char pad1752[40];
    float boostStrength;    /* 0 to 1, above 0 while it boosts */
    int jumpState;          /* 1 in the air over a jump */
    int jumpIndex;          /* the course's jump it takes */
    int startGrade;         /* how well it left the grid, 0 to 2 */
    char pad1808[28];
    float boostGauge[3];    /* 0 to 100 */
    char pad1848[40];
    int wallHit;
    char pad1892[8];
    float wallHitDamage;
    char pad1904[48];
    int carHit;
    char pad1956[8];
    float carHitDamage;
    char pad1968[176];
    float courseDistance;
    char pad2148[64];
    int lapsDone;
};

/* The race information record. */
struct CRaceInfo {
    char *raceKey;
    int pad4[3];
    int sequenceNumber;
    int replay;
    int recordTime;
    int recordLapTime;
    int timeLeft;
    int laps;
    int pad40[2];
    int clock;
    int pad52;
    int phase;
    char pad60[8];
    int qualifyPlace;
    char pad72[36];
    int lap;
    int position;           /* the player's place, 0 for first */
    char pad116[12];
    int bestLap;
    int raceTime;
    char pad136[4];
    float speed;
    float lapPosition;      /* the player's distance along the lap */
    char pad148[44];
    int wrongWay;
    CCar *player;
    int pad200;
    CCar **cars;
    CCar **allCars;
    CCar **standing;        /* the cars by place */
    int count;
    CCar *marked;
};
extern CRaceInfo *g_raceInfo;

struct CSystemFlags {
    int pad0;
    int seed;
    char pad8[3];
    unsigned char pauseMenuOpen;
};
extern CSystemFlags *g_mainLoopJob;

extern int g_courseLength;
extern char g_logBuffer[];
extern char g_debugText[];
extern "C" {
void Printf(void *log, int level, const char *fmt, ...);
void DebugPrint(void *buf, int size, int x, int y, int color, const char *fmt, ...);
}

/* One lap's record of one corner: where it starts and ends, the time to beat, what the DJ says
   there, and when the player entered and left it. */
struct CCornerRecord {
    float start;
    float end;
    int limitTime;
    bool cornering;
    bool drift;
    int enterTime;
    int exitTime;
};

/* The cornering judge: a record per lap and per corner. */
class CCorneringJudge {
public:
    CCorneringJudge();
    ~CCorneringJudge();
    void Load();
    void Free();
    int Process();
    int CountHits();
    int Judge();

    int nState;             /* 0 before the corner, 1 inside it, 2 past it */
    int corner;             /* the corner in turn */
    int reserved;
    int hits;
    int cornerCount;
    CCornerRecord **record; /* a row of corners per lap */
};

/* @implements 0x08f608 us _ZN15CCorneringJudgeC2Ev
   WHAT IT DOES: Builds the judge with no records, then loads them. */
CCorneringJudge::CCorneringJudge()
{
    record = 0;
    Load();
}

/* @implements 0x08f628 us _ZN15CCorneringJudgeC1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x08f648 us _ZN15CCorneringJudgeD2Ev
   WHAT IT DOES: Frees the records. */
CCorneringJudge::~CCorneringJudge()
{
    Free();
}

/* @implements 0x08f664 us _ZN15CCorneringJudgeD1Ev
   WHAT IT DOES: The same, as the complete object. */

/* A player car's settings. */
static inline Pair GetM(int i)
{
    Pair r = g_sequence.GetPlayerCar(i);
    return r;
}

/* @implements 0x08f680 us _ZN15CCorneringJudge4LoadEv
   WHAT IT DOES: Looks up the player car's class, counts the course's corners and allocates a
   record row per lap, each record starting from the corner's start, end and limit time for that
   class and the DJ's two flags. */
void CCorneringJudge::Load()
{
    nState = 0;
    corner = 0;
    reserved = 0;
    hits = 0;
    Pair p = GetM(0);
    char *c = p.a;
    char *f = g_carDataBase.Get("Class", c, 0, 0);
    memcpy(g_cellCopy, f, s_cellSize[1]);
    int cls = g_cellCopy[0];
    cornerCount = g_radioInterface.drive->GetPointCount();
    int n = g_raceInfo->laps;
    if (cornerCount == 0) {
        record = 0;
        return;
    }
    record = new CCornerRecord *[n];
    for (int i = 0; i < n; i++)
        record[i] = new CCornerRecord[cornerCount];
    for (int j = 0; j < n; j++) {
        for (int k = 0; k < cornerCount; k++) {
            record[j][k].start = g_radioInterface.drive->GetCornerStart(k, cls);
            record[j][k].end = g_radioInterface.drive->GetCornerEnd(k, cls);
            record[j][k].limitTime = g_radioInterface.drive->GetCornerLimitTime(k, cls);
            record[j][k].cornering = g_radioInterface.drive->TalksAboutCorner(k);
            record[j][k].drift = g_radioInterface.drive->TalksAboutDrift(k);
            record[j][k].exitTime = record[j][k].enterTime = 0;
        }
    }
}

/* @implements 0x08f8e4 us _ZN15CCorneringJudge4FreeEv
   WHAT IT DOES: Frees every lap's record row and the row table. */
void CCorneringJudge::Free()
{
    if (record) {
        for (int i = 0; i < g_raceInfo->laps; i++)
            if (record[i])
                delete[] record[i];
        if (record)
            delete[] record;
        record = 0;
    }
}

/* @draft 0x08f988 us _ZN15CCorneringJudge7ProcessEv
   WHAT IT DOES: The cornering judge's state machine (its log line names it). State 0 waits for
   the player to enter the corner in turn (the debug screen shows the corner's start, its kind and
   the previous corner's limit and process times); state 1 shows the progress through the corner
   as dots, records the time of entry and, once past the corner's end, the time of exit, moving to
   state 2; state 2 goes back to 0. An unknown state is logged and reset. Returns the state.
   HOW: the bar's width is named first.
   DRAFT: 3 words: in the first line printed in state 0 retail moves the text buffer into a0 after
   the two halves of the double, ours before; order of the scheduler. */
int CCorneringJudge::Process()
{
    CCar *p = g_raceInfo->player;
    float width = 60.0f;
    if (cornerCount == 0) {
        nState = 0;
        return nState;
    }
    if (nState == 0) {
        DebugPrint(g_debugText, 0x800000, 1, 18, 0xffffff, "Next Corner Rzp = %.1f",
                 record[p->lapsDone][corner].start);
        if (record[p->lapsDone][corner].cornering && record[p->lapsDone][corner].drift)
            DebugPrint(g_debugText, 0x800000, 30, 18, 0xffffff, "(Cornering or Drift)");
        else if (record[p->lapsDone][corner].cornering)
            DebugPrint(g_debugText, 0x800000, 30, 18, 0xffffff, "(Cornering)");
        else if (record[p->lapsDone][corner].drift)
            DebugPrint(g_debugText, 0x800000, 30, 18, 0xffffff, "(Drift)");
        else
            DebugPrint(g_debugText, 0x800000, 30, 18, 0xffffff, "(not assigned)");
        DebugPrint(g_debugText, 0x800000, 1, 19, 0xffffff, "MyCar Rzp = %.1f", g_raceInfo->lapPosition);
        {
            int prev = corner - 1;
            if (prev == -1)
                prev = cornerCount - 1;
            DebugPrint(g_debugText, 0x800000, 1, 21, 0xffffff, "Limit time = %d",
                     record[p->lapsDone][prev].limitTime);
            DebugPrint(g_debugText, 0x800000, 1, 22, 0xffffff, "Process time = %d",
                     record[p->lapsDone][prev].exitTime - record[p->lapsDone][prev].enterTime);
        }
        if (record[p->lapsDone][corner].start < g_raceInfo->lapPosition && g_raceInfo->lapPosition < record[p->lapsDone][corner].end
            && record[p->lapsDone][corner].enterTime == 0)
            nState = 1;
    } else if (nState == 1) {
        int n = (int)((g_raceInfo->lapPosition - record[p->lapsDone][corner].start)
                      / (record[p->lapsDone][corner].end - record[p->lapsDone][corner].start) * width);
        DebugPrint(g_debugText, 0x800000, 1, 18, 0xffffff, "timing......");
        DebugPrint(g_debugText, 0x800000, 1, 19, 0xffffff, "MyCar Rzp = %.1f", g_raceInfo->lapPosition);
        for (int i = 0; i < n; i++)
            DebugPrint(g_debugText, 0x800000, i, 20, 0xffffff, ".");
        DebugPrint(g_debugText, 0x800000, 1, 21, 0xffffff, "Limit time = %d",
                 record[p->lapsDone][corner].limitTime);
        DebugPrint(g_debugText, 0x800000, 1, 22, 0xffffff, "timing......");
        if (record[p->lapsDone][corner].enterTime == 0)
            record[p->lapsDone][corner].enterTime = g_raceInfo->clock / 3;
        if (record[p->lapsDone][corner].exitTime == 0 && record[p->lapsDone][corner].end < g_raceInfo->lapPosition) {
            record[p->lapsDone][corner].exitTime = g_raceInfo->clock / 3;
            nState = 2;
        }
    } else if (nState == 2) {
        nState = 0;
    } else {
        Printf(g_logBuffer, 0x800000, "Errer!! in func CCorneringJudge::Process(): nState = %d\n", nState);
        nState = 0;
    }
    return nState;
}

/* @implements 0x08fef4 us _ZN15CCorneringJudge9CountHitsEv
   WHAT IT DOES: Counts the player's wall and car hits while in a corner (state 0 clears the
   count) and returns the count. */
int CCorneringJudge::CountHits()
{
    if (nState == 0) {
        hits = 0;
        return 0;
    }
    if (nState != 1)
        return hits;
    CCar *p = g_raceInfo->player;
    if (p->wallHit)
        hits++;
    if (p->carHit)
        hits++;
    return hits;
}

/* @implements 0x08ff5c us _ZN15CCorneringJudge5JudgeEv
   WHAT IT DOES: The corner check, while racing (phase 1): runs the state machine and the hit
   count; once a corner is done, without a hit and under its limit time, returns 3, 1, 2 or 4 by
   the corner's two flags (0 otherwise), then moves on to the next corner. */
int CCorneringJudge::Judge()
{
    int r = 0;
    CCar *p = g_raceInfo->player;
    if (g_raceInfo->phase == 1 && p->lapsDone >= 0) {
        int a = Process();
        int b = CountHits();
        if (a == 2) {
            if (b == 0 && record[p->lapsDone][corner].exitTime - record[p->lapsDone][corner].enterTime < record[p->lapsDone][corner].limitTime) {
                if (record[p->lapsDone][corner].cornering && record[p->lapsDone][corner].drift)
                    r = 3;
                else if (record[p->lapsDone][corner].cornering)
                    r = 1;
                else
                    r = record[p->lapsDone][corner].drift ? 2 : 4;
            }
            if (++corner == cornerCount)
                corner = 0;
        }
    }
    return r;
}

static inline CCar *Car(int i)
{
    return g_raceInfo->cars[i];
}

/* The event detector. */
class CDjDetect {
public:
    CDjDetect();
    ~CDjDetect();
    void Init();
    void Free();
    void RaiseEvent(int n);
    void RaiseEventOnce(int n);
    void ClearFlags();
    void ClearCounts();
    int *GetFlags();
    void EndStep();
    int CountCars();
    CCar *PlayerCar();
    CCar *MarkedCar();
    CCar *CarAhead();
    CCar *CarBehind();
    CCar *NearestCar();
    int IsSequence1();
    int IsSequence2();
    int IsSequence3();
    int IsSequence4();
    int IsSequence5();
    int IsPhase0();
    int IsPhase5();
    int IsPhase1();
    int IsPhase2();
    float CourseLength();
    void NoteNewLap();
    void SaveLast();
    void Step();
    void StepReplay();
    void StepBeforeRace();
    void CheckStart();
    void CheckLap();
    void CheckFinish();
    void CheckPlayer();
    void CheckRivals();
    int WatchCarBehind();
    int WatchCarAhead();
    int HasNewBestLap();
    int WatchBoosts();
    int CountFullGauges();
    int WatchSpin();
    int WatchOvertake();
    int WatchBattle();
    void CheckTimes();
    void CheckCorner();
    int CarHitLevel();
    int WallHitLevel();
    int JumpSize();

    CCorneringJudge *cornering;
    int *count;             /* the times each event was raised */
    int *flag;              /* the events raised this frame */
    int startCalls;
    int frames;
    int runFrames;          /* frames in phases 5 and 1 */
    int raceFrames;         /* frames in phase 1 */
    int lastLap;
    float lastDistance;
    int lastPosition;
    float lastBoost[32];    /* per car, its boost strength last seen */
    int boosting[32];       /* per car, 1 once its boost was noticed */
    float gauge[3];
    int fullGauges;
    float lastHeading;
    float turned;           /* the angle turned one way so far */
    int turnFrames;
    int reserved;
    struct {
        int frame;
        int ahead;
        int behind;
    } battle[3];            /* the cars around the player at the last lap ends */
    int behindFrames;
    int overtake;           /* 1 passed a car, -1 was passed, 0 none pending */
    int overtakeFrames;
    int aheadFrames;
    int flagFrames;
    int idleFrames;
    int slowFrames;
    int newLap;
    int lastBestLap;
    bool finished;
};

/* @implements 0x090094 us _ZN9CDjDetectC2Ev
   WHAT IT DOES: Builds the detector. */
CDjDetect::CDjDetect()
{
    Init();
}

/* @implements 0x0900b0 us _ZN9CDjDetectC1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x0900cc us _ZN9CDjDetectD2Ev
   WHAT IT DOES: Frees the detector's tables. */
CDjDetect::~CDjDetect()
{
    Free();
}

/* @implements 0x0900e8 us _ZN9CDjDetectD1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x090104 us _ZN9CDjDetect4InitEv
   WHAT IT DOES: Creates the cornering judge and the event flag and count arrays (82 events
   each), and clears every counter and record. */
void CDjDetect::Init()
{
    cornering = new CCorneringJudge;
    flag = new int[82];
    count = new int[82];
    ClearFlags();
    ClearCounts();
    startCalls = 0;
    frames = 0;
    runFrames = 0;
    raceFrames = 0;
    int i;
    for (i = 0; i < 32; i++) {
        lastBoost[i] = 0;
        boosting[i] = 0;
    }
    for (int j = 0; j < 3; j++)
        gauge[j] = 0;
    fullGauges = 0;
    lastHeading = 0;
    turned = 0;
    turnFrames = 0;
    lastLap = -1;
    lastBestLap = -1;
    behindFrames = 0;
    overtake = 0;
    overtakeFrames = 0;
    aheadFrames = 0;
    flagFrames = 0;
    idleFrames = 0;
    slowFrames = 0;
    finished = 0;
    reserved = 0;
    for (i = 0; i < 3; i++) {
        battle[i].frame = 0;
        battle[i].ahead = -1;
        battle[i].behind = -1;
    }
}

/* @implements 0x09022c us _ZN9CDjDetect4FreeEv
   WHAT IT DOES: Frees the flag and count arrays and the cornering judge. */
void CDjDetect::Free()
{
    if (flag)
        delete[] flag;
    flag = 0;
    if (count)
        delete[] count;
    count = 0;
    delete cornering;
    cornering = 0;
}

/* @implements 0x0902bc us _ZN9CDjDetect10RaiseEventEi
   WHAT IT DOES: Raises event n and counts it. */
void CDjDetect::RaiseEvent(int n)
{
    flag[n] = 1;
    count[n]++;
}

/* @implements 0x0902e8 us _ZN9CDjDetect14RaiseEventOnceEi
   WHAT IT DOES: Raises event n the first time only, and counts it. */
void CDjDetect::RaiseEventOnce(int n)
{
    if (count[n] == 0)
        flag[n] = 1;
    count[n]++;
}

/* @implements 0x090320 us _ZN9CDjDetect10ClearFlagsEv
   WHAT IT DOES: Lowers every event flag. */
void CDjDetect::ClearFlags()
{
    for (int i = 0; i < 82; i++)
        flag[i] = 0;
}

/* @implements 0x090340 us _ZN9CDjDetect11ClearCountsEv
   WHAT IT DOES: Clears every event count. */
void CDjDetect::ClearCounts()
{
    for (int i = 0; i < 82; i++)
        count[i] = 0;
}

/* @implements 0x090360 us _ZN9CDjDetect8GetFlagsEv
   WHAT IT DOES: Returns the event flags. */
int *CDjDetect::GetFlags()
{
    return flag;
}

/* @implements 0x090368 us _ZN9CDjDetect7EndStepEv
   WHAT IT DOES: Nothing. */
void CDjDetect::EndStep()
{
}

/* @implements 0x090370 us _ZN9CDjDetect9CountCarsEv
   WHAT IT DOES: Counts the cars still in the race. */
int CDjDetect::CountCars()
{
    int n = 0;
    for (int i = 0; i < g_raceInfo->count; i++)
        if (Car(i)->active)
            n++;
    return n;
}

/* @implements 0x0903c4 us _ZN9CDjDetect9PlayerCarEv
   WHAT IT DOES: Returns the player's car. */
CCar *CDjDetect::PlayerCar()
{
    return g_raceInfo->player;
}

/* @implements 0x0903d4 us _ZN9CDjDetect9MarkedCarEv
   WHAT IT DOES: Returns the race's marked car. */
CCar *CDjDetect::MarkedCar()
{
    return g_raceInfo->marked;
}

/* @implements 0x0903e4 us _ZN9CDjDetect8CarAheadEv
   WHAT IT DOES: Returns the car one place ahead of the player, or 0 when the player leads. */
CCar *CDjDetect::CarAhead()
{
    int i;
    for (i = 0; i < g_raceInfo->count; i++)
        if (g_raceInfo->standing[i] == PlayerCar())
            break;
    if (i == 0)
        return 0;
    return g_raceInfo->standing[i - 1];
}

/* @implements 0x090474 us _ZN9CDjDetect9CarBehindEv
   WHAT IT DOES: Returns the car one place behind the player, or 0 when the player is last of
   the cars still running. */
CCar *CDjDetect::CarBehind()
{
    int i;
    for (i = 0; i < g_raceInfo->count; i++)
        if (g_raceInfo->standing[i] == PlayerCar())
            break;
    if (i < CountCars() - 1)
        return g_raceInfo->standing[i + 1];
    return 0;
}

/* @implements 0x090530 us _ZN9CDjDetect10NearestCarEv
   WHAT IT DOES: Returns the nearest rival by distance: the car ahead or behind, whichever gap
   is smaller (0 when the player runs alone). */
CCar *CDjDetect::NearestCar()
{
    if (CountCars() == 1)
        return 0;
    int i;
    for (i = 0; i < g_raceInfo->count; i++)
        if (g_raceInfo->allCars[i] == PlayerCar())
            break;
    if (i >= CountCars() - 1)
        return g_raceInfo->standing[i - 1];
    if (i == 0)
        return g_raceInfo->standing[1];
    CCar **o = g_raceInfo->standing;
    if (o[i - 1]->courseDistance - o[i]->courseDistance < o[i]->courseDistance - o[i + 1]->courseDistance)
        return o[i - 1];
    return o[i + 1];
}

/* @implements 0x090654 us _ZN9CDjDetect11IsSequence1Ev
   WHAT IT DOES: Tells whether the race's sequence number is 1. */
int CDjDetect::IsSequence1()
{
    return g_raceInfo->sequenceNumber == 1;
}

/* @implements 0x09066c us _ZN9CDjDetect11IsSequence2Ev
   WHAT IT DOES: Tells whether the race's sequence number is 2. */
int CDjDetect::IsSequence2()
{
    return g_raceInfo->sequenceNumber == 2;
}

/* @implements 0x090684 us _ZN9CDjDetect11IsSequence3Ev
   WHAT IT DOES: Tells whether the race's sequence number is 3. */
int CDjDetect::IsSequence3()
{
    return g_raceInfo->sequenceNumber == 3;
}

/* @implements 0x09069c us _ZN9CDjDetect11IsSequence4Ev
   WHAT IT DOES: Tells whether the race's sequence number is 4. */
int CDjDetect::IsSequence4()
{
    return g_raceInfo->sequenceNumber == 4;
}

/* @implements 0x0906b4 us _ZN9CDjDetect11IsSequence5Ev
   WHAT IT DOES: Tells whether the race's sequence number is 5. */
int CDjDetect::IsSequence5()
{
    return g_raceInfo->sequenceNumber == 5;
}

/* @implements 0x0906cc us _ZN9CDjDetect8IsPhase0Ev
   WHAT IT DOES: Tells whether the race phase is 0. */
int CDjDetect::IsPhase0()
{
    return g_raceInfo->phase == 0;
}

/* @implements 0x0906e0 us _ZN9CDjDetect8IsPhase5Ev
   WHAT IT DOES: Tells whether the race phase is 5. */
int CDjDetect::IsPhase5()
{
    return g_raceInfo->phase == 5;
}

/* @implements 0x0906f8 us _ZN9CDjDetect8IsPhase1Ev
   WHAT IT DOES: Tells whether the race phase is 1. */
int CDjDetect::IsPhase1()
{
    return g_raceInfo->phase == 1;
}

/* @implements 0x090710 us _ZN9CDjDetect8IsPhase2Ev
   WHAT IT DOES: Tells whether the race phase is 2. */
int CDjDetect::IsPhase2()
{
    return g_raceInfo->phase == 2;
}

/* @implements 0x090728 us _ZN9CDjDetect12CourseLengthEv
   WHAT IT DOES: Returns the course's length as a float. */
float CDjDetect::CourseLength()
{
    return g_courseLength;
}

/* @implements 0x090738 us _ZN9CDjDetect10NoteNewLapEv
   WHAT IT DOES: Notes whether the player has begun a new lap since the last frame. */
void CDjDetect::NoteNewLap()
{
    if (lastLap < PlayerCar()->lapsDone)
        newLap = 1;
    else
        newLap = 0;
}

/* @implements 0x090778 us _ZN9CDjDetect8SaveLastEv
   WHAT IT DOES: Remembers the player's lap, distance and place for the next frame. */
void CDjDetect::SaveLast()
{
    lastLap = PlayerCar()->lapsDone;
    lastDistance = PlayerCar()->courseDistance;
    lastPosition = g_raceInfo->position;
}

/* @implements 0x0907c4 us _ZN9CDjDetect4StepEv
   WHAT IT DOES: The frame step. Unless the pause menu is open: notes a new lap; until the
   player has finished runs the event checks; then the finish check, remembers the player's state
   and counts the frames, the frames in phases 5 or 1 and the frames in phase 1. */
void CDjDetect::Step()
{
    if (g_mainLoopJob->pauseMenuOpen)
        return;
    NoteNewLap();
    if (!finished) {
        CheckStart();
        CheckLap();
        CheckPlayer();
        if (!IsSequence2())
            CheckRivals();
        CheckTimes();
        CheckCorner();
    }
    CheckFinish();
    SaveLast();
    frames++;
    if (IsPhase5() || IsPhase1())
        runFrames++;
    if (IsPhase1())
        raceFrames++;
}

/* @implements 0x0908c0 us _ZN9CDjDetect10StepReplayEv
   WHAT IT DOES: The step of a replay: raises event 63 in sequence 2 (time attack), otherwise event 62. */
void CDjDetect::StepReplay()
{
    if (IsSequence2())
        RaiseEventOnce(63);
    else
        RaiseEventOnce(62);
}

/* @implements 0x090900 us _ZN9CDjDetect14StepBeforeRaceEv
   WHAT IT DOES: Raises event 0 on the first call and counts the calls. */
void CDjDetect::StepBeforeRace()
{
    if (startCalls == 0)
        RaiseEventOnce(0);
    startCalls++;
}

/* @implements 0x090944 us _ZN9CDjDetect10CheckStartEv
   WHAT IT DOES: Start checks: raises events 5 to 8 as the clock passes -9, -6 and -3 seconds
   and zero, events 11, 10 and 9 by how well the player left the grid at frame 120, and once the
   player is 300 along the first lap, event 12 (13 in second place in sequence 3). */
void CDjDetect::CheckStart()
{
    if (g_raceInfo->clock > -9000)
        RaiseEventOnce(5);
    if (g_raceInfo->clock > -6000)
        RaiseEventOnce(6);
    if (g_raceInfo->clock > -3000)
        RaiseEventOnce(7);
    if (g_raceInfo->clock >= 0)
        RaiseEventOnce(8);
    if (runFrames == 120) {
        int s = PlayerCar()->startGrade;
        if (s == 0)
            RaiseEventOnce(11);
        else if (s == 1)
            RaiseEventOnce(10);
        else if (s == 2)
            RaiseEventOnce(9);
    }
    CCar *p = PlayerCar();
    if (p->lapsDone == 0 && p->courseDistance > 300.0f) {
        if (IsSequence3() && g_raceInfo->position == 1)
            RaiseEventOnce(13);
        else
            RaiseEventOnce(12);
    }
}

/* @implements 0x090aa4 us _ZN9CDjDetect8CheckLapEv
   WHAT IT DOES: Lap checks when a new lap begins: event 14 for a new best lap, 17, 16 and 24
   with three, two and one lap to go, and on the last lap outside sequence 2 the events 18 to 23
   by the player's place. */
void CDjDetect::CheckLap()
{
    if (newLap != 1)
        return;
    if (g_raceInfo->phase == 2)
        return;
    int r = g_raceInfo->laps - g_raceInfo->lap;
    if (r != g_raceInfo->laps) {
        if (HasNewBestLap() == 1)
            RaiseEvent(14);
    }
    if (r == 3)
        RaiseEventOnce(17);
    if (r == 2)
        RaiseEventOnce(16);
    if (r == 1) {
        if (IsSequence2())
            RaiseEventOnce(24);
    }
    if (r == 1 && !IsSequence2()) {
        int lap = g_raceInfo->position;
        if (lap == 0)
            RaiseEvent(18);
        else if (lap == 1)
            RaiseEvent(19);
        else if (lap == 2)
            RaiseEvent(20);
        else if (lap == 3)
            RaiseEvent(21);
        else if (lap >= 4 && lap <= 7)
            RaiseEvent(22);
        else if (lap >= 8)
            RaiseEvent(23);
    }
}

/* @implements 0x090c2c us _ZN9CDjDetect11CheckFinishEv
   WHAT IT DOES: The finish checks, every frame: on the last lap past the last corner (or the
   last straight when the course gives no corner) raises event 48 (49 for the straight) and stops
   the event checks; then, in phase 2, the result events for sequences 1 (50 to 53 by place), 2
   (61 or 60 by the record), 3 (58 or 59), 4 (57, or 54 to 56 by the tour's extra class) and 5
   (58 or 59). */
void CDjDetect::CheckFinish()
{
    int first = 1;
    float pos = g_radioInterface.drive->GetLastCornerPos();
    if (pos == 0) {
        pos = g_radioInterface.drive->GetLastStraightPos();
        first = 0;
    }
    if (PlayerCar()->lapsDone == g_raceInfo->laps - 1 && pos <= g_raceInfo->lapPosition) {
        if (first)
            RaiseEventOnce(48);
        else
            RaiseEventOnce(49);
        finished = 1;
    }
    CRaceInfo *ri = g_raceInfo;
    if (ri->phase != 2)
        return;
    if (IsSequence1()) {
        int lap = ri->position;
        if (lap == 0)
            RaiseEventOnce(50);
        if (lap == 1)
            RaiseEventOnce(51);
        if (lap == 2)
            RaiseEventOnce(52);
        if (lap >= 3)
            RaiseEventOnce(53);
    }
    if (IsSequence2()) {
        if (g_raceInfo->raceTime < g_raceInfo->recordTime)
            RaiseEventOnce(61);
        else
            RaiseEventOnce(60);
    }
    if (IsSequence3()) {
        if (g_raceInfo->position == 0)
            RaiseEventOnce(58);
        else
            RaiseEventOnce(59);
    }
    if (IsSequence4()) {
        if (g_raceInfo->position < g_raceInfo->qualifyPlace) {
            char *f = g_raceDataBase.Get("TourExtra", g_raceInfo->raceKey, 0, 0);
            memcpy(g_cellCopy, f, s_cellSize[1]);
            int cls = g_cellCopy[0];
            if (cls == 1)
                RaiseEventOnce(54);
            if (cls == 2)
                RaiseEventOnce(55);
            if (cls == 3)
                RaiseEventOnce(56);
        } else
            RaiseEventOnce(57);
    }
    if (IsSequence5()) {
        if (g_raceInfo->position == 0)
            RaiseEventOnce(58);
        else
            RaiseEventOnce(59);
    }
}

/* @implements 0x090ef0 us _ZN9CDjDetect11CheckPlayerEv
   WHAT IT DOES: The checks on the player's driving: the boosts (events 25, and 26 outside
   sequence 2), the full boost gauges in phase 1 (27 to 29), the car hits (38, 37, 40, 39), the
   wall hits (41, 42), the spin (45) and the jumps (46, 47). */
void CDjDetect::CheckPlayer()
{
    int r = WatchBoosts();
    if (r == 1)
        RaiseEvent(25);
    if (!IsSequence2() && r == 2)
        RaiseEvent(26);
    r = CountFullGauges();
    if (IsPhase1()) {
        if (r == 1)
            RaiseEvent(27);
        if (r == 2)
            RaiseEvent(28);
        if (r == 3)
            RaiseEvent(29);
    }
    r = CarHitLevel();
    if (r == -2)
        RaiseEvent(38);
    if (r == -1)
        RaiseEvent(37);
    if (r == 2)
        RaiseEvent(40);
    if (r == 1)
        RaiseEvent(39);
    r = WallHitLevel();
    if (r == 1)
        RaiseEvent(41);
    if (r == 2)
        RaiseEvent(42);
    r = WatchSpin();
    if (r == 1)
        RaiseEvent(45);
    r = JumpSize();
    if (r == 1)
        RaiseEvent(46);
    if (r == 2)
        RaiseEvent(47);
}

/* @implements 0x0910f4 us _ZN9CDjDetect11CheckRivalsEv
   WHAT IT DOES: The rival checks of phase 1: outside sequence 3 the car behind (events 30, 31),
   then the overtakes (33 passed, 32 passed by), and outside sequence 3 the car ahead (36, 35)
   and the battle event 34. */
void CDjDetect::CheckRivals()
{
    if (g_raceInfo->phase != 1)
        return;
    int r;
    if (!IsSequence3()) {
        r = WatchCarBehind();
        if (r == 1)
            RaiseEvent(30);
        if (r == 2)
            RaiseEvent(31);
    }
    r = WatchOvertake();
    if (r == 1)
        RaiseEvent(33);
    if (r == -1)
        RaiseEvent(32);
    if (!IsSequence3()) {
        r = WatchCarAhead();
        if (r == 1)
            RaiseEvent(36);
        if (r == 2)
            RaiseEvent(35);
    }
    if (!IsSequence3()) {
        r = WatchBattle();
        if (r == 1)
            RaiseEvent(34);
    }
}

/* @implements 0x091258 us _ZN9CDjDetect10CheckTimesEv
   WHAT IT DOES: The checks of phases 5 and 1: 300 frames of a race flag raise event 78; the
   player giving no pedal input for over 300 frames raises 79; over 180 frames at a speed of 50 or
   less raises 81 in sequence 2, otherwise 80; then the events of the time left: 64 and 65 below
   3:02.7 and 1:32.7 (not in sequence 3), and 66 to 76 as it falls below the thresholds from 32.7
   down to 0.15 seconds. */
void CDjDetect::CheckTimes()
{
    CRaceInfo *ri = g_raceInfo;
    if ((ri->phase == 5) | (ri->phase == 1)) {
        if (ri->wrongWay == 0)
            flagFrames = 0;
        else if (++flagFrames == 300) {
            RaiseEvent(78);
            flagFrames = 0;
        }
        int wait = 300;
        CCar *p = PlayerCar();
        if (p->brake == 0 && p->throttle == 0) {
            if (++idleFrames > wait) {
                RaiseEvent(79);
                idleFrames = 0;
            }
        } else
            idleFrames = 0;
        int slow = 180;
        if (g_raceInfo->speed > 50.0f)
            slowFrames = 0;
        else if (++slowFrames > slow) {
            if (IsSequence2())
                RaiseEvent(81);
            else
                RaiseEvent(80);
            slowFrames = 0;
        }
        if (!IsSequence3()) {
            if (g_raceInfo->timeLeft < 182700)
                RaiseEventOnce(64);
            if (g_raceInfo->timeLeft < 92700)
                RaiseEventOnce(65);
        }
        if (g_raceInfo->timeLeft < 32699)
            RaiseEventOnce(66);
        if (g_raceInfo->timeLeft < 29699)
            RaiseEventOnce(67);
        if (g_raceInfo->timeLeft < 26699)
            RaiseEventOnce(68);
        if (g_raceInfo->timeLeft < 23700)
            RaiseEventOnce(69);
        if (g_raceInfo->timeLeft < 20700)
            RaiseEventOnce(70);
        if (g_raceInfo->timeLeft < 17700)
            RaiseEventOnce(71);
        if (g_raceInfo->timeLeft < 14700)
            RaiseEventOnce(72);
        if (g_raceInfo->timeLeft < 11700)
            RaiseEventOnce(73);
        if (g_raceInfo->timeLeft < 8700)
            RaiseEventOnce(74);
        if (g_raceInfo->timeLeft < 5700)
            RaiseEventOnce(75);
        if (g_raceInfo->timeLeft < 150)
            RaiseEventOnce(76);
    }
}

/* @implements 0x091578 us _ZN9CDjDetect11CheckCornerEv
   WHAT IT DOES: Turns the cornering judge's result into events 44 and 43 (result 3 picks one by
   the frame count's parity). */
void CDjDetect::CheckCorner()
{
    int r = cornering->Judge();
    if (r == 1)
        RaiseEvent(44);
    if (r == 2)
        RaiseEvent(43);
    if (r == 3) {
        if ((frames & 1) == 0)
            RaiseEvent(44);
        else
            RaiseEvent(43);
    }
    if (r == 4)
        RaiseEvent(44);
}

/* @implements 0x091634 us _ZN9CDjDetect14WatchCarBehindEv
   WHAT IT DOES: Watches the car behind: once it has stayed within 15 for 300 frames, returns 1
   (2 unless it is the race's marked car); otherwise 0. */
int CDjDetect::WatchCarBehind()
{
    if (!CarBehind())
        return 0;
    float d = PlayerCar()->courseDistance;
    d = d - CarBehind()->courseDistance;
    if (d < 0)
        d += CourseLength();
    if (d > 15.0f) {
        behindFrames = 0;
        return 0;
    }
    int wait = 300;
    behindFrames++;
    if (behindFrames > wait) {
        behindFrames = 0;
        CCar *b = CarBehind();
        int h = b != MarkedCar();
        return h + 1;
    }
    return 0;
}

/* Whether a count of frames has gone past its limit. */
static inline int djd01Past(int count, int limit)
{
    return count > limit;
}

/* The size of a number without its sign. */
static inline double djd01Magnitude(double x)
{
    if (!(x >= 0.0))
        x = -x;
    return x;
}

/* @implements 0x09196c us _ZN9CDjDetect13WatchCarAheadEv
   WHAT IT DOES: Watches the car ahead: once the player has stayed within 15 of it (20 in second
   place) for 180 frames, returns 1 (2 in second place); otherwise 0.
   HOW: the two limits are named first (retail's constants stand in the order 15, 20) and one is
   picked by the place; each outcome is a return of its own.
   WAITS: no
   entry: aheadFrames counts the frames so far; exit: it is counted on, or cleared. */
int CDjDetect::WatchCarAhead()
{
    float near = 15.0f;
    float nearSecond = 20.0f;

    if (!CarAhead()) {
        aheadFrames = 0;
        return 0;
    }
    float d = CarAhead()->courseDistance;

    d = d - PlayerCar()->courseDistance;
    if (d < 0)
        d += CourseLength();
    float lim;

    if (g_raceInfo->position == 1)
        lim = nearSecond;
    else
        lim = near;
    if (lim < d) {
        aheadFrames = 0;
        return 0;
    }
    aheadFrames++;
    if (aheadFrames < 181)
        return 0;
    if (g_raceInfo->position == 1) {
        aheadFrames = 0;
        return 2;
    }
    aheadFrames = 0;
    return 1;
}

/* @implements 0x091714 us _ZN9CDjDetect13WatchOvertakeEv
   WHAT IT DOES: Overtake check. Measures the gaps to the cars ahead and behind (500 when there
   is none) and forgets a pending overtake once both are beyond 15. When the player's place
   changed, notes an overtake made (1) or suffered (-1), or cancels it if the place went back.
   Otherwise counts the frames of a pending overtake: after 48 it is dropped, and once the gap
   (behind for a pass made, ahead for one suffered) exceeds 10 it returns 1 or -1; else 0.
   HOW: the limits are named first (retail's constants stand in the order 10, 5, 500).
   WAITS: no
   entry: lastPosition is the place of the last frame; exit: overtake and overtakeFrames. */
int CDjDetect::WatchOvertake()
{
    float lim = 10.0f;
    float margin = 5.0f;
    float ahead = 500.0f;

    if (CarAhead()) {
        float d = CarAhead()->courseDistance;

        ahead = d - PlayerCar()->courseDistance;
        if (ahead < 0)
            ahead += CourseLength();
    }
    float behind;

    if (CarBehind()) {
        float d = PlayerCar()->courseDistance;

        behind = d - CarBehind()->courseDistance;
        if (behind < 0)
            behind += CourseLength();
    } else {
        behind = 500.0f;
    }
    if (ahead > lim + margin && behind > lim + margin) {
        overtake = 0;
        overtakeFrames = 0;
    }
    if (lastPosition != g_raceInfo->position) {
        overtakeFrames = 0;
        if (overtake == 0) {
            if (g_raceInfo->position < lastPosition) {
                overtake = 1;
                return 0;
            }
            if (g_raceInfo->position > lastPosition) {
                overtake = -1;
                return 0;
            }
        } else if (overtake == 1) {
            if (g_raceInfo->position < lastPosition) {
                overtake = 1;
                return 0;
            }
            if (g_raceInfo->position > lastPosition) {
                overtake = 0;
                return 0;
            }
        } else if (overtake == -1) {
            if (g_raceInfo->position < lastPosition) {
                overtake = 0;
                return 0;
            }
            if (g_raceInfo->position > lastPosition) {
                overtake = -1;
                return 0;
            }
        }
        return 0;
    }
    if (overtake == 0)
        return 0;
    if (overtake == 1) {
        int wait = 48;

        if (++overtakeFrames > wait) {
            overtake = 0;
            overtakeFrames = 0;
            return 0;
        }
        if (behind > lim) {
            overtake = 0;
            overtakeFrames = 0;
            return 1;
        }
    } else if (overtake == -1) {
        int wait = 48;

        if (++overtakeFrames > wait) {
            overtake = 0;
            overtakeFrames = 0;
            return 0;
        }
        if (ahead > lim) {
            overtake = 0;
            overtakeFrames = 0;
            return -1;
        }
    }
    return 0;
}

/* @implements 0x091a4c us _ZN9CDjDetect11WatchBattleEv
   WHAT IT DOES: Battle check, once per lap: forgets records older than 3600 frames, records
   the cars ahead and behind in the first free of three slots, and when all three slots are
   full returns 1 if one car of the first record is also in the second and the third (the
   player has been fighting the same car for three laps), clearing the newest record. */
int CDjDetect::WatchBattle()
{
    int r = 0;
    if (lastPosition != g_raceInfo->position) {
        for (int i = 0; i < 3; i++)
            if (frames - battle[i].frame > 3600) {
                battle[i].frame = 0;
                battle[i].ahead = -1;
                battle[i].behind = -1;
            }
        for (int i = 0; i < 3; i++)
            if (battle[i].frame == 0) {
                battle[i].frame = frames;
                battle[i].ahead = (int)CarAhead();
                battle[i].behind = (int)CarBehind();
                break;
            }
        if (battle[0].frame && battle[1].frame && battle[2].frame) {
            if (battle[0].ahead == battle[1].ahead || battle[0].ahead == battle[1].behind) {
                if (battle[0].ahead == battle[2].ahead || battle[0].ahead == battle[2].behind)
                    r = 1;
            } else if (battle[0].behind == battle[1].ahead || battle[0].behind == battle[1].behind) {
                if (battle[0].behind == battle[2].ahead || battle[0].behind == battle[2].behind)
                    r = 1;
            }
            int k = 0;
            for (int i = 0; i < 3; i++)
                if (battle[k].frame < battle[i].frame)
                    k = i;
            battle[k].frame = 0;
            battle[k].ahead = -1;
            battle[k].behind = -1;
        }
    }
    return r;
}

/* @implements 0x091bf0 us _ZN9CDjDetect11CarHitLevelEv
   WHAT IT DOES: A hit between cars: when the player was hit with a damage of at least 1.5,
   returns on 20 of every 100 frames below 3, and on every frame from 3 up, a value for the hit:
   -1 or -2 when the player is slower than the nearest car, 1 or 2 otherwise; else 0. */
int CDjDetect::CarHitLevel()
{
    float lo = 1.5f;
    float hi = 3.0f;
    int n = 100;
    if (!PlayerCar()->carHit)
        return 0;
    CCar *c = NearestCar();
    if (!c)
        return 0;
    float d = c->speed;
    CCar *p = PlayerCar();
    if (p->speed < d) {
        if (p->carHitDamage < lo)
            return 0;
        if (p->carHitDamage < hi) {
            if (frames % 100 < 20)
                return -1;
            return 0;
        }
        if (frames % 100 < n)
            return -2;
        return 0;
    }
    if (p->carHitDamage < lo)
        return 0;
    if (p->carHitDamage < hi)
        return frames % 100 < 20;
    if (frames % 100 < n)
        return 2;
    return 0;
}

/* @implements 0x091d9c us _ZN9CDjDetect12WallHitLevelEv
   WHAT IT DOES: A wall hit: when the player hit a wall with a damage of at least 1.5, returns 1
   on 20 of every 100 frames below 3, and 2 from 3 up; otherwise 0. The 100 held in a local is what
   the remainder's multiplier uses.
   HOW: the two limits are named first, as in CarHitLevel. */
int CDjDetect::WallHitLevel()
{
    float lo = 1.5f;
    float hi = 3.0f;
    int n = 100;
    if (!PlayerCar()->wallHit)
        return 0;
    CCar *p = PlayerCar();
    if (p->wallHitDamage < lo)
        return 0;
    if (p->wallHitDamage < hi)
        return frames % 100 < 20;
    if (frames % 100 < n)
        return 2;
    return 0;
}

/* @implements 0x091e74 us _ZN9CDjDetect13HasNewBestLapEv
   WHAT IT DOES: Tells whether the best lap changed since the last call. */
int CDjDetect::HasNewBestLap()
{
    int r = 0;
    if (g_raceInfo->bestLap != lastBestLap) {
        lastBestLap = g_raceInfo->bestLap;
        r = 1;
    }
    return r;
}

/* @implements 0x091e9c us _ZN9CDjDetect11WatchBoostsEv
   WHAT IT DOES: Watches every car's boost: a boost that ends clears the car's mark; one that
   rises marks the car once, and the player's first rise returns 1 while that of a rival within 15
   of the player returns 2 (logging its slot and distance); a full boost marks the car, a falling
   one clears the mark. */
int CDjDetect::WatchBoosts()
{
    for (int i = 0; i < g_raceInfo->count; i++) {
        CCar *c = g_raceInfo->cars[i];
        if (c->boostStrength == 0) {
            lastBoost[i] = 0;
            boosting[i] = 0;
        } else if (lastBoost[i] < c->boostStrength) {
            lastBoost[i] = c->boostStrength;
            if (boosting[i] == 0) {
                boosting[i] = 1;
                CCar *p = PlayerCar();
                if (c == p)
                    return 1;
                double dist = p->courseDistance - c->courseDistance;
                Printf(g_logBuffer, 0x800000, "BufferNum = %d  Distance = %f\n", i, dist);
                double a = dist;
                if (!(a >= 0))
                    a = -a;
                if (a < 15.0)
                    return 2;
            } else {
                lastBoost[i] = c->boostStrength;
                boosting[i] = 1;
            }
        } else if (c->boostStrength == 1.0f) {
            lastBoost[i] = 1.0f;
            boosting[i] = 1;
        } else if (c->boostStrength < lastBoost[i]) {
            lastBoost[i] = c->boostStrength;
            boosting[i] = 0;
        }
    }
    return 0;
}

/* @implements 0x092080 us _ZN9CDjDetect15CountFullGaugesEv
   WHAT IT DOES: Copies the player's three boost gauges and counts the full ones; returns the
   count when it grew since the last call, otherwise 0. */
int CDjDetect::CountFullGauges()
{
    int n = 0;
    for (int i = 0; i < 3; i++) {
        float v = PlayerCar()->boostGauge[i];
        gauge[i] = v;
        if (v == 100.0f)
            n++;
    }
    if (fullGauges < n) {
        fullGauges = n;
        return n;
    }
    fullGauges = n;
    return 0;
}

/* @implements 0x09211c us _ZN9CDjDetect9WatchSpinEv
   WHAT IT DOES: Spin check: adds up the player's heading change (wrapped into -pi to pi);
   a change of direction or 199 frames restart it, and a full turn either way returns 1.
   HOW: the limit of 198 frames is an inline test of its own, apart from the change of direction. */
int CDjDetect::WatchSpin()
{
    float a[4];
    QuatToEulerDup(a, PlayerCar()->rot, 4);
    float d = a[1] - lastHeading;
    lastHeading = a[1];
    if (d < -3.14159265f)
        d += 6.2831853f;
    if (d > 3.14159265f)
        d -= 6.2831853f;
    float sum = turned + d;
    turned = sum;
    turnFrames++;
    if ((sum > 0 && d < 0) || (sum < 0 && d > 0)) {
        turned = 0;
        turnFrames = 0;
        return 0;
    }
    if (djd01Past(turnFrames, 198)) {
        turned = 0;
        turnFrames = 0;
        return 0;
    }
    if (djd01Magnitude(turned) > 6.28318548202514648) {
        turned = 0;
        turnFrames = 0;
        return 1;
    }
    return 0;
}

/* @implements 0x0922a0 us _ZN9CDjDetect8JumpSizeEv
   WHAT IT DOES: Jump check: when the player is in the air over a jump the DJ talks about,
   returns 2 for a large jump and 1 for a small one; otherwise 0. */
int CDjDetect::JumpSize()
{
    int r;
    if (PlayerCar()->jumpState == 1 && g_radioInterface.drive->TalksAboutJump(PlayerCar()->jumpIndex))
        r = g_radioInterface.drive->IsLargeJump(PlayerCar()->jumpIndex) ? 2 : 1;
    else
        r = 0;
    return r;
}
