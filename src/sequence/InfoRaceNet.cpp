/* The wireless race information object file (retail 0x0f088c to 0x0f27b4,
   "RacePSP::CInfoRaceNet"). The information side of a wireless (ad hoc) race: as the normal
   circuit information, a state machine (countdown, race, final lap, finish, result and replay
   states) stepped once a frame keeps the shared race information record up to date and
   decides when the race, the replay and the camera changes happen; here it also follows the
   network session (g_netSession): every member's car, the members' finishing times and the
   session's end of race. It owns a ranking checker (src/race/CheckRanking.cpp). */

extern "C" {
void _ZN9Component13CCheckRanking11WriteResultEv(void *);
void _ZN9Component13CCheckRanking11FreeRecordsEv(void *);
void _ZN17CPlayerInputProxy15FinishRecordingEv(void *);
extern "C" void _ZN14GamePacketProc5ClearEv(void *);
void qsort(void *base, int n, int size, int (*cmp)(const void *, const void *));
int CompareInts(const void *a, const void *b);
float SectorDistanceToTime(int count, int n, float x);
extern "C" void _ZN9Component13CCheckRankingC1Ev(void *);
extern "C" void _ZN9Component13CCheckRankingD1Ev(void *);
int _ZN9Component13CCheckRanking12GetPlayerCarEv(void *);
void _ZN9Component13CCheckRanking16UpdateTimeAttackEv(void *);
extern "C" void _ZN17CPlayerInputProxy2DoEv(void *);
int f_094254(void *);
void _ZN9Component13CCheckRanking10UpdateRaceEv(void *);
void _ZN9Component13CCheckRanking14SortFirstOrderEi(void *, int);
int _ZN9Component13CCheckRanking14GetPlayerPlaceEv(void *);
void _ZN9Component13CCheckRanking18MarkPlayerFinishedEii(void *, int, int);
int CrossingStep(void *pos, float *at, int a, int b, int c);
}
extern char g_radioInterface[];
extern int g_racePhase;
/* The race settings (made elsewhere); +8 is the time a lap is worth in the session's
   converted times. */
struct RaceSetup {
    int m0[2];
    int ringLength;
};
extern RaceSetup g_courseAreas;

struct Name;

/* A name and row kept in a record. */
struct Slot {
    int a;
    int b;
    inline Slot &operator=(const Name &n);
};

/* A row of a table named by its interned name, as the lookups return it (see
   src/sequence/RaceSetup.cpp). */
struct Name {
    int a;
    int b;
    Name() {}
    Name(const Name &o) { a = o.a; b = o.b; }
    Name(const Slot &o) { a = o.a; b = o.b; }
};

inline Slot &Slot::operator=(const Name &n)
{
    a = n.a;
    b = n.b;
    return *this;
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
extern unsigned char g_cellValue[]; /* a field read from a table */
extern const int s_cellSize[];     /* the size of each field type */
extern "C" void *memcpy(void *, const void *, unsigned int);

/* The race's lap timing block: the player's sector times per lap (cumulative within the
   lap), the best times, and every car's sector times (see src/sequence/InfoTimeAttack.cpp). */
struct InfoCar;
struct RaceLaps {
    int sectorTimes[99][3];      /* the player's time at each sector end, per lap */
    int bestTimes[99][3];   /* the best times (see src/race/CheckRanking.cpp) */
    int sector;          /* the player's sector */
    int m2380;
    int lap;          /* the player's lap */
    int m2388;
    float sectorEnd[3];     /* where each sector ends */
    int sectorCount;          /* sectors per lap */
    int carSectorTimes[13][99][3]; /* every car's time at each sector end */
    int carSector[13];     /* every car's sector */
    int carLap[13];     /* every car's lap */
    InfoCar *cars[13]; /* the cars */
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
/* The game packet processor (src/system/GamePacketProc.cpp); its first word is the shared
   race clock. */
struct PacketProc {
    int clock;
};
extern PacketProc g_gamePacketProc;

/* The race packet sender (src/race/NetRacePacket.cpp). */
struct CNetRacePacket {
    void SendTimingRequest(int t);
    int TakeTimingReply(int *a, int *b, int *c);
};
extern CNetRacePacket D_241804;
extern int D_27ece4; /* frames spent waiting for the host's start */
extern int D_27ece8; /* frames the host has waited for the start time */


/* The race information record shared by the sequences. */
struct RaceInfo {
    Slot seq;   /* the race sequence (its row in the sequence table) */
    Slot course; /* the course (its row in the course table) */
    int sequenceNumber;    /* the sequence number */
    int replay;    /* a replay */
    int recordTime;
    int recordLapTime;
    int timeLeft;    /* race clock to go */
    int laps;    /* laps of the race */
    int m40;
    int m44;
    int clock;    /* race clock */
    int m52;
    int phase;    /* race phase */
    int cars;    /* cars racing */
    int timeTrial;
    int qualifyPlace;
    int m72;
    int m76;
    int m80;
    int m84;
    int m88;
    int m92;
    Slot car;   /* the player's car (its row in the car table) */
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
    float lapPosition;
    int m148;
    int m152;
    float redZone; /* the engine's red zone */
    float topRevs; /* the engine's top revs */
    int m164[8];
    InfoCar *playerCar; /* the player's car */
    RaceLaps *lapTimes;
    int m204;
    int m208;
    void *standing; /* the ranking's standing table */
    int m216;
    int cameraShot;
};
extern RaceInfo *g_raceInfoOwner;
extern RaceInfo *g_raceInfo;

/* A member of the network session (40 bytes). */
struct NetMember {
    char name[10];    /* the player's name (WirelessBattleModeJob's NetEntry) */
    signed char state;  /* the member's race state (7 ready to start) */
    char m11[7];
    signed char present;  /* the member is in the session */
    char m19[9];
    int raceTime;    /* finishing time (-2 none yet, -1 retired) */
    int finishTime;
    float convertedTime;
};

/* The network session (src/system/NetSession.cpp). */
struct NetState {
    char m0[9];
    signed char sessionStatus;   /* the session's race state */
    char m10[8];
    unsigned char raceSettings; /* the session's race settings */
    char m19[5];
    int startTime;          /* the start time on the race clock */
    char m28[56];
};
struct CNetSession {
    char m0[4];
    int mode;  /* 0 host, 1 client (CNetSession in NetSession.cpp) */
    char m8[76];
    NetState state;
    NetMember member[8];
    NetMember *Me() { return &member[0]; }
    NetState *State() { return &state; }
    int AnnounceMemberEntry();
    int AnnounceMemberState();
    int BroadcastSessionRecord();
    int AnnounceSessionRecord();
    int NetSessionIsUp();
    bool NetSessionHasJoined();
    void *FindMemberByNumber(int n);
    void *FindMemberByMac(const char *mac, unsigned char self);
};
extern CNetSession g_netSession;

/* The ad hoc connection (src/system/AdhocControl.cpp). */
struct CAdhocControl;
extern CAdhocControl g_adhocControl;
extern "C" int AdhocGetState(CAdhocControl *);
extern "C" unsigned int sceKernelGetSystemTimeLow(void);
extern unsigned int D_27ece0; /* the system time at the last frame */

/* The game's settings that pause the race. */
struct GameFlags {
    char m0[11];
    unsigned char m11;
    unsigned char m12;
};
extern GameFlags *g_mainLoopJob;

/* The player's car as the information reads it. */
struct InfoCar {
    char m0[76];
    int m76;         /* taking part in the ranking */
    char m80[12];
    Name carRow;        /* the car (its row in the car table) */
    char m100[4];
    char m104[20];   /* the console's address in the session */
    int finishKind;
    char m128[2000];
    char tracker[84];  /* the course position tracker */
    int lapsDone;       /* laps done */
    char m2216[7900];
    void *m10116;    /* the car's input */
};

/* The car job controller (src/race/CarJobCtrl.cpp). */
struct CCarJobCtrlPSP {
    char m0[12];
    int m12;  /* the player's cars */
    int m16;  /* the other cars */
    char m20[8];
    int m28;
    int m32;
    InfoCar *GetMyCar(int i);
    InfoCar *GetOtherCar(int i);
};

/* The recorder and player of a car's inputs (src/race/PlayerInputProxy.cpp). */
struct CPlayerInputProxy {
    void Open(int m, int mirrored);
    void f_0386a8();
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
    CPlayerInputProxy *m32;
    int m36;
    int m40;
    int m44;
    int m48;
    int m52;          /* seconds of countdown */
    int m56[9];
    int m92;          /* the course is mirrored */
};

/* The ranking checker (src/race/CheckRanking.cpp), made and destroyed with the
   information. */
extern "C" void InitCheckRanking(void *, CCarJobCtrlPSP *ctrl, Slot laps, int single, float f);
struct CDirector {
    CDirector() { _ZN9Component13CCheckRankingC1Ev(this); }
    ~CDirector() { _ZN9Component13CCheckRankingD1Ev(this); }
    int GetPlayerCar() { return ::_ZN9Component13CCheckRanking12GetPlayerCarEv(this); }
    void UpdateTimeAttack() { ::_ZN9Component13CCheckRanking16UpdateTimeAttackEv(this); }
    void WriteResult() { ::_ZN9Component13CCheckRanking11WriteResultEv(this); }
    void FreeRecords() { ::_ZN9Component13CCheckRanking11FreeRecordsEv(this); }
    void UpdateRace() { ::_ZN9Component13CCheckRanking10UpdateRaceEv(this); }
    void SortFirstOrder(int from) { ::_ZN9Component13CCheckRanking14SortFirstOrderEi(this, from); }
    int GetPlayerPlace() { return ::_ZN9Component13CCheckRanking14GetPlayerPlaceEv(this); }
    void MarkPlayerFinished(int t, int t2) { ::_ZN9Component13CCheckRanking18MarkPlayerFinishedEii(this, t, t2); }
    void Init(CCarJobCtrlPSP *ctrl, Slot laps, int single, float f) { InitCheckRanking(this, ctrl, laps, single, f); }
    int Holding() { return m20; }
    void *Standing() { return m24; }
    char m0[20];
    int m20;   /* the race clock is held at five minutes */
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

class CInfoRaceNet;
typedef int (CInfoRaceNet::*InfoHandler)();

class CInfoRaceNet : public CInfoBase {
public:
    CInfoRaceNet();
    virtual ~CInfoRaceNet();
    void Setup(InfoSetup *s);
    virtual int Step();
    virtual void Finish();
    void SetupRace(InfoSetup *s);
    int RaceNetCountdownState();
    int RaceNetStep();
    void RaceNetFinish();
    virtual void StepInputProxy();
    int RaceNetRaceState();
    int RaceNetFinalLapState();
    int RaceNetResultState();
    int RaceNetFinishAfterFinalLap();
    int RaceNetFinishAfterRace();
    int RaceNetReplayState();
    void RaceNetFinalLapsStep();
    void RaceNetEarlyLapsStep();

    int replay;
    int finishFrame;
    int m32;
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
    CPlayerInputProxy *m84;
    int state;
    InfoCar *car;
    int endFrame;
    int finishWait;
    int lapKind;
    CDirector director;
    int m144;     /* clock samples taken */
    int m148[3];  /* the clock offsets sampled from the host */
    int m160;
    int m164;     /* the start time has not been applied yet */
};
}

using namespace RacePSP;

extern InfoHandler D_1d5ad0[];

/* @implements 0x0f088c us CompareInts
   WHAT IT DOES: The sort comparator of two ints (ascending): *a - *b. (Its user, 0x0f178c, is
   not transcribed yet, so it is kept external here to be emitted.) */
extern "C" int CompareInts(const void *a, const void *b)
{
    return *(const int *)a - *(const int *)b;
}

/* @implements 0x0f089c us _ZN7RacePSP12CInfoRaceNetC2Ev
   WHAT IT DOES: builds the information on its base and makes its ranking checker. */
CInfoRaceNet::CInfoRaceNet()
{
}

/* @implements 0x0f08f0 us _ZN7RacePSP12CInfoRaceNetC1Ev
   WHAT IT DOES: the complete-object copy of the constructor above. */

/* @implements 0x0f0944 us _ZN7RacePSP12CInfoRaceNetD2Ev
   WHAT IT DOES: destroys the ranking checker, then the base. */
CInfoRaceNet::~CInfoRaceNet()
{
}

/* @implements 0x0f099c us _ZN7RacePSP12CInfoRaceNetD1Ev
   WHAT IT DOES: the complete-object copy of the destructor above. */

/* @implements 0x0f09f4 us _ZN7RacePSP12CInfoRaceNetD0Ev
   WHAT IT DOES: the deleting destructor. */

/* @implements 0x0f0a54 us _ZN7RacePSP12CInfoRaceNet5SetupEP9InfoSetup
   WHAT IT DOES: sets the information up for the race (0x0f0aa8). */
void CInfoRaceNet::Setup(InfoSetup *s)
{
    SetupRace(s);
}

/* @implements 0x0f0a70 us _ZN7RacePSP12CInfoRaceNet4StepEv
   WHAT IT DOES: the per frame step (0x0f10bc). */
int CInfoRaceNet::Step()
{
    return RaceNetStep();
}

/* @implements 0x0f0a8c us _ZN7RacePSP12CInfoRaceNet6FinishEv
   WHAT IT DOES: the end of the race (0x0f1474). */
void CInfoRaceNet::Finish()
{
    RaceNetFinish();
}

/* The course of a race sequence: the course table's row named by the sequence's course
   number. */
static inline Slot CourseOf(const char *seq)
{
    return g_courseDataBase.FindRow((const char *)g_raceDataBase.Get("CourseNumber", seq, 0));
}

/* @draft 0x0f0aa8 us _ZN7RacePSP12CInfoRaceNet9SetupRaceEP9InfoSetup
   WHAT IT DOES: sets the information up for the race from the sequence's race setup. Resets
   the packet processor and every member's finishing times (none yet), looks up the race
   sequence and its number, clears the frame count and the race clock, and takes the replay
   flag and frames (the end and its timed events; none outside the replay), the player's
   inputs (recording, or playing back in the replay) and the second input object. Then fills
   the race information record: the sequence and course rows, the number, the replay flag,
   the laps, the clock (three hours to go, the countdown before zero), the number of cars,
   the session's race settings, the player's car (its finish kind 2 until it crosses the
   line, its row, its engine's red zone and top revs from the car table), the lap and sector
   counters, the course's sectors and where each ends (no times yet), the course sizes, and
   starts the ranking checker on the cars (the player's place, the standing table and its
   shot); finally the ranking's car of each place.
   Cycle 2026-11-16: the sequence, course and car rows held in named locals (seq, course,
   row; the lever from CInfoTimeAttack::f_0eefd8) give retail's 112-byte frame (was 80) --
   kept, 323 -> 311 words, 1520 -> 1516 vs 1556 bytes.
   Remaining difference: the control flow, the calls and the stores follow retail; the
   stack slots of the rows may still differ as on 0x0eefd8 (retail: course found at 32 and
   copied to 16, car row at 48, laps at 32). Retail also addresses the size
   table s_cellSize from a base register at every read (lui/addiu then lw 4 or 8), as if the
   size index were a variable propagated after expansion; here one address is CSE'd for the
   whole function. Register allocation and store order follow from those. */
void CInfoRaceNet::SetupRace(InfoSetup *s)
{
    ClearLapOffset();
    _ZN14GamePacketProc5ClearEv(&g_gamePacketProc);
    NetMember *m = g_netSession.Me();
    for (int i = 0; i < 8; i++) {
        m[i].raceTime = -2;
        m[i].finishTime = -2;
        m[i].convertedTime = 1.17549435e-38f;
    }
    const char *name = s->m0;
    if (name)
        sequenceRow = (int)g_raceDataBase.Lookup(name, 0, g_raceDataBase.rowNames, g_raceDataBase.nRows);
    else
        sequenceRow = 0;
    {
        void *rec = g_raceDataBase.Get("SequenceNumber", (const char *)sequenceRow, 0);
        memcpy(g_cellValue, rec, s_cellSize[1]);
        sequenceNumber = g_cellValue[0];
    }
    frameCount = 0;
    seed = s->m8;
    g_gamePacketProc.clock = 0;
    m144 = 0;
    state = 0;
    replay = s->m16;
    if (replay) {
        endFrame = s->m20;
        fadeOut = 0;
        finishFrame = s->m20;
        fadeOutFrame = s->m20 - 60;
    } else {
        fadeOutFrame = -1;
        endFrame = -1;
        finishFrame = -1;
        fadeOut = 0;
    }
    playerInput = s->m28;
    m84 = s->m32;
    startEventFrame = -1;
    raceRunning = 0;
    startEvent = 0;
    resultPulse = 0;
    lapKind = 0;
    started = 0;
    if (replay) {
        playerInput->Open(1, s->m92);
    } else {
        playerInput->Open(0, s->m92);
        m84->f_0386a8();
    }
    RaceInfo *ri = g_raceInfoOwner;
    Name seq = g_raceDataBase.Find((const char *)sequenceRow);
    ri->seq = seq;
    ri = g_raceInfoOwner;
    Name course = CourseOf((const char *)sequenceRow);
    ri->course = course;
    ri = g_raceInfoOwner;
    ri->sequenceNumber = sequenceNumber;
    ri->replay = s->m16;
    ri->recordTime = s->m44;
    ri->recordLapTime = s->m48;
    ri->timeLeft = 10800000;
    ri->laps = s->m12;
    ri->m52 = 0;
    ri->clock = ri->m52 - s->m52 * 50 - 3000;
    ri->cars = s->m24->m12 + s->m24->m16;
    ri->timeTrial = 0;
    ri->qualifyPlace = 0;
    ri->m72 = g_netSession.State()->raceSettings & 3;
    ri->m84 = 0;
    ri->m88 = 0;
    ri->m92 = 0;
    ri->playerCar = s->m24->GetMyCar(0);
    InfoCar *c = s->m24->GetMyCar(0);
    c->finishKind = 2;
    car = c;
    ri = g_raceInfoOwner;
    Name row = c->carRow;
    ri->car = row;
    c->m10116 = playerInput;
    ri->position = ri->cars - 1;
    ri->bestLapTime = ri->recordLapTime;
    ri->playerFinishKind = c->finishKind;
    ri->bestLap = -1;
    ri->lap = 0;
    ri->lapClock = 0;
    ri->lastLapTime = 0;
    ri->raceTime = 0;
    ri->finishTime = 0;
    {
        void *rec = g_carDataBase.Get("RedRev", (const char *)ri->car.a, 0);
        int size = s_cellSize[2];
        memcpy(g_cellValue, rec, size);
        ri->redZone = *(short *)g_cellValue;
        ri = g_raceInfoOwner;
        rec = g_carDataBase.Get("MaxRev", (const char *)ri->car.a, 0);
        memcpy(g_cellValue, rec, size);
        ri->topRevs = *(short *)g_cellValue;
    }
    CopyCarState(0);
    RaceLaps *l = g_raceInfoOwner->lapTimes;
    l->sector = 0;
    l->lap = 0;
    {
        void *rec = g_courseDataBase.Get("SectionNum", (const char *)g_raceInfoOwner->course.a, 0);
        memcpy(g_cellValue, rec, s_cellSize[1]);
        l->sectorCount = g_cellValue[0];
    }
    for (int j = 0; j < g_raceInfoOwner->lapTimes->sectorCount; j++) {
        RaceLaps *l2 = g_raceInfoOwner->lapTimes;
        void *rec = g_courseDataBase.Get("SectionRzp_0", (const char *)g_raceInfoOwner->course.a, j, 0);
        memcpy(g_cellValue, rec, s_cellSize[2]);
        l2->sectorEnd[j] = *(short *)g_cellValue;
        for (int k = 0; k < 99; k++)
            g_raceInfoOwner->lapTimes->sectorTimes[k][j] = -1;
    }
    CCarJobCtrlPSP *ctrl = s->m24;
    ri = g_raceInfoOwner;
    ri->phase = 0;
    ri->m216 = ctrl->m12 + ctrl->m16;
    ri->m204 = ctrl->m32;
    ri->m208 = ctrl->m28;
    g_racePhase = 0;
    director.Init(ctrl, ri->course, 0, g_courseAreas.ringLength);
    g_raceInfoOwner->position = director.GetPlayerPlace();
    ri = g_raceInfoOwner;
    ri->standing = director.Standing();
    ri->cameraShot = director.GetPlayerCar();
    m160 = 1;
    for (int i = 0; i < s->m24->m16; i++)
        g_raceInfoOwner->lapTimes->cars[i] = s->m24->GetOtherCar(i);
}

/* @draft 0x0f10bc us _ZN7RacePSP12CInfoRaceNet11RaceNetStepEv
   WHAT IT DOES: the per frame step. Runs the current state's handler and counts the frame.
   While the session is up and every member is still there (each car's console found among
   the members; a car whose console is gone is dropped from the ranking), advances the race
   clock by the frames the system clock has gone on since the last frame (rounded; one frame
   right after the start). Once the end is scheduled, marks the player's member finished
   when every member has a finishing time, and the host marks the session finished when
   every member is. Returns 1 for the end once its frame has come and the session is
   finished, 2 (3 when the connection is lost) when the session is down, and raises the two
   timed events at +40 and +48.
   Cycle 2026-11-16: both member scans written 'if (!m[i].present) continue;' followed by the
   test (handbook: a block after 'if (cond) continue;' goes out of line), so the rest of the
   test sits out of line and the flag test falls through to the latch as in retail: 115 ->
   12 words, size now 952 as retail.
   Remaining difference: register choice only: retail loads endFrame into a2 (here a0) at the
   three reloads after the clock, and the State()->sessionStatus == 8 test uses v0/a0/v1 where here it
   is a1/v1/v0. Not yet diagnosed (next: the lreg/greg allocation of the endFrame pseudo).
   Second pass 2026-11-16 (no edit; .23.lreg/.24.greg): endFrame is global pseudo 414, conflicting
   with v0/v1 and with 292 (a3), 328/391 (a1), so greg gives it the first free reg, a0. The
   &g_netSession base 328 (lo_sum, insn 404) is global because CSE reuses it for Me() + 168
   (insn 428, block 25); the local m9 byte 331 and constant 8 (332) take v1/v0 first, pushing
   328 to a1. Retail's base v0 / byte a0 / 8 in v1 / endFrame a2 fits 328 being local to the test
   block (v0 first) so a0 and a1 are taken where endFrame lives. No source shape that keeps the base
   out of the Me() address identified; not tried. */
int CInfoRaceNet::RaceNetStep()
{
    if (resultPulse == 1)
        resultPulse = 2;
    int r = (this->*D_1d5ad0[state])();
    frameCount++;
    if (AdhocGetState(&g_adhocControl) != 5 || !g_netSession.NetSessionIsUp())
        return AdhocGetState(&g_adhocControl) == 10 ? 3 : 2;
    if (!g_netSession.NetSessionHasJoined())
        return 2;
    if (!g_netSession.FindMemberByNumber(0))
        return 2;
    if (!g_netSession.FindMemberByMac(car->m104, 1))
        return 2;
    for (int i = 0; i < 13; i++) {
        InfoCar *c = g_raceInfoOwner->lapTimes->cars[i];
        if (!c)
            break;
        void *e = g_netSession.FindMemberByMac(c->m104, 1);
        if (!e && c->m76) {
            g_raceInfoOwner->cars--;
            director.SortFirstOrder(0);
            c->m76 = 0;
        }
    }
    unsigned int t = sceKernelGetSystemTimeLow();
    t -= 0x10000000;
    if (m160) {
        g_gamePacketProc.clock += 50;
        m160 = 0;
    } else {
        unsigned int d = t - D_27ece0;
        unsigned int n = d / 16666;
        if (d % 16666 >= 8334)
            n++;
        g_gamePacketProc.clock += n * 50;
    }
    D_27ece0 = t;
    if (endFrame != -1) {
        NetMember *m = g_netSession.Me();
        if (g_netSession.State()->sessionStatus == 8)
            goto finished;
        int ok = 1;
        for (int i = 0; i < 8; i++) {
            if (!m[i].present)
                continue;
            if (m[i].raceTime == -2 && m[i].finishTime == -2) {
                ok = 0;
                break;
            }
        }
        if (ok)
            m->state = 8;
        g_netSession.AnnounceMemberEntry();
        if (g_netSession.mode == 0) {
            int all = 1;
            for (int i = 0; i < 8; i++) {
                if (!m[i].present)
                    continue;
                if (m[i].state != 8) {
                    all = 0;
                    break;
                }
            }
            if (all) {
                g_netSession.State()->sessionStatus = 8;
                g_netSession.AnnounceSessionRecord();
            }
        }
    }
finished:
    int f = frameCount;
    if (f >= endFrame && g_netSession.State()->sessionStatus == 8) {
        for (int i = 0; i < 8; i++)
            ;
        r = 1;
    }
    if (f == startEventFrame)
        startEvent = 1;
    if (f == fadeOutFrame)
        fadeOut = 1;
    return r;
}

/* @implements 0x0f1474 us _ZN7RacePSP12CInfoRaceNet13RaceNetFinishEv
   WHAT IT DOES: the end of the race: outside the replay writes the ranking into the race
   result, frees the ranking checker and the object at +80, and, outside the replay, notes
   the frame the race ended on and fills the race result: the final phase, the player's
   place, each lap's time from the player's sector times (sectors 2 or 3 a lap; -1 for a lap
   not timed), each lap's time converted for display and no sector times. Then ends the
   session's race: clears the player's member's flag, marks it ended (3), tells the session
   and, when it is the host (mode 0), marks the session's state ended too and tells the members. */
void CInfoRaceNet::RaceNetFinish()
{
    if (replay == 0)
        director.WriteResult();
    director.FreeRecords();
    if (playerInput)
        _ZN17CPlayerInputProxy15FinishRecordingEv(playerInput);
    if (replay == 0) {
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
    }
    _ZN14GamePacketProc5ClearEv(&g_gamePacketProc);
    CNetSession *net = &g_netSession;
    NetMember *me = net->Me();
    NetState *st = net->State();
    me->state = 3;
    me->name[9] = 0;
    net->AnnounceMemberEntry();
    if (net->mode == 0) {
        st->sessionStatus = 3;
        net->AnnounceSessionRecord();
    }
}

/* @implements 0x0f1770 us _ZN7RacePSP12CInfoRaceNet14StepInputProxyEv
   WHAT IT DOES: passes the object at +80 on to its handler. */
void CInfoRaceNet::StepInputProxy()
{
    _ZN17CPlayerInputProxy2DoEv(playerInput);
}

/* @draft 0x0f178c us _ZN7RacePSP12CInfoRaceNet21RaceNetCountdownStateEv
   WHAT IT DOES: the countdown state: records the car and agrees the start time with the
   other consoles. The host, once every member in the session is ready, sets the start six
   seconds on, marks itself and the session ready and sends the table. A client already
   ready tells the host; otherwise it asks the host for its clock now and then and, from
   three replies, moves the race clock by the median offset and marks itself ready. Once the
   session is ready: until the start time the host repeats its table every eighth frame;
   then the race clock is moved by the time past the start (once), advances, and when the
   countdown is over the race starts (state 1, race phase 5) as in the normal circuit
   information.
   Remaining difference: the frame (retail 64 bytes, two fewer saved registers) and the
   member scan's addressing (retail steps a member pointer from member 1 with member 0's
   address precomputed); the clock sampling loop is close.
   Cycle 2026-11-16: retail rebuilds &g_netSession (lui/addiu) where needed; here it stays in s2
   and &member-scan bases in s6/s7. Tried dropping the 'net' local (g_netSession. directly): 123
   -> 196 words, 800 bytes, still 80-byte frame with s0-s7 -- reverted; the extra saved
   registers come from elsewhere (the member scan's precomputed bases, s7 = g_netSession+168). */
int CInfoRaceNet::RaceNetCountdownState()
{
    CopyCarState(0);
    if (g_netSession.State()->sessionStatus != 7) {
        m164 = 1;
        if (g_netSession.mode == 0) {
            NetMember *m = g_netSession.Me();
            int ok = 1;
            for (int i = 1; i < 8; i++) {
                if (!m[i].present)
                    continue;
                if (m[i].state != 7) {
                    ok = 0;
                    break;
                }
            }
            if (ok) {
                g_netSession.State()->startTime = g_gamePacketProc.clock + 6000;
                m->state = 7;
                g_netSession.State()->sessionStatus = 7;
                g_netSession.AnnounceSessionRecord();
            }
        } else if (g_netSession.Me()->state == 7) {
            g_netSession.AnnounceMemberState();
        } else {
            if ((D_27ece4 & 15) == 0 && g_netSession.State()->sessionStatus == 5)
                D_241804.SendTimingRequest(g_gamePacketProc.clock);
            D_27ece4++;
            for (;;) {
                int sent, host, back;
                if (D_241804.TakeTimingReply(&sent, &host, &back) == -1)
                    break;
                if (!host)
                    break;
                m148[m144++] = (int)(host + (back - sent) * 0.5f) - g_gamePacketProc.clock;
                if (m144 >= 3) {
                    qsort(m148, 3, 4, CompareInts);
                    g_gamePacketProc.clock += m148[m144 / 2];
                    g_netSession.Me()->state = 7;
                    g_netSession.AnnounceMemberState();
                    break;
                }
            }
        }
    } else {
        int clk = g_gamePacketProc.clock;
        if (clk < g_netSession.State()->startTime) {
            if (g_netSession.mode == 0) {
                if ((++D_27ece8 & 7) == 0)
                    g_netSession.BroadcastSessionRecord();
            }
        } else {
            if (m164) {
                g_raceInfoOwner->clock += clk - g_netSession.State()->startTime;
                m164 = 0;
            }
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
        }
    }
    g_raceInfoOwner->playerFinishKind = car->finishKind;
    return 0;
}

/* @implements 0x0f1aa0 us _ZN7RacePSP12CInfoRaceNet16RaceNetRaceStateEv
   WHAT IT DOES: the race state: steps the race; when the laps are done goes to the finish
   (state 5, phase 3) for two seconds; advances the race clock. */
int CInfoRaceNet::RaceNetRaceState()
{
    if (replay == 0)
        raceRunning = 1;
    RaceNetEarlyLapsStep();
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

/* @implements 0x0f1b34 us _ZN7RacePSP12CInfoRaceNet20RaceNetFinalLapStateEv
   WHAT IT DOES: the final lap state: as the race state through the other step, unless the
   car's finish is of kind 2; then goes to state 4. */
int CInfoRaceNet::RaceNetFinalLapState()
{
    if (replay == 0)
        raceRunning = 1;
    RaceNetFinalLapsStep();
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

/* @draft 0x0f1bd8 us _ZN7RacePSP12CInfoRaceNet18RaceNetResultStateEv
   WHAT IT DOES: the result state: when the player's member has no finishing time yet, gives
   it the race and finishing times and the time converted with the session's lap length,
   and tells the session; then steps the session and the ranking checker, records the
   checker's shot and the car, advances the race clock and, outside the replay, schedules
   the end once the music allows (or after eight seconds).
   Remaining difference: allocation around the checker's shot, as in the normal circuit
   information's result state: retail computes the checker's address late into s0 and loads
   g_raceInfoOwner into the same register in the call's slot; here the address gets its own saved
   register. The control flow and the stores match.
   Cycle 2026-11-16 (diff + sched order): the root is the order of two insns before the
   _ZN9Component13CCheckRanking12GetPlayerCarEv call. Retail: a0 = &director, then the g_raceInfoOwner load (dbr puts it in the jal
   slot), so &director dies before the pointer is born and both share s0. Here the pointer
   load comes first (expand_assignment expands the LHS before the inlined wrapper's body,
   whose parameter copy carries the a0 move), so they overlap. Same order on 0x0f1f78 and on
   the normal circuit's 0x03f5b8. A non-inline direct call is not the answer (a CALL_EXPR
   rhs is expanded before the LHS, putting the load after the call). No change tried. */
int CInfoRaceNet::RaceNetResultState()
{
    NetMember *me = g_netSession.Me();
    if (me->raceTime == -2 && me->finishTime == -2) {
        RaceInfo *ri = g_raceInfo;
        me->raceTime = ri->raceTime;
        me->finishTime = ri->finishTime;
        me->convertedTime = g_courseAreas.ringLength * ri->lap + ri->lapPosition;
        g_netSession.AnnounceMemberEntry();
    }
    g_netSession.AnnounceMemberEntry();
    director.UpdateTimeAttack();
    g_raceInfoOwner->cameraShot = director.GetPlayerCar();
    g_raceInfoOwner->playerFinishKind = car->finishKind;
    CopyCarState(0);
    g_raceInfoOwner->clock += 50;
    lapKind = 0;
    if (replay == 0 && endFrame < 0) {
        if (f_094254(g_radioInterface) == 1) {
            endFrame = frameCount + 120;
            fadeOutFrame = frameCount + 60;
        } else if (finishFrame + 480 < frameCount) {
            endFrame = frameCount + 120;
            fadeOutFrame = frameCount + 60;
        }
    }
    return 0;
}

/* @implements 0x0f1d44 us _ZN7RacePSP12CInfoRaceNet26RaceNetFinishAfterFinalLapEv
   WHAT IT DOES: the finish state after the final lap step: marks the player's member retired
   when it has no finishing time yet, steps the session and, when its two seconds are up
   (and the finish is not of kind 2), goes to the result (state 6, phase 4) and schedules the
   end. */
int CInfoRaceNet::RaceNetFinishAfterFinalLap()
{
    NetMember *me = g_netSession.Me();
    if (me->raceTime == -2 && me->finishTime == -2) {
        me->raceTime = -1;
        me->finishTime = -1;
        me->convertedTime = g_raceInfo->lap * g_courseAreas.ringLength + g_raceInfo->lapPosition;
        g_netSession.AnnounceMemberEntry();
    }
    g_netSession.AnnounceMemberEntry();
    RaceNetFinalLapsStep();
    if (--finishWait <= 0 && lapKind != 2) {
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

/* @implements 0x0f1e64 us _ZN7RacePSP12CInfoRaceNet22RaceNetFinishAfterRaceEv
   WHAT IT DOES: the same finish state after the race step, the retired member's converted
   time being one lap short. */
int CInfoRaceNet::RaceNetFinishAfterRace()
{
    NetMember *me = g_netSession.Me();
    if (me->raceTime == -2 && me->finishTime == -2) {
        me->raceTime = -1;
        me->finishTime = -1;
        me->convertedTime = -g_courseAreas.ringLength + g_raceInfo->lapPosition;
        g_netSession.AnnounceMemberEntry();
    }
    g_netSession.AnnounceMemberEntry();
    RaceNetEarlyLapsStep();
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

/* @draft 0x0f1f78 us _ZN7RacePSP12CInfoRaceNet18RaceNetReplayStateEv
   WHAT IT DOES: the replay state: records the ranking checker's shot and the car.
   Remaining difference: the saved registers of g_raceInfoOwner's high part and of the loaded record
   pointer are swapped (retail s1/s2), and retail loads the pointer in the call's slot (the
   same residue as the normal circuit information's replay state).
   Cycle 2026-11-16 (lreg): local-alloc orders by priority log2(refs)*refs/span: the record
   pointer (pseudo 183, 2 refs over 6 insns) outranks g_raceInfoOwner's high part (185, 3 refs over
   22), so it takes s1. Retail's order needs the pointer live over more than ~15 insns, i.e.
   sched1 loading it earlier or its store later. No source change found that implies that;
   none tried. (tools/fn.py --rtl misses this section: the bare tag name is matched without
   the class prefix.) */
int CInfoRaceNet::RaceNetReplayState()
{
    g_raceInfoOwner->cameraShot = director.GetPlayerCar();
    g_raceInfoOwner->playerFinishKind = car->finishKind;
    CopyCarState(0);
    return 0;
}

/* @draft 0x0f1fdc us _ZN7RacePSP12CInfoRaceNet20RaceNetFinalLapsStepEv
   WHAT IT DOES: the race step of the final laps: records the car, steps the ranking, then asks
   the car's position tracker how far it is from the line. A car that reaches a new lap is
   noted (kind 1, or 2 when it is the race's last). Kind 1 closes the lap: its time, the
   player's lap and sector table, and the lap clock restarts. Kind 2 finishes the race: the
   lap, race and finishing times, the finish phase (state 3), outside the replay the end
   schedule, the last sector time and the ranking's finish. Otherwise kind 0 times the
   player's sector ends. Then the best lap, the ranking sort, the player's place and the
   ranking's shot, every other car's sector and lap times, and the race clock (held at five
   minutes while the ranking says so). As the time attack information's (0x0f013c).
   Remaining difference: two words, the same as the time attack information's: retail keeps
   the sector end step's tracker result in a3 (the register of the race time it was computed
   from); here it shares t0 with the first tracker result. A separate local gives a1 (it is
   allocated before the laps pointer); reusing the race time's variable for the result makes
   it one multi-block pseudo that conflicts with a0..a3 and gets t1. */
void CInfoRaceNet::RaceNetFinalLapsStep()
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
    switch (lapKind) {
    case 0: {
        float at2 = end;
        int clk2 = ri->raceTime;
        int ph2 = clk2 / 3;
        ph2 = clk2 - ph2 * 3;
        r = CrossingStep(car->tracker, &at2, 50, 3, ph2);
        if (r >= -2 && car->lapsDone == lap) {
            RaceInfo *q = g_raceInfoOwner;
            RaceLaps *l2 = q->lapTimes;
            if (sec != l2->sectorCount - 1) {
                l2->sectorTimes[lap][sec] = q->clock + r;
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
                if (f_094254(g_radioInterface) == 1) {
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
    g_raceInfoOwner->cameraShot = director.GetPlayerCar();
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
        int r3 = CrossingStep(c->tracker, &at3, 50, 3, ph3);
        if (r3 < -2)
            continue;
        RaceLaps *l3 = g_raceInfoOwner->lapTimes;
        if (l3->cars[i]->lapsDone < lp)
            continue;
        l3->carSectorTimes[i][lp][sec] = g_raceInfoOwner->clock + r3;
        if (++l3->carSector[i] == l3->sectorCount) {
            l3->carSector[i] = 0;
            l3->carLap[i]++;
        }
    }
    if (director.Holding() && lapKind != 2 && g_raceInfoOwner->timeLeft > 30050)
        g_raceInfoOwner->timeLeft = 30000;
    else
        g_raceInfoOwner->timeLeft -= 50;
}

/* @implements 0x0f24ec us _ZN7RacePSP12CInfoRaceNet20RaceNetEarlyLapsStepEv
   WHAT IT DOES: the race step before the final laps: records the car, steps the ranking and,
   once the car has crossed the line onto its first lap, starts the lap clock and the race
   time, notes the first lap's start and goes to the race state (state 2, phase 1). Then the
   ranking sort, the player's place and the ranking's shot, every other car's sector and lap
   times, and the race clock (held at five minutes while the ranking says so). As the time
   attack information's (0x0f0638). */
void CInfoRaceNet::RaceNetEarlyLapsStep()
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
    g_raceInfoOwner->cameraShot = director.GetPlayerCar();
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
    if (director.Holding() && lapKind != 2 && g_raceInfoOwner->timeLeft > 30050)
        g_raceInfoOwner->timeLeft = 30000;
    else
        g_raceInfoOwner->timeLeft -= 50;
}
