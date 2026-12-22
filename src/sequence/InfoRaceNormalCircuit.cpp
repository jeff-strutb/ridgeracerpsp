/* The normal circuit race information object file (retail 0x03e364 to 0x03fe80,
   "RacePSP::CInfoRaceNormalCircuit"). The information side of a normal circuit race: a state
   machine (countdown, race, final lap, finish, result and replay states) stepped once a frame,
   which keeps the shared race information record up to date and decides when the race, the
   replay and the camera changes happen. */

extern "C" {
void ConstructCheckRanking(void *) __asm__("_ZN9Component13CCheckRankingC1Ev");
void DestroyCheckRanking(void *) __asm__("_ZN9Component13CCheckRankingD1Ev");
void WriteResult(void *) __asm__("_ZN9Component13CCheckRanking11WriteResultEv");
void FreeRecords(void *) __asm__("_ZN9Component13CCheckRanking11FreeRecordsEv");
struct CCar *GetPlayerCar(void *) __asm__("_ZN9Component13CCheckRanking12GetPlayerCarEv");
void UpdateTimeAttack(void *) __asm__("_ZN9Component13CCheckRanking16UpdateTimeAttackEv");
void UpdateRace(void *) __asm__("_ZN9Component13CCheckRanking10UpdateRaceEv");
void SortFirstOrder(void *, int) __asm__("_ZN9Component13CCheckRanking14SortFirstOrderEi");
int GetPlayerPlace(void *) __asm__("_ZN9Component13CCheckRanking14GetPlayerPlaceEv");
void MarkPlayerFinished(void *, int, int) __asm__("_ZN9Component13CCheckRanking18MarkPlayerFinishedEii");
int CrossingStep(void *pos, float *at, int a, int b, int c);
void FinishRecording(void *) __asm__("_ZN17CPlayerInputProxy15FinishRecordingEv");
void StepInput(void *) __asm__("_ZN17CPlayerInputProxy2DoEv");
int RadioInterfaceHasFinishedPendingCondition(void *) __asm__("_ZN5Radio10CInterface27HasFinishedPendingConditionEv");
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
    int fifthList;
    int sixthList;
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
    Name seq;    /* the race sequence (its row in the sequence table) */
    Name course; /* the course (its row in the course table) */
    int sequenceNumber;     /* the sequence number */
    int replay;     /* a replay */
    int recordTime;   /* the race time to beat */
    int recordLapTime; /* the lap time to beat (the best lap starts at it) */
    int timeLeft;   /* laps to go */
    int laps;
    int m40;
    int m44;
    int clock;   /* race clock */
    int clockBase;
    int phase;   /* race phase */
    int cars;   /* cars racing */
    int timeTrial;   /* a time trial sequence */
    int qualifyPlace;   /* the qualifying place */
    int rubberBandLevel;
    int m76;
    int m80;
    int showGhost;
    int customTourMinutes;
    int customTourRace;
    Name car;  /* the player's car (its row in the car table) */
    int playerFinishKind;
    int lap;  /* the player's laps */
    int position;  /* the player's place */
    int lapClock;  /* lap clock */
    int lastLapTime;  /* last lap time */
    int bestLapTime;  /* best lap time */
    int bestLap;  /* best lap */
    int raceTime;  /* race time */
    int finishTime;  /* finishing time */
    int m140[4];
    float redZone; /* the engine's red zone */
    float topRevs; /* the engine's top revs */
    int m164[8];
    InfoCar *playerCar; /* the player's car */
    RaceLaps *lapTimes;
    InfoCar **sortedCars; /* the cars in order */
    InfoCar **allCars; /* all the cars */
    void *standing; /* the ranking's standing table */
    int carCount;
    CCar *cameraShot; /* the car the camera follows */
};
extern RaceInfo *g_raceInfoOwner;
extern RaceInfo *g_raceInfo;

/* The race's lap timing block (see src/sequence/InfoTimeAttack.cpp). */
struct RaceLaps {
    int sectorTimes[99][3];      /* the player's time at each sector end, per lap */
    int m1188[99][3];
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
    int targetTimes[3][3];   /* the target times of each lap's sectors */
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

/* The race settings (made elsewhere). */
struct RaceSettings {
    int m0[2];
    int ringLength;   /* the course road line ring length */
};
extern RaceSettings g_courseAreas;

/* The game's settings that pause the race. */
struct GameFlags {
    char pad0[11];
    unsigned char pauseMenuOpen;
    unsigned char paused;
};
extern GameFlags *g_mainLoopJob;

struct CPlayerInputProxy;

/* The player's car as the information reads it. */
struct InfoCar {
    char pad0[92];
    Slot carName;        /* the car (its row in the car table) */
    char pad100[24];
    int finishKind;
    char pad128[2000];
    char tracker[84];  /* the course position tracker */
    int lapsDone;       /* laps done */
    char pad2216[7900];
    CPlayerInputProxy *input;    /* the car's input */
};

/* The car job controller (src/race/CarJobCtrl.cpp). */
struct CCarJobCtrlPSP {
    char pad0[12];
    int myCarCount;  /* the player's cars */
    int otherCarCount;  /* the other cars */
    char pad20[8];
    InfoCar **allCars; /* all the cars */
    InfoCar **sortedCars; /* the cars in order */
    InfoCar *GetMyCar(int i);
    InfoCar *GetOtherCar(int i);
};

/* The recorder and player of a car's inputs (src/race/PlayerInputProxy.cpp). */
struct CPlayerInputProxy {
    void Open(int m, int mirrored);
    void ResetChannels();
};

/* What the race information is made from (the sequence's race setup). */
struct InfoSetup {
    const char *sequence;   /* the race sequence's name */
    int m4;
    int seed;           /* the random seed */
    int laps;          /* laps of the race */
    int replay;          /* a replay */
    int endFrame;          /* the frame the replay ends on */
    CCarJobCtrlPSP *cars; /* the cars */
    CPlayerInputProxy *playerInput; /* the player's inputs */
    CPlayerInputProxy *ghostInput;
    int m36[2];
    int recordTime;
    int recordLapTime;
    int replayLength;          /* the opening's length in frames, before the clock's zero */
    int targetTimes[3][3];    /* the target times of each lap's sectors (0x7fffffff: none) */
    int mirrored;          /* the course is mirrored */
    int showGhost;
    int customTourMinutes;
    int customTourRace;
};

extern "C" void InitCheckRanking(void *, CCarJobCtrlPSP *ctrl, Slot laps, int single, float f);

/* The ranking checker and race camera director (src/race/CheckRanking.cpp), made and
   destroyed with the information. */
struct CDirector {
    CDirector() { ConstructCheckRanking(this); }
    ~CDirector() { DestroyCheckRanking(this); }
    void WriteResult() { ::WriteResult(this); }
    void FreeRecords() { ::FreeRecords(this); }
    CCar *GetPlayerCar() { return ::GetPlayerCar(this); }
    void UpdateTimeAttack() { ::UpdateTimeAttack(this); }
    void UpdateRace() { ::UpdateRace(this); }
    void SortFirstOrder(int from) { ::SortFirstOrder(this, from); }
    int GetPlayerPlace() { return ::GetPlayerPlace(this); }
    void MarkPlayerFinished(int t, int t2) { ::MarkPlayerFinished(this, t, t2); }
    int CarFinished() { return carFinished; }
    void *Standing() { return standingCars; }
    char pad0[20];
    int carFinished;
    void *standingCars; /* the standing table */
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
    int RandomTime();
    void CopyCarState(int);
    int sequenceRow;
    int reserved8;
    int sequenceNumber;
    int frameCount;
    unsigned int seed;
};

class CInfoRaceNormalCircuit;
typedef int (CInfoRaceNormalCircuit::*InfoHandler)();

class CInfoRaceNormalCircuit : public CInfoBase {
public:
    CInfoRaceNormalCircuit();
    virtual ~CInfoRaceNormalCircuit();
    virtual int Step();
    virtual void Finish();
    virtual void StepInputProxy();
    void SetupNormalCircuit(InfoSetup *s);
    /* The place the race's sequence asks for to qualify (size: the size of a byte cell). */
    int Qualify(int size)
    {
        void *rec = g_raceDataBase.Get("QualifyPos", (const char *)sequenceRow, 0);
        memcpy(g_cellCopy, rec, size);
        return g_cellCopy[0];
    }
    int NormalCircuitCountdownState();
    int NormalCircuitRaceState();
    int NormalCircuitFinalLapState();
    int NormalCircuitResultState();
    int NormalCircuitFinishAfterFinalLap();
    int NormalCircuitFinishAfterRace();
    int NormalCircuitReplayState();
    void NormalCircuitFinalLapsStep();
    void NormalCircuitEarlyLapsStep();

    int frame() { return frameCount; }

    int replay;
    int finishFrame;
    int unused32;
    int raceRunning;
    int startEvent;
    int startEventFrame;
    int fadeOut;
    int unused52;
    int unused56;
    int fadeOutFrame;
    int unused64;
    int unused68;
    int resultPulse;
    int started;
    CPlayerInputProxy *playerInput; /* the player's inputs */
    CPlayerInputProxy *secondInput;
    int state;
    InfoCar *car;
    int endFrame;
    int finishWait;
    int lapKind;
    CDirector director;
};
}

using namespace RacePSP;

extern InfoHandler g_normalCircuitStates[];

/* @implements 0x03e364 us _ZN7RacePSP22CInfoRaceNormalCircuitC2Ev
   WHAT IT DOES: builds the information on its base and makes its camera director. */
CInfoRaceNormalCircuit::CInfoRaceNormalCircuit()
{
}

/* @implements 0x03e3b8 us _ZN7RacePSP22CInfoRaceNormalCircuitC1Ev
   WHAT IT DOES: the complete-object copy of the constructor above. */

/* @implements 0x03e40c us _ZN7RacePSP22CInfoRaceNormalCircuitD2Ev
   WHAT IT DOES: destroys the camera director, then the base. */
CInfoRaceNormalCircuit::~CInfoRaceNormalCircuit()
{
}

/* @implements 0x03e464 us _ZN7RacePSP22CInfoRaceNormalCircuitD1Ev
   WHAT IT DOES: the complete-object copy of the destructor above. */

/* @implements 0x03e4bc us _ZN7RacePSP22CInfoRaceNormalCircuitD0Ev
   WHAT IT DOES: the deleting destructor. */

/* Where a sector of the course with the given row ends. */
static inline int SectorEndOf(int course, int sector)
{
    void *rec = g_courseDataBase.Get("SectionRzp_0", (const char *)course, sector, 0);
    memcpy(g_cellCopy, rec, s_cellSize[2]);
    return *(short *)g_cellCopy;
}

/* The number of the race sequence with the given row (size: the size of a byte cell). */
static inline int SequenceNumberOf(int row, int size)
{
    void *rec = g_raceDataBase.Get("SequenceNumber", (const char *)row, 0);
    memcpy(g_cellCopy, rec, size);
    return g_cellCopy[0];
}

/* Whether the race sequence with the given row has the given number (size: the size of a byte
   cell). */
static inline bool irc01SequenceIs(int row, int number, int size)
{
    return SequenceNumberOf(row, size) == number;
}

/* @implements 0x03e51c us SetupNormalCircuit
   WHAT IT DOES: sets the information up for the race from the sequence's race setup: looks
       up the race sequence and its number, clears the frame count, takes the random seed, the
       replay flag and frames (the end and its timed events; none outside the replay) and the
       player's inputs (recording, or playing back in the replay). Then fills the race
       information record: the sequence and course rows, the number, the replay flag, the laps,
       the clock (three hours to go, the countdown before zero after a random wait), the number
       of cars, whether the sequence is a time trial, the qualifying place (sequences 4 and 5),
       the player's car (its finish kind 2 until it crosses the line, its row, its engine's red
       zone and top revs from the car table), the lap and sector counters, the course's sectors
       and where each ends (no times yet), outside the replay each lap's sector target times
       (the setup's, or defaults by the number of sectors), the course sizes, and starts the
       ranking checker on the cars (the standing table and the player's car); finally the
       ranking's car of each place.
   HOW: the record is read afresh after each call that may change it, each time into a pointer
       of its own, so the one the qualifying place goes to stays live over the cell reads. The
       tests of the sequence number are bool results. The rows are found into named copies,
       then stored in the record. The car's finish kind is read before the record's counters
       are set, the course row before the sector and lap are cleared.
   WAITS: no
   entry: this, the race setup; exit: none
   NAMES: g_cellCopy's name must be numbered ahead of g_raceInfoOwner's by the compiler's hash (it was chosen for it,
   the original name is not known). */
void CInfoRaceNormalCircuit::SetupNormalCircuit(InfoSetup *s)
{
    ClearLapOffset();
    const char *name = s->sequence;
    if (name)
        sequenceRow = (int)g_raceDataBase.Lookup(name, 0, g_raceDataBase.rowNames, g_raceDataBase.nRows);
    else
        sequenceRow = 0;
    {
        void *rec = g_raceDataBase.Get("SequenceNumber", (const char *)sequenceRow, 0);
        memcpy(g_cellCopy, rec, s_cellSize[1]);
        sequenceNumber = g_cellCopy[0];
    }
    seed = s->seed;
    frameCount = 0;
    state = 0;
    replay = s->replay;
    if (replay) {
        endFrame = s->endFrame;
        finishFrame = s->endFrame;
        fadeOut = 0;
        fadeOutFrame = s->endFrame - 60;
    } else {
        endFrame = -1;
        finishFrame = -1;
        fadeOut = 0;
        fadeOutFrame = -1;
    }
    playerInput = s->playerInput;
    secondInput = s->ghostInput;
    startEventFrame = -1;
    raceRunning = 0;
    startEvent = 0;
    resultPulse = 0;
    lapKind = 0;
    started = 0;
    if (replay) {
        playerInput->Open(1, s->mirrored);
    } else {
        playerInput->Open(0, s->mirrored);
        secondInput->ResetChannels();
    }
    RaceInfo *seqInfo = g_raceInfoOwner;
    Name seq = g_raceDataBase.Find((const char *)sequenceRow);
    seqInfo->seq = seq;
    RaceInfo *courseInfo = g_raceInfoOwner;
    Name course = g_courseDataBase.FindRow(
        (const char *)g_raceDataBase.Get("CourseNumber", (const char *)sequenceRow, 0));
    courseInfo->course = course;

    RaceInfo *ri = g_raceInfoOwner;
    ri->sequenceNumber = sequenceNumber;
    ri->replay = s->replay;
    ri->recordTime = s->recordTime;
    ri->recordLapTime = s->recordLapTime;
    ri->timeLeft = 10800000;
    ri->laps = s->laps;
    ri->clockBase = -RandomTime();

    RaceInfo *clockInfo = g_raceInfoOwner;
    clockInfo->clock = clockInfo->clockBase - s->replayLength * 50 - 3000;
    clockInfo->cars = s->cars->myCarCount + s->cars->otherCarCount;
    void *number = g_raceDataBase.Get("SequenceNumber", (const char *)clockInfo->seq.a, 0);
    int size = s_cellSize[1];
    memcpy(g_cellCopy, number, size);
    clockInfo->timeTrial = g_cellCopy[0] == 5;
    RaceInfo *qualifyInfo = g_raceInfoOwner;
    qualifyInfo->qualifyPlace = (irc01SequenceIs(qualifyInfo->seq.a, 4, size)
                                 || irc01SequenceIs(g_raceInfoOwner->seq.a, 5, size))
                                    ? Qualify(size) : 0;

    RaceInfo *playerInfo = g_raceInfoOwner;
    playerInfo->rubberBandLevel = 0;
    playerInfo->showGhost = 0;
    playerInfo->customTourMinutes = s->customTourMinutes;
    playerInfo->customTourRace = s->customTourRace;
    playerInfo->playerCar = s->cars->GetMyCar(0);
    InfoCar *c = s->cars->GetMyCar(0);
    c->finishKind = 2;
    car = c;
    RaceInfo *carInfo = g_raceInfoOwner;
    Name row = c->carName;
    carInfo->car = row;
    c->input = playerInput;
    int kind = c->finishKind;
    carInfo->position = carInfo->cars - 1;
    carInfo->bestLapTime = carInfo->recordLapTime;
    carInfo->playerFinishKind = kind;
    carInfo->bestLap = -1;
    carInfo->lap = 0;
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
        if (s->targetTimes[0][0] != 0x7fffffff) {
            for (int i = 0; i < 3; i++)
                for (int j = 0; j < g_raceInfoOwner->lapTimes->sectorCount; j++)
                    g_raceInfoOwner->lapTimes->targetTimes[i][j] = s->targetTimes[i][j];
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
    CCarJobCtrlPSP *ctrl = s->cars;
    RaceInfo *raceInfo = g_raceInfoOwner;
    raceInfo->carCount = ctrl->myCarCount + ctrl->otherCarCount;
    raceInfo->phase = 0;
    raceInfo->sortedCars = ctrl->sortedCars;
    raceInfo->allCars = ctrl->allCars;
    g_racePhase = 0;
    InitCheckRanking(&director, ctrl, raceInfo->course, 0, g_courseAreas.ringLength);
    RaceInfo *rankInfo = g_raceInfoOwner;
    rankInfo->standing = director.Standing();
    rankInfo->cameraShot = director.GetPlayerCar();
    for (int i = 0; i < s->cars->otherCarCount; i++)
        g_raceInfoOwner->lapTimes->cars[i] = s->cars->GetOtherCar(i);
}

/* @implements 0x03ed4c us _ZN7RacePSP22CInfoRaceNormalCircuit4StepEv
   WHAT IT DOES: the per frame step. Does nothing while the game is paused; otherwise runs the
   current state's handler, counts the frame and raises the flags whose frame has come: the
   end (returned), and the two timed events at +40 and +48. */
int CInfoRaceNormalCircuit::Step()
{
    GameFlags *g = g_mainLoopJob;
    if (g->pauseMenuOpen || g->paused)
        return 0;
    if (resultPulse == 1)
        resultPulse = 2;
    int r = (this->*g_normalCircuitStates[state])();
    int f = ++frameCount;
    if (f == endFrame)
        r = 1;
    if (f == startEventFrame)
        startEvent = 1;
    if (frameCount == fadeOutFrame)
        fadeOut = 1;
    return r;
}

/* @implements 0x03ee54 us _ZN7RacePSP22CInfoRaceNormalCircuit6FinishEv
   WHAT IT DOES: the end of the race: outside the replay writes the ranking into the race
   result, frees the ranking checker and the object at +80, and, outside the replay, notes the
   frame the race ended on and fills the race result: the final phase, the player's place,
   each lap's time from the player's sector times measured from the start line time (sectors
   2 or 3 a lap; -1 for a lap not timed), each lap's time converted for display and, when the
   race time is under the record time, the player's sector times from the start (-1 elsewhere). */
void CInfoRaceNormalCircuit::Finish()
{
    if (replay == 0)
        director.WriteResult();
    director.FreeRecords();
    if (playerInput)
        FinishRecording(playerInput);
    if (replay)
        return;
    if (finishFrame < 0)
        finishFrame = frameCount;
    RaceInfo *ri = g_raceInfoOwner;
    RaceResult *r = &g_raceResult;
    g_raceResult.finalPhase = ri->phase;
    r->me = ri->position;
    r->best[2] = r->best[1] = r->best[0] = -1;
    RaceLaps *l = ri->lapTimes;
    if (l->sectorCount == 2) {
        if (l->sectorTimes[0][0] >= 0 && l->sectorTimes[0][1] >= 0) {
            r->best[0] = l->sectorTimes[0][1] - l->sectorTimes[ri->laps][0];
            if (l->sectorTimes[1][0] >= 0 && l->sectorTimes[1][1] >= 0) {
                r->best[1] = l->sectorTimes[1][1] - l->sectorTimes[0][1];
                if (l->sectorTimes[2][0] >= 0 && l->sectorTimes[2][1] >= 0)
                    r->best[2] = l->sectorTimes[2][1] - l->sectorTimes[1][1];
            }
        }
    } else if (l->sectorCount == 3) {
        if (l->sectorTimes[0][0] >= 0 && l->sectorTimes[0][1] >= 0 && l->sectorTimes[0][2] >= 0) {
            r->best[0] = l->sectorTimes[0][2] - l->sectorTimes[ri->laps][0];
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
                g_raceResult.rec[i].v[j] = g_raceInfoOwner->lapTimes->sectorTimes[i][j]
                    - g_raceInfoOwner->lapTimes->sectorTimes[g_raceInfoOwner->laps][0];
    }
}

/* @implements 0x03f1ac us _ZN7RacePSP22CInfoRaceNormalCircuit14StepInputProxyEv
   WHAT IT DOES: passes the object at +80 on to its handler. */
void CInfoRaceNormalCircuit::StepInputProxy()
{
    StepInput(playerInput);
}

/* @implements 0x03f1c8 us NormalCircuitCountdownState
   WHAT IT DOES: the countdown state: records the car, advances the race clock and, once the
   countdown is over, starts the race (state 1, race phase 5) and schedules the first timed
   event two seconds on. */
int CInfoRaceNormalCircuit::NormalCircuitCountdownState()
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

/* @implements 0x03f25c us NormalCircuitRaceState
   WHAT IT DOES: the race state: steps the race; when the laps are done goes to the finish
   (state 5, phase 3) for two seconds; advances the race clock. */
int CInfoRaceNormalCircuit::NormalCircuitRaceState()
{
    if (replay == 0)
        raceRunning = 1;
    NormalCircuitEarlyLapsStep();
    RaceInfo *ri = g_raceInfoOwner;
    if (ri->timeLeft <= 0) {
        ri->phase = 3;
        g_racePhase = 3;
        car->finishKind = 3;
        state = 5;
        finishWait = 120;
        raceRunning = 0;
    }
    int c = car->finishKind;
    ri->playerFinishKind = c;
    ri->clock += 50;
    return 0;
}

/* @implements 0x03f2f0 us NormalCircuitFinalLapState
   WHAT IT DOES: the final lap state: as the race state through the other step, unless the
   car's finish is of kind 2; then goes to state 4. */
int CInfoRaceNormalCircuit::NormalCircuitFinalLapState()
{
    if (replay == 0)
        raceRunning = 1;
    NormalCircuitFinalLapsStep();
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

/* @implements 0x03f394 us NormalCircuitResultState
   WHAT IT DOES: the result state: steps the ranking checker and records its player car,
       records the car, advances the race clock and, outside the replay, schedules the end once
       the music allows (or after eight seconds).
   HOW: the followed car is a car pointer of the ranking checker's type (not the type of this
       object's own car, nor an int), so the later loads do not wait for its store.
   WAITS: no
   entry: this; exit: 0 */
int CInfoRaceNormalCircuit::NormalCircuitResultState()
{
    director.UpdateTimeAttack();
    g_raceInfoOwner->cameraShot = director.GetPlayerCar();
    g_raceInfoOwner->playerFinishKind = car->finishKind;
    CopyCarState(0);
    g_raceInfoOwner->clock += 50;
    lapKind = 0;
    if (replay == 0 && endFrame < 0) {
        if (RadioInterfaceHasFinishedPendingCondition(g_radioInterface) == 1) {
            endFrame = frameCount + 120;
            fadeOutFrame = frameCount + 60;
        } else if (finishFrame + 480 < frameCount) {
            endFrame = frameCount + 120;
            fadeOutFrame = frameCount + 60;
        }
    }
    return 0;
}

/* @implements 0x03f480 us NormalCircuitFinishAfterFinalLap
   WHAT IT DOES: the finish state after the final lap step: when its two seconds are up (and
   the finish is not of kind 2) goes to the result (state 6, phase 4) and schedules the end. */
int CInfoRaceNormalCircuit::NormalCircuitFinishAfterFinalLap()
{
    NormalCircuitFinalLapsStep();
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

/* @implements 0x03f51c us NormalCircuitFinishAfterRace
   WHAT IT DOES: the same finish state after the race step. */
int CInfoRaceNormalCircuit::NormalCircuitFinishAfterRace()
{
    NormalCircuitEarlyLapsStep();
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

/* @implements 0x03f5b8 us NormalCircuitReplayState
   WHAT IT DOES: the replay state: records the ranking checker's player car and the car's finish
       kind and state.
   HOW: the followed car's type as in the result state.
   WAITS: no
   entry: this; exit: 0 */
int CInfoRaceNormalCircuit::NormalCircuitReplayState()
{
    g_raceInfoOwner->cameraShot = director.GetPlayerCar();
    g_raceInfoOwner->playerFinishKind = car->finishKind;
    CopyCarState(0);
    return 0;
}

/* @implements 0x03f61c us NormalCircuitFinalLapsStep
   WHAT IT DOES: the race step of the final laps: records the car, steps the ranking, then asks
   the car's position tracker how far it is from the line. A car that reaches a new lap is
   noted (kind 1, or 2 when it is the race's last). Kind 1 closes the lap: its time, the
   player's sector table, and the lap clock restarts. Kind 2 finishes the race: the lap, race
   and finishing times, the finish phase (state 3), the end schedule outside the replay, the
   last sector time and the ranking's finish. Otherwise kind 0 times the player's sector ends.
   Then the best lap, the ranking sort, the player's place and the director's shot, every
   other car's sector and lap times, and the race clock (held at 900000 once a car has finished
   and the race is not over).
   HOW: the player's sector end and the other cars' lines keep the tracker's answer in one variable. */
void CInfoRaceNormalCircuit::NormalCircuitFinalLapsStep()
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
                l2->sectorTimes[lap][sec] = q->clock + past;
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
        l->sectorTimes[lap][sec] = ri->clock + r;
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
                if (RadioInterfaceHasFinishedPendingCondition(g_radioInterface) == 1) {
                    endFrame = frameCount + 120;
                    fadeOutFrame = frameCount + 60;
                } else if (finishFrame + 480 < frameCount) {
                    endFrame = frameCount + 120;
                    fadeOutFrame = frameCount + 60;
                }
            }
        }
        {
            RaceInfo *q = g_raceInfoOwner;
            q->lapTimes->sectorTimes[lap][sec] = q->finishTime;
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
    RaceInfo *q2 = g_raceInfoOwner;
    q2->cameraShot = director.GetPlayerCar();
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
    if (director.CarFinished() && lapKind != 2 && g_raceInfoOwner->timeLeft > 900050)
        g_raceInfoOwner->timeLeft = 900000;
    else
        g_raceInfoOwner->timeLeft -= 50;
}

/* @implements 0x03fb40 us NormalCircuitEarlyLapsStep
   WHAT IT DOES: the race step before the final laps: records the car, steps the ranking and,
   once the car has crossed the line onto its first lap, notes the start line time, starts the
   lap clock and the race time and goes to the race state (state 2, phase 1). Then the ranking
   sort, the player's place and the director's shot, every other car's sector and lap times,
   and the race clock (held at 900000 once a car has finished and the race is not over). */
void CInfoRaceNormalCircuit::NormalCircuitEarlyLapsStep()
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
        ri->lapTimes->sectorTimes[ri->laps][0] = ri->clock + r;
        state = 2;
        ri->phase = 1;
        g_racePhase = 1;
    }
    director.SortFirstOrder(0);
    RaceInfo *ri = g_raceInfoOwner;
    ri->position = director.GetPlayerPlace();
    RaceInfo *q2 = g_raceInfoOwner;
    q2->cameraShot = director.GetPlayerCar();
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
    if (director.CarFinished() && lapKind != 2 && g_raceInfoOwner->timeLeft > 900050)
        g_raceInfoOwner->timeLeft = 900000;
    else
        g_raceInfoOwner->timeLeft -= 50;
}

/* Two words of which only the first is set when made. */
struct CarPair {
    int a;
    int b;
    CarPair() : a(0) {}
};
struct CarPair2 {
    int a;
    int b;
    CarPair2() : a(0) {}
};

/* The race's rivals (g_raceRivals): the cars the race runs against, chosen from the car table or
   made from the wireless link, with each one's paint colours and name. */
struct RaceCars {
    CarPair seq;
    long seed;
    int carClass;
    int rivalCount;
    CarPair2 cars[13];
    int colour565[13];
    int colour555[13];
    int nameIndex[13];
    int linkId[13];
    int hostNameIndex;
    void Clear();
};

/* @implements 0x03fe1c us _ZN8RaceCars5ClearEv
   WHAT IT DOES: clears the per car record: the counters, every car's pair and the three
   per car slots (to -1).
   Compiler choice (handbook rule 54): seed is a `long`. The zero stores carClass, rivalCount, hostNameIndex and seed
   are int stores that sched2 cannot prove disjoint from the stack store of the temporary and the
   later load, so each gets a dependence edge and priority 6 and they all go before the copy of
   the temporary's second word (priority 3). Typing seed differently removes its edges, so it
   drops to the lowest priority and lands after that copy and the loop pointer move, retail's
   order. Types inferred from the schedule. */
void RaceCars::Clear()
{
    carClass = 0;
    rivalCount = 0;
    hostNameIndex = 0;
    seed = 0;
    seq = CarPair();
    for (int i = 0; i < 13; i++) {
        cars[i] = CarPair2();
        colour565[i] = -1;
        colour555[i] = -1;
        nameIndex[i] = -1;
    }
}
