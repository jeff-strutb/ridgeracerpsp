/* The wireless battle mode job (retail 0x00d46c to 0x0117fc): the game mode that runs ad hoc
   races between consoles, with the lobby, the race entry, the result exchange and the memory
   stick checks around them. Like every mode job it is a state machine: a table of 41 member
   functions, one per state, a queue of state events and a small script interpreter (in the
   base class) that decides the next state. The constructors and Begin come first, then Step,
   the state handlers and the static data's initialisation, then the class's inline methods
   emitted out of line (0x01172c to 0x0117fc). The vtable
   (_ZTVN8Sequence22CWirelessBattleModeJobE) names Begin, Step, End, the state runner at
   0x01172c and the event sender at 0x011794. */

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
struct ScreenMgr;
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
void FinishMenu(ScreenMgr *);
void EndNetSession(void *);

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
}

/* The main loop job, as far as this file reads it. */
struct MainLoopJobView {
    char m0[11];
    bool pauseMenuOpen;
    bool paused;
};
extern MainLoopJobView *g_mainLoopJob;

/* The front end's screen manager. Its first member is the object running the current screen,
   called through its vtable. */
class CScreen {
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
    virtual void v11();
    virtual void v12();
    virtual void v13();
    virtual void v14();
    virtual void v15();
    virtual void v16();
    virtual void v17();
    virtual void v18();
    virtual void v19();
    virtual void v20();
    virtual void SetTeam(int team);
    virtual int Team();
};
struct ScreenMgr {
    CScreen *screen;
    int m4[3];
    int phase;
    int m20;
    int result;
    bool Ready() { return phase == 4; }
};
extern ScreenMgr g_screenManager;
extern "C" CScreen *GetSwgOverlay(void);

/* The ad hoc network session. */
struct NetInfo {
    char m0[11];
    signed char team;
};
/* A player taking part in a race: name, presence, colour, console id, two small settings,
   car, the player's games played and win percentage. */
struct Racer {
    char name[10];
    signed char present;
    signed char color;
    char id[6];
    unsigned char flags;
    unsigned char car;
    unsigned int record;
    int m24;
    bool IsPresent() const { return present != 0; }
    void SetWinPercent(int pct) { record = (record & 0xffffff) + (pct << 24); }
    void SetGames(int games) { record = (record & 0xff000000) + (games & 0xffffff); }
    void SetRank(int rank) { flags = (flags & 0x1c) + (rank & 3); }
    void SetGroup(int group) { flags = (flags & 3) + ((group & 7) << 2); }
};

/* One console in the session: its player's name, state, colour, whether it is present, its
   car, its body and light colours, games and win percentage, its finishing time, its gap to the winner
   (-1 when it did not finish) and its distance run. */
struct NetEntry {
    char name[10];
    signed char state;
    signed char color;
    char id[6];
    signed char active;
    unsigned char car;
    unsigned int colours;
    unsigned int record;
    int time;
    int gap;
    float dist;
    void SetWinPercent(int pct) { record = (record & 0xffffff) + (pct << 24); }
    void SetGames(int games) { record = (record & 0xff000000) + (games & 0xffffff); }
};
struct NetSession {
    int state;
    int mode;
    char m8[76];
    NetInfo info;
    char m96[16];
    Racer racers[2];
    NetEntry entries[8];
    Racer *Racers() { return racers; }
    NetEntry *Entries() { return entries; }
};
extern NetSession g_netSession;
extern char g_adhocControl[];
extern "C" void NetSessionLock(NetSession *, int);
extern "C" void NetSessionFrame(NetSession *);
extern "C" void NetSessionUnlock(NetSession *, int);
extern "C" int AdhocGetState(void *);
extern "C" int NetSessionIsUp(NetSession *);
extern "C" int NetSessionHasJoined(NetSession *);
extern "C" int NetSessionGetStatus(NetSession *);
extern "C" int NetSessionAllMembersReady(NetSession *);
extern "C" void _ZN11CNetSession15StartRaceAsHostEv(NetSession *);
extern "C" int _ZN11CNetSession20AllMembersHaveStatusEih(NetSession *, int, int);
extern "C" int _ZN11CNetSession12CountMembersEv(NetSession *);
extern "C" int _ZN11CNetSession14IsRaceStartingEv(NetSession *);
extern "C" void _ZN11CNetSession20AcknowledgeRaceStartEv(NetSession *);
extern "C" int _ZN11CNetSession21AnnounceSessionStatusEv(NetSession *);
extern "C" int _ZN11CNetSession12IsOpenToJoinEv(NetSession *);
extern "C" int _ZN11CNetSession5StartEiP3RecP5Entry(NetSession *, int join, Racer *me, NetEntry *entry);
extern "C" Racer *_ZN11CNetSession17FindHostSeenByMacEPKc(NetSession *, char *id);
extern "C" int _ZN11CNetSession11RequestJoinEP3Rec(NetSession *, Racer *host);
extern "C" int _ZN11CNetSession17StopTakingMembersEb(NetSession *, int);
extern "C" int _ZN11CNetSession19AnnounceMemberEntryEv(NetSession *);
extern "C" NetEntry *_ZN11CNetSession18FindMemberByNumberEi(NetSession *, int i);
extern "C" int _ZN11CNetSession8SetReadyEb(NetSession *, int);
extern "C" void _ZN11CNetSession9OpenLobbyEv(NetSession *);

/* The race settings shared with the race itself. */
struct RaceSettings {
    int m0[6];
    int courseRecord[336];
    int lapRecord[336];
    char p2712[14848 - 2712];
    int selectedCar;
    int team;
    int carColor;
    char p14860[15468 - 14860];
    int bgmMenuNo;
    char p15472[15684 - 15472];
    int gamesPlayed;
    char p15688[15700 - 15688];
    int gamesWon;
    char p15704[15716 - 15704];
    char playerName[12];
    int useMiles;
};
extern RaceSettings g_gameSaveData;

/* The memory stick state. */
struct MemoryStick {
    int result;
    bool noStick;
    bool full;
    bool missing;
    bool broken;
};
extern MemoryStick g_memoryStick;

/* The system message dialog. */
extern char g_msgDialog[];

/* The sound and music player. */
extern char g_sequence[];

extern "C" void _ZN6Select13CMainMenuDataC1Ev(void *);
extern "C" void _ZN6Select13CMainMenuDataD1Ev(void *);
extern "C" void _ZN6Select14CPauseMenuDataC1Ev(void *);
extern "C" void _ZN6Select14CPauseMenuDataD1Ev(void *);

/* The reply the lobby screen fills in about the race settings chosen. */
struct LobbyReply {
    LobbyReply() { _ZN6Select13CMainMenuDataC1Ev(this); }
    ~LobbyReply() { _ZN6Select13CMainMenuDataD1Ev(this); }
    int m0[2];
    int mode;
    int car;
    int m16;
    int carColor;
    int m24[65];
    int bgmMenuNo;
    int m288[4];
};


/* A request to the lobby's message screen. */
struct LobbyMsg {
    LobbyMsg() { _ZN6Select14CPauseMenuDataC1Ev(this); }
    ~LobbyMsg() { _ZN6Select14CPauseMenuDataD1Ev(this); }
    int m0[5];
    int role;
    int m24[2];
};

extern "C" void _ZN6Select22CWirelessLanSwitchDataC1Ev(void *);
extern "C" void _ZN6Select22CWirelessLanSwitchDataD1Ev(void *);
extern "C" void _ZN6Select26CWirelessRaceEntryListDataC1Ev(void *);
extern "C" void _ZN6Select26CWirelessRaceEntryListDataD1Ev(void *);
extern "C" void _ZN6Select21CWirelessRaceListDataC1Ev(void *);
extern "C" void _ZN6Select21CWirelessRaceListDataD1Ev(void *);
extern "C" void _ZN6Select21CWirelessRacePermDataC1Ev(void *);
extern "C" void _ZN6Select21CWirelessRacePermDataD1Ev(void *);
extern "C" void _ZN6Select26CWirelessRaceEntryInfoDataC1Ev(void *);
extern "C" void _ZN6Select26CWirelessRaceEntryInfoDataD1Ev(void *);
extern "C" void _ZN6Select21CWirelessRaceOpenDataC1Ev(void *);
extern "C" void _ZN6Select21CWirelessRaceOpenDataD1Ev(void *);
extern "C" void _ZN6Select22CWirelessRaceEntryDataC1Ev(void *);
extern "C" void _ZN6Select22CWirelessRaceEntryDataD1Ev(void *);
extern "C" void _ZN6Select15COptionMenuDataC1Ev(void *);
extern "C" void _ZN6Select15COptionMenuDataD1Ev(void *);
extern "C" void _ZN6Select15CCarObjMenuDataC1Ev(void *);
extern "C" void _ZN6Select15CCarObjMenuDataD1Ev(void *);
extern "C" void _ZN6Select15CCarObjMenuData4InitEv(void *);

/* Tells the lobby screen whether the link is usable. */
struct LinkMsg {
    LinkMsg() { _ZN6Select22CWirelessLanSwitchDataC1Ev(this); }
    ~LinkMsg() { _ZN6Select22CWirelessLanSwitchDataD1Ev(this); }
    int m0[2];
    bool ok;
};

/* The list of consoles found: names, games played, win percentages and cars. */
struct ConsoleList {
    ConsoleList() { _ZN6Select26CWirelessRaceEntryListDataC1Ev(this); }
    ~ConsoleList() { _ZN6Select26CWirelessRaceEntryListDataD1Ev(this); }
    int m0[2];
    int count;
    char name[8][8];
    int games[8];
    int pct[8];
    int car[8];
};

/* The two racers of the agreed race, as tables the screen reads. */
struct RacerList {
    RacerList() { _ZN6Select21CWirelessRaceListDataC1Ev(this); }
    ~RacerList() { _ZN6Select21CWirelessRaceListDataD1Ev(this); }
    int m0[2];
    int count;
    char **names;
    int *car;
    int *pct;
    int *games;
    int *rank;
    int *group;
    int *color;
};

/* Tells the lobby screen the other console refused or dropped the race. */
struct RefusedMsg {
    RefusedMsg() { _ZN6Select21CWirelessRacePermDataC1Ev(this); }
    ~RefusedMsg() { _ZN6Select21CWirelessRacePermDataD1Ev(this); }
    int m0[2];
    bool permitted;
};

/* Tells the lobby screen the connection was lost. */
struct LostMsg {
    LostMsg() { _ZN6Select26CWirelessRaceEntryInfoDataC1Ev(this); }
    ~LostMsg() { _ZN6Select26CWirelessRaceEntryInfoDataD1Ev(this); }
    int m0[2];
    bool sessionClosed;
};

/* The settings the player chose to host with. */
struct HostReply {
    HostReply() { _ZN6Select21CWirelessRaceOpenDataC1Ev(this); }
    ~HostReply() { _ZN6Select21CWirelessRaceOpenDataD1Ev(this); }
    int m0[2];
    int rank;
    int group;
    int color;
};

/* The session the player chose to join. */
struct JoinReply {
    JoinReply() { _ZN6Select22CWirelessRaceEntryDataC1Ev(this); }
    ~JoinReply() { _ZN6Select22CWirelessRaceEntryDataD1Ev(this); }
    int m0[2];
    int index;
};

/* The body colour chosen for each car. */
struct EmblemReply {
    EmblemReply() { _ZN6Select15COptionMenuDataC1Ev(this); }
    ~EmblemReply() { _ZN6Select15COptionMenuDataD1Ev(this); }
    int m0[21];
    int bodyColour[63];
};

/* The car model to preview: its model, texture, palette and reflection data. */
struct ModelMsg {
    ModelMsg() { _ZN6Select15CCarObjMenuDataC1Ev(this); }
    ~ModelMsg() { _ZN6Select15CCarObjMenuDataD1Ev(this); }
    void Reset() { _ZN6Select15CCarObjMenuData4InitEv(this); }
    int m0[2];
    int mdl;
    int clut;
    int tex;
    int m20;
    int ref;
};

extern unsigned char g_wirelessLobbyFlag;
extern int g_chosenEmblem;
extern char g_adhocControl[];

extern "C" {
unsigned int _Z19GetBodyColourPackedi(int);
unsigned int _Z20GetLightColourPackedi(int);
extern "C" void _ZN9CSequence8SetRivalEi4Pair(char *seq, int i, struct Row *r);
extern "C" void _ZN9CSequence17SetSequenceNumberEi(char *seq, int n);
void _ZN9CSequence11ClearRivalsEv(char *seq);
extern "C" void _ZN9CSequence12RequestResetEv(char *seq);
int sprintf(char *, const char *, ...);
int WasStickInserted(void);
int HandSetupToRules(void);
int WaitLinkPlayers(void);
void BuildRaceSetup(void);
void BuildWirelessRaceSetup(void);
void StartRaceRules(void);
void AbandonRace(void);
void EndRaceKeepResults(void);
void EndRace(void);
int HasUnsavedChanges(void);
int IsRaceRunning(void);
int TakeStartEvent(void);
void SelectWirelessBattle(int team, int car);
}

/* The game database's tables: records found by index or by name. */
struct CTable {
    int m0;
    int m4;
    int count;
    int m12[3];
    int index; /* the address of the row names' offsets, kept as a plain word */
};
extern CTable g_carDataBase;
extern CTable g_courseDataBase;
extern CTable g_raceDataBase;
extern unsigned char g_cellCopy[];
extern const int s_cellSize[];
extern "C" char *_ZN2DB9CDataBase6LookupEPKciPij(CTable *t, char *key, int i, int *index, int count);

/* A record found in a database table. */
struct Rec {
    char *rec;
    int m4;
};

/* A car's record, as the car lookup leaves it. */
struct Row {
    char *rec;
    int m4[3];
};

/* The race the player chose (its record in the race table). */
struct Param {
    char *rec;
    int b;
};
extern Param g_sequenceRaceRow;
extern int g_selectedMode;

extern "C" void _ZN6Select15CResultMenuDataC1Ev(void *);
extern "C" void _ZN6Select15CResultMenuDataD1Ev(void *);
extern "C" void _ZN6Select15CResultMenuData4InitEv(void *);
extern "C" void _ZN6Select15CRaceResultDataC1Ev(void *);
extern "C" void _ZN6Select15CRaceResultDataD1Ev(void *);
extern "C" void _ZN6Select15CRaceResultData4InitEv(void *);
extern "C" void _ZN6Select23CWirelessRaceResultDataC1Ev(void *);
extern "C" void _ZN6Select23CWirelessRaceResultDataD1Ev(void *);

/* A request to the screen manager to open a screen. */
struct ScreenReq {
    ScreenReq() { _ZN6Select15CResultMenuDataC1Ev(this); }
    ~ScreenReq() { _ZN6Select15CResultMenuDataD1Ev(this); }
    void Reset() { _ZN6Select15CResultMenuData4InitEv(this); }
    int m0[2];
    unsigned char isClient;
    unsigned int mode;
    unsigned char useMiles;
    unsigned char finished;
    unsigned char ghostSavable;
    int m20[3];
};

/* The result of the race just run: the finishing times by position, the player's lap times,
   the player's position and the best lap times. */
struct RaceResult {
    char p0[120];
    int time[14];
    float lap[3];
    int me;
    int best[3];
};
extern RaceResult g_raceResult;

/* The result screen's message: the player's place, car and times. */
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
    int m116;
    int m120;
    int m124;
};

/* The ranking screen's list: one line per console. */
struct RankLine {
    int rank;
    int car;
    int gap;
    int movieAnswer;
    char name[12];
};
struct RankMsg {
    RankMsg() { _ZN6Select23CWirelessRaceResultDataC1Ev(this); }
    ~RankMsg() { _ZN6Select23CWirelessRaceResultDataD1Ev(this); }
    void *vt;
    int m4;
    int count;
    RankLine line[8];
};
extern "C" {
void _ZN9ScreenMgr13SetResultMenuERK14ResultMenuData(ScreenMgr *, ScreenReq *);
void _ZN9ScreenMgr13SetRaceResultERK14RaceResultData(ScreenMgr *, ResultMsg *);
void _ZN9ScreenMgr21SetWirelessRaceResultERK22WirelessRaceResultData(ScreenMgr *, RankMsg *);
void _ZN9ScreenMgr11RequestMenuEi(ScreenMgr *, int);
}
extern int g_selectedCourse;

/* Finds the car whose SelectNum is the given number. */
#define FIND_CAR(out, num)                                                               \
    do {                                                                                 \
        Row *o_ = (out);                                                                 \
        int key_ = (num);                                                                \
        int i_;                                                                          \
        for (i_ = 0; i_ < g_carDataBase.count; i_++) {                                        \
            memcpy(g_cellCopy, ((DB::CDataBase *)&g_carDataBase)->Get("SelectNum", 0, 0, i_), s_cellSize[1]);   \
            if (key_ == g_cellCopy[0])                                                     \
                break;                                                                   \
        }                                                                                \
        char *p_ = _ZN2DB9CDataBase6LookupEPKciPij(&g_carDataBase, 0, i_, (int *)g_carDataBase.index, g_carDataBase.count);           \
        if (p_)                                                                          \
            o_->rec = _ZN2DB9CDataBase6LookupEPKciPij(&g_carDataBase, p_, 0, (int *)g_carDataBase.index, g_carDataBase.count);        \
        else                                                                             \
            o_->rec = 0;                                                                 \
    } while (0)

/* The same search, with the cell taken in a statement of its own. */
#define FIND_CAR_ROW(out, num)                                                               \
    do {                                                                                 \
        Row *o_ = (out);                                                                 \
        int key_ = (num);                                                                \
        int i_;                                                                          \
        for (i_ = 0; i_ < g_carDataBase.count; i_++) {                                        \
            char *f_ = ((DB::CDataBase *)&g_carDataBase)->Get("SelectNum", 0, 0, i_);              \
            memcpy(g_cellCopy, f_, s_cellSize[1]);   \
            if (key_ == g_cellCopy[0])                                                     \
                break;                                                                   \
        }                                                                                \
        char *p_ = _ZN2DB9CDataBase6LookupEPKciPij(&g_carDataBase, 0, i_, (int *)g_carDataBase.index, g_carDataBase.count);           \
        if (p_)                                                                          \
            o_->rec = _ZN2DB9CDataBase6LookupEPKciPij(&g_carDataBase, p_, 0, (int *)g_carDataBase.index, g_carDataBase.count);        \
        else                                                                             \
            o_->rec = 0;                                                                 \
    } while (0)

/* The course's index in its table. The table is reached through a pointer: its fields are then
   read after the row's copy is stored, as retail does. */
inline int CourseIndex(Rec c)
{
    CTable *t = &g_courseDataBase;
    return ((DB::CDataBase *)t)->Find(c.rec, (int *)t->index, t->count);
}

/* The record of the course the player chose. */
inline Rec ChosenCourse(Param sel)
{
    Rec r;
    char *n = ((DB::CDataBase *)&g_raceDataBase)->Get("CourseNumber", sel.rec, 0, 0);
    if (n)
        r.rec = _ZN2DB9CDataBase6LookupEPKciPij(&g_courseDataBase, n, 0, (int *)g_courseDataBase.index, g_courseDataBase.count);
    else
        r.rec = 0;
    return r;
}

extern short g_wirelessScriptTable[];
extern unsigned char g_wirelessScriptCode[];
extern int g_autoSave;
extern unsigned char g_gameSaved;

/* This object file's own data: the two racers of a wireless battle (names, name pointers and
   per racer values) and the state of the session. */
bool g_sessionStarted;
Racer g_racers[2];
char g_racerNames[2][8];
char *g_racerNamePtrs[2];
int g_racerGroups[2];
int g_racerColours[2];
int g_racerCars[2];
int g_racerPercent[2];
int g_racerGames[2];
int g_racerRanks[2];
int g_racerListFrames;
int g_joinStep;
unsigned char g_lobbyPreviewLoading;
int g_lobbyPreviewRequest;
int g_lobbyPreviewLoadingCar;
unsigned char g_lobbyPreviewActive;
Racer g_localRacer;
NetEntry g_localEntry;
int g_hosting;
int g_joinChoice;
int g_sessionEndReason;
struct Tri {
    int v[3];
};
/* What the race needs to start: the chosen event, random seeds, the course's records, the
   cars and the options. Separate globals (each field is addressed on its own in retail). */
int g_chosenMusicMenu; /* the chosen event */
unsigned int g_chosenSeed; /* the first random seed */
unsigned int g_chosenRivalSeed; /* the second random seed */
int g_chosenRecordTime; /* the course record */
int g_chosenRecordLapTime; /* the course lap record */
Tri g_chosenRecordSplits[3]; /* three more course values */
int g_chosenPlayers; /* set to 1 when a race is set up */
int g_chosenCar[2]; /* the two cars */
int g_chosenCarColour[2]; /* their colours */
int g_chosenCarOption[2]; /* their options */
int g_chosenUseMiles; /* the race settings value */

/* The pad: buttons held (with repeat) and buttons newly pressed. */
namespace Controller {
class CCustomController {
public:
    int Held(int mask) { return held & mask; }
    int Trig(int mask) { return pressed & mask; }
    int m0[2];
    int held;
    int m12;
    int pressed;
};
}
extern Controller::CCustomController g_pad[1];

/* The network race's message display. */
extern char g_bgm[];
extern "C" void BgmStopAndClear(char *);
extern "C" void BgmStartGame(char *, int);
extern "C" int BgmPauseMusic(char *);
extern "C" int BgmResumeMusic(char *);

/* Sets the player's team and car, finds the course chosen in the lobby and takes its
   settings, then shows the race entry (event 12). */
#define PICK_COURSE(team)                                                                \
    do {                                                                                 \
        SelectWirelessBattle((team), selectedCar);                                                         \
        Row car_;                                                                        \
        FIND_CAR(&car_, selectedCar);                                                           \
        char *f_ = ((DB::CDataBase *)&g_carDataBase)->Get("Class", car_.rec, 0, 0);                        \
        memcpy(g_cellCopy, f_, s_cellSize[1]);                                               \
        int cls_ = g_cellCopy[0] - 1;                                                      \
        int index_ = CourseIndex(ChosenCourse(g_sequenceRaceRow));                                \
        int n_ = cls_ * 24 + index_;                                                     \
        g_chosenRecordLapTime = lapRecord[n_];                                                            \
        g_chosenRecordTime = courseRecord[n_];                                                             \
        FinishMenu(&g_screenManager);                                                             \
        queue.Push(12);                                                                  \
    } while (0)

namespace Ng {
class CJob {
public:
    virtual void Begin() = 0;
    virtual int Step() = 0;
    virtual void End() = 0;
};
}

namespace System {
class CGameModeJob {
public:
    void RequestMode(int mode);
    unsigned int Rand()
    {
        seed = seed * 0x19660d + 0x3c6ef35f;
        return seed;
    }
    int m0[4];
    unsigned int seed;
};
}
extern System::CGameModeJob g_gameModeJob;

namespace Sequence {
/* The base of every mode job. Its two virtual functions after the job's own (named here by
   their vtable slot) run a state handler and send the script an event. */
class CModeJob : public Ng::CJob {
public:
    virtual void f_3(int);
    virtual void f_4();
    int DeliverEvent(int state, int event);
};

/* A queue of sixteen state events, read at head and written at tail. */
class CStateQueue {
public:
    CStateQueue() { head = tail = 0; }
    void Push(int v)
    {
        buf[tail++] = v;
        tail &= 15;
    }
    int Pop()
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

class CWirelessBattleModeJob : public CModeJob {
public:
    typedef void (CWirelessBattleModeJob::*State)();

    CWirelessBattleModeJob();
    virtual ~CWirelessBattleModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void f_3(int i) { (this->*states[i])(); }
    virtual void f_4() { queue.Push(3); }

    int RunScriptFrame();
    void StoreKeptSettings();
    void TakeLobbySettings();
    void ClearSession();
    void ResetSessionAndRaceData();

    void WirelessState0Idle();
    void WirelessState1Advance();
    void WirelessState2LeaveToMainMenu();
    void WirelessState3Reset();
    void WirelessState4Lobby();
    void WirelessState5Idle();
    void WirelessState6WaitScreens();
    void WirelessState7LobbyStep();
    void WirelessState8LobbyScreen();
    void WirelessState9NextScreen();
    void WirelessState10OpenLobby();
    void WirelessState11InLobby();
    void WirelessState12LobbyMessage();
    void WirelessState13RaceEntry();
    void WirelessState14Idle();
    void WirelessState15WaitScreen();
    void WirelessState16CloseLobby();
    void WirelessState17Result();
    void WirelessState18UpdateScreens();
    void WirelessState19Idle();
    void WirelessState20Lobby();
    void WirelessState21Idle();
    void WirelessState22Message();
    void WirelessState23MessageClosed();
    void WirelessState24Idle();
    void WirelessState25StickCheckStart();
    void WirelessState26StickCheckDone();
    void WirelessState27Idle();
    void WirelessState28LoadStart();
    void WirelessState29LoadDone();
    void WirelessState30Idle();
    void WirelessState31FlushSettings();
    void WirelessState32SaveStart();
    void WirelessState33SaveDone();
    void WirelessState34Idle();
    void WirelessState35StickErrorMessage();
    void WirelessState36MessageClosed();
    void WirelessState37Idle();
    void WirelessState38SaveMessage();
    void WirelessState39MessageClosed();
    void WirelessState40Idle();

    int state;
    int m8[11];
    short *table;
    unsigned char *code;
    bool entered;
    int currentState;
    int frames;
    CStateQueue queue;
    State states[41];
    int m472;
    int courseRecord[336];
    int lapRecord[336];
    int selectedCar;
    int team;
    int carColor;
    int bgmMenuNo;
    int gamesPlayed;
    int gamesWon;
    int useMiles;
    char *playerName;
    int group;
    int rank;
    unsigned int m3204;
    unsigned int m3208;
    signed char cancelHeldFrames;
    bool clientLinkReported;
    int clearedOnReset3216;
};
}

bool IsLinkUsable(void);
void EndSession(void);

/* @implements 0x00d46c us _ZN8Sequence22CWirelessBattleModeJobC2Ev
   WHAT IT DOES: Constructs the wireless battle mode job: an empty event queue, the table of
   state handlers and the job's script. */
/* @implements 0x00d8e8 us _ZN8Sequence22CWirelessBattleModeJobC1Ev
   WHAT IT DOES: The same constructor, for a complete object. */
Sequence::CWirelessBattleModeJob::CWirelessBattleModeJob()
{
    states[0] = &CWirelessBattleModeJob::WirelessState0Idle;
    states[1] = &CWirelessBattleModeJob::WirelessState1Advance;
    states[2] = &CWirelessBattleModeJob::WirelessState2LeaveToMainMenu;
    states[3] = &CWirelessBattleModeJob::WirelessState3Reset;
    states[4] = &CWirelessBattleModeJob::WirelessState4Lobby;
    states[5] = &CWirelessBattleModeJob::WirelessState5Idle;
    states[6] = &CWirelessBattleModeJob::WirelessState6WaitScreens;
    states[7] = &CWirelessBattleModeJob::WirelessState7LobbyStep;
    states[8] = &CWirelessBattleModeJob::WirelessState8LobbyScreen;
    states[9] = &CWirelessBattleModeJob::WirelessState9NextScreen;
    states[10] = &CWirelessBattleModeJob::WirelessState10OpenLobby;
    states[11] = &CWirelessBattleModeJob::WirelessState11InLobby;
    states[12] = &CWirelessBattleModeJob::WirelessState12LobbyMessage;
    states[13] = &CWirelessBattleModeJob::WirelessState13RaceEntry;
    states[14] = &CWirelessBattleModeJob::WirelessState14Idle;
    states[15] = &CWirelessBattleModeJob::WirelessState15WaitScreen;
    states[16] = &CWirelessBattleModeJob::WirelessState16CloseLobby;
    states[17] = &CWirelessBattleModeJob::WirelessState17Result;
    states[18] = &CWirelessBattleModeJob::WirelessState18UpdateScreens;
    states[19] = &CWirelessBattleModeJob::WirelessState19Idle;
    states[20] = &CWirelessBattleModeJob::WirelessState20Lobby;
    states[21] = &CWirelessBattleModeJob::WirelessState21Idle;
    states[22] = &CWirelessBattleModeJob::WirelessState22Message;
    states[23] = &CWirelessBattleModeJob::WirelessState23MessageClosed;
    states[24] = &CWirelessBattleModeJob::WirelessState24Idle;
    states[25] = &CWirelessBattleModeJob::WirelessState25StickCheckStart;
    states[26] = &CWirelessBattleModeJob::WirelessState26StickCheckDone;
    states[27] = &CWirelessBattleModeJob::WirelessState27Idle;
    states[28] = &CWirelessBattleModeJob::WirelessState28LoadStart;
    states[29] = &CWirelessBattleModeJob::WirelessState29LoadDone;
    states[30] = &CWirelessBattleModeJob::WirelessState30Idle;
    states[31] = &CWirelessBattleModeJob::WirelessState31FlushSettings;
    states[32] = &CWirelessBattleModeJob::WirelessState32SaveStart;
    states[33] = &CWirelessBattleModeJob::WirelessState33SaveDone;
    states[34] = &CWirelessBattleModeJob::WirelessState34Idle;
    states[35] = &CWirelessBattleModeJob::WirelessState35StickErrorMessage;
    states[36] = &CWirelessBattleModeJob::WirelessState36MessageClosed;
    states[37] = &CWirelessBattleModeJob::WirelessState37Idle;
    states[38] = &CWirelessBattleModeJob::WirelessState38SaveMessage;
    states[39] = &CWirelessBattleModeJob::WirelessState39MessageClosed;
    states[40] = &CWirelessBattleModeJob::WirelessState40Idle;
    table = g_wirelessScriptTable;
    code = g_wirelessScriptCode;
}

/* @implements 0x00dd64 us _ZN8Sequence22CWirelessBattleModeJob5BeginEv
   WHAT IT DOES: Starts the mode from its first state, with a copy of the race settings it may
   change. */
void Sequence::CWirelessBattleModeJob::Begin()
{
    RaceSettings *g = &g_gameSaveData;
    int i;

    frames = 0;
    for (i = 0; i < 336; i++) {
        courseRecord[i] = g->courseRecord[i];
        lapRecord[i] = g->lapRecord[i];
    }
    selectedCar = g->selectedCar;
    entered = 1;
    playerName = g->playerName;
    team = g->team;
    carColor = g->carColor;
    bgmMenuNo = g->bgmMenuNo;
    gamesPlayed = g->gamesPlayed;
    gamesWon = g->gamesWon;
    useMiles = g->useMiles;
    frames = 0;
    state = 0;
    currentState = 0;
}

/* @implements 0x00ddf8 us _ZN8Sequence22CWirelessBattleModeJob4StepEv
   WHAT IT DOES: Runs one frame of the mode inside the network session's frame: it opens the
   session's frame, polls the session, runs the mode's frame and closes the session's frame. */
int Sequence::CWirelessBattleModeJob::Step()
{
    NetSessionLock(&g_netSession, 84);
    NetSessionFrame(&g_netSession);
    int r = RunScriptFrame();
    NetSessionUnlock(&g_netSession, 84);
    return r;
}

/* @implements 0x00de58 us RunScriptFrame
   WHAT IT DOES: One frame of the mode, unless the game is paused: on the first frame of a state
   it sends the script the state's entry event; every frame it sends the update event, letting
   the script react to each queued event, and counts the frames spent in the state. Then,
   depending on the state, it updates the menu screens, or (in two states, while paused) keeps
   the network wait going. */
int Sequence::CWirelessBattleModeJob::RunScriptFrame()
{
    int v;

    if (!g_mainLoopJob->paused) {
        if (entered) {
            queue.Push(0);
            while ((v = queue.Pop()) >= 0)
                DeliverEvent(currentState, v);
        }
        entered = 0;
        queue.Push(1);
        int s = currentState;
        while ((v = queue.Pop()) >= 0)
            DeliverEvent(s, v);
        frames++;
    }
    switch (currentState) {
    case 7:
    case 18:
    case 20:
        break;
    case 10:
        if (g_mainLoopJob->paused)
            GetRulesResult();
        break;
    case 11:
        if (g_mainLoopJob->paused)
            StepRaceRulesAndEffects();
        break;
    default:
        UpdateScreens(&g_screenManager);
        break;
    }
    return 0;
}

/* @implements 0x00e034 us _ZN8Sequence22CWirelessBattleModeJob3EndEv
   WHAT IT DOES: Leaves the mode: ends the network session and writes back the two race
   settings the mode keeps. */
void Sequence::CWirelessBattleModeJob::End()
{
    EndNetSession((void *)&g_netSession);
    StoreKeptSettings();
}

/* @implements 0x00e068 us StoreKeptSettings
   WHAT IT DOES: Writes the mode's two kept settings back into the race settings. */
void Sequence::CWirelessBattleModeJob::StoreKeptSettings()
{
    g_gameSaveData.gamesPlayed = gamesPlayed;
    g_gameSaveData.gamesWon = gamesWon;
}

/* @implements 0x00e084 us TakeLobbySettings
   WHAT IT DOES: Asks the lobby screen for the race settings the player chose and keeps the
   course and the second setting. */
void Sequence::CWirelessBattleModeJob::TakeLobbySettings()
{
    LobbyReply r;
    g_screenManager.screen->v3(&r, 0);
    carColor = r.carColor;
    bgmMenuNo = r.bgmMenuNo;
}

/* @implements 0x00e0f4 us WirelessState0Idle
   WHAT IT DOES: State 0: nothing to do. */
void Sequence::CWirelessBattleModeJob::WirelessState0Idle()
{
}

/* @implements 0x00e0fc us WirelessState1Advance
   WHAT IT DOES: State 1: sends the script event 2. */
void Sequence::CWirelessBattleModeJob::WirelessState1Advance()
{
    queue.Push(2);
}

/* @implements 0x00e12c us ClearSession
   WHAT IT DOES: Clears the racers' names and values and the session's counters. */
void Sequence::CWirelessBattleModeJob::ClearSession()
{
    memset(g_racerNames, 0, sizeof(g_racerNames));
    memset(g_racerNamePtrs, 0, sizeof(g_racerNamePtrs));
    memset(g_racerGroups, 0, sizeof(g_racerGroups));
    memset(g_racerColours, 0, sizeof(g_racerColours));
    memset(g_racerCars, 0, sizeof(g_racerCars));
    memset(g_racerPercent, 0, sizeof(g_racerPercent));
    memset(g_racerGames, 0, sizeof(g_racerGames));
    memset(g_racerRanks, 0, sizeof(g_racerRanks));
    g_racerListFrames = 0;
    g_joinStep = 0;
    g_lobbyPreviewLoading = 0;
    g_lobbyPreviewRequest = 0;
    g_lobbyPreviewLoadingCar = 0;
    g_lobbyPreviewActive = 0;
    g_joinChoice = 0;
    clientLinkReported = 0;
}

/* @implements 0x00e21c us WirelessState3Reset
   WHAT IT DOES: State 3: resets the session and this mode's race data. */
void Sequence::CWirelessBattleModeJob::WirelessState3Reset()
{
    ResetSessionAndRaceData();
}

/* @implements 0x00e238 us ResetSessionAndRaceData
   WHAT IT DOES: Ends any network session, clears the race data this mode exchanges, puts the
   player's name into both name slots and sets the default colours. */
void Sequence::CWirelessBattleModeJob::ResetSessionAndRaceData()
{
    EndNetSession((void *)&g_netSession);
    clearedOnReset3216 = 0;
    g_sessionStarted = 0;
    ClearSession();
    strncpy(g_localRacer.name, playerName, 9);
    strncpy(g_localEntry.name, playerName, 9);
    g_localEntry.colours = (g_localEntry.colours & 0xffff) + (0xfbe0 << 16);
    g_localEntry.colours = (g_localEntry.colours & 0xffff8000) + 0x1ff;
}

/* @implements 0x00e2c8 us IsLinkUsable
   WHAT IT DOES: Tells whether the network link is usable: true when no session is active, or
   when the link is not in one of its three failure states. */
bool IsLinkUsable(void)
{
    if (!g_sessionStarted)
        return 1;
    int s = AdhocGetState(g_adhocControl);
    int failed = s >= 8 && s <= 10;
    return failed == 0;
}

/* @implements 0x00e30c us EndSession
   WHAT IT DOES: Ends the network session and marks it inactive. */
void EndSession(void)
{
    g_sessionStarted = 0;
    EndNetSession((void *)&g_netSession);
}

/* @draft 0x00e334 us WirelessState4Lobby
   WHAT IT DOES: State 4: the wireless lobby itself, run every frame. It draws two random
   numbers for the session, tells the lobby screen how the link is (and whether this console
   hosts), and follows the session's state: it lists the consoles found while searching (state
   8), collects the two racers' names, cars, colours and records once a race is agreed (states
   12 and 2, after three seconds), and reports a lost or refused connection (states 6 and 4).
   It then acts on the lobby screen's request: host a race (1), join one (2), pick a session
   to join (5), cancel the search (6), leave (7), show the consoles in the chosen session (8)
   or end the session (9). It previews the car the player points at, and when the player
   leaves the screen it ends the session (event 6); when the screen is done it takes the race
   settings, the random seeds, the course records and the player's car for the race and moves
   on (event 4).
   HOW: the console list is ended by a `break` when not every member is ready; the refused arm of
   a join is written first; each empty racer place is passed over with `continue`.
   Remaining difference: 2 of 1613 words, the size agrees: retail loads the course record (+6b4)
   before the lap record (+6b8), here the other way round. Both loads have the same priority, but
   the lap record's register is written again by the event queue's address (12 insns wait for it,
   11 for the course record), so it goes first. Another type for the record time (long) moves its
   store, and storing both through one inline call swaps the registers.
   Also without effect: the two values read into locals first, in either order; the statements
   swapped (6 words); either record array, or both, as long (17 words and more). */
void Sequence::CWirelessBattleModeJob::WirelessState4Lobby()
{
    m3204 = g_gameModeJob.Rand();
    m3208 = g_gameModeJob.Rand();
    int link = AdhocGetState(g_adhocControl);
    int st = g_netSession.state;
    if (st == 8) {
        LinkMsg msg;
        msg.ok = IsLinkUsable();
        g_screenManager.screen->v2(&msg, 0);
    } else if (g_netSession.mode == 1 && !clientLinkReported) {
        LinkMsg msg;
        msg.ok = IsLinkUsable();
        g_screenManager.screen->v2(&msg, 0);
        clientLinkReported = 1;
    }
    if (st == 11)
        g_screenManager.screen->v13();
    else if (g_sessionStarted && (link == 11 || st == 4 || st == 10 || st == 9))
        g_screenManager.screen->v11();
    else if (!IsLinkUsable())
        g_screenManager.screen->v12();

    if (st == 8) {
        NetEntry *e = g_netSession.Entries();
        ConsoleList list;
        int n = 0;
        for (int i = 0; i < 8; i++) {
            if (!e[i].active)
                continue;
            if (e[i].state != 1)
                continue;
            sprintf(list.name[n], "%s", e[i].name);
            list.games[n] = e[i].record & 0xffffff;
            list.pct[n] = (e[i].record & 0xff000000) >> 24;
            list.car[n] = e[i].car;
            n++;
        }
        list.count = n;
        if (n == 8)
            _ZN11CNetSession17StopTakingMembersEb(&g_netSession, 1);
        for (; n < 8; n++)
            ;
        g_screenManager.screen->v2(&list, 0);
    }
    if (st == 12) {
        g_racerListFrames++;
        if (g_joinStep == 0 && g_racerListFrames > 180) {
            g_joinStep = 1;
            for (int i = 0; i < 2; i++)
                g_racerNamePtrs[i] = g_racerNames[i];
            RacerList rl;
            rl.names = g_racerNamePtrs;
            rl.group = g_racerGroups;
            rl.color = g_racerColours;
            rl.car = g_racerCars;
            rl.pct = g_racerPercent;
            rl.games = g_racerGames;
            rl.rank = g_racerRanks;
            Racer *racers = g_netSession.Racers();
            int n = 0;
            for (int i = 0; i < 2; i++) {
                g_racers[i] = racers[i];
                if (!racers[i].IsPresent())
                    continue;
                sprintf(g_racerNames[n], "%s", racers[i].name);
                g_racerGroups[n] = (racers[i].flags & 0x1c) >> 2;
                g_racerColours[n] = racers[i].color;
                g_racerCars[n] = racers[i].car;
                g_racerPercent[n] = racers[i].record >> 24;
                g_racerGames[n] = racers[i].record & 0xffffff;
                g_racerRanks[n] = racers[i].flags & 3;
                n++;
            }
            rl.count = n;
            for (; n < 2; n++)
                g_racerNames[n][0] = 0;
            g_screenManager.screen->v2(&rl, 0);
        } else if (g_joinStep == 1) {
            Racer *racers = g_netSession.Racers();
            int n = 0;
            for (int i = 0; i < 2; i++) {
                g_racers[i] = racers[i];
                if (!racers[i].IsPresent())
                    continue;
                sprintf(g_racerNames[n], "%s", racers[i].name);
                g_racerGroups[n] = (racers[i].flags & 0x1c) >> 2;
                g_racerColours[n] = racers[i].color;
                g_racerCars[n] = racers[i].car;
                g_racerPercent[n] = racers[i].record >> 24;
                g_racerGames[n] = racers[i].record & 0xffffff;
                g_racerRanks[n] = racers[i].flags & 3;
                n++;
            }
        }
    }
    if (st == 2) {
        g_racerListFrames++;
        if (g_joinStep == 0 && g_racerListFrames > 180) {
            g_joinStep = 1;
            for (int i = 0; i < 2; i++)
                g_racerNamePtrs[i] = g_racerNames[i];
            RacerList rl;
            rl.names = g_racerNamePtrs;
            rl.group = g_racerGroups;
            rl.color = g_racerColours;
            rl.car = g_racerCars;
            rl.pct = g_racerPercent;
            rl.games = g_racerGames;
            rl.rank = g_racerRanks;
            Racer *racers = g_netSession.Racers();
            int n = 0;
            for (int i = 0; i < 2; i++) {
                g_racers[i] = racers[i];
                if (!racers[i].IsPresent())
                    continue;
                sprintf(g_racerNames[n], "%s", racers[i].name);
                g_racerGroups[n] = (racers[i].flags & 0x1c) >> 2;
                g_racerColours[n] = racers[i].color;
                g_racerCars[n] = racers[i].car;
                g_racerPercent[n] = racers[i].record >> 24;
                g_racerGames[n] = racers[i].record & 0xffffff;
                g_racerRanks[n] = racers[i].flags & 3;
                n++;
            }
            rl.count = n;
            for (; n < 2; n++)
                g_racerNames[n][0] = 0;
            if (rl.count == 0 && AdhocGetState(g_adhocControl) == 5)
                EndNetSession((void *)&g_netSession);
            g_screenManager.screen->v2(&rl, 0);
        } else if (g_joinStep == 1) {
            Racer *racers = g_netSession.Racers();
            int n = 0;
            for (int i = 0; i < 2; i++) {
                g_racers[i] = racers[i];
                if (!racers[i].IsPresent())
                    continue;
                sprintf(g_racerNames[n], "%s", racers[i].name);
                g_racerGroups[n] = (racers[i].flags & 0x1c) >> 2;
                g_racerColours[n] = racers[i].color;
                g_racerCars[n] = racers[i].car;
                g_racerPercent[n] = racers[i].record >> 24;
                g_racerGames[n] = racers[i].record & 0xffffff;
                g_racerRanks[n] = racers[i].flags & 3;
                n++;
            }
        }
    }
    if (st == 6 && g_joinStep == 2) {
        g_joinStep = 3;
        RefusedMsg m;
        m.permitted = 1;
        g_screenManager.screen->v2(&m, 0);
        if (!NetSessionHasJoined(&g_netSession)) {
            ResetSequence((CSequence *)g_sequence);
            queue.Push(7);
        }
    } else if (st == 4) {
        if (g_joinStep == 2) {
            g_joinStep = 3;
            if (AdhocGetState(g_adhocControl) == 5)
                EndNetSession((void *)&g_netSession);
            RefusedMsg m;
            m.permitted = 0;
            g_screenManager.screen->v2(&m, 0);
        }
    } else if (!_ZN11CNetSession12IsOpenToJoinEv(&g_netSession) && g_joinStep == 3) {
        g_joinStep = 4;
        LostMsg m;
        m.sessionClosed = 1;
        g_screenManager.screen->v2(&m, 0);
    }

    switch (g_screenManager.screen->v10(2)) {
    case 1: {
        ClearSession();
        int pct = 0;
        if (gamesPlayed)
            pct = gamesWon * 100 / gamesPlayed;
        g_localEntry.SetWinPercent(pct);
        g_localEntry.SetGames(gamesPlayed);
        HostReply h;
        g_screenManager.screen->v3(&h, 0);
        group = h.group;
        team = h.color;
        rank = h.rank;
        EndNetSession((void *)&g_netSession);
        g_localRacer.color = team;
        g_localRacer.SetWinPercent(pct);
        g_localRacer.SetGames(gamesPlayed);
        g_localRacer.SetRank(rank);
        g_localRacer.SetGroup(group);
        g_sessionStarted = 1;
        g_hosting = 0;
        _ZN11CNetSession5StartEiP3RecP5Entry(&g_netSession, 0, &g_localRacer, &g_localEntry);
        g_racerListFrames = 0;
        g_joinStep = 0;
        break;
    }
    case 2:
        ClearSession();
        EndNetSession((void *)&g_netSession);
        g_sessionStarted = 1;
        g_hosting = 1;
        _ZN11CNetSession5StartEiP3RecP5Entry(&g_netSession, 1, &g_localRacer, &g_localEntry);
        g_racerListFrames = 0;
        g_joinStep = 0;
        break;
    case 5: {
        JoinReply j;
        g_screenManager.screen->v3(&j, 0);
        g_racerListFrames = 0;
        g_joinChoice = j.index;
        g_joinStep = 2;
        if (st == 2) {
            Racer *e = _ZN11CNetSession17FindHostSeenByMacEPKc(&g_netSession, g_racers[j.index].id);
            if (!e) {
                g_joinStep = 3;
                RefusedMsg m;
                m.permitted = 0;
                g_screenManager.screen->v2(&m, 0);
            } else {
                NetEntry *me = g_netSession.Entries();
                team = e->color;
                rank = e->flags & 3;
                int pct = 0;
                if (gamesPlayed)
                    pct = gamesWon * 100 / gamesPlayed;
                me->SetWinPercent(pct);
                me->SetGames(gamesPlayed);
                _ZN11CNetSession11RequestJoinEP3Rec(&g_netSession, e);
            }
        }
        break;
    }
    case 6:
        _ZN11CNetSession17StopTakingMembersEb(&g_netSession, 1);
        break;
    case 7:
        EndSession();
        break;
    case 8: {
        if (g_wirelessLobbyFlag)
            g_wirelessLobbyFlag = 0;
        ConsoleList list;
        LobbyReply r;
        g_screenManager.screen->v3(&r, 0);
        selectedCar = r.car;
        NetEntry *me = g_netSession.Entries();
        EmblemReply q;
        g_screenManager.screen->v3(&q, 0);
        int em = q.bodyColour[selectedCar];
        if (em) {
            me->colours &= ~0x8000;
            unsigned int c = _Z19GetBodyColourPackedi(em - 1);
            me->colours = (me->colours & 0xffff)
                + (((c >> 19) << 27) + (((c >> 10) & 0x3f) << 21) + (((c & 0xff) >> 3) << 16));
            unsigned int d = _Z20GetLightColourPackedi(em - 1);
            unsigned int red = (d >> 16) & 0xff;
            unsigned int green = (d >> 8) & 0xff;
            unsigned int blue = d & 0xff;
            me->colours = (me->colours & 0xffff8000) + (((red >> 3) << 10) + ((green >> 3) << 5) + (blue >> 3));
        } else {
            me->colours |= 0x8000;
        }
        if (me->car != selectedCar)
            me->car = selectedCar;
        _ZN11CNetSession19AnnounceMemberEntryEv(&g_netSession);
        int n = 0;
        for (int k = 0; k < 8; k++) {
            NetEntry *e = _ZN11CNetSession18FindMemberByNumberEi(&g_netSession, k);
            if (e) {
                sprintf(list.name[n], "%s", e->name);
                list.games[n] = e->record & 0xffffff;
                list.pct[n] = (e->record & 0xff000000) >> 24;
                list.car[n] = e->car;
                n++;
            }
        }
        list.count = n;
        for (; n < 8; n++)
            list.name[n][0] = 0;
        g_screenManager.screen->v2(&list, 0);
        _ZN11CNetSession8SetReadyEb(&g_netSession, 1);
        if (!NetSessionAllMembersReady(&g_netSession))
            break;
        FinishMenu(&g_screenManager);
        break;
    }
    case 9:
        EndNetSession((void *)&g_netSession);
        break;
    }

    int car = g_screenManager.screen->v10(7);
    if (car < 0) {
        car = 0;
        if (g_lobbyPreviewActive) {
            g_lobbyPreviewActive = 0;
            g_lobbyPreviewRequest = 0;
            g_lobbyPreviewLoading = 0;
            _ZN9CSequence12RequestResetEv(g_sequence);
        }
    }
    if (car == 0 && !g_lobbyPreviewLoading && g_lobbyPreviewRequest != 0)
        car = g_lobbyPreviewRequest;
    if (car != 0) {
        g_lobbyPreviewRequest = car;
        if (!g_lobbyPreviewLoading && !IsSequenceBusy((CSequence *)g_sequence)) {
            Row c;
            FIND_CAR_ROW(&c, car);
            _ZN9CSequence8SetRivalEi4Pair(g_sequence, 0, &c);
            _ZN9CSequence17SetSequenceNumberEi(g_sequence, 4);
            StartSequence((CSequence *)g_sequence, 1);
            g_lobbyPreviewLoadingCar = car;
            g_lobbyPreviewActive = 1;
            g_lobbyPreviewLoading = 1;
        }
    }
    if (g_lobbyPreviewLoading && !IsSequenceBusy((CSequence *)g_sequence)) {
        g_lobbyPreviewLoading = 0;
        if (g_lobbyPreviewLoadingCar == g_lobbyPreviewRequest) {
            g_lobbyPreviewRequest = 0;
            ModelMsg mm;
            mm.Reset();
            mm.mdl = FindNamedData((CSequence *)g_sequence, "Mdl");
            mm.tex = FindNamedData((CSequence *)g_sequence, "Tex");
            mm.clut = FindNamedData((CSequence *)g_sequence, "Clut");
            mm.ref = FindNamedData((CSequence *)g_sequence, "Ref");
            g_screenManager.screen->v2(&mm, 0);
        }
    }

    g_screenManager.screen->v10(3);
    if (g_screenManager.screen->v10(6) == 2) {
        EndSession();
        TakeLobbySettings();
        StoreKeptSettings();
        queue.Push(6);
        return;
    }
    if (!g_screenManager.result)
        return;
    LobbyReply r;
    g_screenManager.screen->v3(&r, 0);
    g_selectedMode = r.mode;
    g_selectedCourse = 6;
    TakeLobbySettings();
    _ZN9CSequence11ClearRivalsEv(g_sequence);
    {
        EmblemReply q;
        g_screenManager.screen->v3(&q, 0);
        g_chosenEmblem = q.bodyColour[selectedCar] - 1;
    }
    g_chosenUseMiles = useMiles;
    g_chosenMusicMenu = bgmMenuNo;
    g_chosenSeed = g_gameModeJob.Rand();
    g_chosenRivalSeed = g_gameModeJob.Rand();
    SelectWirelessBattle(team, selectedCar);
    Row c;
    FIND_CAR_ROW(&c, selectedCar);
    char *f = ((DB::CDataBase *)&g_carDataBase)->Get("Class", c.rec, 0, 0);
    memcpy(g_cellCopy, f, s_cellSize[1]);
    int cls = g_cellCopy[0] - 1;
    int index = CourseIndex(ChosenCourse(g_sequenceRaceRow));
    int k = cls * 24 + index;
    g_chosenRecordLapTime = lapRecord[k];
    g_chosenRecordTime = courseRecord[k];
    g_chosenCar[0] = selectedCar;
    g_chosenCarColour[0] = carColor - 1;
    g_chosenCarOption[0] = 0;
    g_chosenPlayers = 1;
    queue.Push(4);
}

/* @implements 0x00fc68 us WirelessState5Idle
   WHAT IT DOES: State 5: nothing to do. */
void Sequence::CWirelessBattleModeJob::WirelessState5Idle()
{
}

/* @implements 0x00fc70 us WirelessState6WaitScreens
   WHAT IT DOES: State 6: sends the script event 2 once the screen manager is idle. */
void Sequence::CWirelessBattleModeJob::WirelessState6WaitScreens()
{
    if (g_screenManager.phase == 0)
        queue.Push(2);
}

/* @implements 0x00fcb4 us WirelessState2LeaveToMainMenu
   WHAT IT DOES: State 2: asks the game mode job to switch to mode 1 (the main menu). */
void Sequence::CWirelessBattleModeJob::WirelessState2LeaveToMainMenu()
{
    g_gameModeJob.RequestMode(1);
}

/* @implements 0x00fcd8 us WirelessState7LobbyStep
   WHAT IT DOES: State 7: sends event 2 when the lobby step is done; if the network session is
   down, stops the sound and sends event 7. */
void Sequence::CWirelessBattleModeJob::WirelessState7LobbyStep()
{
    if (WaitLinkPlayers())
        queue.Push(2);
    if (!NetSessionIsUp(&g_netSession) || !NetSessionHasJoined(&g_netSession)) {
        ResetSequence((CSequence *)g_sequence);
        queue.Push(7);
    }
}

/* @implements 0x00fd98 us WirelessState8LobbyScreen
   WHAT IT DOES: State 8: on its first frame starts the lobby screen and its music; later sends
   event 2 once the music has stopped. The screen manager is updated every frame. */
void Sequence::CWirelessBattleModeJob::WirelessState8LobbyScreen()
{
    if (frames == 1) {
        RunSequenceUntilIdle((CSequence *)g_sequence);
        BuildRaceSetup();
        StartSequence((CSequence *)g_sequence, 1);
    } else if (!IsSequenceBusy((CSequence *)g_sequence)) {
        queue.Push(2);
    }
    ShowLoadingScreen(&g_screenManager);
}

/* @implements 0x00fe44 us WirelessState9NextScreen
   WHAT IT DOES: State 9: on its first frame starts the next screen and its music; once the
   music has stopped it closes the screen manager's step, finishes the screen and sends event
   2; otherwise the screen manager is updated. */
void Sequence::CWirelessBattleModeJob::WirelessState9NextScreen()
{
    if (frames == 1) {
        BuildWirelessRaceSetup();
        StartSequence((CSequence *)g_sequence, 1);
    } else {
        if (IsSequenceBusy((CSequence *)g_sequence))
            goto update;
        RestartLoadingScreen(&g_screenManager);
        StartRaceRules();
        queue.Push(2);
        return;
    }
update:
    ShowLoadingScreen(&g_screenManager);
}

/* @implements 0x00fefc us WirelessState10OpenLobby
   WHAT IT DOES: State 10: clears the retry counter, opens the lobby, starts the network session
   if it is not running and sends event 2. */
void Sequence::CWirelessBattleModeJob::WirelessState10OpenLobby()
{
    cancelHeldFrames = 0;
    HandSetupToRules();
    if (!g_netSession.mode)
        _ZN11CNetSession9OpenLobbyEv(&g_netSession);
    queue.Push(2);
}

/* @implements 0x00ff74 us WirelessState11InLobby
   WHAT IT DOES: State 11: waits in the lobby. When the lobby closes, it ends the session for
   results 2 and 3 (remembering why, event 9) and goes on with event 5 otherwise. While the
   lobby is open, holding cancel or the second button for six frames after pressing it asks
   to leave (event 8). */
void Sequence::CWirelessBattleModeJob::WirelessState11InLobby()
{
    int r = GetRulesResult();
    if (r) {
        EndRaceKeepResults();
        BgmStopAndClear(g_bgm);
        if (r == 2 || r == 3) {
            EndSession();
            g_sessionEndReason = r;
            queue.Push(9);
        } else {
            queue.Push(5);
        }
        return;
    }
    if (TakeStartEvent() == 1)
        BgmStartGame(g_bgm, -1);
    if (g_pad[0].Trig(2) || g_pad[0].Trig(0x400000)) {
        cancelHeldFrames = 1;
    } else if (cancelHeldFrames > 0 && (g_pad[0].Held(2) || g_pad[0].Held(0x400000))) {
        cancelHeldFrames++;
        if (cancelHeldFrames >= 6) {
            cancelHeldFrames = 0;
            if (IsRaceRunning()) {
                BgmPauseMusic(g_bgm);
                queue.Push(8);
            }
        }
    } else {
        cancelHeldFrames = 0;
    }
}

/* @implements 0x010100 us WirelessState12LobbyMessage
   WHAT IT DOES: State 12: shows the lobby message for the session's role (1 when joining, 2
   when hosting). */
void Sequence::CWirelessBattleModeJob::WirelessState12LobbyMessage()
{
    LobbyMsg msg;
    int hosting = g_hosting != 0;
    msg.role = hosting + 1;
    GetSwgOverlay()->v2(&msg, 0);
}

/* @implements 0x010170 us WirelessState13RaceEntry
   WHAT IT DOES: State 13: waits for the race entry screen. When the player enters, it starts
   the session as host if it is not running; when the entry is cancelled it ends the session
   and leaves (event 10); when the entry fails, or the session drops while waiting, it shows
   the error and goes back (event 6). */
void Sequence::CWirelessBattleModeJob::WirelessState13RaceEntry()
{
    switch (StepRaceRulesAndEffects()) {
    case 2:
        if (!g_netSession.mode && NetSessionAllMembersReady(&g_netSession)) {
            BgmStopAndClear(g_bgm);
            _ZN11CNetSession15StartRaceAsHostEv(&g_netSession);
        }
        break;
    case 4:
    case 5:
        EndSession();
        BgmStopAndClear(g_bgm);
        queue.Push(10);
        break;
    case 1:
        BgmResumeMusic(g_bgm);
        queue.Push(6);
        break;
    default:
        if (NetSessionGetStatus(&g_netSession) != 7) {
            BgmResumeMusic(g_bgm);
            queue.Push(6);
        }
        break;
    }
}

/* @implements 0x010284 us WirelessState14Idle
   WHAT IT DOES: State 14: nothing to do. */
void Sequence::CWirelessBattleModeJob::WirelessState14Idle()
{
}

/* @implements 0x01028c us WirelessState15WaitScreen
   WHAT IT DOES: State 15: on its first frame opens the wait screen; when the wait is over it
   closes it, sends event 2 and clears the main loop's flag. */
void Sequence::CWirelessBattleModeJob::WirelessState15WaitScreen()
{
    if (frames == 1)
        AbandonRace();
    if (GetRulesResult()) {
        EndRaceKeepResults();
        queue.Push(2);
        g_mainLoopJob->pauseMenuOpen = 0;
    }
}

/* @implements 0x01031c us WirelessState16CloseLobby
   WHAT IT DOES: State 16: closes the lobby, stops the sound and sends event 2. */
void Sequence::CWirelessBattleModeJob::WirelessState16CloseLobby()
{
    EndRace();
    ResetSequence((CSequence *)g_sequence);
    queue.Push(2);
}

/* @implements 0x010378 us WirelessState17Result
   WHAT IT DOES: State 17: shows the race result. It finds the record slot of the chosen course
   and car class, opens the result screen, fills the result message with the player's place,
   car, finishing time, best laps, lap times and the course record, then ranks the consoles
   that finished (by gap to the winner; those that did not finish after them, by distance run)
   and shows the ranking with each player's car and gap. It counts the race, and a win when
   the player's time is the winner's.
   A tie for first place counts as a game won, and every game counts as played. */
void Sequence::CWirelessBattleModeJob::WirelessState17Result()
{
    int me = g_raceResult.me;
    Row car;
    FIND_CAR(&car, selectedCar);
    char *f = ((DB::CDataBase *)&g_carDataBase)->Get("Class", car.rec, 0, 0);
    memcpy(g_cellCopy, f, s_cellSize[1]);
    int cls = g_cellCopy[0] - 1;
    int index = CourseIndex(ChosenCourse(g_sequenceRaceRow));
    int k = cls * 24 + index;

    ScreenReq req;
    req.Reset();
    req.mode = g_selectedMode;
    req.useMiles = useMiles;
    req.isClient = g_hosting == 0;
    req.finished = 0;
    req.ghostSavable = 0;
    _ZN9ScreenMgr13SetResultMenuERK14ResultMenuData(&g_screenManager, &req);

    ResultMsg m;
    m.Reset();
    m.place = me + 1;
    m.car = selectedCar;
    m.color = team;
    m.tour = 1;
    m.race = 1;
    m.time = g_raceResult.time[me] / 3;
    m.record = (unsigned int)courseRecord[k] / 3;
    for (int i = 0; i < 6; i++)
        m.laps[i] = 0;
    m.avg = 0;
    for (int i = 0; i < 6; i++)
        m.lapMs[i] = 0;
    m.bestLap = -1;
    for (int i = 0; i < 3; i++)
        m.laps[i] = g_raceResult.best[i] / 3;
    for (int i = 0; i < 3; i++)
        m.lapMs[i] = (unsigned int)(g_raceResult.lap[i] * 1000.0f);
    m.newRecord = 0;
    m.text = 0;
    m.tourOutcome = 0;
    _ZN9ScreenMgr13SetRaceResultERK14RaceResultData(&g_screenManager, &m);

    NetEntry *e = g_netSession.Entries();
    int list[8];
    int n = 0;
    for (int i = 0; i < 8; i++) {
        if (!e[i].active)
            continue;
        if (e[i].time == -2)
            continue;
        list[n++] = i;
    }
    for (int i = 0; i < n - 1; i++) {
        int b = i;
        for (int j = i + 1; j < n; j++) {
            NetEntry *pj = &e[list[j]];
            NetEntry *pb = &e[list[b]];
            if (pj->gap == -1) {
                if (pb->gap != -1)
                    continue;
                if (pj->dist < pb->dist)
                    continue;
            } else if (pb->gap != -1 && pb->gap < pj->gap) {
                continue;
            }
            b = j;
        }
        int t = list[b];
        list[b] = list[i];
        list[i] = t;
    }

    RankMsg r;
    int i;
    for (i = 0; i < n; i++) {
        r.line[i].rank = i + 1;
        r.line[i].car = e[list[i]].car;
        if (i == 0)
            r.line[i].gap = e[list[0]].time / 3;
        else if (e[list[i]].gap == -1)
            r.line[i].gap = 0;
        else
            r.line[i].gap = (e[list[i]].gap - e[list[0]].gap) / 3;
        r.line[i].movieAnswer = 1;
        sprintf(r.line[i].name, "%s", e[list[i]].name);
    }
    for (; i < 8; i++)
        r.line[i].name[0] = 0;
    r.count = n;
    _ZN9ScreenMgr21SetWirelessRaceResultERK22WirelessRaceResultData(&g_screenManager, &r);
    if (e[list[0]].time == g_raceResult.time[me])
        gamesWon++;
    gamesPlayed++;
    _ZN9ScreenMgr11RequestMenuEi(&g_screenManager, 13);
}

/* @implements 0x010ac4 us WirelessState18UpdateScreens
   WHAT IT DOES: State 18: updates the screen manager; once it is ready, finishes its step and
   sends event 2. */
void Sequence::CWirelessBattleModeJob::WirelessState18UpdateScreens()
{
    ShowLoadingScreen(&g_screenManager);
    if (g_screenManager.Ready()) {
        RestartLoadingScreen(&g_screenManager);
        queue.Push(2);
    }
}

/* @implements 0x010b44 us WirelessState19Idle
   WHAT IT DOES: State 19: nothing to do. */
void Sequence::CWirelessBattleModeJob::WirelessState19Idle()
{
}

/* @implements 0x010b4c us WirelessState20Lobby
   WHAT IT DOES: State 20: the lobby. As a guest it keeps the screen's team choice and the
   session's in step; as host it follows the host's choice. When the session is ready the race
   course is picked (event 12); when the session is lost it ends it and goes back (event 7).
   Otherwise, once the screen has an answer: leaving with 3 or 0 and 2 ends the session and
   goes back to the menu (event 10), 4 enters the race (event 12) and 1 restarts the session as
   host when it is not running. */
void Sequence::CWirelessBattleModeJob::WirelessState20Lobby()
{
    if (g_netSession.mode == 1) {
        g_screenManager.screen->SetTeam(g_netSession.info.team);
        team = g_screenManager.screen->Team();
        if (_ZN11CNetSession14IsRaceStartingEv(&g_netSession)) {
            _ZN11CNetSession20AcknowledgeRaceStartEv(&g_netSession);
            PICK_COURSE(team);
            return;
        }
    } else {
        signed char team = g_screenManager.screen->Team();
        NetInfo *info = &g_netSession.info;
        if (info->team != team) {
            info->team = team;
            _ZN11CNetSession21AnnounceSessionStatusEv(&g_netSession);
            this->team = team;
        }
        if (NetSessionGetStatus(&g_netSession) == 4) {
            if (g_netSession.state != 8 || _ZN11CNetSession12CountMembersEv(&g_netSession) < 2) {
                EndNetSession((void *)&g_netSession);
                queue.Push(7);
                return;
            }
        }
        if (_ZN11CNetSession20AllMembersHaveStatusEih(&g_netSession, 4, 1)) {
            if (g_netSession.state != 8) {
                queue.Push(7);
                return;
            }
            PICK_COURSE(team);
            return;
        }
    }
    if (!g_screenManager.result)
        return;
    ScreenReq req;
    g_screenManager.screen->v3(&req, 0);
    switch (req.mode) {
    case 1:
        if (!g_netSession.mode && NetSessionGetStatus(&g_netSession) != 4)
            _ZN11CNetSession15StartRaceAsHostEv(&g_netSession);
        break;
    case 2:
    default:
        EndSession();
        g_selectedCourse = 6;
        queue.Push(10);
        break;
    case 3:
        EndSession();
        g_selectedCourse = 2;
        queue.Push(10);
        break;
    case 4:
        queue.Push(12);
        break;
    }
}

/* @implements 0x011184 us WirelessState21Idle
   WHAT IT DOES: State 21: nothing to do. */
void Sequence::CWirelessBattleModeJob::WirelessState21Idle()
{
}

/* @implements 0x01118c us WirelessState22Message
   WHAT IT DOES: State 22: opens the system message dialog, with message 2 when the race ended
   for reason 3 and message 0 otherwise. */
void Sequence::CWirelessBattleModeJob::WirelessState22Message()
{
    if (g_sessionEndReason == 3)
        OpenMessageDialog(g_msgDialog, 2);
    else
        OpenMessageDialog(g_msgDialog, 0);
}

/* @implements 0x0111d0 us WirelessState23MessageClosed
   WHAT IT DOES: State 23: sends event 2 when the message dialog closes. */
void Sequence::CWirelessBattleModeJob::WirelessState23MessageClosed()
{
    if (StepDialog(g_msgDialog))
        queue.Push(2);
}

/* @implements 0x01122c us WirelessState24Idle
   WHAT IT DOES: State 24: nothing to do. */
void Sequence::CWirelessBattleModeJob::WirelessState24Idle()
{
}

/* @implements 0x011234 us WirelessState25StickCheckStart
   WHAT IT DOES: State 25: starts checking the memory stick. */
void Sequence::CWirelessBattleModeJob::WirelessState25StickCheckStart()
{
    StartVerify(&g_memoryStick);
}

/* @implements 0x011254 us WirelessState26StickCheckDone
   WHAT IT DOES: State 26: when the memory stick check is done, sends event 13 if the stick can
   be written, and event 7 otherwise. */
void Sequence::CWirelessBattleModeJob::WirelessState26StickCheckDone()
{
    if (!StepVerify(&g_memoryStick))
        return;
    if (!g_memoryStick.broken && Succeeded(&g_memoryStick))
        queue.Push(13);
    else
        queue.Push(7);
}

/* @implements 0x011308 us WirelessState27Idle
   WHAT IT DOES: State 27: nothing to do. */
void Sequence::CWirelessBattleModeJob::WirelessState27Idle()
{
}

/* @implements 0x011310 us WirelessState28LoadStart
   WHAT IT DOES: State 28: starts loading the save data from the memory stick. */
void Sequence::CWirelessBattleModeJob::WirelessState28LoadStart()
{
    StartSave(&g_memoryStick, 0);
}

/* @implements 0x011334 us WirelessState29LoadDone
   WHAT IT DOES: State 29: when the memory stick access is done, sends event 13 on success and
   event 7 on failure. */
void Sequence::CWirelessBattleModeJob::WirelessState29LoadDone()
{
    if (!StepSave(&g_memoryStick))
        return;
    if (Succeeded(&g_memoryStick))
        queue.Push(13);
    else
        queue.Push(7);
}

/* @implements 0x0113cc us WirelessState30Idle
   WHAT IT DOES: State 30: nothing to do. */
void Sequence::CWirelessBattleModeJob::WirelessState30Idle()
{
}

/* @implements 0x0113d4 us WirelessState31FlushSettings
   WHAT IT DOES: State 31: writes the kept settings back, then sends event 15 when there is
   nothing new to save, event 14 when the game should save automatically, and event 16
   otherwise. */
void Sequence::CWirelessBattleModeJob::WirelessState31FlushSettings()
{
    StoreKeptSettings();
    if (!HasUnsavedChanges())
        queue.Push(15);
    else if (WasStickInserted() || !g_gameSaved)
        queue.Push(16);
    else
        queue.Push(14);
}

/* @implements 0x011490 us WirelessState32SaveStart
   WHAT IT DOES: State 32: starts writing the save data to the memory stick. */
void Sequence::CWirelessBattleModeJob::WirelessState32SaveStart()
{
    StartSave(&g_memoryStick, 1);
}

/* @implements 0x0114b4 us WirelessState33SaveDone
   WHAT IT DOES: State 33: when the memory stick access is done, sends event 13 on success and
   event 7 on failure. */
void Sequence::CWirelessBattleModeJob::WirelessState33SaveDone()
{
    if (!StepSave(&g_memoryStick))
        return;
    if (Succeeded(&g_memoryStick))
        queue.Push(13);
    else
        queue.Push(7);
}

/* @implements 0x01154c us WirelessState34Idle
   WHAT IT DOES: State 34: nothing to do. */
void Sequence::CWirelessBattleModeJob::WirelessState34Idle()
{
}

/* @implements 0x011554 us WirelessState35StickErrorMessage
   WHAT IT DOES: State 35: opens the system message dialog for the memory stick's error. */
void Sequence::CWirelessBattleModeJob::WirelessState35StickErrorMessage()
{
    OpenErrorDialog(g_msgDialog, g_memoryStick.result);
}

/* @implements 0x01157c us WirelessState36MessageClosed
   WHAT IT DOES: State 36: sends event 2 when the message dialog closes. */
void Sequence::CWirelessBattleModeJob::WirelessState36MessageClosed()
{
    if (StepDialog(g_msgDialog))
        queue.Push(2);
}

/* @implements 0x0115d8 us WirelessState37Idle
   WHAT IT DOES: State 37: nothing to do. */
void Sequence::CWirelessBattleModeJob::WirelessState37Idle()
{
}

/* @implements 0x0115e0 us WirelessState38SaveMessage
   WHAT IT DOES: State 38: clears the pending save flag and opens the system message dialog
   with message 1. */
void Sequence::CWirelessBattleModeJob::WirelessState38SaveMessage()
{
    g_autoSave = 0;
    OpenMessageDialog(g_msgDialog, 1);
}

/* @implements 0x01160c us WirelessState39MessageClosed
   WHAT IT DOES: State 39: sends event 2 when the message dialog closes. */
void Sequence::CWirelessBattleModeJob::WirelessState39MessageClosed()
{
    if (StepDialog(g_msgDialog))
        queue.Push(2);
}

/* @implements 0x011668 us WirelessState40Idle
   WHAT IT DOES: State 40: nothing to do. */
void Sequence::CWirelessBattleModeJob::WirelessState40Idle()
{
}

/* The static data of this object file: the lobby's screen request, built at startup. */
ScreenReq g_wirelessScreenRequest;

/* @implements 0x011670 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, constructs the lobby's screen request; at shutdown, destroys it. */

/* @implements 0x0116ec us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x01170c us _GLOBAL__D_
   WHAT IT DOES: The shutdown entry for this file's static data. */

/* The class's inline virtual functions and destructors, emitted out of line here with the
   vtable.
   @implements 0x01172c us _ZN8Sequence22CWirelessBattleModeJob3f_3Ei
   WHAT IT DOES: Runs the state handler the script names. */

/* @implements 0x011794 us _ZN8Sequence22CWirelessBattleModeJob3f_4Ev
   WHAT IT DOES: Sends the script event 3. */

/* @implements 0x0117c4 us _ZN8Sequence22CWirelessBattleModeJobD1Ev
   WHAT IT DOES: The destructor, which has nothing to release. */
/* @implements 0x0117d4 us _ZN8Sequence22CWirelessBattleModeJobD0Ev
   WHAT IT DOES: The deleting destructor: destroys the job and frees its memory. */
