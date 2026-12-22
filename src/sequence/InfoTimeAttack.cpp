/* The time attack race information object file (retail 0x0eee20 to 0x0f088c,
   "RacePSP::CInfoTimeAttack"). The information side of a time attack race: it reads the
   race setup (the sequence and course numbers, the car's engine and the course's sectors),
   then steps a state machine once a frame (countdown, race, final lap, finish, result and
   replay states) which keeps the shared race information record and the race result up to
   date, times the sectors and the laps, and decides when the race and the replay end. It
   owns a ranking checker (src/race/CheckRanking.cpp). */

extern "C" {
extern "C" void _ZN9Component13CCheckRankingC1Ev(void *);
extern "C" void _ZN9Component13CCheckRankingD1Ev(void *);
void _ZN9Component13CCheckRanking11WriteResultEv(void *);
void _ZN9Component13CCheckRanking11FreeRecordsEv(void *);
void _ZN9Component13CCheckRanking16UpdateTimeAttackEv(void *);
void _ZN9Component13CCheckRanking10UpdateRaceEv(void *);
void _ZN9Component13CCheckRanking14SortFirstOrderEi(void *, int);
int _ZN9Component13CCheckRanking14GetPlayerPlaceEv(void *);
void _ZN9Component13CCheckRanking18MarkPlayerFinishedEii(void *, int, int);
int CrossingStep(void *pos, float *at, int a, int b, int c);
void _ZN17CPlayerInputProxy15FinishRecordingEv(void *);
extern "C" void _ZN17CPlayerInputProxy2DoEv(void *);
int HasFinishedPendingCondition(void *) __asm__("_ZN5Radio10CInterface27HasFinishedPendingConditionEv");
float SectorDistanceToTime(int count, int n, float x);
}
extern char g_radioInterface[];
extern int g_racePhase;

struct Name;
struct CCar; /* a car as the ranking checker gives it (src/race/CheckRanking.cpp) */

/* A name and row as the lookups and the ranking checker pass it. */
struct Slot {
    int a;
    int b;
    Slot() {}
    Slot(const Slot &o) { a = o.a; b = o.b; }
    inline Slot(const Name &n);
    inline operator Name() const;
};

/* A row of a table named by its interned name, as the lookups return it (see
   src/sequence/RaceSetup.cpp). */
struct Name {
    int a;
    int b;
    Name() {}
    Name(const Name &o) { a = o.a; b = o.b; }
};

inline Slot::Slot(const Name &n)
{
    a = n.a;
    b = n.b;
}

inline Slot::operator Name() const
{
    Name n;
    n.a = a;
    n.b = b;
    return n;
}

/* A table of the game database (src/system/DataBase.cpp). */
namespace DB {
struct CDataBase {
    int m0;
    int nCols;
    int nRows;
    int m12;
    int m16;
    int *colNames;
    int *rowNames;
    int m28;
    int m32;
    char *strings;

    const char *Lookup(const char *name, int add, int *names, unsigned int count);
    void *Get(const char *col, const char *row, int colAdd, int rowAdd);

    void *Get(const char *col, const char *row, int i) { return Get(col, row, i, 0); }
    Name Find(const char *name)
    {
        Name r;
        if (name)
            r.a = (int)Lookup(name, 0, rowNames, nRows);
        else
            r.a = 0;
        return r;
    }
    /* The same row as a record keeps it. */
    Slot FindRow(const char *name)
    {
        Slot r;
        if (name)
            r.a = (int)Lookup(name, 0, rowNames, nRows);
        else
            r.a = 0;
        return r;
    }
};
}
typedef DB::CDataBase CTable;
extern CTable g_raceDataBase; /* the race sequences */
extern CTable g_courseDataBase; /* the courses */
extern CTable g_carDataBase; /* the cars */
extern unsigned char g_cellCopy[]; /* a field read from a table */
extern const int s_cellSize[];     /* the size of each field type */
extern "C" void *memcpy(void *, const void *, unsigned int);

/* The race information record shared by the sequences. */
struct RaceLaps;
struct InfoCar;
struct RaceInfo {
    Name seq;   /* the race sequence (its row in the sequence table) */
    Name course; /* the course (its row in the course table) */
    int sequenceNumber;    /* the sequence number */
    int replay;    /* a replay */
    int recordTime;    /* laps of the race */
    int recordLapTime;
    int timeLeft;    /* laps to go */
    int laps;
    int m40;
    int m44;
    int clock;    /* race clock */
    int clockBase;
    int phase;    /* race phase */
    int cars;    /* cars racing */
    int timeTrial;
    int qualifyPlace;
    int m72;
    int courseRecord;    /* the course record */
    int newRecord;    /* a new record was set */
    int showGhost;
    int m88;
    int m92;
    Name car;   /* the player's car (its row in the car table) */
    int playerFinishKind;
    int lap;   /* the player's laps */
    int position;   /* the player's place */
    int lapClock;   /* lap clock */
    int lastLapTime;   /* last lap time */
    int bestLapTime;   /* best lap time */
    int bestLap;   /* best lap */
    int raceTime;   /* race time */
    int finishTime;   /* finishing time */
    int m140;
    float m144;
    int m148;
    int m152;
    float redZone; /* the engine's red zone */
    float topRevs; /* the engine's top revs */
    int m164[8];
    InfoCar *playerCar; /* the player's car */
    RaceLaps *lapTimes;
    InfoCar **sortedCars;
    InfoCar **allCars;
    void *standing; /* the ranking's standing table */
    int carCount;
    CCar *cameraShot; /* the car the camera follows */
};
extern RaceInfo *g_raceInfoOwner;
extern RaceInfo *g_raceInfo;

/* The race's lap timing block: the player's sector times per lap (cumulative within the
   lap), then the best times by lap and sector (see src/race/CheckRanking.cpp). */
struct RaceLaps {
    int sectorTimes[99][3];      /* the player's time at each sector end, per lap */
    int bestTimes[99][3];   /* the best times (see src/race/CheckRanking.cpp) */
    int sector;          /* the player's sector */
    int leaderSector;
    int lap;          /* the player's lap */
    int leaderLap;
    float sectorEnd[3];     /* where each sector ends */
    int sectorCount;          /* sectors per lap */
    int carSectorTimes[13][99][3]; /* every car's time at each sector end */
    int carSector[13];     /* every car's sector */
    int carLap[13];     /* every car's lap */
    InfoCar *cars[13]; /* the cars */
    int targetTimes[3][3];   /* the target time at each sector end of the first three laps */
};

/* The race result (see src/sequence/SingleRaceModeJob.cpp). */
struct Tri {
    int v[3];
};
struct RaceResult {
    int finalPhase;
    int m4[29];
    int time[14];
    float lap[3];
    int me;
    int best[3];
    Tri rec[3];
};
extern RaceResult g_raceResult;

/* The time attack settings (made elsewhere). */
struct TimeAttackSetup {
    int m0[2];
    int ringLength;
};
extern TimeAttackSetup g_courseAreas;

/* The game's settings that pause the race. */
struct GameFlags {
    char m0[11];
    unsigned char pauseMenuOpen;
    unsigned char paused;
};
extern GameFlags *g_mainLoopJob;

struct CPlayerInputProxy;

/* The player's car as the information reads it. */
struct InfoCar {
    char m0[92];
    Slot carRow;        /* the car (its row in the car table) */
    char m100[24];
    int finishKind;
    char m128[2000];
    char tracker[84];  /* the course position tracker */
    int lapsDone;       /* laps done */
    char m2216[4048];
    int raceProgress;
    char m6268[3848];
    CPlayerInputProxy *m10116;    /* the car's input */
};

/* The car job controller (src/race/CarJobCtrl.cpp). */
struct CCarJobCtrlPSP {
    char m0[12];
    int m12;  /* the player's cars */
    int m16;  /* the other cars */
    char m20[8];
    InfoCar **m28; /* all the cars */
    InfoCar **m32; /* the cars in order */
    InfoCar *GetMyCar(int i);
};

/* The recorder and player of a car's inputs (src/race/PlayerInputProxy.cpp). */
struct CPlayerInputProxy {
    void Open(int m, int mirrored);
    char m0[2104];
    int m2104;
};

/* What the race information is made from (the sequence's race setup). */
struct InfoSetup {
    const char *m0;   /* the race sequence's name */
    int m4;
    int m8;
    int m12;          /* laps of the race */
    int m16;          /* a replay */
    int m20;          /* the frame the replay ends on */
    CCarJobCtrlPSP *m24; /* the cars */
    CPlayerInputProxy *m28; /* the player's inputs */
    CPlayerInputProxy *m32; /* the ghost's inputs */
    int m36;
    int m40;
    int m44;
    int m48;
    int m52;          /* seconds of countdown */
    int m56[3][3];    /* the target sector times (0x7fffffff: the defaults) */
    int m92;          /* the course is mirrored */
    int m96;
};

/* The race display flags object (made elsewhere). */
struct InfoView {
    char m0[76];
    int active;
    char m80[48];
    int hidden;
};

/* The ranking checker (src/race/CheckRanking.cpp), made and destroyed with the
   information. */
extern "C" void InitCheckRanking(void *, CCarJobCtrlPSP *ctrl, Slot laps, int single, float f);
struct CDirector {
    CDirector() { _ZN9Component13CCheckRankingC1Ev(this); }
    ~CDirector() { _ZN9Component13CCheckRankingD1Ev(this); }
    void WriteResult() { ::_ZN9Component13CCheckRanking11WriteResultEv(this); }
    void FreeRecords() { ::_ZN9Component13CCheckRanking11FreeRecordsEv(this); }
    void UpdateTimeAttack() { ::_ZN9Component13CCheckRanking16UpdateTimeAttackEv(this); }
    void UpdateRace() { ::_ZN9Component13CCheckRanking10UpdateRaceEv(this); }
    void SortFirstOrder(int from) { ::_ZN9Component13CCheckRanking14SortFirstOrderEi(this, from); }
    int GetPlayerPlace() { return ::_ZN9Component13CCheckRanking14GetPlayerPlaceEv(this); }
    void MarkPlayerFinished(int t, int t2) { ::_ZN9Component13CCheckRanking18MarkPlayerFinishedEii(this, t, t2); }
    void *Standing() { return m24; }
    char m0[24];
    void *m24; /* the standing table */
    char m28[8];
};

namespace RacePSP {
/* The information base (its own object file). */
class CInfoBase {
public:
    CInfoBase();
    virtual ~CInfoBase();
    virtual int Step();
    virtual void Update();
    virtual void Finish();
    virtual void StepInputProxy();
    void ClearLapOffset();
    void CopyCarState(int);
    int sequenceRow;
    int reserved8;
    int sequenceNumber;
    int frameCount;
    unsigned int seed;
};

class CInfoTimeAttack;
typedef int (CInfoTimeAttack::*InfoHandler)();

class CInfoTimeAttack : public CInfoBase {
public:
    CInfoTimeAttack();
    virtual ~CInfoTimeAttack();
    virtual int Step();
    virtual void Finish();
    virtual void StepInputProxy();
    void SetupTimeAttack(InfoSetup *s);
    int TimeAttackCountdownState();
    int TimeAttackRaceState();
    int TimeAttackFinalLapState();
    int TimeAttackResultState();
    int TimeAttackFinishAfterFinalLap();
    int TimeAttackFinishAfterRace();
    int TimeAttackReplayState();
    void TimeAttackFinalLapsStep();
    void TimeAttackEarlyLapsStep();

    int frame() { return frameCount; }

    int replay;
    int finishFrame;
    int ghost;
    int raceRunning;
    int startEvent;
    int startEventFrame;
    int fadeOut;
    int m52;
    int m56;
    int fadeOutFrame;
    int m64;
    int m68;
    int resultPulse;
    int started;
    CPlayerInputProxy *playerInput; /* the player's inputs */
    CPlayerInputProxy *ghostInput; /* the ghost's inputs */
    int state;
    InfoCar *car;
    InfoView *view;
    int endFrame;
    int finishWait;
    int lapKind;
    CDirector director;
    int recording;
    int ghostPlaying;
    float ghostEndFrame;
    float progressLimit;
};
}

using namespace RacePSP;

/* Where a sector of the course with the given row ends. */
static inline int SectorEndOf(int course, int sector)
{
    void *rec = g_courseDataBase.Get("SectionRzp_0", (const char *)course, sector, 0);
    memcpy(g_cellCopy, rec, s_cellSize[2]);
    return *(short *)g_cellCopy;
}

extern InfoHandler g_timeAttackStates[];

/* @implements 0x0eee20 us _ZN7RacePSP15CInfoTimeAttackC2Ev
   WHAT IT DOES: builds the information on its base and makes its ranking checker. */
CInfoTimeAttack::CInfoTimeAttack()
{
}

/* @implements 0x0eee74 us _ZN7RacePSP15CInfoTimeAttackC1Ev
   WHAT IT DOES: the complete-object copy of the constructor above. */

/* @implements 0x0eeec8 us _ZN7RacePSP15CInfoTimeAttackD2Ev
   WHAT IT DOES: destroys the ranking checker, then the base. */
CInfoTimeAttack::~CInfoTimeAttack()
{
}

/* @implements 0x0eef20 us _ZN7RacePSP15CInfoTimeAttackD1Ev
   WHAT IT DOES: the complete-object copy of the destructor above. */

/* @implements 0x0eef78 us _ZN7RacePSP15CInfoTimeAttackD0Ev
   WHAT IT DOES: the deleting destructor. */

/* @draft 0x0eefd8 us SetupTimeAttack
   WHAT IT DOES: sets the information up for the race from the sequence's race setup: looks
       up the race sequence and its number, clears the frame count, takes the replay flag and
       frames, the player's and the ghost's inputs, then fills the race information record
       (rows, laps, clock, cars, the ghost, the course record, the player's car, the lap and
       sector counters, the sector ends and target times), and starts the ranking checker;
       finally the standing table and the ghost car.
   HOW: the record is read afresh after each call that may change it, each time into a pointer
       of its own. The rows are found into named copies, then stored in the record. The car's
       finish kind is read before the record's counters are set, the course row before the
       sector and lap are cleared.
   WAITS: no
   entry: this, the race setup; exit: none
   Remaining difference (14 of 494 words): a3 and t0 swapped between the time left (8 / 44) and the
   car controller (10 / 56), and the record is loaded after the sector count's cell for the first
   loop test, before it in retail. Both would follow if the upper half of g_raceInfoOwner's address
   were set inside these two blocks at sched1: its load then waits for the stores ahead of it and
   falls into the time left's life, and at the loop test it goes first. Here gcse keeps one
   register for it over the whole function. Another symbol for the first two records changes the
   listing elsewhere, so it is not that.
   Tried without change: the sector count through an inline, the controller read in place or through
   inlines, the ghost as a conditional, one record for the laps, the loop counter outside. Further
   off: the ghost with if and else, the float cleared later, the sequence number as long, the record's
   address or the controller as an int, the setup's words as long, the rows as pointers. */
void CInfoTimeAttack::SetupTimeAttack(InfoSetup *s)
{
    ClearLapOffset();
    const char *name = s->m0;
    if (name)
        sequenceRow = (int)g_raceDataBase.Lookup(name, 0, g_raceDataBase.rowNames, g_raceDataBase.nRows);
    else
        sequenceRow = 0;
    {
        void *rec = g_raceDataBase.Get("SequenceNumber", (const char *)sequenceRow, 0);
        memcpy(g_cellCopy, rec, s_cellSize[1]);
        sequenceNumber = g_cellCopy[0];
    }
    seed = s->m8;
    frameCount = 0;
    state = 0;
    replay = s->m16;
    if (replay) {
        endFrame = s->m20;
        finishFrame = s->m20;
        fadeOut = 0;
        fadeOutFrame = s->m20 - 60;
    } else {
        endFrame = -1;
        finishFrame = -1;
        fadeOut = 0;
        fadeOutFrame = -1;
    }
    playerInput = s->m28;
    ghostInput = s->m32;
    startEventFrame = -1;
    raceRunning = 0;
    startEvent = 0;
    resultPulse = 0;
    lapKind = 0;
    started = 0;
    recording = 0;
    ghostPlaying = 0;
    if (replay) {
        playerInput->Open(1, s->m92);
        ghostInput->Open(1, s->m92);
    } else {
        playerInput->Open(0, s->m92);
        ghostInput->Open(1, 0);
    }
    RaceInfo *seqInfo = g_raceInfoOwner;
    Name seq = g_raceDataBase.Find((const char *)sequenceRow);
    seqInfo->seq = seq;
    RaceInfo *courseInfo = g_raceInfoOwner;
    Name course = g_courseDataBase.FindRow(
        (const char *)g_raceDataBase.Get("CourseNumber", (const char *)sequenceRow, 0));
    courseInfo->course = course;

    RaceInfo *ri = g_raceInfoOwner;
    ghostEndFrame = 0;
    ri->sequenceNumber = sequenceNumber;
    ri->replay = s->m16;
    ri->recordTime = s->m44;
    ri->recordLapTime = s->m48;
    ri->timeLeft = 10800000;
    ri->laps = s->m12;
    ri->clockBase = -9000;
    ri->clock = ri->clockBase - s->m52 * 50 - 3000;
    CCarJobCtrlPSP *ctrl = s->m24;
    ri->cars = ctrl->m12 + ctrl->m16;
    ri->qualifyPlace = 0;
    ri->m72 = 0;
    ghost = (ctrl->m12 == 2) - 1;
    ri->courseRecord = s->m40;
    ri->newRecord = 0;
    ri->showGhost = s->m96;
    ri->m88 = 0;
    ri->m92 = 0;
    ri->playerCar = s->m24->GetMyCar(0);
    InfoCar *c = s->m24->GetMyCar(0);
    c->finishKind = 2;
    car = c;
    c->m10116 = playerInput;
    if (ghost >= 0) {
        InfoCar *g = s->m24->GetMyCar(1);
        g->finishKind = 2;
        g->m10116 = ghostInput;
        view = (InfoView *)g;
        ghostEndFrame = ghostInput->m2104;
        view->hidden = 1;
    }
    InfoCar *player = car;
    RaceInfo *carInfo = g_raceInfoOwner;
    Name row = player->carRow;
    carInfo->car = row;
    int kind = player->finishKind;
    carInfo->bestLapTime = carInfo->recordLapTime;
    carInfo->playerFinishKind = kind;
    carInfo->bestLap = -1;
    carInfo->lap = 0;
    carInfo->position = 0;
    carInfo->lapClock = 0;
    carInfo->lastLapTime = 0;
    carInfo->raceTime = 0;
    carInfo->finishTime = 0;
    {
        void *rec = g_carDataBase.Get("RedRev", (const char *)carInfo->car.a, 0);
        int size = s_cellSize[2];
        memcpy(g_cellCopy, rec, size);
        carInfo->redZone = *(short *)g_cellCopy;
        RaceInfo *revInfo = g_raceInfoOwner;
        rec = g_carDataBase.Get("MaxRev", (const char *)revInfo->car.a, 0);
        memcpy(g_cellCopy, rec, size);
        revInfo->topRevs = *(short *)g_cellCopy;
    }
    CopyCarState(0);
    RaceLaps *l = g_raceInfoOwner->lapTimes;
    const char *courseRow = (const char *)g_raceInfoOwner->course.a;
    l->sector = 0;
    l->lap = 0;
    {
        void *rec = g_courseDataBase.Get("SectionNum", courseRow, 0);
        memcpy(g_cellCopy, rec, s_cellSize[1]);
        l->sectorCount = g_cellCopy[0];
    }
    for (int j = 0; j < g_raceInfoOwner->lapTimes->sectorCount; j++) {
        g_raceInfoOwner->lapTimes->sectorEnd[j] = SectorEndOf(g_raceInfoOwner->course.a, j);
        for (int k = 0; k < 99; k++)
            g_raceInfoOwner->lapTimes->sectorTimes[k][j] = -1;
    }
    if (g_raceInfoOwner->replay == 0) {
        if (s->m56[0][0] != 0x7fffffff) {
            for (int i = 0; i < 3; i++)
                for (int j = 0; j < g_raceInfoOwner->lapTimes->sectorCount; j++)
                    g_raceInfoOwner->lapTimes->targetTimes[i][j] = s->m56[i][j];
        } else {
            RaceLaps *l3 = g_raceInfoOwner->lapTimes;
            int t = 0;
            if (l3->sectorCount == 2) {
                for (int i = 0; i < 3; i++) {
                    t += 899295;
                    l3->targetTimes[i][0] = t;
                    t += 900000;
                    l3->targetTimes[i][1] = t;
                    l3->targetTimes[i][2] = -1;
                }
            } else if (l3->sectorCount == 3) {
                for (int i = 0; i < 3; i++) {
                    t += 719295;
                    l3->targetTimes[i][0] = t;
                    t += 540000;
                    l3->targetTimes[i][1] = t;
                    t += 540000;
                    l3->targetTimes[i][2] = t;
                }
            }
        }
    }
    recording = 1;
    if (ghost >= 0)
        ghostPlaying = 1;
    progressLimit = car->raceProgress * 0.009765f - 10.0f;
    CCarJobCtrlPSP *cars = s->m24;
    RaceInfo *raceInfo = g_raceInfoOwner;
    raceInfo->carCount = cars->m12 + cars->m16;
    raceInfo->phase = 0;
    raceInfo->sortedCars = cars->m32;
    raceInfo->allCars = cars->m28;
    g_racePhase = 0;
    InitCheckRanking(&director, cars, raceInfo->course, ghost >= 0, g_courseAreas.ringLength);
    RaceInfo *rankInfo = g_raceInfoOwner;
    rankInfo->standing = director.Standing();
    rankInfo->cameraShot = ghost >= 0 ? (CCar *)s->m24->GetMyCar(1) : 0;
    g_raceInfoOwner->lapTimes->cars[0] = ghost >= 0 ? s->m24->GetMyCar(1) : 0;
}

/* @implements 0x0ef790 us _ZN7RacePSP15CInfoTimeAttack4StepEv
   WHAT IT DOES: the per frame step. Does nothing while the game is paused; otherwise runs the
   current state's handler, counts the frame and raises the flags whose frame has come: the
   end (returned) and the two timed events at +40 and +48. Outside the replay, when the
   pending display change's frame comes, clears it and switches the display flags. */
int CInfoTimeAttack::Step()
{
    GameFlags *g = g_mainLoopJob;
    if (g->pauseMenuOpen || g->paused)
        return 0;
    if (resultPulse == 1)
        resultPulse = 2;
    int r = (this->*g_timeAttackStates[state])();
    int f = ++frameCount;
    if (f == endFrame)
        r = 1;
    if (f == startEventFrame)
        startEvent = 1;
    if (frameCount == fadeOutFrame)
        fadeOut = 1;
    if (ghost >= 0 && ghostPlaying && frameCount == ghostEndFrame) {
        ghostPlaying = 0;
        view->hidden = 1;
        view->active = 0;
    }
    return r;
}

/* @implements 0x0ef8e0 us _ZN7RacePSP15CInfoTimeAttack6FinishEv
   WHAT IT DOES: the end of the race: outside the replay writes the ranking into the race
   result, frees the ranking checker and the objects at +80 and +84, and, outside the replay,
   notes the frame the race ended on and fills the race result: the final phase, the winning
   time, each lap's time from the player's sector times (sectors 2 or 3 a lap; -1 for a lap
   not timed), each lap's time converted for display and, when the race was not completed,
   the player's sector times (-1 elsewhere). */
void CInfoTimeAttack::Finish()
{
    if (replay == 0)
        director.WriteResult();
    director.FreeRecords();
    if (playerInput)
        _ZN17CPlayerInputProxy15FinishRecordingEv(playerInput);
    if (ghostInput)
        _ZN17CPlayerInputProxy15FinishRecordingEv(ghostInput);
    if (replay)
        return;
    if (finishFrame < 0)
        finishFrame = frameCount;
    RaceInfo *ri = g_raceInfoOwner;
    RaceResult *r = &g_raceResult;
    g_raceResult.finalPhase = ri->phase;
    if (r->time[1] > 0)
        r->time[0] = r->time[1];
    r->best[2] = r->best[1] = r->best[0] = -1;
    r->me = 0;
    RaceLaps *l = ri->lapTimes;
    if (l->sectorCount == 2) {
        if (l->sectorTimes[0][0] >= 0 && l->sectorTimes[0][1] >= 0) {
            r->best[0] = l->sectorTimes[0][1];
            if (l->sectorTimes[1][0] >= 0 && l->sectorTimes[1][1] >= 0) {
                r->best[1] = l->sectorTimes[1][1] - l->sectorTimes[0][1];
                if (l->sectorTimes[2][0] >= 0 && l->sectorTimes[2][1] >= 0)
                    r->best[2] = l->sectorTimes[2][1] - l->sectorTimes[1][1];
            }
        }
    } else if (l->sectorCount == 3) {
        if (l->sectorTimes[0][0] >= 0 && l->sectorTimes[0][1] >= 0 && l->sectorTimes[0][2] >= 0) {
            r->best[0] = l->sectorTimes[0][2];
            if (l->sectorTimes[1][0] >= 0 && l->sectorTimes[1][1] >= 0 && l->sectorTimes[1][2] >= 0) {
                r->best[1] = l->sectorTimes[1][2] - l->sectorTimes[0][2];
                if (l->sectorTimes[2][0] >= 0 && l->sectorTimes[2][1] >= 0 && l->sectorTimes[2][2] >= 0)
                    r->best[2] = l->sectorTimes[2][2] - l->sectorTimes[1][2];
            }
        }
    }
    for (int i = 0; i < g_raceInfo->laps; i++) {
        if (g_raceResult.best[i] > 0)
            g_raceResult.lap[i] = SectorDistanceToTime(g_raceResult.best[i], 1, g_courseAreas.ringLength);
        else
            g_raceResult.lap[i] = 0;
    }
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            g_raceResult.rec[i].v[j] = -1;
    if (g_raceInfoOwner->raceTime < g_raceInfoOwner->recordTime) {
        for (int i = 0; i < 3; i++)
            for (int j = 0; j < g_raceInfoOwner->lapTimes->sectorCount; j++)
                g_raceResult.rec[i].v[j] = g_raceInfoOwner->lapTimes->sectorTimes[i][j];
    }
}

/* @implements 0x0efc08 us _ZN7RacePSP15CInfoTimeAttack14StepInputProxyEv
   WHAT IT DOES: the per frame display step: clears the display flags whose condition is over
   and passes the objects at +80 and +84 on to their handler when their flags are set. */
void CInfoTimeAttack::StepInputProxy()
{
    RaceInfo *ri = g_raceInfoOwner;
    if (ri->showGhost && ghost >= 0 && ghostPlaying && ri->clock >= 0)
        view->hidden = 0;
    if (!replay && ghost >= 0 && !ghostPlaying)
        view->active = 0;
    if (recording)
        _ZN17CPlayerInputProxy2DoEv(playerInput);
    if (ghostPlaying)
        _ZN17CPlayerInputProxy2DoEv(ghostInput);
}

/* @implements 0x0efcc8 us _ZN7RacePSP15CInfoTimeAttack24TimeAttackCountdownStateEv
   WHAT IT DOES: the countdown state: records the car, advances the race clock and, once the
   countdown is over, starts the race (state 1, race phase 5) and schedules the first timed
   event two seconds on. */
int CInfoTimeAttack::TimeAttackCountdownState()
{
    CopyCarState(0);
    RaceInfo *ri = g_raceInfoOwner;
    ri->clock += 50;
    if (ri->clock >= 0) {
        state = 1;
        ri->phase = 5;
        g_racePhase = 5;
        car->finishKind = 0;
        if (replay == 0)
            startEventFrame = frameCount + 120;
        started = 1;
    }
    g_raceInfoOwner->playerFinishKind = car->finishKind;
    return 0;
}

/* @implements 0x0efd5c us _ZN7RacePSP15CInfoTimeAttack19TimeAttackRaceStateEv
   WHAT IT DOES: the race state: steps the race; when the laps are done goes to the finish
   (state 5, phase 3) for two seconds; when the car's time has run past the limit at +160,
   goes straight to the result (state 6, phase 7) and schedules the end; advances the race
   clock. */
int CInfoTimeAttack::TimeAttackRaceState()
{
    if (replay == 0)
        raceRunning = 1;
    TimeAttackEarlyLapsStep();
    RaceInfo *ri = g_raceInfoOwner;
    if (ri->timeLeft <= 0) {
        ri->phase = 3;
        g_racePhase = 3;
        car->finishKind = 3;
        state = 5;
        finishWait = 120;
        raceRunning = 0;
    }
    if (car->raceProgress * 0.009765f < progressLimit) {
        ri->phase = 7;
        g_racePhase = 7;
        car->finishKind = 5;
        state = 6;
        resultPulse = 1;
        if (replay == 0) {
            endFrame = frameCount + 120;
            fadeOutFrame = frameCount + 60;
        }
    }
    g_raceInfoOwner->playerFinishKind = car->finishKind;
    g_raceInfoOwner->clock += 50;
    return 0;
}

/* @implements 0x0efe5c us _ZN7RacePSP15CInfoTimeAttack23TimeAttackFinalLapStateEv
   WHAT IT DOES: the final lap state: as the race state through the other step, unless the
   car's finish is of kind 2; then goes to state 4. */
int CInfoTimeAttack::TimeAttackFinalLapState()
{
    if (replay == 0)
        raceRunning = 1;
    TimeAttackFinalLapsStep();
    RaceInfo *ri = g_raceInfoOwner;
    if (ri->timeLeft <= 0 && lapKind != 2) {
        ri->phase = 3;
        g_racePhase = 3;
        car->finishKind = 3;
        state = 4;
        finishWait = 120;
        raceRunning = 0;
    }
    g_raceInfoOwner->playerFinishKind = car->finishKind;
    g_raceInfoOwner->clock += 50;
    return 0;
}

/* @implements 0x0eff00 us _ZN7RacePSP15CInfoTimeAttack21TimeAttackResultStateEv
   WHAT IT DOES: the result state: steps the ranking checker, records the car, advances the
   race clock and, outside the replay, schedules the end once the music allows (or after
   eight seconds). */
int CInfoTimeAttack::TimeAttackResultState()
{
    director.UpdateTimeAttack();
    g_raceInfoOwner->playerFinishKind = car->finishKind;
    CopyCarState(0);
    g_raceInfoOwner->clock += 50;
    lapKind = 0;
    if (replay == 0 && endFrame < 0) {
        if (HasFinishedPendingCondition(g_radioInterface) == 1) {
            endFrame = frameCount + 120;
            fadeOutFrame = frameCount + 60;
        } else if (finishFrame + 480 < frameCount) {
            endFrame = frameCount + 120;
            fadeOutFrame = frameCount + 60;
        }
    }
    return 0;
}

/* @implements 0x0effd0 us _ZN7RacePSP15CInfoTimeAttack29TimeAttackFinishAfterFinalLapEv
   WHAT IT DOES: the finish state after the final lap step: when its two seconds are up (and
   the finish is not of kind 2) goes to the result (state 6, phase 4) and schedules the end. */
int CInfoTimeAttack::TimeAttackFinishAfterFinalLap()
{
    TimeAttackFinalLapsStep();
    if (--finishWait == 0 && lapKind != 2) {
        g_raceInfoOwner->phase = 4;
        state = 6;
        resultPulse = 1;
        if (replay == 0) {
            endFrame = frameCount + 120;
            fadeOutFrame = frameCount + 60;
        }
    }
    int c = car->finishKind;
    g_raceInfoOwner->playerFinishKind = c;
    g_raceInfoOwner->clock += 50;
    return 0;
}

/* @implements 0x0f006c us _ZN7RacePSP15CInfoTimeAttack25TimeAttackFinishAfterRaceEv
   WHAT IT DOES: the same finish state after the race step. */
int CInfoTimeAttack::TimeAttackFinishAfterRace()
{
    TimeAttackEarlyLapsStep();
    if (--finishWait == 0 && lapKind != 2) {
        g_raceInfoOwner->phase = 4;
        state = 6;
        resultPulse = 1;
        if (replay == 0) {
            endFrame = frameCount + 120;
            fadeOutFrame = frameCount + 60;
        }
    }
    int c = car->finishKind;
    g_raceInfoOwner->playerFinishKind = c;
    g_raceInfoOwner->clock += 50;
    return 0;
}

/* @implements 0x0f0108 us _ZN7RacePSP15CInfoTimeAttack21TimeAttackReplayStateEv
   WHAT IT DOES: the replay state: records the car. */
int CInfoTimeAttack::TimeAttackReplayState()
{
    g_raceInfoOwner->playerFinishKind = car->finishKind;
    CopyCarState(0);
    return 0;
}

/* @implements 0x0f013c us _ZN7RacePSP15CInfoTimeAttack23TimeAttackFinalLapsStepEv
   WHAT IT DOES: the race step of the final laps: records the car, steps the ranking, then asks
   the car's position tracker how far it is from the line. A car that reaches a new lap is
   noted (kind 1, or 2 when it is the race's last). Kind 1 closes the lap: its time, the
   player's lap and sector table, and the lap clock restarts. Kind 2 finishes the race: the
   lap, race and finishing times, the finish phase (state 3), the course record check outside
   the replay, the end schedule, the last sector time and the ranking's finish. Otherwise
   kind 0 times the player's sector ends. Then the best lap, the ranking sort and the player's
   place, every other car's sector and lap times, and the race clock.
   HOW: the player's sector end and the other cars' lines keep the tracker's answer in one variable.
   The remainder is written q = c / 3; q = c - q * 3, which keeps the quotient and the remainder
   in one register. */
void CInfoTimeAttack::TimeAttackFinalLapsStep()
{
    CopyCarState(0);
    director.UpdateRace();
    float at = 0;
    int clk = g_raceInfoOwner->lapClock;
    int ph = clk / 3;
    ph = clk - ph * 3;
    int r = CrossingStep(car->tracker, &at, 50, 3, ph);
    if (r < -2) {
        lapKind = 0;
    } else {
        InfoCar *c = car;
        RaceInfo *ri = g_raceInfoOwner;
        int laps = c->lapsDone;
        if (ri->lap < laps) {
            ri->lap = laps;
            if (laps == ri->laps)
                lapKind = 2;
            else
                lapKind = 1;
        } else {
            lapKind = 0;
        }
    }
    RaceInfo *ri = g_raceInfoOwner;
    RaceLaps *l = ri->lapTimes;
    int sec = l->sector;
    int lap = l->lap;
    float end = l->sectorEnd[sec];
    int past;
    switch (lapKind) {
    case 0: {
        float at2 = end;
        int clk2 = ri->raceTime;
        int ph2 = clk2 / 3;
        ph2 = clk2 - ph2 * 3;
        past = CrossingStep(car->tracker, &at2, 50, 3, ph2);
        if (past >= -2 && car->lapsDone == lap) {
            RaceInfo *q = g_raceInfoOwner;
            RaceLaps *l2 = q->lapTimes;
            if (sec != l2->sectorCount - 1) {
                l2->sectorTimes[lap][sec] = q->raceTime + past;
                l2->sector++;
            }
        }
        g_raceInfoOwner->lapClock += 50;
        g_raceInfoOwner->raceTime += 50;
        break;
    }
    case 1:
        ri->lastLapTime = ri->lapClock + r;
        ri->lapClock = 50 - r;
        l->sectorTimes[lap][sec] = ri->raceTime + r;
        l->lap++;
        l->sector = 0;
        ri->raceTime += 50;
        break;
    case 2:
        ri->lapClock = ri->lastLapTime = ri->lapClock + r;
        ri->raceTime += r;
        ri->finishTime = ri->clock + r;
        car->finishKind = 1;
        ri->phase = 2;
        g_racePhase = 2;
        state = 3;
        if (replay == 0) {
            if (finishFrame < 0)
                finishFrame = frameCount + 120;
            if (endFrame < 0) {
                if (HasFinishedPendingCondition(g_radioInterface) == 1) {
                    endFrame = frameCount + 120;
                    fadeOutFrame = frameCount + 60;
                } else if (finishFrame + 480 < frameCount) {
                    endFrame = frameCount + 120;
                    fadeOutFrame = frameCount + 60;
                }
            }
            if (ghost < 0 || g_raceInfoOwner->raceTime < g_raceInfoOwner->courseRecord) {
                g_raceInfoOwner->newRecord = 1;
                g_raceInfoOwner->courseRecord = g_raceInfoOwner->raceTime;
            } else {
                g_raceInfoOwner->newRecord = 0;
            }
        }
        {
            RaceInfo *q = g_raceInfoOwner;
            q->lapTimes->sectorTimes[lap][sec] = q->raceTime;
            q->lapTimes->lap++;
            q->lapTimes->sector = 0;
            director.MarkPlayerFinished(q->finishTime, q->raceTime);
        }
        raceRunning = 0;
        break;
    }
    if (lapKind) {
        RaceInfo *q = g_raceInfoOwner;
        if (q->lastLapTime < q->bestLapTime) {
            q->bestLapTime = q->lastLapTime;
            q->bestLap = q->lap - 1;
        }
    }
    director.SortFirstOrder(0);
    RaceInfo *q = g_raceInfoOwner;
    q->position = director.GetPlayerPlace();
    for (int i = 0; i < 13; i++) {
        InfoCar *c = g_raceInfoOwner->lapTimes->cars[i];
        if (!c)
            break;
        int lp = g_raceInfoOwner->lapTimes->carLap[i];
        if (lp == g_raceInfoOwner->laps)
            continue;
        int clk3 = g_raceInfoOwner->clock;
        sec = g_raceInfoOwner->lapTimes->carSector[i];
        float at3 = g_raceInfoOwner->lapTimes->sectorEnd[sec];
        int ph3 = clk3 / 3;
        ph3 = clk3 - ph3 * 3;
        past = CrossingStep(c->tracker, &at3, 50, 3, ph3);
        if (past < -2)
            continue;
        RaceLaps *l3 = g_raceInfoOwner->lapTimes;
        if (l3->cars[i]->lapsDone < lp)
            continue;
        l3->carSectorTimes[i][lp][sec] = g_raceInfoOwner->clock + past;
        if (++l3->carSector[i] == l3->sectorCount) {
            l3->carSector[i] = 0;
            l3->carLap[i]++;
        }
    }
    g_raceInfoOwner->timeLeft -= 50;
}

/* @implements 0x0f0638 us _ZN7RacePSP15CInfoTimeAttack23TimeAttackEarlyLapsStepEv
   WHAT IT DOES: the race step before the final laps: records the car, steps the ranking and,
   once the car has crossed the line onto its first lap, starts the lap clock and the race
   time and goes to the race state (state 2, phase 1). Then the ranking sort and the player's
   place, every other car's sector and lap times, and the race clock.
   The remainder for the tracker calls is written q = c / 3; q = c - q * 3 (see 0x0f013c). */
void CInfoTimeAttack::TimeAttackEarlyLapsStep()
{
    CopyCarState(0);
    director.UpdateRace();
    float at = 0;
    int clk = g_raceInfoOwner->lapClock;
    int ph = clk / 3;
    ph = clk - ph * 3;
    int r = CrossingStep(car->tracker, &at, 50, 3, ph);
    if (r < -2) {
        lapKind = 0;
    } else {
        InfoCar *c = car;
        if (c->lapsDone < 0) {
            lapKind = 0;
        } else {
            lapKind = 1;
            g_raceInfoOwner->lap = c->lapsDone;
        }
    }
    if (lapKind) {
        RaceInfo *ri = g_raceInfoOwner;
        ri->raceTime = ri->lapClock = 50 - r;
        state = 2;
        ri->phase = 1;
        g_racePhase = 1;
    }
    director.SortFirstOrder(0);
    RaceInfo *ri = g_raceInfoOwner;
    ri->position = director.GetPlayerPlace();
    for (int i = 0; i < 13; i++) {
        InfoCar *c = g_raceInfoOwner->lapTimes->cars[i];
        if (!c)
            break;
        int lp = g_raceInfoOwner->lapTimes->carLap[i];
        if (lp == g_raceInfoOwner->laps)
            continue;
        int clk3 = g_raceInfoOwner->clock;
        int s3 = g_raceInfoOwner->lapTimes->carSector[i];
        float at3 = g_raceInfoOwner->lapTimes->sectorEnd[s3];
        int ph3 = clk3 / 3;
        ph3 = clk3 - ph3 * 3;
        int r3 = CrossingStep(c->tracker, &at3, 50, 3, ph3);
        if (r3 < -2)
            continue;
        RaceLaps *l3 = g_raceInfoOwner->lapTimes;
        if (l3->cars[i]->lapsDone < lp)
            continue;
        l3->carSectorTimes[i][lp][s3] = g_raceInfoOwner->clock + r3;
        if (++l3->carSector[i] == l3->sectorCount) {
            l3->carSector[i] = 0;
            l3->carLap[i]++;
        }
    }
    g_raceInfoOwner->timeLeft -= 50;
}
