/* The race setup (retail 0x014950 to 0x017968): the record that describes the race about to be
   run (its sequence, course, laps, the cars of the player and of the rivals, the ghosts), the
   lookups that turn menu choices into that record through the course, car and race tables, the
   copy of the record into the sequence manager, and its save and load through a byte stream
   (the replay and ghost data). */

#include <stdio.h>
#include <string.h>

extern "C" {
void *memcpy(void *, const void *, size_t);
}

/* Two words kept together: a name in a table and its row, or any value pair. */
struct Pair {
    int a;
    int b;
    Pair() {}
    Pair(int v) { a = v; }
    inline void Set(const struct Name &n);
    inline Pair(const struct Name &n);
    inline Pair(const struct Slot &s);
};

/* A name and row kept in a record (plain data, saved byte for byte). */
struct Slot {
    int a;
    int b;
    Slot &operator=(const Pair &p)
    {
        a = p.a;
        b = p.b;
        return *this;
    }
    inline Slot &operator=(const struct Name &n);
};

inline Pair::Pair(const Slot &s)
{
    a = s.a;
    b = s.b;
}

namespace DB { struct CDataBase; }
typedef DB::CDataBase CTable;

/* A row of a table as the lookups pass it on (the course rows). */
struct RowRef {
    int a;
    int b;
    inline void Set(CTable &t, const char *name);
};

/* A row of a table named by its interned name (the race sequence rows). */

struct Name {
    int a;
    int b;
    Name() {}
    Name(const Name &o) { a = o.a; b = o.b; }
    inline void Set(CTable &t, const char *name);
};


/* An address kept as a plain word. */
struct Address {
    int word;
};

/* A table of the game database: named columns and named rows over a string pool. */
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
    int Find(const char *name, int *names, unsigned int count);

    /* The names' address is read as a word field here: neither stores of pointers nor a store to
       a plain int variable hold it back. */
    const char *Row(int i) { return Lookup(0, i, (int *)((Address &)rowNames).word, nRows); }
    int Index(const char *name) { return Find(name, rowNames, nRows); }
    void *Get(const char *col, const char *row, int i) { return Get(col, row, 0, i); }
    RowRef FindRow(const char *name)
    {
        RowRef r;
        if (name)
            r.a = (int)Lookup(name, 0, rowNames, nRows);
        else
            r.a = 0;
        return r;
    }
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

inline Slot &Slot::operator=(const Name &n)
{
    a = n.a;
    b = n.b;
    return *this;
}

inline Pair::Pair(const Name &n)
{
    a = n.a;
    b = n.b;
}

inline void Pair::Set(const Name &n)
{
    a = n.a;
    b = n.b;
}

/* Names the row of the table with the given name (its interned name), none for no name. */
inline void Name::Set(CTable &t, const char *name)
{
    if (name)
        a = (int)t.Lookup(name, 0, t.rowNames, t.nRows);
    else
        a = 0;
}

inline void RowRef::Set(CTable &t, const char *name)
{
    if (name)
        a = (int)t.Lookup(name, 0, t.rowNames, t.nRows);
    else
        a = 0;
}

/* The part of the sequence manager the setup writes. */
class CSequence {
public:
    char m0[276];
    Pair course;
    int m284;
    char m288[4];
    int m292;
    char m296[24];
    int m320;

    void SetRace(Name row, int level)
    {
        course.Set(row);
        m320 = level;
    }
    void SetSequenceNumber(int v);
    void SetRival(int i, Pair p);
    void SetPlayerCar(int i, Pair p);
    void ResetSequence();
};

/* Hands the sequence manager the course the race runs on (CSequence::SetCourse). */
extern "C" void _ZN9CSequence9SetCourseE4Pair(CSequence *, RowRef course);

/* The two players' cars; their setup code is in the next object file. */
struct Cars {
    Slot e[2];
    Cars() { f_017968(); }
    void f_017968();
};

/* Three options kept together. */
struct Choice3 {
    int a;
    int b;
    int c;
};

extern int g_chosenRecordTime;

/* The race setup record (652 bytes; saved and loaded byte for byte). */
struct RaceSetup {
    Name seq;
    int seed;
    int laps;
    long carLevel; /* long: an int here is copied ahead of the race's row */
    int rivalSeed;
    int replay;
    int endFrame;
    Cars car;
    int playerId[2];
    int playerNameIndex[2];
    int carColour[2];
    int carOption[2];
    Slot rival[13];
    int rivalId[13];
    int rivalNameIndex[13];
    int bodyColour[2];
    int lightColour[2];
    int rivalBodyColour[13];
    int rivalLightColour[13];
    char name[8][20];
    int m568;
    int ghostTime;
    int newGhost;
    struct GhostData *playerInput;
    struct GhostData *ghostInput;
    int recordTime;
    int recordLapTime;
    int useMiles;
    Choice3 opt[3];
    int reverse;
    int m640;
    int m644;
    int m648;

    RaceSetup() {}
    inline void SetOptions();
    void SetMode() { recordTime = g_chosenRecordTime; }
    void ClearPlayer(int i)
    {
        playerId[i] = -1;
        bodyColour[i] = -1;
        lightColour[i] = -1;
        carColour[i] = 0;
        carOption[i] = 0;
    }
};

extern CSequence g_sequence;
extern RaceSetup g_raceSetup;
extern CTable g_courseDataBase;
extern CTable g_carDataBase;
extern CTable g_raceDataBase;
extern int g_playersSwapped;
extern int g_raceResult;
extern unsigned char g_cellValue[];
extern const int s_cellSize[];
extern const int s_courseSequenceNumber[];
extern const int s_courseEndFrame[];
extern char g_tourRaceName[];
extern char g_singleRaceName[];
extern char g_timeAttackName[];
extern char g_wirelessBattleName[];

/* The race's information object, as far as the setup reads it. */
struct RaceJob {
    char m0[36];
    int raceRunning;
    int startEvent;
};

/* The sequence object that runs the race, made for the race's mode. */
namespace RacePSP {
class CSequenceBase {
public:
    virtual ~CSequenceBase();
    virtual void Start(struct RaceSetup *setup);
    virtual int Step();
    int Result()
    {
        int r = Step();
        if (r)
            return r;
        return 0;
    }
    virtual void End();
    static CSequenceBase *CreateSequence(unsigned int kind);
    int m4[5];
    int finished;
    int m28[3];
    RaceJob *info;
    int m44[4];
    int m60;
    int endFrame;
    int result;
    int ghostTime;
    int newGhost;
};
}
typedef RacePSP::CSequenceBase CRaceRule;
extern CRaceRule *g_raceSequence;

/* The overlay object, reached through its accessor; its last slot here gives what the music
   choice is made from. */
class CSwg {
public:
    virtual void v0();
    virtual void v4();
    virtual void v8();
    virtual void v12();
    virtual void v16();
    virtual void v20();
    virtual void v24();
    virtual void v28();
    virtual void v32();
    virtual void v36();
    virtual void v40();
    virtual void v44();
    virtual void v48();
    virtual void v52();
    virtual void v56();
    virtual void v60();
    virtual void v64();
    virtual void v68();
    virtual void v72();
    virtual void v76();
    virtual void *RaceMusicMenu();
};
CSwg *GetSwgOverlay();

void StartSwgOverlay();
int StepSwgOverlay();
void StopSwgOverlay();

extern "C" {
int BgmIsPackmanRace(void *);
int RaceMusicMenuForCourse(void *, int);
void MapManager6Delete(void *);
void _ZN7RacePSP9CInfoBase10CreateInfoEv(const Name &seq);
void _ZN7RacePSP9CInfoBase10DeleteInfoEv(void);
}
extern char g_bgm[];
extern char g_mapManager[];
extern int g_raceMusicMenu;

/* A ghost record: the recorded runs of up to 16 cars. */
struct GhostTrack {
    int f_044608(int i);
    void f_04461c(int i);
    int f_044644(int i);
    void f_0447ac(void *data, int size);
    void f_044c3c(int i);
};
extern "C" {
void _ZN2Is8CHuffmanC1Ev(void *);
void _ZN2Is8CHuffmanD1Ev(void *);
}

/* The packer's dictionary (made and destroyed by the packer code). */
struct CodecDict {
    char m0[16];
    CodecDict() { _ZN2Is8CHuffmanC1Ev(this); }
    ~CodecDict() { _ZN2Is8CHuffmanD1Ev(this); }
};

/* Three counters of a packer channel. */
struct CodecCount {
    int a;
    int b;
    int c;
    void Clear()
    {
        a = 0;
        b = 0;
        c = 0;
    }
};

/* One channel of the packer. */
struct CodecChannel {
    int m0;
    int m4;
    CodecCount in;
    CodecCount out;
    int m32;
    int m36;
    int m40;
    int m44;
    char m48;
    int m52;
    int m56;
    int m60;
    CodecChannel()
    {
        m0 = 0;
        m4 = 0;
        m32 = 1;
        m36 = 0;
        m40 = 0;
        m44 = 0;
        m48 = 0;
        m52 = 0;
        in.Clear();
        out.Clear();
        m60 = 0;
    }
};

/* The packer used for the saved replays: 16 channels of bytes packed into one stream. */
struct Codec {
    char m0[2056];
    CodecChannel ch[16];
    CodecDict dict;

    void f_0447ac(void *data, int size);
    int f_044608(int i);
    void f_04461c(int i);
    int f_044644(int i);
    void f_0449c0(int i, int byte);
    void f_044a28(int i);
    int f_044a68(int i);
    void f_044aa4(void *work, int n);
    void f_044b44(int i, int a);
    void f_044c3c(int i);
    void f_044d98();
};

extern "C" {
void _ZN17CPlayerInputProxyC1Ev(void *);
void _ZN17CPlayerInputProxyD1Ev(void *);
}
struct GhostData {
    int m0[3];
    GhostTrack track;
    char m13[134220 - 13];
    GhostData() { _ZN17CPlayerInputProxyC1Ev(this); }
    ~GhostData() { _ZN17CPlayerInputProxyD1Ev(this); }
    void f_037d30(int a, int b);
};

/* The number of bytes recorded in one channel of a ghost record. */
static inline int ChannelSize(GhostData *g, int i)
{
    return g->track.f_044608(i);
}

/* The next recorded byte of one channel of a ghost record. */
static inline int NextByte(GhostData *g, int i)
{
    return g->track.f_044644(i);
}

extern GhostData g_playerInputRecord;
extern GhostData g_ghostInputRecord;

/* The wireless session. */
extern "C" {
void _ZN20CStartingGridManagerC1Ev(void *);
void _ZN20CStartingGridManagerD1Ev(void *);
}

/* A player's name entry of the wireless link (made and destroyed by the link code). */
struct CStartingGridManager {
    int m0[6];
    unsigned char m24;
    CStartingGridManager() { _ZN20CStartingGridManagerC1Ev(this); }
    ~CStartingGridManager() { _ZN20CStartingGridManagerD1Ev(this); }
    void BeginEntry(int n);
    void TakeEntry(int id);
    void DealPositions();
};
extern CStartingGridManager g_startingGrid;

/* A counter of the link, cleared at program start. */
struct LinkCount {
    int n;
    LinkCount() { n = 0; }
};

/* The race's other cars: the computer cars picked from the tables, or the players of a
   wireless race. */
struct RaceCars {
    int m0[4];
    int count;
    Slot cars[13];
    int m124[13];
    int m176[13];
    int m228[13];
    int m280[13];
    int m332;
    int m336;
    char name[20];
    char names[13][20];

    /* The car chosen for rival i: the session's cars are dealt out in turn. */
    Slot &Car(int i) { return cars[i % count]; }

    void Clear();
    void f_03fe80(const int &mode, const Name &seq, int c1, int c2);
    void f_0408b8(CStartingGridManager n);
};
extern RaceCars g_raceRivals;

/* One player entry of the wireless link. */
struct LinkEntry {
    char m0[10];
    signed char state;
    signed char id;
    char m12[6];
    signed char used;
    char m19;
    unsigned long colours;
    char m24[16];
};

/* The wireless link. */
struct CNetSession {
    int m0;
    int m4;
    char m8[85];
    signed char memberState; /* this console's state: 6 started, 5 stopped */
    char m94[74];
    LinkEntry entry[8];
    int MemberState() { return memberState; }
    int IsUp();
    int CountMembers();
    void AnnounceMemberState();
    void AnnounceSessionStatus();
};
extern CNetSession g_netSession;

/* The message queue of the wireless link. */
struct CNetRacePacket {
    void SendStartingGrid(CStartingGridManager *n);
    int TakeStartingGrid(CStartingGridManager *n);
};
extern CNetRacePacket g_netRacePacket;
extern int g_startingGridDue;
extern unsigned char g_startingGridSteps;

extern int g_chosenMusicMenu;
extern int g_chosenSeed;
extern int g_chosenRivalSeed;
extern int g_chosenRecordTime;
extern int g_chosenRecordLapTime;
extern Choice3 g_chosenRecordSplits[3];
extern int g_chosenPlayers;
extern int g_chosenCar[2];
extern int g_chosenCarColour[2];
extern int g_chosenCarOption[2];
extern int g_chosenUseMiles;
extern int g_chosenEmblem[2];
extern int D_1d1640;
extern int D_1d1644;
extern int D_1d1648;

int GetBodyColourPacked(int);
int GetLightColourPacked(int);

RaceSetup g_raceSetup;
GhostData g_playerInputRecord;
GhostData g_ghostInputRecord;
CStartingGridManager g_startingGrid;
LinkCount g_startingGridCount;

/* @implements 0x014950 us ClearSecondCarAndGhosts
   WHAT IT DOES: Clears the parts of the setup that describe the second car and the ghosts:
   no ghost and no rival record, the wireless flag off, and the second car slot of the sequence
   manager emptied. */
void ClearSecondCarAndGhosts()
{
    g_raceSetup.m568 = -1;
    g_raceSetup.endFrame = -1;
    g_raceSetup.ghostTime = -1;
    g_raceSetup.newGhost = 0;
    g_playersSwapped = 0;
    for (int i = 1; i < 2; i++) {
        g_sequence.SetPlayerCar(i, Pair(0));
        g_raceSetup.car.e[i] = Pair(0);
        g_raceSetup.ClearPlayer(i);
    }
}

/* @implements 0x0149e8 us IsGhostMode
   WHAT IT DOES: Tells whether the current race mode is one of the two ghost modes (2 or 6). */
int IsGhostMode()
{
    return g_raceResult == 2 || g_raceResult == 6;
}

/* @implements 0x014a08 us IsRaceRunning
   WHAT IT DOES: Tells whether the race is running (the race information's flag), 0 when
   there is no race information. */
int IsRaceRunning()
{
    RaceJob *g = g_raceSequence->info;
    if (g)
        return g->raceRunning;
    return 0;
}

/* @implements 0x014a28 us TakeStartEvent
   WHAT IT DOES: Takes the race information's pending start event (clearing it), 0 when there
   is no race information. */
int TakeStartEvent()
{
    RaceJob *g = g_raceSequence->info;
    int r = 0;
    if (g) {
        r = g->startEvent;
        g->startEvent = 0;
    }
    return r;
}

/* The row of a table whose selection number is the given one. */
static inline void FindSelect(Name &out, CTable &t, int num)
{
    int i;

    for (i = 0; i < t.nRows; i++) {
        void *rec = t.Get("SelectNum", 0, i);
        memcpy(g_cellValue, rec, s_cellSize[1]);
        if (num == g_cellValue[0])
            break;
    }
    out.Set(t, t.Row(i));
}

/* @implements 0x014a4c us CourseSequenceNumber
   WHAT IT DOES: Turns a course number of the menus into the course's entry: numbers past 24
   are the reverse layouts of 1 to 24 (the flag is set). It finds the course table row whose
   selection number matches and returns the course value listed for that row. */
int CourseSequenceNumber(int course, bool *reverse)
{
    Name id;

    *reverse = 0;
    if (course >= 25) {
        *reverse = 1;
        course -= 24;
    }
    FindSelect(id, g_courseDataBase, course);
    return s_courseSequenceNumber[g_courseDataBase.Index((const char *)id.a)];
}

/* @implements 0x014b9c us CarClassOf
   WHAT IT DOES: Turns a car number of the menus into the car's class (0 to 6): it finds the
   car table row whose selection number matches and reads the class from the car's record. */
int CarClassOf(int car)
{
    Name id;

    FindSelect(id, g_carDataBase, car);
    void *rec = g_carDataBase.Get("Class", (const char *)id.a, 0);
    memcpy(g_cellValue, rec, s_cellSize[1]);
    int c = g_cellValue[0];
    if (c >= 7)
        c = 6;
    return c;
}

/* Names the row of a table with the given name. */
static inline void Lookup(Name &out, const char *name)
{
    Name n = g_raceDataBase.Find(name);
    out = g_raceDataBase.Find((const char *)n.a);
}

/* Names the row of the course table given by another row. */
static inline void Lookup2(Name &out, RowRef n)
{
    out.Set(g_courseDataBase, (const char *)n.a);
}

/* The same in the form the sequence manager takes a course in. */
static inline void Lookup2(RowRef &out, RowRef n)
{
    out.Set(g_courseDataBase, (const char *)n.a);
}

/* @implements 0x014cf8 us SelectTourRace
   WHAT IT DOES: Selects the world tour race sequence for the given tour and race
   ("wt_<a>_<b>"), forward direction. */
void SelectTourRace(int a, int b)
{
    sprintf(g_tourRaceName, "wt_%d_%d", a, b);
    Lookup(g_raceSetup.seq, g_tourRaceName);
    g_raceSetup.reverse = 0;
    g_sequence.course.Set(g_raceSetup.seq);
}

/* @implements 0x014dd0 us SelectSingleRace
   WHAT IT DOES: Selects the single race sequence for the chosen course and car
   ("sr_<course>_c<class>"), in the course's direction. */
void SelectSingleRace(int course, int car)
{
    bool reverse = 0;
    int c = CourseSequenceNumber(course, &reverse);
    int cls = CarClassOf(car);
    sprintf(g_singleRaceName, "sr_%02d_c%d", c, cls);
    Lookup(g_raceSetup.seq, g_singleRaceName);
    g_raceSetup.reverse = reverse;
    g_sequence.course.Set(g_raceSetup.seq);
}

/* @implements 0x014ec8 us SelectTimeAttack
   WHAT IT DOES: Selects the time attack sequence for the chosen course ("ta_<course>"), in the
   course's direction, and clears the new ghost flag. */
void SelectTimeAttack(int course)
{
    bool reverse = 0;
    int c = CourseSequenceNumber(course, &reverse);
    sprintf(g_timeAttackName, "ta_%02d", c);
    Lookup(g_raceSetup.seq, g_timeAttackName);
    g_raceSetup.reverse = reverse;
    g_raceSetup.newGhost = 0;
    g_sequence.course.Set(g_raceSetup.seq);
}

/* @implements 0x014fb0 us SelectWirelessBattle
   WHAT IT DOES: Selects the wireless battle sequence for the chosen course ("wb_<course>_c1"),
   in the course's direction. */
void SelectWirelessBattle(int course)
{
    bool reverse = 0;
    int c = CourseSequenceNumber(course, &reverse);
    sprintf(g_wirelessBattleName, "wb_%02d_c1", c);
    Lookup(g_raceSetup.seq, g_wirelessBattleName);
    g_raceSetup.reverse = reverse;
    g_sequence.course.Set(g_raceSetup.seq);
}

/* @implements 0x015094 us RaceSequenceName
   WHAT IT DOES: Returns the name of the current race sequence. */
const char *RaceSequenceName()
{
    return (const char *)g_raceSetup.seq.a;
}

/* @implements 0x0150a0 us RaceCourse
   WHAT IT DOES: Returns the course of the current race sequence: the course table row named by
   the sequence's course number. */
RowRef RaceCourse()
{
    Name seq = g_raceDataBase.Find((const char *)g_raceSetup.seq.a);
    void *num = g_raceDataBase.Get("CourseNumber", (const char *)seq.a, 0);
    return g_courseDataBase.FindRow((const char *)num);
}

/* @implements 0x01515c us RaceLaps
   WHAT IT DOES: Returns the number of laps of the current race sequence. */
int RaceLaps()
{
    Name seq = g_raceDataBase.Find((const char *)g_raceSetup.seq.a);
    void *rec = g_raceDataBase.Get("Laps", (const char *)seq.a, 0);
    memcpy(g_cellValue, rec, s_cellSize[1]);
    return g_cellValue[0];
}

/* @implements 0x0151e8 us IsNewGhost
   WHAT IT DOES: Tells whether the race just run set a new ghost time (the time attack beat
   the ghost). */
int IsNewGhost()
{
    return g_raceSetup.newGhost;
}

/* @implements 0x0151f4 us IsReverseCourse
   WHAT IT DOES: Tells whether the course is run in reverse. */
bool IsReverseCourse()
{
    return g_raceSetup.reverse != 0;
}

/* Copies the chosen race options into the setup. */
inline void RaceSetup::SetOptions()
{
    int j;

    recordTime = g_chosenRecordTime;
    recordLapTime = g_chosenRecordLapTime;
    for (j = 0; j < 3; j++) {
        opt[j].a = g_chosenRecordSplits[j].a;
        opt[j].b = g_chosenRecordSplits[j].b;
        opt[j].c = g_chosenRecordSplits[j].c;
    }
    useMiles = g_chosenUseMiles;
}

/* Tells whether the record just read is of the given race mode. */
static inline bool IsMode(int mode)
{
    return g_cellValue[0] == mode;
}

/* @draft 0x015204 us BuildRaceSetup
   WHAT IT DOES: Builds the setup for a race from the player's choices: picks which ghost
   record is written and which is played against, copies the chosen options, clears the
   second car (unless the sequence is a two player one) and every rival, reads the laps and
   the rivals' level of the sequence, and fills in each player's car (from its selection
   number), colour and options. Then it resets the sequence manager.
   Remaining difference: 239 of 308 words differ (1236 bytes against 1232), nearly all registers. The address
   of the emptied pair (sp + 16) is kept in s5 over both clearing loops, where retail forms it on each
   pass; that takes the register retail uses for the race table's address half (s6), and the rest
   shift with it. The second car's row is reached from the setup's address, retail from the car row's. */
void BuildRaceSetup()
{
    Name seq = g_raceDataBase.Find((const char *)g_raceSetup.seq.a);
    g_playerInputRecord.f_037d30(0, 0);
    g_ghostInputRecord.f_037d30(0, 1);
    g_raceSetup.playerInput = !g_playersSwapped ? &g_playerInputRecord : &g_ghostInputRecord;
    g_raceSetup.ghostInput = !g_playersSwapped ? &g_ghostInputRecord : &g_playerInputRecord;
    g_raceSetup.replay = 0;
    g_raceRivals.Clear();
    g_raceSetup.SetOptions();
    void *rec = g_raceDataBase.Get("SequenceNumber", (const char *)g_raceSetup.seq.a, 0);
    memcpy(g_cellValue, rec, s_cellSize[1]);
    if (!IsMode(2)) {
        for (int i = 1; i < 2; i++) {
            {
                Pair none;
                none.a = 0;
                g_sequence.SetPlayerCar(i, none);
            }
            {
                Pair none;
                none.a = 0;
                g_raceSetup.car.e[i].a = none.a;
                g_raceSetup.car.e[i].b = none.b;
            }
            g_raceSetup.ClearPlayer(i);
        }
    }
    Slot *rival = g_raceSetup.rival;
    RaceSetup &setup = g_raceSetup;
    for (int i = 0; i < 13; i++) {
        {
            Pair none;
            none.a = 0;
            g_sequence.SetRival(i, none);
        }
        {
            Pair none;
            none.a = 0;
            rival[i].a = none.a;
            rival[i].b = none.b;
        }
        setup.rivalId[i] = -1;
        setup.rivalBodyColour[i] = -1;
        setup.rivalLightColour[i] = -1;
    }
    setup.seed = g_chosenSeed;
    setup.rivalSeed = g_chosenRivalSeed;
    setup.m640 = D_1d1640;
    setup.m644 = D_1d1644;
    setup.m648 = D_1d1648;
    int player = 0;
    void *laps = g_raceDataBase.Get("Laps", (const char *)seq.a, 0);
    int size = s_cellSize[1];
    memcpy(g_cellValue, laps, size);
    setup.laps = g_cellValue[0];
    void *level = g_raceDataBase.Get("CCar_Level", (const char *)seq.a, 0);
    memcpy(g_cellValue, level, size);
    setup.carLevel = g_cellValue[0];
    if (player < g_chosenPlayers) {
        RaceSetup &chosen = g_raceSetup;
        Slot *row = chosen.car.e;
        do {
            int num = g_chosenCar[player];
            int k;
            for (k = 0; k < g_carDataBase.nRows; k++) {
                void *select = g_carDataBase.Get("SelectNum", 0, k);
                memcpy(g_cellValue, select, s_cellSize[1]);
                if (num == g_cellValue[0])
                    break;
            }
            Pair car;
            const char *name = g_carDataBase.Row(k);
            if (name)
                car.a = (int)g_carDataBase.Lookup(name, 0, g_carDataBase.rowNames, g_carDataBase.nRows);
            else
                car.a = 0;
            row->a = car.a;
            row->b = car.b;
            if (g_chosenEmblem[player] < 0) {
                chosen.bodyColour[player] = -1;
                chosen.lightColour[player] = -1;
            } else {
                chosen.bodyColour[player] = GetBodyColourPacked(g_chosenEmblem[player]);
                chosen.lightColour[player] = GetLightColourPacked(g_chosenEmblem[player]);
            }
            chosen.playerId[player] = player;
            chosen.carColour[player] = g_chosenCarColour[player];
            chosen.carOption[player] = g_chosenCarOption[player];
            player++;
            row++;
        } while (player < g_chosenPlayers);
    }
    g_sequence.ResetSequence();
    g_sequence.SetSequenceNumber(0);
}

/* A colour packed as 5, 6 and 5 bits (red, green, blue) in the top half of the word, made
   into a 24 bit colour; -1 when the word's bit 15 says there is none. */
static inline int Colour565(unsigned int c)
{
    if (c & 0x8000)
        return -1;
    unsigned int r = c >> 27;
    unsigned int g = (c >> 21) & 0x3f;
    unsigned int b = (c >> 16) & 0x1f;
    return ((r * 255 / 31) << 16) + ((g * 255 / 63) << 8) + b * 255 / 31;
}

/* A colour packed as 5, 5 and 5 bits in the bottom half of the word, made into a 24 bit
   colour; -1 when bit 15 says there is none. */
static inline int Colour555(unsigned int c)
{
    if (c & 0x8000)
        return -1;
    unsigned int r = (c & 0x7c00) >> 10;
    unsigned int g = (c & 0x3e0) >> 5;
    unsigned int b = c & 0x1f;
    return ((r * 255 / 31) << 16) + ((g * 255 / 31) << 8) + b * 255 / 31;
}

/* @draft 0x0156d4 us BuildWirelessRaceSetup
   WHAT IT DOES: Builds the setup of a wireless race. A two player link race sends the local
   player's name entry to the session; other modes send the setup's choices. Every player of
   the session becomes a rival (with its car, colours and options, and in link races its
   name), the local player's own car, colours and name are taken from the link, and the
   sequence manager is given the course, the sequence and the player's car.
   Remaining difference: 40 of 388 words differ, same size. i + 1 takes a2 and the test v0 (retail v0 and v1);
   the body colour's registers are permuted (v0/v1, a3/t0) and its blue part is stepped one slot early;
   the level is loaded after the race's row (retail: between its two words). */
void BuildWirelessRaceSetup()
{
    int n;
    int num;

    Name seq = g_raceDataBase.Find((const char *)g_raceSetup.seq.a);
    int mode = g_raceSetup.rivalSeed;
    void *rec = g_raceDataBase.Get("SequenceNumber", (const char *)seq.a, 0);
    memcpy(g_cellValue, rec, s_cellSize[1]);
    if (IsMode(3))
        g_raceRivals.f_0408b8(g_startingGrid);
    else
        g_raceRivals.f_03fe80(mode, seq, g_raceSetup.bodyColour[0], g_raceSetup.lightColour[0]);
    n = g_raceRivals.count;
    if (g_netSession.IsUp() != 0)
        n = g_netSession.CountMembers() - 1;
    int i = 0;
    int k = 0;
    if (n > 0) {
        int more;
        do {
            if (g_raceRivals.count > 0) {
                g_raceSetup.rival[k] = g_raceRivals.Car(k);
            } else {
                const char *name = "fiera_0_s";
                Slot &rival = g_raceSetup.rival[i];
                Pair car;
                if (name)
                    car.a = (int)g_carDataBase.Lookup(name, 0, g_carDataBase.rowNames, g_carDataBase.nRows);
                else
                    car.a = 0;
                rival = car;
            }
            g_raceSetup.rivalId[i] = g_raceRivals.m228[i];
            g_raceSetup.rivalNameIndex[i] = g_raceRivals.m280[i];
            void *kind = g_raceDataBase.Get("SequenceNumber", (const char *)seq.a, 0);
            memcpy(g_cellValue, kind, s_cellSize[1]);
            if (IsMode(3))
                strcpy(g_raceSetup.name[i + 1], g_raceRivals.names[i]);
            g_raceSetup.rivalBodyColour[i] = g_raceRivals.m124[i];
            g_raceSetup.rivalLightColour[i] = g_raceRivals.m176[i];
            g_sequence.SetRival(i, g_raceSetup.rival[i]);
            num = i + 1;
            more = num < n;
            i = num;
            k = num;
        } while (more);
    }
    g_raceSetup.playerId[0] = g_raceRivals.m332;
    g_raceSetup.playerNameIndex[0] = g_raceRivals.m336;
    void *kind = g_raceDataBase.Get("SequenceNumber", (const char *)seq.a, 0);
    memcpy(g_cellValue, kind, s_cellSize[1]);
    if (IsMode(3)) {
        strcpy(g_raceSetup.name[0], g_raceRivals.name);
        CNetSession &session = g_netSession;
        g_raceSetup.bodyColour[0] = Colour565(session.entry[0].colours);
        g_raceSetup.lightColour[0] = Colour555(session.entry[0].colours);
    }
    void *name = g_raceDataBase.Get("CourseNumber", (const char *)seq.a, 0);
    RowRef course;
    Lookup2(course, g_courseDataBase.FindRow((const char *)name));
    _ZN9CSequence9SetCourseE4Pair(&g_sequence, course);
    num = g_raceSetup.carLevel;
    g_sequence.SetRace(g_raceSetup.seq, num);
    g_sequence.SetSequenceNumber(8);
    g_sequence.SetPlayerCar(0, g_raceSetup.car.e[0]);
    g_sequence.m292 = 0;
}

/* @draft 0x015ce4 us WaitLinkPlayers
   WHAT IT DOES: One step of waiting for the players of a link race. When asked to (and the link
   is idle) it first sends the list of the players taking part. While the link is idle and not
   yet started it checks every other player: when all are ready the link is started; otherwise
   the local player's entry is sent again every 16 steps. Once started (or stopped), it
   answers whether waiting is over (1), or, while the link is busy, takes a message from it and
   marks the local player ready when the message came.
   Remaining difference: 2 of 119 words differ: after a grid is taken, `move a0,s0` is issued before the
   state byte's store, retail after it. One call after the if gives 468 bytes (retail 476). */
extern "C" int WaitLinkPlayers()
{
    int busy = g_netSession.m4;
    LinkEntry *e = g_netSession.entry;

    if (busy == 0 && g_startingGridDue) {
        g_startingGrid.BeginEntry(8);
        LinkEntry *member = e;
        for (int i = 0; i < 8; i++, member++) {
            if (!member->used)
                continue;
            g_startingGrid.TakeEntry(member->id);
        }
        g_startingGrid.DealPositions();
        g_startingGridDue = 0;
    }
    if (g_netSession.MemberState() != 6 && g_netSession.m4 == 0) {
        int ready = 1;
        for (int i = 1; i < 8; i++) {
            if (!e[i].used)
                continue;
            if (e[i].state != 6) {
                ready = 0;
                break;
            }
        }
        if (ready) {
            g_netSession.memberState = 6;
            g_netSession.AnnounceSessionStatus();
        } else {
            if ((g_startingGridSteps & 0xf) == 0)
                g_netRacePacket.SendStartingGrid(&g_startingGrid);
            g_startingGridSteps++;
        }
        return 0;
    }
    if (g_netSession.MemberState() != 6 && g_netSession.MemberState() != 5 && g_netSession.m4 == 1) {
        if (g_netRacePacket.TakeStartingGrid(&g_startingGrid) != -1) {
            g_netSession.entry[0].state = 6;
            g_netSession.AnnounceMemberState();
        } else {
            g_netSession.AnnounceMemberState();
        }
        return 0;
    }
    g_startingGridDue = 1;
    return 1;
}

/* @implements 0x015ec0 us MarkSetupFromReplay
   WHAT IT DOES: Marks the setup as coming from a replay. */
void MarkSetupFromReplay()
{
    g_raceSetup.replay = 1;
}

/* @implements 0x015ed0 us f_015ed0
   WHAT IT DOES: Nothing. */
void f_015ed0()
{
}

void StartRaceEffects(int unused);
void StopRaceEffects();

/* @implements 0x015ed8 us StartRaceRules
   WHAT IT DOES: Starts the rules of the race about to be run. It looks up the course, starts the
   effects, picks the background music (the fixed one in the attract demo, otherwise the one the
   course view chooses for the course), loads the sequence and makes the rules object for the
   sequence's race mode. */
void StartRaceRules()
{
    Name seq = g_raceDataBase.Find((const char *)g_raceSetup.seq.a);
    void *num = g_raceDataBase.Get("CourseNumber", (const char *)seq.a, 0);
    Name course;
    Lookup2(course, g_courseDataBase.FindRow((const char *)num));
    StartRaceEffects(0);
    if (g_chosenMusicMenu == -1) {
        if (BgmIsPackmanRace(g_bgm) == 1) {
            g_raceMusicMenu = 27;
        } else {
            void *v = GetSwgOverlay()->RaceMusicMenu();
            void *rec = g_courseDataBase.Get("SelectNum", (const char *)course.a, 0);
            memcpy(g_cellValue, rec, s_cellSize[1]);
            g_raceMusicMenu = RaceMusicMenuForCourse(v, g_cellValue[0]);
        }
    }
    _ZN7RacePSP9CInfoBase10CreateInfoEv(seq);
    void *rec = g_raceDataBase.Get("SequenceNumber", (const char *)seq.a, 0);
    memcpy(g_cellValue, rec, s_cellSize[1]);
    g_raceSequence = CRaceRule::CreateSequence(g_cellValue[0]);
}

/* @implements 0x0160bc us HandSetupToRules
   WHAT IT DOES: Copies the chosen option into the setup and hands the setup to the rules
   object (vtable slot +8, the sequence's Start); the setup's address, used twice,
   stays in a1 instead of folding into the store's %lo. */
void HandSetupToRules()
{
    CRaceRule *r = g_raceSequence;
    g_raceSetup.SetMode();
    r->Start(&g_raceSetup);
}

/* @implements 0x0160fc us GetRulesResult
   WHAT IT DOES: Asks the rules object for its result; none (0) when it has none. The result
   is an int (callers compare it with 2 and 3): an integer test against 0 gets no branch
   prediction, so block reordering keeps the zero arm in line as retail; typed as a pointer
   the 81% pointer guess moved it out of line. */
extern "C" int GetRulesResult()
{
    return g_raceSequence->Result();
}

/* @implements 0x016138 us AbandonRace
   WHAT IT DOES: Tells the rules object the race has been abandoned. */
void AbandonRace()
{
    g_raceSequence->finished = 1;
}

/* @implements 0x01614c us StartRaceEffects
   WHAT IT DOES: Starts the race effects. */
void StartRaceEffects(int unused)
{
    StartSwgOverlay();
}

/* @implements 0x016168 us StepRaceRulesAndEffects
   WHAT IT DOES: Lets the rules object finish its result, then steps the race effects. */
void StepRaceRulesAndEffects()
{
    g_raceSequence->Step();
    StepSwgOverlay();
}

/* @implements 0x01619c us StopRaceEffects
   WHAT IT DOES: Stops the race effects. */
void StopRaceEffects()
{
    StopSwgOverlay();
}

/* @implements 0x0161b8 us EndRaceKeepResults
   WHAT IT DOES: Ends the race in the rules object and keeps its results in the setup: the
   rival record and the ghost, and (unless the race came from a replay) the best lap and time. */
void EndRaceKeepResults()
{
    g_raceSequence->End();
    CRaceRule *r = g_raceSequence;
    g_raceSetup.endFrame = r->endFrame;
    g_raceSetup.m568 = r->m60;
    if (g_raceSetup.replay == 0) {
        g_raceSetup.ghostTime = r->ghostTime;
        g_raceSetup.newGhost = r->newGhost;
    }
}

/* @implements 0x016220 us _Z7EndRacev
   WHAT IT DOES: Ends the race: stops the effects, deletes the rules object and frees the race
   resources. */
void EndRace()
{
    StopRaceEffects();
    if (g_raceSequence)
        delete g_raceSequence;
    g_raceSequence = 0;
    MapManager6Delete(g_mapManager);
    _ZN7RacePSP9CInfoBase10DeleteInfoEv();
}

/* A byte stream over a buffer of a known size. */
struct Stream {
    unsigned int size;
    unsigned int pos;
    unsigned char *p;

    void Begin(unsigned char *buf, unsigned int n);
    unsigned int Write(const unsigned char *src, unsigned int n);
    unsigned int Read(unsigned char *dst, unsigned int n);
};

/* @implements 0x016280 us _ZN6Stream5BeginEPhj
   WHAT IT DOES: Starts the stream at the beginning of the given buffer. */
void Stream::Begin(unsigned char *buf, unsigned int n)
{
    p = buf;
    size = n;
    pos = 0;
}

/* @implements 0x016290 us _ZN6Stream5WriteEPKhj
   WHAT IT DOES: Writes up to n bytes into the stream (as many as fit) and returns how many. */
unsigned int Stream::Write(const unsigned char *src, unsigned int n)
{
    unsigned int i;
    unsigned int k = size - pos;

    if (n < k)
        k = n;
    for (i = 0; i < k; i++)
        *p++ = *src++;
    pos += k;
    return k;
}

/* @implements 0x0162ec us _ZN6Stream4ReadEPhj
   WHAT IT DOES: Reads up to n bytes from the stream (as many as are left) and returns how many. */
unsigned int Stream::Read(unsigned char *dst, unsigned int n)
{
    unsigned int i;
    unsigned int k = size - pos;

    if (n < k)
        k = n;
    for (i = 0; i < k; i++)
        *dst++ = *p++;
    pos += k;
    return k;
}

void SwapRacePlayers();

/* A car of the setup record as the save sees it: its interned name, and the table row that
   stands for the name in the file. */
struct NamedRow {
    const char *name;
    int row;
};

/* @implements 0x016348 us SaveRaceSetupAndGhosts
   WHAT IT DOES: Saves the race setup and the two ghost records into the given buffer: a zero
   word, the race sequence's row, the packed setup record, then each ghost record (the
   recorded one first), storing the stream position after each ghost. It returns 0, or a
   negative code for the part that did not fit. At the end, a two player race whose setup has
   a ghost choice gets its players swapped back. */
int SaveRaceSetupAndGhosts(unsigned char *data, int *firstEnd, int *total)
{
    int status = 0;
    Stream st;
    unsigned int n;
    unsigned char *blk;
    unsigned char *q;

    st.Begin(data, *total);
    unsigned char *work = new unsigned char[0x20000];
    Codec codec;
    volatile int magic;
    volatile int size;
    int idx;
    codec.f_044aa4(work, 512);
    magic = 0;
    n = st.Write((unsigned char *)&magic, 4);
    if (n != 4) {
        status = -2;
        goto done;
    }
    idx = g_raceDataBase.Index((const char *)g_raceSetup.seq.a);
    n = st.Write((unsigned char *)&idx, 4);
    if (n != 4) {
        status = -2;
        goto done;
    }
    g_raceSetup.seq.b = g_raceDataBase.Index((const char *)g_raceSetup.seq.a);
    for (int i = 0; i < 2; i++) {
        Slot &car = g_raceSetup.car.e[i];
        const char *name = (const char *)car.a;
        if (name)
            car.b = g_carDataBase.Index(name);
    }
    for (int i = 0; i < 13; i++) {
        Slot &car = g_raceSetup.rival[i];
        const char *name = (const char *)car.a;
        if (name)
            car.b = g_carDataBase.Index(name);
    }
    codec.f_044b44(0, 1);
    {
        unsigned char *p = (unsigned char *)&g_raceSetup;
        for (int i = 0; i < sizeof(RaceSetup); i++)
            codec.f_0449c0(0, *p++);
    }
    codec.f_044a28(0);
    size = codec.f_044608(0);
    blk = new unsigned char[size + 4];
    *(int *)blk = size;
    q = blk + 4;
    codec.f_04461c(0);
    for (int k = 0; k < size; k++) {
        *q = codec.f_044644(0);
        q++;
    }
    n = st.Write(blk, size + 4);
    if (n != (unsigned int)(size + 4)) {
        delete[] blk;
        codec.f_044c3c(0);
        status = -7;
        goto done;
    }
    delete[] blk;
    codec.f_044c3c(0);
    if (g_playersSwapped == 0) {
        size = 0;
        for (int i = 0; i < 16; i++) {
            int len = ChannelSize(&g_playerInputRecord, i);
            size += len;
        }
        if (size >= 0) {
            blk = new unsigned char[size + 4];
            *(int *)blk = size;
            q = blk + 4;
            for (int j = 0; j < 16; j++) {
                g_playerInputRecord.track.f_04461c(j);
                int len = g_playerInputRecord.track.f_044608(j);
                for (int k = 0; k < len; k++) {
                    *q = NextByte(&g_playerInputRecord, j);
                    q++;
                }
            }
            n = st.Write(blk, size + 4);
            if (n != (unsigned int)(size + 4)) {
                delete[] blk;
                status = -4;
                goto done;
            }
            delete[] blk;
        }
        *firstEnd = st.pos;
        size = 0;
        for (int i = 0; i < 16; i++) {
            int len = ChannelSize(&g_ghostInputRecord, i);
            size += len;
        }
        if (size >= 0) {
            blk = new unsigned char[size + 4];
            *(int *)blk = size;
            q = blk + 4;
            for (int j = 0; j < 16; j++) {
                g_ghostInputRecord.track.f_04461c(j);
                int len = g_ghostInputRecord.track.f_044608(j);
                for (int k = 0; k < len; k++) {
                    *q = NextByte(&g_ghostInputRecord, j);
                    q++;
                }
            }
            n = st.Write(blk, size + 4);
            if (n != (unsigned int)(size + 4)) {
                delete[] blk;
                status = -5;
                goto done;
            }
            delete[] blk;
        }
        *total = st.pos;
    } else {
        size = 0;
        for (int i = 0; i < 16; i++) {
            int len = ChannelSize(&g_ghostInputRecord, i);
            size += len;
        }
        if (size >= 0) {
            blk = new unsigned char[size + 4];
            *(int *)blk = size;
            q = blk + 4;
            for (int j = 0; j < 16; j++) {
                g_ghostInputRecord.track.f_04461c(j);
                int len = g_ghostInputRecord.track.f_044608(j);
                for (int k = 0; k < len; k++) {
                    *q = NextByte(&g_ghostInputRecord, j);
                    q++;
                }
            }
            n = st.Write(blk, size + 4);
            if (n != (unsigned int)(size + 4)) {
                delete[] blk;
                status = -5;
                goto done;
            }
            delete[] blk;
        }
        *firstEnd = st.pos;
        size = 0;
        for (int i = 0; i < 16; i++) {
            int len = ChannelSize(&g_playerInputRecord, i);
            size += len;
        }
        if (size >= 0) {
            blk = new unsigned char[size + 4];
            *(int *)blk = size;
            q = blk + 4;
            for (int j = 0; j < 16; j++) {
                g_playerInputRecord.track.f_04461c(j);
                int len = g_playerInputRecord.track.f_044608(j);
                for (int k = 0; k < len; k++) {
                    *q = NextByte(&g_playerInputRecord, j);
                    q++;
                }
            }
            n = st.Write(blk, size + 4);
            if (n != (unsigned int)(size + 4)) {
                delete[] blk;
                status = -4;
                goto done;
            }
            delete[] blk;
        }
        *total = st.pos;
    }
done:
    codec.f_044d98();
    delete[] work;
    void *rec = g_raceDataBase.Get("SequenceNumber", (const char *)g_raceSetup.seq.a, 0);
    memcpy(g_cellValue, rec, s_cellSize[1]);
    if (IsMode(2) && IsNewGhost())
        SwapRacePlayers();
    return status;
}

/* @draft 0x016b28 us LoadSetup
   WHAT IT DOES: Loads what SaveRaceSetupAndGhosts saved: checks the leading zero word, unpacks the setup
   record, turns its table rows back into names (the sequence, the cars and the rivals), checks
   that the sequence is the one saved, and unpacks the two ghost records. Returns 0, or a
   negative code for the part that was missing or wrong.
   Remaining difference: 16 of 299 words differ, same size. The sequence's row (a2) is loaded after the two
   ghost pointers' stores begin, retail before them; s7 and s8 (the race table's and the setup's
   address halves) are swapped. */
int LoadSetup(unsigned char *data, unsigned int total)
{
    int status = 0;
    Stream st;
    unsigned int n;
    unsigned char *blk;

    st.Begin(data, total);
    unsigned char *work = new unsigned char[0x20000];
    Codec codec;
    volatile int magic;
    volatile int size;
    int idx;
    int row;
    codec.f_044aa4(work, 512);
    n = st.Read((unsigned char *)&magic, 4);
    if (n != 4 || magic != 0) {
        status = -2;
        goto done;
    }
    n = st.Read((unsigned char *)&idx, 4);
    if (n != 4) {
        status = -2;
        goto done;
    }
    n = st.Read((unsigned char *)&size, 4);
    if (n != 4) {
        status = -3;
        goto done;
    }
    if (size > 0) {
        blk = new unsigned char[size];
        n = st.Read(blk, size);
        if (n != (unsigned int)size) {
            delete[] blk;
            status = -3;
            goto done;
        }
        codec.f_0447ac(blk, size);
        delete[] blk;
        unsigned char *p = (unsigned char *)&g_raceSetup;
        for (int i = 0; i < sizeof(RaceSetup); i++) {
            *p = codec.f_044a68(0);
            p++;
        }
        for (int i = 0; i < 16; i++)
            codec.f_044c3c(i);
    }
    row = g_raceSetup.seq.b;
    g_raceSetup.playerInput = &g_playerInputRecord;
    g_raceSetup.ghostInput = &g_ghostInputRecord;
    g_playersSwapped = 0;
    g_raceSetup.seq.a = (int)g_raceDataBase.Row(row);
    for (int i = 0; i < 2; i++) {
        Slot &car = g_raceSetup.car.e[i];
        const char *name = (const char *)car.a;
        if (name)
            car.a = (int)g_carDataBase.Row(car.b);
    }
    for (int i = 0; i < 13; i++) {
        Slot &car = g_raceSetup.rival[i];
        const char *name = (const char *)car.a;
        if (name)
            car.a = (int)g_carDataBase.Row(car.b);
    }
    if (idx != g_raceDataBase.Index((const char *)g_raceSetup.seq.a)) {
        status = -3;
        goto done;
    }
    n = st.Read((unsigned char *)&size, 4);
    if (n != 4) {
        status = -2;
        goto done;
    }
    if (size > 0) {
        blk = new unsigned char[size];
        n = st.Read(blk, size);
        if (n != (unsigned int)size) {
            delete[] blk;
            status = -2;
            goto done;
        }
        for (int i = 0; i < 16; i++)
            g_playerInputRecord.track.f_044c3c(i);
        g_playerInputRecord.track.f_0447ac(blk, size);
        delete[] blk;
    }
    n = st.Read((unsigned char *)&size, 4);
    if (n != 4) {
        status = -2;
        goto done;
    }
    if (size > 0) {
        blk = new unsigned char[size];
        n = st.Read(blk, size);
        if (n != (unsigned int)size) {
            delete[] blk;
            status = -2;
            goto done;
        }
        for (int i = 0; i < 16; i++)
            g_ghostInputRecord.track.f_044c3c(i);
        g_ghostInputRecord.track.f_0447ac(blk, size);
        delete[] blk;
    }
done:
    codec.f_044d98();
    delete[] work;
    return status;
}

/* @implements 0x016fd4 us PrepareReplay
   WHAT IT DOES: Prepares a replay of the race just run: hands the race sequence back to the
   sequence manager, marks the setup as a replay, restarts the wireless session's record and
   resets the sequence manager. */
void PrepareReplay()
{
    g_raceDataBase.Find((const char *)g_raceSetup.seq.a);
    g_sequence.course = Pair(g_raceSetup.seq);
    g_raceSetup.replay = 2;
    g_raceRivals.Clear();
    g_raceDataBase.Find((const char *)g_raceSetup.seq.a);
    g_sequence.ResetSequence();
    g_sequence.SetSequenceNumber(0);
}

/* The seed the rivals are dealt by, as the dealing takes it. */
static inline const int &SeedOf(const int &seed)
{
    return seed;
}

/* @draft 0x0170a8 us BuildWirelessSequenceView
   WHAT IT DOES: Builds the sequence manager's view of a wireless race from the setup: sends the
   setup's choices to the session, gives every player's car as a rival slot, and sets the
   course, the sequence and both players' cars.
   Remaining difference: 4 of 153 words differ: the race row's two words are loaded and stored first word
   first, retail second word first. */
void BuildWirelessSequenceView()
{
    int i;
    int n;

    Name seq = g_raceDataBase.Find((const char *)g_raceSetup.seq.a);
    int mode = g_raceSetup.rivalSeed;
    g_raceRivals.f_03fe80(SeedOf(mode), seq, g_raceSetup.bodyColour[0], g_raceSetup.lightColour[0]);
    n = g_raceRivals.count;
    for (i = 0; i < n; i++)
        g_sequence.SetRival(i, *(Pair *)&g_raceSetup.rival[i]);
    Name seq2 = g_raceDataBase.Find((const char *)g_raceSetup.seq.a);
    void *rec = g_raceDataBase.Get("SequenceNumber", (const char *)seq2.a, 0);
    memcpy(g_cellValue, rec, s_cellSize[1]);
    void *num = g_raceDataBase.Get("CourseNumber", (const char *)seq2.a, 0);
    RowRef course;
    Lookup2(course, g_courseDataBase.FindRow((const char *)num));
    _ZN9CSequence9SetCourseE4Pair(&g_sequence, course);
    g_sequence.SetRace(g_raceSetup.seq, g_raceSetup.carLevel);
    g_sequence.SetSequenceNumber(8);
    g_sequence.SetPlayerCar(0, g_raceSetup.car.e[0]);
    g_sequence.SetPlayerCar(1, g_raceSetup.car.e[1]);
    g_sequence.m292 = 0;
}

/* @draft 0x01730c us LoadReplayIntoSecondPlayer
   WHAT IT DOES: Loads a saved replay into the second player's slot: unpacks the saved setup
   into a local copy, names its rows again, checks the sequence matches, loads the replay's
   ghost record into the second ghost, and copies the first player's car, options, colours and
   record times of the saved race into the second player of the current setup. Returns 0 or a
   negative code.
   Remaining difference: 66 of 287 words differ, same size, most of them moved by one word. The sequence's row
   (a2) is loaded late as in LoadSetup; the setup's address half is kept in s8, where retail keeps the
   race table's and forms the setup's again. */
int LoadReplayIntoSecondPlayer(unsigned char *data, unsigned int total)
{
    int status = 0;
    RaceSetup rs;
    Stream st;
    unsigned int n;
    unsigned char *blk;

    st.Begin(data, total);
    unsigned char *work = new unsigned char[0x20000];
    Codec codec;
    volatile int magic;
    volatile int size;
    int idx;
    int row;
    codec.f_044aa4(work, 512);
    n = st.Read((unsigned char *)&magic, 4);
    if (n != 4 || magic != 0) {
        status = -2;
        goto done;
    }
    n = st.Read((unsigned char *)&idx, 4);
    if (n != 4) {
        status = -2;
        goto done;
    }
    n = st.Read((unsigned char *)&size, 4);
    if (n != 4) {
        status = -3;
        goto done;
    }
    if (size > 0) {
        blk = new unsigned char[size];
        n = st.Read(blk, size);
        if (n != (unsigned int)size) {
            delete[] blk;
            status = -3;
            goto done;
        }
        codec.f_0447ac(blk, size);
        delete[] blk;
        unsigned char *p = (unsigned char *)&rs;
        for (int i = 0; i < sizeof(RaceSetup); i++) {
            *p = codec.f_044a68(0);
            p++;
        }
        for (int i = 0; i < 16; i++)
            codec.f_044c3c(i);
    }
    row = rs.seq.b;
    g_raceSetup.playerInput = &g_playerInputRecord;
    g_raceSetup.ghostInput = &g_ghostInputRecord;
    g_playersSwapped = 0;
    rs.seq.a = (int)g_raceDataBase.Row(row);
    for (int i = 0; i < 2; i++) {
        const char *name = (const char *)rs.car.e[i].a;
        if (name)
            rs.car.e[i].a = (int)g_carDataBase.Row(rs.car.e[i].b);
    }
    for (int i = 0; i < 13; i++) {
        const char *name = (const char *)rs.rival[i].a;
        if (name)
            rs.rival[i].a = (int)g_carDataBase.Row(rs.rival[i].b);
    }
    if (idx != g_raceDataBase.Index((const char *)rs.seq.a)) {
        status = -3;
        goto done;
    }
    n = st.Read((unsigned char *)&size, 4);
    if (n != 4) {
        status = -2;
        goto done;
    }
    if (size > 0) {
        blk = new unsigned char[size];
        n = st.Read(blk, size);
        if (n != (unsigned int)size) {
            delete[] blk;
            status = -2;
            goto done;
        }
        for (int i = 0; i < 16; i++)
            g_ghostInputRecord.track.f_044c3c(i);
        g_ghostInputRecord.track.f_0447ac(blk, size);
        delete[] blk;
    }
    g_raceSetup.car.e[1].a = rs.car.e[0].a;
    g_raceSetup.car.e[1].b = rs.car.e[0].b;
    g_raceSetup.ghostTime = rs.ghostTime;
    g_raceSetup.carColour[1] = rs.carColour[0];
    g_raceSetup.carOption[1] = rs.carOption[0];
    g_raceSetup.bodyColour[1] = rs.bodyColour[0];
    g_raceSetup.lightColour[1] = rs.lightColour[0];
    g_sequence.SetPlayerCar(1, rs.car.e[0]);
done:
    codec.f_044d98();
    delete[] work;
    return status;
}

/* @implements 0x017788 us SetReplayEndFrame
   WHAT IT DOES: Sets the frame the setup's replay ends at from the table of end frames for the
   given course (1 based), when the course has one. */
void SetReplayEndFrame(int course)
{
    int v = s_courseEndFrame[course - 1];
    if (v > 0)
        g_raceSetup.endFrame = v;
}

/* @implements 0x0177b0 us _Z15SwapRacePlayersv
   WHAT IT DOES: Swaps the two players of a two player race: their cars, options and colours,
   and which ghost record each one writes.
   HOW: the second player's fields are read into locals first, then both players' fields are written. */
void SwapRacePlayers()
{
    g_playersSwapped = 1 - g_playersSwapped;
    Slot &second = g_raceSetup.car.e[1];
    Slot car = second;
    int a = g_raceSetup.carColour[1];
    int b = g_raceSetup.carOption[1];
    int bodyColour = g_raceSetup.bodyColour[1];
    int lightColour = g_raceSetup.lightColour[1];
    second = g_raceSetup.car.e[0];
    g_raceSetup.carColour[1] = g_raceSetup.carColour[0];
    g_raceSetup.carOption[1] = g_raceSetup.carOption[0];
    g_raceSetup.bodyColour[1] = g_raceSetup.bodyColour[0];
    g_raceSetup.lightColour[1] = g_raceSetup.lightColour[0];
    g_raceSetup.car.e[0] = car;
    g_raceSetup.carColour[0] = a;
    g_raceSetup.carOption[0] = b;
    g_raceSetup.bodyColour[0] = bodyColour;
    g_raceSetup.lightColour[0] = lightColour;
}

/* @implements 0x017868 us __static_initialization_and_destruction_0
   WHAT IT DOES: Builds the setup record, the two ghost records and the local player's name
   entry at program start, and tears the name entry and the ghost records down at exit. */

/* @implements 0x017928 us _GLOBAL__I_
   WHAT IT DOES: The program-start hook that builds this file's objects. */

/* @implements 0x017948 us _GLOBAL__D_
   WHAT IT DOES: The program-exit hook that tears them down. */
