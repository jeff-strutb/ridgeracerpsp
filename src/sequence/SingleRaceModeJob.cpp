/* The single race mode job (retail 0x008838 to 0x00d46c): the game mode that runs a race
   against the computer cars, time trials and the race menus around them. Like every mode job
   it is a state machine: a table of member functions, one per state, a queue of state events
   and a small script interpreter (in the base class) that decides the next state. Its base
   classes define their virtual functions inline here, so the constructors also set up the base
   classes' vtables on the way; Begin is the class's key function, which makes this file emit
   the vtables, the inline virtual functions and the destructors (0x00d374 to 0x00d46c). */

#include <string.h>

struct CSequence;
struct CSequence;
struct CSequence;
struct CSequence;
void RunSequenceUntilIdle(CSequence *);
int IsSequenceBusy(CSequence *);
void StartSequence(CSequence *, int);
void ResetSequence(CSequence *);

struct CSequence;
struct MemoryStick;
struct MemoryStick;
struct MemoryStick;
struct MemoryStick;
struct MemoryStick;
struct ScreenMgr;
struct ScreenMgr;
struct ScreenMgr;
int GetLanguage();
int FindNamedData(CSequence *, const char *);
int Succeeded(MemoryStick *);
void StartSave(MemoryStick *, int);
int StepSave(MemoryStick *);
void StartVerify(MemoryStick *);
int StepVerify(MemoryStick *);
void UpdateScreens(ScreenMgr *);
void ShowLoadingScreen(ScreenMgr *);
void RestartLoadingScreen(ScreenMgr *);
void OpenErrorDialog(void *, int);
void OpenMessageDialog(void *, int);
int StepDialog(void *);

class CPackage {
public:
    int FindFile(const char *name);
};

namespace DB {
class CDataBase {
public:
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int add, int *names, unsigned int n);
    int Find(const char *name, int *names, unsigned int n);
};
}

extern "C" {
int GetRulesResult(void);
int StepRaceRulesAndEffects(void);
void AbandonRace(void);
void HandSetupToRules(void);
void EndRaceKeepResults(void);
void EndRace(void);
void BuildRaceSetup(void);
void BuildWirelessRaceSetup(void);
void MarkSetupFromReplay(void);
void StartRaceRules(void);
int IsGhostMode(void);
int IsRaceRunning(void);
int TakeStartEvent(void);


void BgmStopAndClear(char *);
void BgmStartGame(char *, int);
int BgmStartReplay(char *);
int BgmFadeOutGame(char *);
void BgmFadeOutReplay(char *);
int BgmPauseMusic(char *);
int BgmResumeMusic(char *);
int StreamBaseStop(char *);
}

extern char g_sequence[];
extern char g_bgm[];
extern int g_selectedCourse;
extern int g_bgmMenuNo;
extern bool g_carPreviewLoading;
extern int g_carPreviewRequest;
extern int g_carPreviewLoadingCar;
extern bool g_carPreviewActive;
extern bool g_coursePreviewActive;
extern int g_coursePreviewRequest;
extern int g_coursePreviewLoadingCourse;

/* The pad, as far as this file uses it. */
namespace Controller {
class CCustomController {
public:
    int PressedCircleOrCross();
    int Trig(int mask) { return trig & mask; }
    int m0[4];
    int trig;
};
}
extern Controller::CCustomController g_pad[1];

namespace System {
class CGameModeJob {
public:
    void RequestMode(int mode);
    unsigned int Rand()
    {
        seed = seed * 0x19660d + 0x3c6ef35f;
        return seed;
    }
    void *vt;
    int mode;
    int nextMode;
    void *job;
    unsigned int seed;
};
}
extern System::CGameModeJob g_gameModeJob;

/* The main loop job, as far as this file reads it. */
struct MainLoopJobView {
    char m0[11];
    bool pauseMenuOpen;
    bool paused;
};
extern MainLoopJobView *g_mainLoopJob;

/* The front end's screen manager. Its first member is the current screen layer, a polymorphic
   object that is given settings (v2) and asked for them (v3). */
struct LayerSub {
    void *p;
    void SwgMovieStep();
};
class CLayer {
public:
    virtual void v0();
    virtual void v1();
    virtual void v2(void *msg, int arg);
    virtual void v3(void *msg, int arg);
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual int v10(int what);
    void Restart()
    {
        restartRequested = 1;
        LayerSub *t = &movie;
        void *q = t->p;
        if (q)
            t->SwgMovieStep();
    }
    LayerSub movie;
    char m8[453 - 8];
    unsigned char restartRequested;
};
struct ScreenMgr {
    CLayer *layer;
    int m4[3];
    int phase;
    int request;
    int result;
    bool Ready() { return phase == 4; }
};
extern ScreenMgr g_screenManager;
extern "C" {
}

/* The memory stick state. */
struct MemoryStick {
    int result;
    bool noStick;
    bool full;
    bool missing;
    bool broken;
    int m8[3];
    char *replayData;
    int replaySize;
    char *replayText;
    int loadedSize;
};
extern MemoryStick g_memoryStick;
extern "C" {
int MemoryStickStepReplaySave(MemoryStick *);
int MemoryStickStepGhostSave(MemoryStick *);
int MemoryStickStepGhostLoad(MemoryStick *);
void MemoryStickStartFreeSpaceQuery(MemoryStick *);
int MemoryStickStepFreeSpaceQuery(MemoryStick *);
}

/* The wireless link. */
struct Link {
    int m0;
};
extern Link g_msgDialog;
extern "C" {
}

/* The debug log; its print is compiled out. */
struct CLog {
    void Printf(int level, const char *fmt, ...) {}
};
extern CLog g_logBuffer;

extern "C" {
int SaveRaceSetupAndGhosts(char *buf, int *out, int *size);
char *LoadReplayIntoSecondPlayer(char *ghost, int arg);
void ClearSecondCarAndGhosts(void);
int HasUnsavedChanges(void);
int WasStickInserted(void);
}
extern char *g_ghostBuffer;

/* A table of the game database: records found by index or by name. */
struct CTable;
struct CTable {
    char *Field(const char *f, char *rec) { return ((DB::CDataBase *)this)->Get(f, rec, 0, 0); }
    int m0;
    int m4;
    int count;
    int m12[3];
    int index; /* the address of the row names' offsets, kept as a plain word */
    int m28[2];
    char *base;
};
extern CTable g_carDataBase;
extern CTable g_courseDataBase;
extern CTable g_raceDataBase;
extern unsigned char g_cellCopy[];
extern const int s_cellSize[];
extern const int s_cellSizeByte; /* s_cellSize[1] */
extern "C" {
void *memcpy(void *, const void *, unsigned int);
extern "C" char *_ZN2DB9CDataBase6LookupEPKciPij(CTable *t, char *name, int i, int *index, int count);
void MemoryStickStartGhostLoad(MemoryStick *, int);
}

/* A record found in a database table. */
struct Row {
    char *rec;
    int m4[3];
};

/* Finds the record of the table whose SelectNum field is the given number (the record after
   the last when none is). */
#define FIND_SELECT(out, table, num)                                                   \
    do {                                                                               \
        int key_ = (num);                                                              \
        Row *o_ = (out);                                                               \
        FIND_SELECT_ROW(o_, table, key_);                                              \
    } while (0)

/* The same with the place for the record taken before the number is read. */
#define FIND_SELECT_INTO(out, table, num)                                              \
    do {                                                                               \
        Row *o_ = (out);                                                               \
        int key_ = (num);                                                              \
        FIND_SELECT_ROW(o_, table, key_);                                              \
    } while (0)

/* The search of both. */
#define FIND_SELECT_ROW(o_, table, key_)                                               \
    do {                                                                               \
        int i_;                                                                        \
        for (i_ = 0; i_ < (table).count; i_++) {                                       \
            char *f_ = ((DB::CDataBase *)&(table))->Get("SelectNum", 0, 0, i_);                      \
            memcpy(g_cellCopy, f_, s_cellSize[1]);                                         \
            if (key_ == g_cellCopy[0])                                                   \
                break;                                                                 \
        }                                                                              \
        char *r_ = _ZN2DB9CDataBase6LookupEPKciPij(&(table), 0, i_, (int *)(table).index, (table).count);            \
        if (r_)                                                                        \
            o_->rec = _ZN2DB9CDataBase6LookupEPKciPij(&(table), r_, 0, (int *)(table).index, (table).count);         \
        else                                                                           \
            o_->rec = 0;                                                               \
    } while (0)
extern int g_autoSave;
extern unsigned char g_gameSaved;

extern "C" {
extern "C" void _ZN6Select15COptionMenuDataC1Ev(void *);
extern "C" void _ZN6Select15COptionMenuDataD1Ev(void *);
extern "C" void _ZN6Select15CCarObjMenuDataC1Ev(void *);
extern "C" void _ZN6Select15CCarObjMenuData4InitEv(void *);
extern "C" void _ZN6Select15CCarObjMenuDataD1Ev(void *);
extern "C" void _ZN6Select18CCarGetObjMenuDataC1Ev(void *);
extern "C" void _ZN6Select18CCarGetObjMenuData4InitEv(void *);
extern "C" void _ZN6Select18CCarGetObjMenuDataD1Ev(void *);
extern "C" void _ZN6Select13CMainMenuDataC1Ev(void *);
extern "C" void _ZN6Select13CMainMenuDataD1Ev(void *);
extern "C" void _ZN6Select15CResultMenuDataC1Ev(void *);
extern "C" void _ZN6Select15CResultMenuDataD1Ev(void *);
extern "C" void _ZN6Select15CResultMenuData4InitEv(void *);
extern "C" void _ZN6Select15CRaceResultDataC1Ev(void *);
extern "C" void _ZN6Select15CRaceResultData4InitEv(void *);
extern "C" void _ZN6Select15CRaceResultDataD1Ev(void *);
}

/* The race setup the front end edits (built and destroyed by the front end code). Its course
   flag table is read 28 bytes long although the next table starts two bytes earlier. */
struct Settings {
    Settings() { _ZN6Select13CMainMenuDataC1Ev(this); }
    ~Settings() { _ZN6Select13CMainMenuDataD1Ev(this); }
    void *vt;
    int m4;
    int mode;
    int car;
    int course;
    int carColor;
    int tour;
    int race;
    int customCourse[24];
    int customCourseCount;
    int customTourMinutes;
    unsigned char tourFinishShown[48];
    unsigned char carUnlockShown[60];
    unsigned char courseUnlockShown[26];
    unsigned char distancePrizeShown[10];
    int m280;
    int bgmMenuNo;
    bool query12Answered;
    bool m289;
    bool showGhost;
    unsigned char nitroEndless;
    char p292[304 - 292];
};

/* The race settings shared with the race itself. */
struct Tri {
    int v[3];
};
struct RaceSettings {
    int m0[5];
    int rallyXBonus;
    int courseRecord[336];
    int lapRecord[336];
    Tri courseRecordSectors[3][336];
    int setOnNewGame14808;
    unsigned int m14812;
    int tourChoice[2];
    int singleRaceChoice[3];
    int timeAttackChoice[3];
    int m14848[3];
    int tourNumber;
    int tourRace;
    int customTourMinutes;
    int tourFinishShown[48];
    int carUnlockShown[60];
    int courseUnlockShown[28];
    int distancePrizeShown[10];
    int bgmMenuNos[4];
    int query12Answered;
    int gameCompleted;
    int showGhost;
    int tourProgress[48];
    int bonusUnlocked;
    int distanceDriven;
    int m15684;
    int m15688;
    int m15692;
    int m15696;
    int m15700;
    int m15704;
    int titleMenuFlag;
    int setOnNewGame15712;
    unsigned char name[8];
    int m15724;
    int useMiles;
};
extern RaceSettings g_gameSaveData;

/* The machine and display settings exchanged with the front end; it holds one value per
   car from +84. */
struct Options {
    Options() { _ZN6Select15COptionMenuDataC1Ev(this); }
    ~Options() { _ZN6Select15COptionMenuDataD1Ev(this); }
    char p0[84];
    int bodyColour[63];
};

/* The models of the car the player has picked, shown on the car select screen. */
struct CarModels {
    CarModels() { _ZN6Select15CCarObjMenuDataC1Ev(this); }
    ~CarModels() { _ZN6Select15CCarObjMenuDataD1Ev(this); }
    void Reset() { _ZN6Select15CCarObjMenuData4InitEv(this); }
    void *vt;
    int m4;
    int mdl;
    int clut;
    int tex;
    int m20;
    int ref;
    int m28;
};

/* The models and data of the course the player has picked, shown on the course select
   screen. */
struct CourseModels {
    CourseModels() { _ZN6Select18CCarGetObjMenuDataC1Ev(this); }
    ~CourseModels() { _ZN6Select18CCarGetObjMenuDataD1Ev(this); }
    void Reset() { _ZN6Select18CCarGetObjMenuData4InitEv(this); }
    void *vt;
    int m4;
    int mdl;
    char p12[28 - 12];
    int clut;
    char p32[48 - 32];
    int tex;
    char p52[68 - 52];
    int model;
    char p72[88 - 72];
    int texVram;
    char p92[108 - 92];
    int texMem;
    char p112[128 - 112];
    int mapClip;
    char p132[148 - 132];
    int event;
    char p152[168 - 152];
    int mapEnvC;
    char p172[188 - 172];
    int mapEnvD;
    char p192[208 - 192];
    int motion;
    char p212[228 - 212];
    int roadArea;
    char p232[248 - 232];
    int danmen;
    char p252[288 - 252];
    int carMotion;
    char p292[308 - 292];
    int cameraMotion;
    char p312[336 - 312];
};

/* A request to the screen manager to open a screen (built and destroyed by the screen
   code). */
struct ScreenReq {
    ScreenReq() { _ZN6Select15CResultMenuDataC1Ev(this); }
    ~ScreenReq() { _ZN6Select15CResultMenuDataD1Ev(this); }
    void Reset() { _ZN6Select15CResultMenuData4InitEv(this); }
    int m0[2];
    bool m8;
    unsigned int mode;
    unsigned char useMiles;
    bool finished;
    bool ghostSavable;
    int m20[3];
};
/* The result of the race just run: the finishing times by position, the player's lap times,
   the player's position, the best lap times and the course records. */
struct RaceResult {
    char p0[120];
    int time[14];
    float lap[3];
    int me;
    int best[3];
    Tri rec[3];
};
extern RaceResult g_raceResult;
extern unsigned char g_newGhostResult;
extern char g_ghostSaveText[];
extern const char *g_ghostSaveTitleFormat[];
extern const char *g_ghostSaveClassFormat[];

/* The result screen's message: the player's place, car and times, the course records and
   whether a record was set. */
struct ResultMsg {
    ResultMsg() { _ZN6Select15CRaceResultDataC1Ev(this); }
    ~ResultMsg() { _ZN6Select15CRaceResultDataD1Ev(this); }
    void Reset() { _ZN6Select15CRaceResultData4InitEv(this); }
    void *vt;
    int m4;
    int place;
    int car;
    int color;
    int tour;
    int race;
    int time;
    int laps[6];
    unsigned int avg;
    unsigned int lapMs[6];
    unsigned int record;
    int bestLap;
    bool newRecord;
    bool text;
    char p94[112 - 94];
    int tourOutcome;
    int customTourMinutes;
    int customTourRaces;
    int m124;
};

/* What the race needs to start: the chosen event, random seeds, the course's records, the
   cars and the options. Separate globals (each field is addressed on its own in retail). */
extern int g_chosenMusicMenu; /* the chosen event */
extern unsigned int g_chosenSeed; /* the first random seed */
extern unsigned int g_chosenRivalSeed; /* the second random seed */
extern int g_chosenRecordTime; /* the course record */
extern int g_chosenRecordLapTime; /* the course lap record */
extern Tri g_chosenRecordSplits[3]; /* three more course values */
extern int g_chosenPlayers; /* set to 1 when a race is set up */
extern int g_chosenCar[2]; /* the two cars */
extern int g_chosenCarColour[2]; /* their colours */
extern int g_chosenCarOption[2]; /* their options */
extern int g_chosenUseMiles; /* the race settings value */
extern int g_chosenEmblem[2];
extern int g_chosenMenuAnswer109;
extern int g_chosenCustomTourMinutes;
extern int g_chosenCustomTourRace;

/* A pair of values; only the first is used here. */
struct Param {
    int a;
    int b;
};
extern Param g_sequenceRaceRow;

/* A record of a lookup returned by value. */
struct Rec {
    char *rec;
    int m4;
};

/* The record of the course the player chose. */
inline Rec ChosenCourse(Param sel)
{
    Rec r;
    char *n = g_raceDataBase.Field("CourseNumber", (char *)sel.a);
    if (n)
        r.rec = _ZN2DB9CDataBase6LookupEPKciPij(&g_courseDataBase, n, 0, (int *)g_courseDataBase.index, g_courseDataBase.count);
    else
        r.rec = 0;
    return r;
}

extern "C" {
extern "C" void _ZN9CSequence8SetRivalEi4Pair(char *seq, int i, Row *p);
extern "C" void _ZN9CSequence17SetSequenceNumberEi(char *seq, int n);
void _ZN9CSequence11ClearRivalsEv(char *seq);
extern "C" void _ZN9CSequence12RequestResetEv(char *seq);
struct Elem280;
extern "C" Elem280 *_ZN9CSequence15FindScenePlayerEPKc(char *seq, const char *name);
void SelectTourRace(int a, int b);
void SelectSingleRace(int a, int b);
void SelectTimeAttack(int a);
int IsReverseCourse(void);
int IsNewGhost(void);
void MemoryStickStartReplaySave(MemoryStick *);
void MemoryStickStartGhostSave(MemoryStick *, int slot);
int sprintf(char *, const char *, ...);
extern "C" {
void _ZN9ScreenMgr13SetResultMenuERK14ResultMenuData(ScreenMgr *, ScreenReq *);
void _ZN9ScreenMgr13SetRaceResultERK14RaceResultData(ScreenMgr *, ResultMsg *);
void _ZN9ScreenMgr11RequestMenuEi(ScreenMgr *, int);
}
}

/* The chosen sequence is of kind 2 (it waits for something to load before the race). */
inline int LoadingSequence(const Param &sel)
{
    char *f = g_raceDataBase.Field("SequenceNumber", (char *)sel.a);
    memcpy(g_cellCopy, f, s_cellSize[1]);
    return g_cellCopy[0] == 2;
}

/* The cell last read is the given kind. */
inline int CellIs(int kind)
{
    return g_cellCopy[0] == kind;
}

/* The chosen sequence is of the given kind (the cell size already read). */
inline int SequenceIs(const Param &sel, int kind, int size)
{
    char *f = g_raceDataBase.Field("SequenceNumber", (char *)sel.a);
    memcpy(g_cellCopy, f, size);
    return g_cellCopy[0] == kind;
}

/* The place is good enough to qualify in the chosen race. */
inline int Qualifies(const Param &sel, const int &place, int size)
{
    char *f = g_raceDataBase.Field("QualifyPos", (char *)sel.a);
    memcpy(g_cellCopy, f, size);
    return g_cellCopy[0] >= place;
}

/* What qualifying in the chosen race of a tour opens. */
inline int TourExtra(const Param &sel, int size)
{
    char *f = g_raceDataBase.Field("TourExtra", (char *)sel.a);
    memcpy(g_cellCopy, f, size);
    return g_cellCopy[0];
}

/* The course's index in the course table. The table is reached through a pointer: its fields
   are then read after the row's copy is stored, as retail does. */
inline int CourseIndex(Rec c)
{
    CTable *t = &g_courseDataBase;
    return ((DB::CDataBase *)t)->Find(c.rec, (int *)t->index, t->count);
}

/* The race mode the main menu selected, and this job's script. */
extern int g_selectedMode;
extern short g_singleRaceScriptTable[];
extern unsigned char g_singleRaceScriptCode[];

namespace Ng {
class CJob {
public:
    virtual void Begin() {}
    virtual int Step() { return 0; }
    virtual void End() {}
};
}

namespace Sequence {
/* A queue of sixteen state events, read at head and written at tail. */
class CStateQueue {
public:
    CStateQueue() { head = tail = 0; }
    void push(int v)
    {
        buf[tail++] = v;
        tail &= 15;
    }
    int pop()
    {
        if (tail == head)
            return -1;
        int v = buf[head++];
        head &= 15;
        return v;
    }
    int buf[16];
    int head;
    int tail;
};

/* The base of every mode job: the script interpreter's stack and program counter, the script
   (an index of entry points per state and the byte code), the current state and the event
   queue. */
class CModeJob : public Ng::CJob {
public:
    virtual void f_3(int) {}
    virtual void f_4() {}
    int DeliverEvent(int state, int event);

    int sp;
    int pc;
    int stack[10];
    short *table;
    unsigned char *code;
    bool entered;
    int state;
    int frames;
    CStateQueue queue;
};

class CSingleRaceModeJob : public CModeJob {
public:
    typedef void (CSingleRaceModeJob::*State)();

    CSingleRaceModeJob();
    virtual ~CSingleRaceModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void f_3(int i) { (this->*states[i])(); }
    virtual void f_4() { queue.push(3); }

    void StoreRaceSetup();
    void TakeFrontEndSetup();
    void SingleRaceState0Idle();
    void SingleRaceState1Advance();
    void SingleRaceState3ClearSaveStatus();
    void SingleRaceState4SetupScreens();
    void SingleRaceState5Idle();
    void SingleRaceState6WaitFrontEnd();
    void SingleRaceState2ReturnToMainMenu();
    void SingleRaceState9MenuScreen();
    void SingleRaceState10ScreenAndMusic();
    void SingleRaceState11StartRaceScene();
    void SingleRaceState12RaceRunning();
    void SingleRaceState13Idle();
    void SingleRaceState14PauseMenu();
    void SingleRaceState15Idle();
    void SingleRaceState16Replay();
    void SingleRaceState17LeaveRaceScene();
    void SingleRaceState18BranchFinished();
    void SingleRaceState19StartResultScreen();
    void SingleRaceState20StartReplayScene();
    void SingleRaceState21ReplayRunning();
    void SingleRaceState22CloseRaceScene();
    void SingleRaceState23LeaveRaceSceneStopMusic();
    void SingleRaceState24Result();
    void SingleRaceState25BuildRaceData();
    void SingleRaceState26Idle();
    void SingleRaceState27ResultMenu();
    void SingleRaceState28Idle();
    void SingleRaceState29SaveGhostStart();
    void SingleRaceState30SaveGhostDone();
    void SingleRaceState31Idle();
    void SingleRaceState32SaveGhostSlotStart();
    void SingleRaceState33SaveGhostSlotDone();
    void SingleRaceState34Idle();
    void SingleRaceState7ReadGhostStart();
    void SingleRaceState8ReadGhostDone();
    void SingleRaceState35StickOpStart();
    void SingleRaceState36StickOpDone();
    void SingleRaceState37Idle();
    void SingleRaceState38StickOpBegin();
    void SingleRaceState39StickOpResult();
    void SingleRaceState40Idle();
    void SingleRaceState41SaveStart();
    void SingleRaceState42SaveDone();
    void SingleRaceState43Idle();
    void SingleRaceState44AutosaveDecision();
    void SingleRaceState45SecondSaveStart();
    void SingleRaceState46SecondSaveDone();
    void SingleRaceState47Idle();
    void SingleRaceState48LinkStart();
    void SingleRaceState49LinkDone();
    void SingleRaceState50Idle();
    void SingleRaceState51SecondLinkStart();
    void SingleRaceState52SecondLinkDone();
    void SingleRaceState53Idle();

    State states[54];
    unsigned char menuRequested;
    int recordTime[336];
    int recordLapTime[336];
    Tri recordSplits[3][336];
    int selectedCar;
    int carColour;
    int selectedCourse;
    int tour;
    int tourRace;
    int tourCourses[24];
    int tourRaces;
    int customTourMinutes;
    int tourFinishShown[48];
    unsigned char carUnlockShown[60];
    unsigned char courseUnlockShown[28];
    unsigned char distancePrizeShown[10];
    int bgmMenuNo;
    bool query12Answered;
    bool gameCompleted;
    bool showGhost;
    int nitroEndless;
    int tourProgress[48];
    bool bonusUnlocked;
    int distanceDriven;
    int useMiles;
    int m15996;
    unsigned char *playerName;
    bool customTour;
    bool customTourDone;
    int randomA;
    int randomB;
    char *ghostSaveBuffer;
    int ghostSaveSize;
    int ghostSaveFirstEnd;
};
}

/* @implements 0x008838 us _ZN8Sequence18CSingleRaceModeJobC2Ev
   WHAT IT DOES: Constructs the single race mode job: an empty event queue, the table of state
   handlers and the job's script. */
/* @implements 0x008e04 us _ZN8Sequence18CSingleRaceModeJobC1Ev
   WHAT IT DOES: The same constructor, for a complete object. */
Sequence::CSingleRaceModeJob::CSingleRaceModeJob()
{
    states[0] = &CSingleRaceModeJob::SingleRaceState0Idle;
    states[1] = &CSingleRaceModeJob::SingleRaceState1Advance;
    states[2] = &CSingleRaceModeJob::SingleRaceState2ReturnToMainMenu;
    states[3] = &CSingleRaceModeJob::SingleRaceState3ClearSaveStatus;
    states[4] = &CSingleRaceModeJob::SingleRaceState4SetupScreens;
    states[5] = &CSingleRaceModeJob::SingleRaceState5Idle;
    states[6] = &CSingleRaceModeJob::SingleRaceState6WaitFrontEnd;
    states[7] = &CSingleRaceModeJob::SingleRaceState7ReadGhostStart;
    states[8] = &CSingleRaceModeJob::SingleRaceState8ReadGhostDone;
    states[9] = &CSingleRaceModeJob::SingleRaceState9MenuScreen;
    states[10] = &CSingleRaceModeJob::SingleRaceState10ScreenAndMusic;
    states[11] = &CSingleRaceModeJob::SingleRaceState11StartRaceScene;
    states[12] = &CSingleRaceModeJob::SingleRaceState12RaceRunning;
    states[13] = &CSingleRaceModeJob::SingleRaceState13Idle;
    states[14] = &CSingleRaceModeJob::SingleRaceState14PauseMenu;
    states[15] = &CSingleRaceModeJob::SingleRaceState15Idle;
    states[16] = &CSingleRaceModeJob::SingleRaceState16Replay;
    states[17] = &CSingleRaceModeJob::SingleRaceState17LeaveRaceScene;
    states[18] = &CSingleRaceModeJob::SingleRaceState18BranchFinished;
    states[19] = &CSingleRaceModeJob::SingleRaceState19StartResultScreen;
    states[20] = &CSingleRaceModeJob::SingleRaceState20StartReplayScene;
    states[21] = &CSingleRaceModeJob::SingleRaceState21ReplayRunning;
    states[22] = &CSingleRaceModeJob::SingleRaceState22CloseRaceScene;
    states[23] = &CSingleRaceModeJob::SingleRaceState23LeaveRaceSceneStopMusic;
    states[24] = &CSingleRaceModeJob::SingleRaceState24Result;
    states[25] = &CSingleRaceModeJob::SingleRaceState25BuildRaceData;
    states[26] = &CSingleRaceModeJob::SingleRaceState26Idle;
    states[27] = &CSingleRaceModeJob::SingleRaceState27ResultMenu;
    states[28] = &CSingleRaceModeJob::SingleRaceState28Idle;
    states[29] = &CSingleRaceModeJob::SingleRaceState29SaveGhostStart;
    states[30] = &CSingleRaceModeJob::SingleRaceState30SaveGhostDone;
    states[31] = &CSingleRaceModeJob::SingleRaceState31Idle;
    states[32] = &CSingleRaceModeJob::SingleRaceState32SaveGhostSlotStart;
    states[33] = &CSingleRaceModeJob::SingleRaceState33SaveGhostSlotDone;
    states[34] = &CSingleRaceModeJob::SingleRaceState34Idle;
    states[35] = &CSingleRaceModeJob::SingleRaceState35StickOpStart;
    states[36] = &CSingleRaceModeJob::SingleRaceState36StickOpDone;
    states[37] = &CSingleRaceModeJob::SingleRaceState37Idle;
    states[38] = &CSingleRaceModeJob::SingleRaceState38StickOpBegin;
    states[39] = &CSingleRaceModeJob::SingleRaceState39StickOpResult;
    states[40] = &CSingleRaceModeJob::SingleRaceState40Idle;
    states[41] = &CSingleRaceModeJob::SingleRaceState41SaveStart;
    states[42] = &CSingleRaceModeJob::SingleRaceState42SaveDone;
    states[43] = &CSingleRaceModeJob::SingleRaceState43Idle;
    states[44] = &CSingleRaceModeJob::SingleRaceState44AutosaveDecision;
    states[45] = &CSingleRaceModeJob::SingleRaceState45SecondSaveStart;
    states[46] = &CSingleRaceModeJob::SingleRaceState46SecondSaveDone;
    states[47] = &CSingleRaceModeJob::SingleRaceState47Idle;
    states[48] = &CSingleRaceModeJob::SingleRaceState48LinkStart;
    states[49] = &CSingleRaceModeJob::SingleRaceState49LinkDone;
    states[50] = &CSingleRaceModeJob::SingleRaceState50Idle;
    states[51] = &CSingleRaceModeJob::SingleRaceState51SecondLinkStart;
    states[52] = &CSingleRaceModeJob::SingleRaceState52SecondLinkDone;
    states[53] = &CSingleRaceModeJob::SingleRaceState53Idle;
    table = g_singleRaceScriptTable;
    code = g_singleRaceScriptCode;
}

/* @implements 0x0093d0 us _ZN8Sequence18CSingleRaceModeJob5BeginEv
   WHAT IT DOES: Starts the single race mode: takes its own copy of the game's race settings
   (two tables of 336 values, three tables of 336 entries, the settings of the race kind the
   main menu selected, the unlocked cars, courses and options, the records and the machine
   settings), then starts the script from its first state. */
void Sequence::CSingleRaceModeJob::Begin()
{
    frames = 0;
    for (int i = 0; i < 336; i++) {
        recordTime[i] = g_gameSaveData.courseRecord[i];
        recordLapTime[i] = g_gameSaveData.lapRecord[i];
    }
    for (int j = 0; j < 3; j++)
        for (int k = 0; k < 336; k++)
        {
            recordSplits[j][k].v[0] = g_gameSaveData.courseRecordSectors[j][k].v[0];
            recordSplits[j][k].v[1] = g_gameSaveData.courseRecordSectors[j][k].v[1];
            recordSplits[j][k].v[2] = g_gameSaveData.courseRecordSectors[j][k].v[2];
        }
    switch (g_selectedMode) {
    case 1:
        selectedCar = g_gameSaveData.tourChoice[0];
        carColour = g_gameSaveData.tourChoice[1];
        break;
    case 2:
        selectedCar = g_gameSaveData.singleRaceChoice[0];
        selectedCourse = g_gameSaveData.singleRaceChoice[1];
        carColour = g_gameSaveData.singleRaceChoice[2];
        break;
    case 3:
        selectedCar = g_gameSaveData.timeAttackChoice[0];
        selectedCourse = g_gameSaveData.timeAttackChoice[1];
        carColour = g_gameSaveData.timeAttackChoice[2];
        break;
    }
    tour = g_gameSaveData.tourNumber;
    tourRace = g_gameSaveData.tourRace;
    customTourMinutes = g_gameSaveData.customTourMinutes;
    for (int i = 0; i < 48; i++)
        tourFinishShown[i] = g_gameSaveData.tourFinishShown[i];
    for (int i = 0; i < 60; i++)
        carUnlockShown[i] = g_gameSaveData.carUnlockShown[i] != 0;
    for (int i = 0; i < 28; i++)
        courseUnlockShown[i] = g_gameSaveData.courseUnlockShown[i] != 0;
    for (int i = 0; i < 10; i++)
        distancePrizeShown[i] = g_gameSaveData.distancePrizeShown[i] != 0;
    switch (g_selectedMode) {
    case 1:
        bgmMenuNo = g_gameSaveData.bgmMenuNos[0];
        break;
    case 2:
        bgmMenuNo = g_gameSaveData.bgmMenuNos[1];
        break;
    case 3:
        bgmMenuNo = g_gameSaveData.bgmMenuNos[2];
        break;
    }
    query12Answered = g_gameSaveData.query12Answered != 0;
    gameCompleted = g_gameSaveData.gameCompleted != 0;
    showGhost = g_gameSaveData.showGhost != 0;
    for (int i = 0; i < 48; i++)
        tourProgress[i] = g_gameSaveData.tourProgress[i];
    bonusUnlocked = g_gameSaveData.bonusUnlocked != 0;
    distanceDriven = g_gameSaveData.distanceDriven;
    useMiles = g_gameSaveData.useMiles;
    playerName = g_gameSaveData.name;
    state = 0;
    frames = 0;
    sp = 0;
    entered = 1;
}

/* @implements 0x00968c us _ZN8Sequence18CSingleRaceModeJob4StepEv
   WHAT IT DOES: Runs one frame of the single race mode. Unless the game is paused, it feeds the
   script the events of the frame (the entry event when a state has just been entered, then the
   frame event), letting it change state, and counts the frame. Then, by state, it updates the
   race (or, while paused, the pause menu) or the front end. */
int Sequence::CSingleRaceModeJob::Step()
{
    int e;

    if (!g_mainLoopJob->paused) {
        if (entered) {
            queue.push(0);
            while ((e = queue.pop()) >= 0)
                DeliverEvent(state, e);
        }
        entered = 0;
        queue.push(1);
        int s = state;
        while ((e = queue.pop()) >= 0)
            DeliverEvent(s, e);
        frames++;
    }
    switch (state) {
    case 8:
    case 17:
        if (g_mainLoopJob->paused)
            GetRulesResult();
        break;
    case 21:
    case 22:
    case 23:
    case 26:
    case 28:
        break;
    case 9:
        if (g_mainLoopJob->paused)
            StepRaceRulesAndEffects();
        break;
    default:
        UpdateScreens(&g_screenManager);
        break;
    }
    return 0;
}

/* @implements 0x009868 us _ZN8Sequence18CSingleRaceModeJob3EndEv
   WHAT IT DOES: Leaves the single race mode, handing its settings back to the shared race
   settings. */
void Sequence::CSingleRaceModeJob::End()
{
    StoreRaceSetup();
}

/* @implements 0x009884 us StoreRaceSetup
   WHAT IT DOES: Copies the mode's race setup (the per car and per course tables, the chosen
   course, car and options, the unlocked items and the special flags) into the shared race
   settings, and marks the special event as done when it was won. */
void Sequence::CSingleRaceModeJob::StoreRaceSetup()
{
    for (int i = 0; i < 336; i++) {
        g_gameSaveData.courseRecord[i] = recordTime[i];
        g_gameSaveData.lapRecord[i] = recordLapTime[i];
    }
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 336; j++)
        {
            g_gameSaveData.courseRecordSectors[i][j].v[0] = recordSplits[i][j].v[0];
            g_gameSaveData.courseRecordSectors[i][j].v[1] = recordSplits[i][j].v[1];
            g_gameSaveData.courseRecordSectors[i][j].v[2] = recordSplits[i][j].v[2];
        }
    g_gameSaveData.tourNumber = tour;
    g_gameSaveData.customTourMinutes = customTourMinutes;
    for (int i = 0; i < 48; i++)
        g_gameSaveData.tourFinishShown[i] = tourFinishShown[i];
    for (int i = 0; i < 60; i++)
        g_gameSaveData.carUnlockShown[i] = carUnlockShown[i];
    for (int i = 0; i < 28; i++)
        g_gameSaveData.courseUnlockShown[i] = courseUnlockShown[i];
    for (int i = 0; i < 10; i++)
        g_gameSaveData.distancePrizeShown[i] = distancePrizeShown[i];
    g_gameSaveData.query12Answered = query12Answered;
    g_gameSaveData.gameCompleted = gameCompleted;
    for (int i = 0; i < 48; i++)
        g_gameSaveData.tourProgress[i] = tourProgress[i];
    if (g_gameSaveData.rallyXBonus && g_gameSaveData.gameCompleted)
        bonusUnlocked = 1;
    g_gameSaveData.bonusUnlocked = bonusUnlocked;
    g_gameSaveData.distanceDriven = distanceDriven;
}

/* @implements 0x009a44 us TakeFrontEndSetup
   WHAT IT DOES: Takes the race setup the player chose on the front end (course, car, options
   and the unlocked items) into the mode. */
void Sequence::CSingleRaceModeJob::TakeFrontEndSetup()
{
    Settings o;

    g_screenManager.layer->v3(&o, 0);
    selectedCar = o.car;
    selectedCourse = o.course;
    carColour = o.carColor;
    tour = o.tour;
    tourRace = o.race;
    for (unsigned int i = 0; i < 24; i++)
        tourCourses[i] = o.customCourse[i];
    tourRaces = o.customCourseCount;
    customTourMinutes = o.customTourMinutes;
    for (unsigned int i = 0; i < 48; i++)
        tourFinishShown[i] = o.tourFinishShown[i];
    for (unsigned int i = 0; i < 60; i++)
        carUnlockShown[i] = o.carUnlockShown[i];
    for (unsigned int i = 0; i < 28; i++)
        courseUnlockShown[i] = o.courseUnlockShown[i];
    for (unsigned int i = 0; i < 10; i++)
        distancePrizeShown[i] = o.distancePrizeShown[i];
    bgmMenuNo = o.bgmMenuNo;
    nitroEndless = o.nitroEndless;
    showGhost = o.showGhost;
    query12Answered = o.query12Answered;
}

/* @implements 0x009bbc us SingleRaceState0Idle
   WHAT IT DOES: State 0: does nothing (the script drives it). */
void Sequence::CSingleRaceModeJob::SingleRaceState0Idle()
{
}

/* @implements 0x009bc4 us SingleRaceState1Advance
   WHAT IT DOES: State 1: moves straight on to the next step of the script. */
void Sequence::CSingleRaceModeJob::SingleRaceState1Advance()
{
    queue.push(2);
}

/* @implements 0x009bf4 us SingleRaceState3ClearSaveStatus
   WHAT IT DOES: State 3: clears the status of the background save and load requests. */
void Sequence::CSingleRaceModeJob::SingleRaceState3ClearSaveStatus()
{
    g_carPreviewLoading = 0;
    g_carPreviewRequest = 0;
    g_carPreviewLoadingCar = 0;
    g_carPreviewActive = 0;
    g_coursePreviewActive = 0;
    g_coursePreviewRequest = 0;
    g_coursePreviewLoadingCourse = 0;
}

/* @draft 0x009c30 us SingleRaceState4SetupScreens
   WHAT IT DOES: State 4: runs the race setup screens. It draws two random seeds; when the
   player moves to another car or course, it plays that car's or course's sound once the
   previous one has finished and then hands the screen the models to show; it restarts the
   screen when asked to. When the player backs out, it keeps the setup and returns (event 6).
   When the player confirms, it takes the chosen setup, prepares the event of the selected
   race kind (normal race, time attack or the others), fills in what the race needs (seeds,
   the course's records, car, colour and options) and starts the race (event 4, or 5 for a
   sequence that waits for something to load).
   Remaining difference: 7 of 817 words, the size is retail's, all from +0x66c where the two
   cars are set: retail loads the first car's option before the -1, stores it before the second
   car's colour and stores the number of players last; here the players come before the option.
   Only the order of these instructions is left; no other order of the eight statements, nor a
   local for the option, comes closer. */
void Sequence::CSingleRaceModeJob::SingleRaceState4SetupScreens()
{
    randomA = g_gameModeJob.Rand();
    randomB = g_gameModeJob.Rand();

    int car = g_screenManager.layer->v10(7);
    if (car < 0) {
        car = 0;
        if (g_carPreviewActive) {
            g_carPreviewActive = 0;
            g_carPreviewRequest = 0;
            g_carPreviewLoading = 0;
            _ZN9CSequence12RequestResetEv(g_sequence);
        }
    }
    if (car == 0 && !g_carPreviewLoading && g_carPreviewRequest)
        car = g_carPreviewRequest;
    if (car != 0) {
        g_carPreviewRequest = car;
        if (!g_carPreviewLoading && !IsSequenceBusy((CSequence *)g_sequence)) {
            if (car == -1) {
                g_carPreviewRequest = 0;
                g_carPreviewLoading = 0;
                if (g_carPreviewActive) {
                    g_carPreviewActive = 0;
                    ResetSequence((CSequence *)g_sequence);
                }
            } else {
                Row row;
                FIND_SELECT(&row, g_carDataBase, car);
                _ZN9CSequence8SetRivalEi4Pair(g_sequence, 0, &row);
                _ZN9CSequence17SetSequenceNumberEi(g_sequence, 4);
                StartSequence((CSequence *)g_sequence, 1);
                g_carPreviewLoadingCar = car;
                g_carPreviewActive = 1;
                g_carPreviewLoading = 1;
            }
        }
    }
    if (g_carPreviewLoading && !IsSequenceBusy((CSequence *)g_sequence)) {
        g_carPreviewLoading = 0;
        if (g_carPreviewLoadingCar == g_carPreviewRequest) {
            g_carPreviewRequest = 0;
            CarModels m;
            m.Reset();
            m.mdl = FindNamedData((CSequence *)g_sequence, "Mdl");
            m.tex = FindNamedData((CSequence *)g_sequence, "Tex");
            m.clut = FindNamedData((CSequence *)g_sequence, "Clut");
            m.ref = FindNamedData((CSequence *)g_sequence, "Ref");
            g_screenManager.layer->v2(&m, 0);
        }
    }

    int course = g_screenManager.layer->v10(8);
    if (course == 0 && !g_coursePreviewActive && g_coursePreviewRequest)
        course = g_coursePreviewRequest;
    if (course != 0) {
        g_coursePreviewRequest = course;
        if (!g_coursePreviewActive && !g_carPreviewLoading) {
            if (course == -1) {
                g_coursePreviewRequest = 0;
                g_coursePreviewActive = 0;
                ResetSequence((CSequence *)g_sequence);
            } else {
                Row row;
                FIND_SELECT(&row, g_carDataBase, course);
                _ZN9CSequence8SetRivalEi4Pair(g_sequence, 0, &row);
                _ZN9CSequence17SetSequenceNumberEi(g_sequence, 5);
                StartSequence((CSequence *)g_sequence, 1);
                g_coursePreviewLoadingCourse = course;
                g_coursePreviewActive = 1;
            }
        }
    }
    if (g_coursePreviewActive && !IsSequenceBusy((CSequence *)g_sequence)) {
        g_coursePreviewActive = 0;
        if (g_coursePreviewLoadingCourse == g_coursePreviewRequest) {
            g_coursePreviewRequest = 0;
            CourseModels m;
            m.Reset();
            m.mdl = FindNamedData((CSequence *)g_sequence, "Mdl");
            m.tex = FindNamedData((CSequence *)g_sequence, "Tex");
            m.clut = FindNamedData((CSequence *)g_sequence, "Clut");
            Elem280 *e = _ZN9CSequence15FindScenePlayerEPKc(g_sequence, "Course");
            m.model = ((CPackage *)e)->FindFile("Model");
            m.texVram = ((CPackage *)e)->FindFile("TexVram");
            m.texMem = ((CPackage *)e)->FindFile("TexMem");
            m.mapClip = ((CPackage *)e)->FindFile("MapClip");
            m.event = ((CPackage *)e)->FindFile("Event");
            m.mapEnvC = ((CPackage *)e)->FindFile("MapEnvC");
            m.mapEnvD = ((CPackage *)e)->FindFile("MapEnvD");
            m.motion = ((CPackage *)e)->FindFile("Motion");
            m.roadArea = ((CPackage *)e)->FindFile("RoadArea");
            m.danmen = ((CPackage *)e)->FindFile("Danmen");
            m.carMotion = ((CPackage *)e)->FindFile("CarMotion");
            m.cameraMotion = ((CPackage *)e)->FindFile("CameraMotion");
            m.roadArea = ((CPackage *)e)->FindFile("RoadArea");
            g_screenManager.layer->v2(&m, 0);
        }
    }

    if (g_screenManager.layer->v10(3) == 7)
        g_screenManager.layer->Restart();
    if (g_screenManager.layer->v10(6) == 2) {
        TakeFrontEndSetup();
        if ((unsigned int)(tour - 1) >= 47)
            tour = 1;
        StoreRaceSetup();
        queue.push(6);
        return;
    }
    if (!g_screenManager.result)
        return;

    Settings o;
    g_screenManager.layer->v3(&o, 0);
    g_selectedCourse = 2;
    g_selectedMode = o.mode;
    TakeFrontEndSetup();
    _ZN9CSequence11ClearRivalsEv(g_sequence);
    {
        Options op;
        g_screenManager.layer->v3(&op, 0);
        g_chosenEmblem[0] = op.bodyColour[selectedCar] - 1;
    }
    g_chosenUseMiles = useMiles;
    g_chosenMusicMenu = bgmMenuNo;
    g_chosenSeed = g_gameModeJob.Rand();
    g_chosenRivalSeed = g_gameModeJob.Rand();
    customTour = 0;
    switch (g_selectedMode) {
    case 1:
        if ((unsigned int)(tour - 1) < 47) {
            SelectTourRace(tour, tourRace);
        } else {
            customTour = 1;
            selectedCourse = (&tourRace)[tourRace];
            SelectSingleRace(selectedCourse, selectedCar);
        }
        break;
    case 2:
        SelectSingleRace(selectedCourse, selectedCar);
        break;
    case 3:
        SelectTimeAttack(selectedCourse);
        break;
    }

    Row carRow;
    FIND_SELECT_INTO(&carRow, g_carDataBase, selectedCar);
    char *f = g_carDataBase.Field("Class", carRow.rec);
    memcpy(g_cellCopy, f, s_cellSize[1]);
    int cls = g_cellCopy[0] - 1;
    int index = CourseIndex(ChosenCourse(g_sequenceRaceRow));
    int k = cls * 24 + index;
    if (nitroEndless)
        k += 168;
    g_chosenRecordLapTime = recordLapTime[k];
    g_chosenRecordTime = recordTime[k];
    Tri *splits = g_chosenRecordSplits;
    for (int i = 0; i < 3; i++, splits++)
        *splits = recordSplits[i][k];
    g_chosenPlayers = 1;
    g_chosenCar[0] = selectedCar;
    g_chosenCarColour[0] = carColour - 1;
    g_chosenCarOption[0] = nitroEndless;
    g_chosenCar[1] = 0;
    g_chosenEmblem[1] = -1;
    g_chosenCarColour[1] = 0;
    g_chosenCarOption[1] = 0;
    ClearSecondCarAndGhosts();
    g_chosenMenuAnswer109 = showGhost;
    if (customTour) {
        g_chosenCustomTourMinutes = customTourMinutes;
        if (tourRace < tourRaces)
            g_chosenCustomTourRace = tourRace;
        else
            g_chosenCustomTourRace = 0;
    } else {
        g_chosenCustomTourRace = -1;
    }
    g_bgmMenuNo = bgmMenuNo;
    if (!LoadingSequence(Param(g_sequenceRaceRow)) || IsReverseCourse())
        queue.push(4);
    else
        queue.push(5);
}

/* @implements 0x00a8f4 us SingleRaceState5Idle
   WHAT IT DOES: State 5: does nothing. */
void Sequence::CSingleRaceModeJob::SingleRaceState5Idle()
{
}

/* @implements 0x00a8fc us SingleRaceState6WaitFrontEnd
   WHAT IT DOES: State 6: waits until the front end is idle, then moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState6WaitFrontEnd()
{
    if (!g_screenManager.phase)
        queue.push(2);
}

/* @implements 0x00a940 us SingleRaceState2ReturnToMainMenu
   WHAT IT DOES: State 2: returns to the main menu mode. */
void Sequence::CSingleRaceModeJob::SingleRaceState2ReturnToMainMenu()
{
    g_gameModeJob.RequestMode(1);
}

/* @implements 0x00a964 us SingleRaceState9MenuScreen
   WHAT IT DOES: On its first frame, starts the menu screen and its music; afterwards moves on
   once the music system is ready. Updates the front end every frame. */
void Sequence::CSingleRaceModeJob::SingleRaceState9MenuScreen()
{
    if (frames == 1) {
        RunSequenceUntilIdle((CSequence *)g_sequence);
        BuildRaceSetup();
        StartSequence((CSequence *)g_sequence, 1);
    } else if (!IsSequenceBusy((CSequence *)g_sequence)) {
        queue.push(2);
    }
    ShowLoadingScreen(&g_screenManager);
}

/* @implements 0x00aa10 us SingleRaceState10ScreenAndMusic
   WHAT IT DOES: On its first frame, starts a screen and its music; once the music system is
   ready, closes the front end screen and moves on. Otherwise updates the front end. */
void Sequence::CSingleRaceModeJob::SingleRaceState10ScreenAndMusic()
{
    if (frames == 1) {
        BuildWirelessRaceSetup();
        StartSequence((CSequence *)g_sequence, 1);
        ShowLoadingScreen(&g_screenManager);
    } else if (!IsSequenceBusy((CSequence *)g_sequence)) {
        RestartLoadingScreen(&g_screenManager);
        StartRaceRules();
        queue.push(2);
    } else {
        ShowLoadingScreen(&g_screenManager);
    }
}

/* @implements 0x00aac8 us SingleRaceState11StartRaceScene
   WHAT IT DOES: Starts the race scene and moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState11StartRaceScene()
{
    HandSetupToRules();
    queue.push(2);
}

/* @implements 0x00ab18 us SingleRaceState12RaceRunning
   WHAT IT DOES: While the race runs, handles the pause request and the end of the race: when
   the race is over, it closes the race and goes on to the result (or to the retry branch), and
   when the player pauses, it opens the pause menu. */
void Sequence::CSingleRaceModeJob::SingleRaceState12RaceRunning()
{
    if (GetRulesResult()) {
        EndRaceKeepResults();
        if (IsGhostMode()) {
            BgmFadeOutGame(g_bgm);
            queue.push(2);
        } else {
            BgmStopAndClear(g_bgm);
            queue.push(8);
        }
    } else {
        if (TakeStartEvent() == 1) {
            bgmMenuNo = g_bgmMenuNo;
            BgmStartGame(g_bgm, g_bgmMenuNo);
        }
        if (g_pad[0].Trig(2) || g_pad[0].Trig(0x400000)) {
            if (IsRaceRunning()) {
                g_mainLoopJob->pauseMenuOpen = 1;
                BgmPauseMusic(g_bgm);
                queue.push(7);
            }
        }
    }
}

/* @implements 0x00ac54 us SingleRaceState13Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState13Idle()
{
}

/* @implements 0x00ac5c us SingleRaceState14PauseMenu
   WHAT IT DOES: Runs the pause menu and acts on the choice: continue the race, retire, restart
   or quit to the menus. */
void Sequence::CSingleRaceModeJob::SingleRaceState14PauseMenu()
{
    switch (StepRaceRulesAndEffects()) {
    case 1:
        g_mainLoopJob->pauseMenuOpen = 0;
        BgmResumeMusic(g_bgm);
        queue.push(6);
        break;
    case 5:
        StreamBaseStop(g_bgm);
        queue.push(10);
        break;
    case 4:
        if (customTour)
            tour = 1;
        g_selectedCourse = 2;
        BgmStopAndClear(g_bgm);
        queue.push(9);
        break;
    case 2:
        BgmStopAndClear(g_bgm);
        queue.push(11);
        break;
    }
}

/* @implements 0x00ad84 us SingleRaceState15Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState15Idle()
{
}

/* @implements 0x00ad8c us SingleRaceState16Replay
   WHAT IT DOES: Starts the replay on its first frame and, when it ends, closes it and moves
   on. */
void Sequence::CSingleRaceModeJob::SingleRaceState16Replay()
{
    if (frames == 1)
        AbandonRace();
    if (GetRulesResult()) {
        EndRaceKeepResults();
        queue.push(2);
        g_mainLoopJob->pauseMenuOpen = 0;
    }
}

/* @implements 0x00ae1c us SingleRaceState17LeaveRaceScene
   WHAT IT DOES: Leaves the race scene, stops the music and moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState17LeaveRaceScene()
{
    EndRace();
    ResetSequence((CSequence *)g_sequence);
    queue.push(2);
}

/* @implements 0x00ae78 us SingleRaceState18BranchFinished
   WHAT IT DOES: Branches on whether the race was finished. */
void Sequence::CSingleRaceModeJob::SingleRaceState18BranchFinished()
{
    if (IsGhostMode())
        queue.push(2);
    else
        queue.push(8);
}

/* @implements 0x00aee8 us SingleRaceState19StartResultScreen
   WHAT IT DOES: Starts the result screen and moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState19StartResultScreen()
{
    MarkSetupFromReplay();
    BgmStartReplay(g_bgm);
    queue.push(2);
}

/* @implements 0x00af44 us SingleRaceState20StartReplayScene
   WHAT IT DOES: Starts the replay scene with no replay request pending and moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState20StartReplayScene()
{
    HandSetupToRules();
    menuRequested = 0;
    queue.push(2);
}

/* @implements 0x00af98 us SingleRaceState21ReplayRunning
   WHAT IT DOES: While the replay runs, starts the replay menu when the player presses the
   button, and when the replay ends moves on (to the menu branch if it was requested). */
void Sequence::CSingleRaceModeJob::SingleRaceState21ReplayRunning()
{
    if (g_pad[0].PressedCircleOrCross()) {
        menuRequested = 1;
        AbandonRace();
        BgmFadeOutReplay(g_bgm);
    }
    if (GetRulesResult()) {
        if (menuRequested == 1)
            queue.push(12);
        else
            queue.push(2);
    }
}

/* @implements 0x00b04c us SingleRaceState22CloseRaceScene
   WHAT IT DOES: Closes the race scene and moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState22CloseRaceScene()
{
    EndRaceKeepResults();
    queue.push(2);
}

/* @implements 0x00b09c us SingleRaceState23LeaveRaceSceneStopMusic
   WHAT IT DOES: Closes and leaves the race scene, stops the music and moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState23LeaveRaceSceneStopMusic()
{
    EndRaceKeepResults();
    EndRace();
    ResetSequence((CSequence *)g_sequence);
    queue.push(2);
}

/* @implements 0x00b100 us SingleRaceState24Result
   WHAT IT DOES: State 24: shows the race result. It finds the record slot of the chosen
   course and car class, opens the result screen (marking a first win of a special event),
   fills the result message with the player's place, finishing time, lap times and average,
   updates the course's best lap and race time records and the record lap times when they
   are beaten, and decides the outcome for the event kind: whether the player qualified in a
   tour (and the tour's extra reward), or the series progress. It adds the course length to
   the total distance driven when the race counts, hands the records to the race settings
   and moves the screen on (to the special page when a tour was completed).
   HOW: the cell size is read once for the two checks of the sequence number and the two reads
   after them; the row of the second check stays alive to the end of the block. */
void Sequence::CSingleRaceModeJob::SingleRaceState24Result()
{
    int me = g_raceResult.me;
    int k;
    {
        Row carRow;
        FIND_SELECT(&carRow, g_carDataBase, selectedCar);
        char *f = g_carDataBase.Field("Class", carRow.rec);
        memcpy(g_cellCopy, f, s_cellSize[1]);
        int cls = g_cellCopy[0] - 1;
        int index = CourseIndex(ChosenCourse(g_sequenceRaceRow));
        k = cls * 24 + index;
        if (nitroEndless)
            k += 168;
    }

    ScreenReq req;
    req.Reset();
    req.mode = g_selectedMode;
    req.useMiles = useMiles;
    req.finished = 1;
    if (g_raceResult.time[me] <= 0)
        req.finished = 0;
    req.ghostSavable = 0;
    if (LoadingSequence(Param(g_sequenceRaceRow)) && IsNewGhost() && !IsReverseCourse() && !nitroEndless) {
        g_newGhostResult = 1;
        req.ghostSavable = 1;
    }
    _ZN9ScreenMgr13SetResultMenuERK14ResultMenuData(&g_screenManager, &req);

    ResultMsg m;
    m.Reset();
    m.place = me + 1;
    m.car = selectedCar;
    m.color = selectedCourse;
    m.tour = tour;
    m.race = tourRace;
    m.time = g_raceResult.time[me] / 3;
    for (int i = 0; i < 6; i++)
        m.laps[i] = 0;
    m.avg = 0;
    for (int i = 0; i < 6; i++)
        m.lapMs[i] = 0;
    m.bestLap = -1;
    for (int i = 0; i < 3; i++) {
        int t = g_raceResult.best[i];
        m.laps[i] = t / 3;
        if (t > 0 && (unsigned int)t < (unsigned int)recordLapTime[k]) {
            recordLapTime[k] = t;
            m.bestLap = i + 1;
        }
    }
    for (int i = 0; i < 3; i++)
        m.lapMs[i] = (unsigned int)(g_raceResult.lap[i] * 1000.0f);
    m.avg = (m.lapMs[0] + m.lapMs[1] + m.lapMs[2]) / 3;
    if (g_raceResult.lap[2] <= 0.0f)
        m.avg = 0;
    m.newRecord = 0;
    int t = g_raceResult.time[me];
    if (t > 0 && (unsigned int)t < (unsigned int)recordTime[k]) {
        recordTime[k] = t;
        m.newRecord = 1;
    }
    m.record = (unsigned int)recordTime[k] / 3;
    if (m.newRecord)
        for (int i = 0; i < 3; i++) {
            recordSplits[i][k].v[0] = g_raceResult.rec[i].v[0];
            recordSplits[i][k].v[1] = g_raceResult.rec[i].v[1];
            recordSplits[i][k].v[2] = g_raceResult.rec[i].v[2];
        }

    customTourDone = 0;
    int tourDone = 0;
    m.text = 0;
    {
        Param race = g_sequenceRaceRow;
        char *kind = g_raceDataBase.Field("SequenceNumber", (char *)race.a);
        int size = s_cellSize[1];
        memcpy(g_cellCopy, kind, size);
        Param again;
        bool tourSequence = CellIs(4) || (again = g_sequenceRaceRow, SequenceIs(again, 5, size));
        if (tourSequence) {
            m.tourOutcome = 0;
            if (Qualifies(Param(g_sequenceRaceRow), m.place, size)) {
                switch (TourExtra(Param(g_sequenceRaceRow), size)) {
                case 1:
                    m.tourOutcome = 2;
                    if (tourProgress[tour] < tourRace)
                        tourProgress[tour] = tourRace;
                    break;
                case 3:
                    tourDone = 1;
                case 2:
                    m.tourOutcome = 1;
                    tourProgress[tour] = 10;
                    break;
                }
            }
        } else if (tourRace < tourRaces) {
            m.tourOutcome = 2;
        } else {
            m.tourOutcome = 1;
            customTourDone = 1;
        }
    }

    if (m.time) {
        Param race = g_sequenceRaceRow;
        char *kind = g_raceDataBase.Field("SequenceNumber", (char *)race.a);
        int size = s_cellSize[1];
        memcpy(g_cellCopy, kind, size);
        if (CellIs(4) || SequenceIs(Param(g_sequenceRaceRow), 5, size) || customTour) {
            Rec course = ChosenCourse(g_sequenceRaceRow);
            char *f = g_courseDataBase.Field("SelectLength", course.rec);
            memcpy(g_cellCopy, f, s_cellSize[2]);
            distanceDriven += *(short *)g_cellCopy * 3;
        }
    }
    m.customTourMinutes = customTourMinutes;
    m.customTourRaces = tourRaces;
    _ZN9ScreenMgr13SetRaceResultERK14RaceResultData(&g_screenManager, &m);
    Tri *splits = g_chosenRecordSplits;
    for (int i = 0; i < 3; i++, splits++)
        *splits = recordSplits[i][k];
    g_chosenRecordLapTime = recordLapTime[k];
    g_chosenRecordTime = recordTime[k];
    if (tourDone) {
        gameCompleted = 1;
        _ZN9ScreenMgr11RequestMenuEi(&g_screenManager, 14);
    } else {
        _ZN9ScreenMgr11RequestMenuEi(&g_screenManager, 12);
    }
}

/* @implements 0x00bb14 us SingleRaceState25BuildRaceData
   WHAT IT DOES: Waits for the front end to finish its screen, then closes it, allocates a half
   megabyte buffer and builds the race data in it, and moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState25BuildRaceData()
{
    ShowLoadingScreen(&g_screenManager);
    if (g_screenManager.Ready()) {
        RestartLoadingScreen(&g_screenManager);
        ghostSaveSize = 0x80000;
        ghostSaveBuffer = new char[0x80000];
        SaveRaceSetupAndGhosts(ghostSaveBuffer, &ghostSaveFirstEnd, &ghostSaveSize);
        queue.push(2);
    }
}

/* @implements 0x00bbb8 us SingleRaceState26Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState26Idle()
{
}

/* @implements 0x00bbc0 us SingleRaceState27ResultMenu
   WHAT IT DOES: State 27: runs the menu after the race result. Its first four choices go to
   the replay, the result branch or the save branch. When the player confirms a choice, it
   frees the race data buffer and acts on it: back to the menus (the race kind's mode), to the
   series next race (moving on in the series, or preparing the next race of a time attack and
   its course records) or to retrying the race.
   HOW: the menu's choice and the race mode share one variable, and each mode stores the
   selected course itself. */
void Sequence::CSingleRaceModeJob::SingleRaceState27ResultMenu()
{
    switch (g_screenManager.layer->v10(3)) {
    case 1:
        queue.push(16);
        break;
    case 2:
        queue.push(15);
        break;
    case 3:
        queue.push(17);
        break;
    case 4:
        queue.push(17);
        break;
    }
    if (!g_screenManager.result)
        return;

    ScreenReq req;
    g_screenManager.layer->v3(&req, 0);
    int choice = req.mode;
    switch ((unsigned int)choice) {
    case 1:
        if (ghostSaveBuffer)
            ::operator delete[](ghostSaveBuffer);
        queue.push(13);
        break;
    case 4: {
        if (ghostSaveBuffer)
            ::operator delete[](ghostSaveBuffer);
        tourRace++;
        if (customTour) {
            selectedCourse = (&tourRace)[tourRace];
            SelectSingleRace(selectedCourse, selectedCar);
            if (tourRace < tourRaces)
                g_chosenCustomTourRace = tourRace;
            else
                g_chosenCustomTourRace = 0;
        } else {
            SelectTourRace(tour, tourRace);
        }
        g_chosenMusicMenu = -1;
        Row carRow;
        FIND_SELECT(&carRow, g_carDataBase, selectedCar);
        char *f = g_carDataBase.Field("Class", carRow.rec);
        memcpy(g_cellCopy, f, s_cellSize[1]);
        int cls = g_cellCopy[0] - 1;
        int index = CourseIndex(ChosenCourse(g_sequenceRaceRow));
        int k = cls * 24 + index;
        if (nitroEndless)
            k += 168;
        g_chosenRecordLapTime = recordLapTime[k];
        g_chosenRecordTime = recordTime[k];
        queue.push(14);
        break;
    }
    case 3:
        if (ghostSaveBuffer)
            ::operator delete[](ghostSaveBuffer);
        g_selectedCourse = 2;
        if (customTour && !customTourDone)
            tour = 1;
        queue.push(9);
        break;
    case 2: {
        if (ghostSaveBuffer)
            ::operator delete[](ghostSaveBuffer);
        choice = g_selectedMode;
        switch (choice) {
        case 2:
            g_selectedCourse = 4;
            break;
        case 1:
            g_selectedCourse = 5;
            break;
        case 3:
            g_selectedCourse = 3;
            break;
        default:
            g_selectedCourse = 4;
            break;
        }
        if (customTour && !customTourDone)
            tour = 1;
        queue.push(9);
        break;
    }
    }
}

/* @implements 0x00c0bc us SingleRaceState28Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState28Idle()
{
}

/* @implements 0x00c0c4 us SingleRaceState29SaveGhostStart
   WHAT IT DOES: State 29: starts saving the race's ghost to the memory stick, with a title
   naming the course, the car (and its class, unless it is a special car) and the finishing
   time in minutes, seconds and milliseconds, in the console's language.
   HOW: the number of cars is read before the course's record is copied. */
void Sequence::CSingleRaceModeJob::SingleRaceState29SaveGhostStart()
{
    Rec course;
    {
        Param sel = g_sequenceRaceRow;
        Rec r;
        char *n = g_raceDataBase.Field("CourseNumber", (char *)sel.a);
        if (n)
            r.rec = _ZN2DB9CDataBase6LookupEPKciPij(&g_courseDataBase, n, 0, (int *)g_courseDataBase.index, g_courseDataBase.count);
        else
            r.rec = 0;
        int cars = g_carDataBase.count;
        course = r;
    }
    Row carRow;
    FIND_SELECT_INTO(&carRow, g_carDataBase, selectedCar);
    int time = g_raceResult.time[g_raceResult.me] / 3;
    int secs = time / 1000;
    int minutes = time / 60000;
    int ms = time % 1000;
    int s = secs % 60;
    char *p = g_carDataBase.Field("Class", carRow.rec);
    int size = s_cellSize[1];
    memcpy(g_cellCopy, p, size);
    if (g_cellCopy[0] == 7) {
        const char **fmt = &g_ghostSaveTitleFormat[GetLanguage()];
        char *name = g_courseDataBase.Field("CourseName", course.rec);
        sprintf(g_ghostSaveText, *fmt, name, g_carDataBase.Field("CarFullName", carRow.rec),
                minutes, s, ms);
    } else {
        const char **fmt = &g_ghostSaveClassFormat[GetLanguage()];
        char *name = g_courseDataBase.Field("CourseName", course.rec);
        memcpy(g_cellCopy, g_carDataBase.Field("Class", carRow.rec), size);
        int cls = g_cellCopy[0];
        sprintf(g_ghostSaveText, *fmt, name, cls,
                g_carDataBase.Field("CarFullName", carRow.rec), minutes, s, ms);
    }
    g_memoryStick.replayData = ghostSaveBuffer;
    g_memoryStick.replaySize = ghostSaveSize;
    g_memoryStick.replayText = g_ghostSaveText;
    MemoryStickStartReplaySave(&g_memoryStick);
}

/* @implements 0x00c4b4 us SingleRaceState30SaveGhostDone
   WHAT IT DOES: When the memory stick operation is done, restarts the front end screen and
   moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState30SaveGhostDone()
{
    if (!MemoryStickStepReplaySave(&g_memoryStick))
        return;
    g_screenManager.layer->Restart();
    queue.push(2);
}

/* @implements 0x00c538 us SingleRaceState31Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState31Idle()
{
}

/* @implements 0x00c540 us SingleRaceState32SaveGhostSlotStart
   WHAT IT DOES: State 32: starts saving the race's ghost into the memory stick slot of the
   course and car class, with a title naming the course, the car (and its class, unless it is
   a special car) and the winning time in minutes, seconds and milliseconds, in the console's
   language. */
void Sequence::CSingleRaceModeJob::SingleRaceState32SaveGhostSlotStart()
{
    Row course, car;

    FIND_SELECT(&course, g_courseDataBase, selectedCourse);
    FIND_SELECT(&car, g_carDataBase, selectedCar);
    char *p = g_courseDataBase.Field("SelectNum", course.rec);
    int size = s_cellSize[1];
    memcpy(g_cellCopy, p, size);
    int c = g_cellCopy[0] - 1;
    memcpy(g_cellCopy, g_carDataBase.Field("Class", car.rec), size);
    int k = g_cellCopy[0] - 1;
    int slot = c * 7 + k;
    int time = g_raceResult.time[0] / 3;
    int secs = time / 1000;
    int minutes = time / 60000;
    int ms = time % 1000;
    int s = secs % 60;
    memcpy(g_cellCopy, g_carDataBase.Field("Class", car.rec), size);
    if (g_cellCopy[0] == 7) {
        const char **fmt = &g_ghostSaveTitleFormat[GetLanguage()];
        char *name = g_courseDataBase.Field("CourseName", course.rec);
        sprintf(g_ghostSaveText, *fmt, name, g_carDataBase.Field("CarFullName", car.rec),
                minutes, s, ms);
    } else {
        const char **fmt = &g_ghostSaveClassFormat[GetLanguage()];
        char *name = g_courseDataBase.Field("CourseName", course.rec);
        memcpy(g_cellCopy, g_carDataBase.Field("Class", car.rec), size);
        int cls = g_cellCopy[0];
        sprintf(g_ghostSaveText, *fmt, name, cls,
                g_carDataBase.Field("CarFullName", car.rec), minutes, s, ms);
    }
    g_memoryStick.replayData = ghostSaveBuffer;
    g_memoryStick.replaySize = ghostSaveFirstEnd;
    g_memoryStick.replayText = g_ghostSaveText;
    MemoryStickStartGhostSave(&g_memoryStick, slot);
}

/* @implements 0x00c9c8 us SingleRaceState33SaveGhostSlotDone
   WHAT IT DOES: When the memory stick operation is done, restarts the front end screen and
   moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState33SaveGhostSlotDone()
{
    if (MemoryStickStepGhostSave(&g_memoryStick)) {
        g_screenManager.layer->Restart();
        queue.push(2);
    }
}

/* @implements 0x00ca4c us SingleRaceState34Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState34Idle()
{
}

/* @implements 0x00ca54 us SingleRaceState7ReadGhostStart
   WHAT IT DOES: Starts reading the ghost of the chosen course and car class from the memory
   stick into a new half megabyte buffer. */
void Sequence::CSingleRaceModeJob::SingleRaceState7ReadGhostStart()
{
    Row course, car;

    FIND_SELECT(&course, g_courseDataBase, selectedCourse);
    FIND_SELECT(&car, g_carDataBase, selectedCar);
    char *p = g_courseDataBase.Field("SelectNum", course.rec);
    int size = s_cellSize[1];
    memcpy(g_cellCopy, p, size);
    int c = g_cellCopy[0] - 1;
    memcpy(g_cellCopy, g_carDataBase.Field("Class", car.rec), size);
    int k = g_cellCopy[0] - 1;
    int n = c * 7 + k;
    g_ghostBuffer = new char[0x80000];
    g_memoryStick.replayData = g_ghostBuffer;
    g_memoryStick.replaySize = 0x80000;
    MemoryStickStartGhostLoad(&g_memoryStick, n);
}

/* @implements 0x00ccd4 us SingleRaceState8ReadGhostDone
   WHAT IT DOES: When the ghost data has been read from the memory stick, unpacks it (or, when
   the read failed, falls back to no ghost), frees the read buffer and moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState8ReadGhostDone()
{
    if (MemoryStickStepGhostLoad(&g_memoryStick)) {
        if (Succeeded(&g_memoryStick))
            g_logBuffer.Printf(4, "GhostLoad: %d\n", LoadReplayIntoSecondPlayer(g_ghostBuffer, g_memoryStick.loadedSize));
        else
            ClearSecondCarAndGhosts();
        if (g_ghostBuffer)
            ::operator delete[](g_ghostBuffer);
        queue.push(2);
    }
}

/* @implements 0x00cdb0 us SingleRaceState35StickOpStart
   WHAT IT DOES: Starts a memory stick operation. */
void Sequence::CSingleRaceModeJob::SingleRaceState35StickOpStart()
{
    MemoryStickStartFreeSpaceQuery(&g_memoryStick);
}

/* @implements 0x00cdd0 us SingleRaceState36StickOpDone
   WHAT IT DOES: When the memory stick operation is done, restarts the front end screen and
   moves on. */
void Sequence::CSingleRaceModeJob::SingleRaceState36StickOpDone()
{
    if (MemoryStickStepFreeSpaceQuery(&g_memoryStick)) {
        g_screenManager.layer->Restart();
        queue.push(2);
    }
}

/* @implements 0x00ce54 us SingleRaceState37Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState37Idle()
{
}

/* @implements 0x00ce5c us SingleRaceState38StickOpBegin
   WHAT IT DOES: Starts a memory stick operation. */
void Sequence::CSingleRaceModeJob::SingleRaceState38StickOpBegin()
{
    StartVerify(&g_memoryStick);
}

/* @implements 0x00ce7c us SingleRaceState39StickOpResult
   WHAT IT DOES: When the memory stick operation is done, goes on to the error branch if it was
   cancelled or failed, and otherwise to the success branch. */
void Sequence::CSingleRaceModeJob::SingleRaceState39StickOpResult()
{
    if (StepVerify(&g_memoryStick)) {
        if (g_memoryStick.broken || !Succeeded(&g_memoryStick))
            queue.push(18);
        else
            queue.push(12);
    }
}

/* @implements 0x00cf30 us SingleRaceState40Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState40Idle()
{
}

/* @implements 0x00cf38 us SingleRaceState41SaveStart
   WHAT IT DOES: Starts saving to the memory stick (first kind of save). */
void Sequence::CSingleRaceModeJob::SingleRaceState41SaveStart()
{
    StartSave(&g_memoryStick, 0);
}

/* @implements 0x00cf5c us SingleRaceState42SaveDone
   WHAT IT DOES: When the save is done, goes on to the success or the error branch. */
void Sequence::CSingleRaceModeJob::SingleRaceState42SaveDone()
{
    if (StepSave(&g_memoryStick)) {
        if (Succeeded(&g_memoryStick))
            queue.push(12);
        else
            queue.push(18);
    }
}

/* @implements 0x00cff4 us SingleRaceState43Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState43Idle()
{
}

/* @implements 0x00cffc us SingleRaceState44AutosaveDecision
   WHAT IT DOES: Hands the race setup back to the shared settings and decides whether to offer
   an autosave: not when saving is off, otherwise only when there is something new to save. */
void Sequence::CSingleRaceModeJob::SingleRaceState44AutosaveDecision()
{
    StoreRaceSetup();
    if (!HasUnsavedChanges())
        queue.push(20);
    else if (WasStickInserted() || !g_gameSaved)
        queue.push(21);
    else
        queue.push(19);
}

/* @implements 0x00d0b8 us SingleRaceState45SecondSaveStart
   WHAT IT DOES: Starts saving to the memory stick (second kind of save). */
void Sequence::CSingleRaceModeJob::SingleRaceState45SecondSaveStart()
{
    StartSave(&g_memoryStick, 1);
}

/* @implements 0x00d0dc us SingleRaceState46SecondSaveDone
   WHAT IT DOES: When the save is done, goes on to the success or the error branch. */
void Sequence::CSingleRaceModeJob::SingleRaceState46SecondSaveDone()
{
    if (StepSave(&g_memoryStick)) {
        if (Succeeded(&g_memoryStick))
            queue.push(12);
        else
            queue.push(18);
    }
}

/* @implements 0x00d174 us SingleRaceState47Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState47Idle()
{
}

/* @implements 0x00d17c us SingleRaceState48LinkStart
   WHAT IT DOES: Starts the wireless link exchange. */
void Sequence::CSingleRaceModeJob::SingleRaceState48LinkStart()
{
    OpenErrorDialog((void *)&g_msgDialog, g_memoryStick.result);
}

/* @implements 0x00d1a4 us SingleRaceState49LinkDone
   WHAT IT DOES: Moves on when the wireless link exchange is done. */
void Sequence::CSingleRaceModeJob::SingleRaceState49LinkDone()
{
    if (StepDialog((void *)&g_msgDialog))
        queue.push(2);
}

/* @implements 0x00d200 us SingleRaceState50Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState50Idle()
{
}

/* @implements 0x00d208 us SingleRaceState51SecondLinkStart
   WHAT IT DOES: Clears the pending link request and starts the second wireless exchange. */
void Sequence::CSingleRaceModeJob::SingleRaceState51SecondLinkStart()
{
    g_autoSave = 0;
    OpenMessageDialog((void *)&g_msgDialog, 1);
}

/* @implements 0x00d234 us SingleRaceState52SecondLinkDone
   WHAT IT DOES: Moves on when the wireless link exchange is done. */
void Sequence::CSingleRaceModeJob::SingleRaceState52SecondLinkDone()
{
    if (StepDialog((void *)&g_msgDialog))
        queue.push(2);
}

/* @implements 0x00d290 us SingleRaceState53Idle
   WHAT IT DOES: An idle state. */
void Sequence::CSingleRaceModeJob::SingleRaceState53Idle()
{
}

/* A screen request this file keeps for the whole game (built and destroyed by the screen
   code). */
ScreenReq g_screenRequest;

/* @implements 0x00d298 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup constructs this file's screen request; at shutdown destroys it. */

/* @implements 0x00d314 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x00d334 us _GLOBAL__D_
   WHAT IT DOES: The shutdown entry for this file's static data. */

/* @implements 0x00d354 us Printf
   WHAT IT DOES: The debug log's print, compiled to nothing. */

/* @implements 0x00d374 us _ZN2Ng4CJob5BeginEv
   WHAT IT DOES: A job's default start: nothing. */

/* @implements 0x00d37c us _ZN2Ng4CJob4StepEv
   WHAT IT DOES: A job's default frame: reports it is not finished. */

/* @implements 0x00d384 us _ZN2Ng4CJob3EndEv
   WHAT IT DOES: A job's default stop: nothing. */

/* @implements 0x00d38c us _ZN8Sequence8CModeJob3f_4Ev
   WHAT IT DOES: A mode job's default script hook: nothing. */

/* @implements 0x00d394 us _ZN8Sequence8CModeJob3f_3Ei
   WHAT IT DOES: A mode job's default state runner: nothing. */

/* @implements 0x00d39c us _ZN8Sequence18CSingleRaceModeJob3f_3Ei
   WHAT IT DOES: Runs the handler of the given state. */

/* @implements 0x00d404 us _ZN8Sequence18CSingleRaceModeJob3f_4Ev
   WHAT IT DOES: Sends the script the "finished" event (3). */

/* @implements 0x00d434 us _ZN8Sequence18CSingleRaceModeJobD1Ev
   WHAT IT DOES: Destroys the single race job (nothing to release). */

/* @implements 0x00d444 us _ZN8Sequence18CSingleRaceModeJobD0Ev
   WHAT IT DOES: Destroys the single race job and frees it. */
