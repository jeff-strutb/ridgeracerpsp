/* The title screen mode job (retail 0x006bbc to 0x0078a0): the game mode that shows the title
   and waits for the player. Like every mode job it is driven by a small script (a table of
   state ranges and a byte code, run by the mode job base): each frame the job queues events
   (0 when a state is entered, 1 once per frame) and the script answers them by running one of
   the job's state handlers, a table of member functions, or by switching state. */

struct CSequence;
struct CSequence;
int IsSequenceBusy(CSequence *);
void StartSequence(CSequence *, int);

struct MemoryStick;
struct MemoryStick;
struct MemoryStick;
struct ScreenMgr;
int Succeeded(MemoryStick *);
void StartLoad(MemoryStick *, int);
int StepLoad(MemoryStick *);
void UpdateScreens(ScreenMgr *);
void OpenErrorDialog(void *, int);
int StepDialog(void *);

class CPackage {
public:
    int FindFile(const char *name);
};

extern short g_titleScriptTable[];
extern unsigned char g_titleScriptCode[];

/* The part of the main loop job this object file reads: a flag byte set while the game is
   paused. */
struct MainLoopJobView {
    char m0[12];
    unsigned char paused;
};
extern MainLoopJobView *g_mainLoopJob;

/* The front end screen object the title drives: its first member is the current screen layer,
   a polymorphic object; its other words are the screen's status. */
struct LayerSub {
    void *p;
    void SwgMovieStep();
};
class CLayer {
public:
    virtual void v0();
    virtual void v1();
    virtual void v2(void *msg, int arg);
    virtual void v3();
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
    LayerSub movie;
    char m8[453 - 8];
    unsigned char restartRequested;
};
struct Screen {
    CLayer *layer;
    int m4[3];
    int status;
    int request;
    int result;
    int m28[2];
    bool IsStatus(int s) { return status == s; }
};
extern Screen g_screenManager;
extern char g_menuPackage[];

/* The global game state words this mode saves, restores and sets. */
struct SavedPair {
    void Set(int i, int value) { v[i] = value; }
    int v[2];
};
struct GameState {
    int m0[3];
    int rallyXScore0;
    int rallyXScore1;
    int rallyXBonus;
    char p24[14808 - 24];
    int setOnNewGame14808;
    char p14812[15476 - 14812];
    int gameCompleted;
    char p15480[15676 - 15480];
    int bonusUnlocked;
    char p15680[15708 - 15680];
    int titleMenuFlag;
};
extern GameState g_gameSaveData;
SavedPair g_raceSettingWords = {{20000, 2000}};
extern int g_rallyXBonusEarned;
extern int g_savedOption120;

/* The memory stick state the title polls. */
struct MemoryStick {
    int result;
    char m4[2];
    unsigned char inserted;
};
extern MemoryStick g_memoryStick;
extern char g_msgDialog[];
extern char g_rallyXCommonPackage[];
extern char g_rallyXBgmPackage[];
extern char g_engineSound[];
extern char g_sequence[];

extern "C" void _ZN8CPackage4LoadEh(void *loader, unsigned char nowait);
extern "C" void _ZN9CSequence17SetSequenceNumberEi(void *, int);
extern "C" void ClearStickInserted(void);
extern "C" int GetMemoryStickFreeKB(void);
void ScreenMgrSetStartMenuSettings(Screen *, void *msg) __asm__("_ZN9ScreenMgr20SetStartMenuSettingsERK13StartMenuData");
void ScreenMgrRequestMenu(Screen *, int) __asm__("_ZN9ScreenMgr11RequestMenuEi");
void ScreenMgrSetSaveMenuData(Screen *, void *msg) __asm__("_ZN9ScreenMgr15SetSaveMenuDataERK12SaveMenuData");
extern "C" void _ZN6Select14CStartMenuDataC1Ev(void *);
extern "C" void _ZN6Select14CStartMenuDataD1Ev(void *);
extern "C" void _ZN6Select13CSaveMenuDataC1Ev(void *);
extern "C" void _ZN6Select13CSaveMenuDataD1Ev(void *);

/* A request sent to the screen layer (built and destroyed by the screen code). */
struct LayerMsg {
    LayerMsg() { _ZN6Select14CStartMenuDataC1Ev(this); }
    ~LayerMsg() { _ZN6Select14CStartMenuDataD1Ev(this); }
    void *vt;
    int m4;
    int notice;
    bool titleMenuFlag;
};

/* A notice sent to the screen object. */
struct ScreenMsg {
    ScreenMsg() { _ZN6Select13CSaveMenuDataC1Ev(this); }
    ~ScreenMsg() { _ZN6Select13CSaveMenuDataD1Ev(this); }
    void *vt;
    int m4;
    unsigned char dataPresent;
    unsigned char stickInserted;
};

namespace System {
class CGameModeJob {
public:
    void RequestMode(int mode);
};
}
extern System::CGameModeJob g_gameModeJob;

namespace Ng {
class CJob {
public:
    virtual void Begin() = 0;
    virtual int Step() = 0;
    virtual void End() = 0;
};
}

namespace Sequence {
/* The base of every mode job. Its two virtual functions after the job's own (named here by
   their vtable slot) run a state handler and queue a state. */
class CModeJob : public Ng::CJob {
public:
    virtual void f_3(int);
    virtual void f_4();
    int DeliverEvent(int state, int event);
};

/* A queue of sixteen script events, read at head and written at tail. */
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

class CTitleModeJob : public CModeJob {
public:
    typedef void (CTitleModeJob::*State)();

    CTitleModeJob();
    virtual ~CTitleModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void f_3(int);
    virtual void f_4();

    void TitleState0OpenLayer();
    void TitleState1StartTitle();
    void TitleState2CheckStickSpace();
    void TitleState3StickResult();
    void TitleState4StickMessage();
    void TitleState5MessageClosed();
    void TitleState6Idle();
    void TitleState7Idle();
    void TitleState8WaitForPlayer();
    void TitleState9Idle();
    void TitleState10WaitIdle();
    void TitleState11ToMainMenu();

    int state;
    int m8[11];
    short *table;
    unsigned char *code;
    bool entered;
    int currentState;
    int frames;
    CStateQueue queue;
    State states[12];
    int freeKB;
    unsigned char freeSpaceError;
};
}

/* @implements 0x006bbc us _ZN8Sequence13CTitleModeJobC2Ev
   WHAT IT DOES: Constructs the title mode job: an empty state queue, the table of state
   handlers and the two layout tables the title screen draws from. */
/* @implements 0x006d6c us _ZN8Sequence13CTitleModeJobC1Ev
   WHAT IT DOES: The same constructor, for a complete object. */
Sequence::CTitleModeJob::CTitleModeJob()
{
    states[0] = &CTitleModeJob::TitleState0OpenLayer;
    states[1] = &CTitleModeJob::TitleState1StartTitle;
    states[2] = &CTitleModeJob::TitleState2CheckStickSpace;
    states[3] = &CTitleModeJob::TitleState3StickResult;
    states[4] = &CTitleModeJob::TitleState4StickMessage;
    states[5] = &CTitleModeJob::TitleState5MessageClosed;
    states[6] = &CTitleModeJob::TitleState6Idle;
    states[7] = &CTitleModeJob::TitleState7Idle;
    states[8] = &CTitleModeJob::TitleState8WaitForPlayer;
    states[9] = &CTitleModeJob::TitleState9Idle;
    states[10] = &CTitleModeJob::TitleState10WaitIdle;
    states[11] = &CTitleModeJob::TitleState11ToMainMenu;
    table = g_titleScriptTable;
    code = g_titleScriptCode;
}

/* @implements 0x006f1c us _ZN8Sequence13CTitleModeJob5BeginEv
   WHAT IT DOES: Starts the title screen from its first state. */
void Sequence::CTitleModeJob::Begin()
{
    currentState = 0;
    frames = 0;
    state = 0;
    entered = 1;
}

/* @implements 0x006f34 us _ZN8Sequence13CTitleModeJob4StepEv
   WHAT IT DOES: Runs one frame of the title screen, unless the game is paused: on the first
   frame of a state it sends the script the enter event, then the per frame event, and counts
   the frames spent in the state. It then updates the screen. */
int Sequence::CTitleModeJob::Step()
{
    int e;

    if (!g_mainLoopJob->paused) {
        if (entered) {
            queue.Push(0);
            while ((e = queue.Pop()) >= 0)
                DeliverEvent(currentState, e);
        }
        entered = 0;
        queue.Push(1);
        int s = currentState;
        while ((e = queue.Pop()) >= 0)
            DeliverEvent(s, e);
        frames++;
    }
    UpdateScreens((ScreenMgr *)&g_screenManager);
    return 0;
}

/* @implements 0x007090 us _ZN8Sequence13CTitleModeJob3EndEv
   WHAT IT DOES: Leaves the title screen: records a pending flag in the game state, and puts
   back the two game state words the title saved when it started. */
void Sequence::CTitleModeJob::End()
{
    if (g_rallyXBonusEarned)
        g_gameSaveData.rallyXBonus = 1;
    if (g_gameSaveData.rallyXBonus && g_gameSaveData.gameCompleted)
        g_gameSaveData.bonusUnlocked = 1;
    g_gameSaveData.rallyXScore0 = g_raceSettingWords.v[0];
    g_gameSaveData.rallyXScore1 = g_raceSettingWords.v[1];
}

/* @draft 0x0070ec us TitleState0OpenLayer
   WHAT IT DOES: State 0: saves two game state words, then opens the title screen layer.
   Remaining difference: 2 of 35 words: the two loads from g_gameSaveData come out second word
   first. The second store goes through the pair's address in a register and waits for the call
   after it, the first goes to the symbol itself and does not, so the scheduler puts the second
   pair's load first. Set takes an index, which puts the two stores in retail's order; statement
   order, temporaries and a struct copy (wrong base: g_gameSaveData+12) do not move the loads. */
void Sequence::CTitleModeJob::TitleState0OpenLayer()
{
    g_raceSettingWords.Set(0, g_gameSaveData.rallyXScore0);
    g_raceSettingWords.Set(1, g_gameSaveData.rallyXScore1);
    LayerMsg msg;
    msg.titleMenuFlag = 1;
    msg.notice = 0;
    ScreenMgrSetStartMenuSettings(&g_screenManager, &msg);
    ScreenMgrRequestMenu(&g_screenManager, 9);
}

/* @implements 0x007178 us TitleState1StartTitle
   WHAT IT DOES: State 1: once the screen reports it is ready, starts the title layer, queues the
   loading of four packages, starts the title music and queues event 2. */
void Sequence::CTitleModeJob::TitleState1StartTitle()
{
    if (g_screenManager.IsStatus(4)) {
        g_screenManager.layer->v10(3);
        _ZN8CPackage4LoadEh(g_rallyXCommonPackage, 1);
        _ZN8CPackage4LoadEh(g_rallyXBgmPackage, 1);
        _ZN8CPackage4LoadEh(g_engineSound, 1);
        _ZN8CPackage4LoadEh(g_menuPackage, 1);
        _ZN9CSequence17SetSequenceNumberEi(g_sequence, 11);
        StartSequence((CSequence *)g_sequence, 1);
        queue.Push(2);
    }
}

/* @implements 0x00725c us TitleState2CheckStickSpace
   WHAT IT DOES: State 2: reads the free space on the memory stick in kilobytes (0, with an
   error flag, when the stick cannot be asked), then starts the memory stick check. */
void Sequence::CTitleModeJob::TitleState2CheckStickSpace()
{
    freeSpaceError = 0;
    freeKB = GetMemoryStickFreeKB();
    if (freeKB < 0) {
        freeSpaceError = 1;
        freeKB = 0;
    }
    StartLoad(&g_memoryStick, 1);
}

/* @implements 0x0072b0 us TitleState3StickResult
   WHAT IT DOES: State 3: when the memory stick check has finished, decides what the title
   tells the player: nothing special (0) when the check reports its first result; a stick
   that could not be read (1, also forgetting the insertion); otherwise, with no stick it
   opens the message dialog instead (event 4), and with less than 700 KB free it warns (2).
   It then starts the title layer with that notice, marks the game state and notifies the
   screen (event 3).
   The sub-object's pointer is read into a pointer-typed local before the test, so GCC's pointer
   heuristic predicts the call; the lower frequency after it lets the g_gameSaveData base outrank
   the notice's address in global allocation (s1 versus s3), as in retail. */
void Sequence::CTitleModeJob::TitleState3StickResult()
{
    if (!StepLoad(&g_memoryStick))
        return;
    LayerMsg msg;
    if (Succeeded(&g_memoryStick)) {
        queue.Push(3);
        msg.notice = 0;
    } else if (freeSpaceError) {
        msg.notice = 1;
        ClearStickInserted();
        queue.Push(3);
    } else if (!g_memoryStick.inserted) {
        queue.Push(4);
        return;
    } else if (freeKB < 700) {
        queue.Push(3);
        msg.notice = 2;
    } else {
        queue.Push(3);
        msg.notice = 0;
    }
    msg.titleMenuFlag = g_gameSaveData.titleMenuFlag != 0;
    g_screenManager.layer->v2(&msg, 0);
    CLayer *l = g_screenManager.layer;
    LayerSub *sub = &l->movie;
    l->restartRequested = 1;
    void *q = sub->p;
    if (q)
        sub->SwgMovieStep();
    g_gameSaveData.setOnNewGame14808 = 1;
    ScreenMsg n;
    n.dataPresent = Succeeded(&g_memoryStick);
    n.stickInserted = 1;
    ScreenMgrSetSaveMenuData(&g_screenManager, &n);
}

/* @implements 0x0074d0 us TitleState4StickMessage
   WHAT IT DOES: State 4: opens the system message dialog about the memory stick. */
void Sequence::CTitleModeJob::TitleState4StickMessage()
{
    OpenErrorDialog(g_msgDialog, g_memoryStick.result);
}

/* @implements 0x0074f8 us TitleState5MessageClosed
   WHAT IT DOES: State 5: when the message dialog closes, starts the title layer normally,
   notifies the screen and queues event 2. */
void Sequence::CTitleModeJob::TitleState5MessageClosed()
{
    if (!StepDialog(g_msgDialog))
        return;
    LayerMsg msg;
    msg.notice = 0;
    msg.titleMenuFlag = g_savedOption120 != 0;
    g_screenManager.layer->v2(&msg, 0);
    CLayer *l = g_screenManager.layer;
    LayerSub *sub = &l->movie;
    l->restartRequested = 1;
    if (sub->p)
        sub->SwgMovieStep();
    ScreenMsg n;
    n.dataPresent = Succeeded(&g_memoryStick);
    n.stickInserted = 1;
    ScreenMgrSetSaveMenuData(&g_screenManager, &n);
    queue.Push(2);
}

/* @implements 0x007630 us TitleState6Idle
   WHAT IT DOES: State 6: nothing to do. */
void Sequence::CTitleModeJob::TitleState6Idle()
{
}

/* @implements 0x007638 us TitleState7Idle
   WHAT IT DOES: State 7: nothing to do. */
void Sequence::CTitleModeJob::TitleState7Idle()
{
}

/* @implements 0x007640 us TitleState8WaitForPlayer
   WHAT IT DOES: State 8: the title waiting for the player. When the layer reports a choice it
   queues event 6. Otherwise it keeps the high score display and the music going, and queues
   event 2 when the screen asks for it. */
void Sequence::CTitleModeJob::TitleState8WaitForPlayer()
{
    if (g_screenManager.layer->v10(3) == 1) {
        queue.Push(6);
        return;
    }
    if (((CPackage *)g_rallyXBgmPackage)->FindFile("HIGH"))
        g_screenManager.layer->v18();
    if (!IsSequenceBusy((CSequence *)g_sequence))
        g_screenManager.layer->v17();
    if (g_screenManager.result)
        queue.Push(2);
}

/* @implements 0x007760 us TitleState9Idle
   WHAT IT DOES: State 9: nothing to do. */
void Sequence::CTitleModeJob::TitleState9Idle()
{
}

/* @implements 0x007768 us TitleState10WaitIdle
   WHAT IT DOES: State 10: queues event 2 once the screen is idle. */
void Sequence::CTitleModeJob::TitleState10WaitIdle()
{
    if (g_screenManager.status == 0)
        queue.Push(2);
}

/* @implements 0x0077ac us TitleState11ToMainMenu
   WHAT IT DOES: State 11: asks the game mode job to switch to mode 1 (the main menu). */
void Sequence::CTitleModeJob::TitleState11ToMainMenu()
{
    g_gameModeJob.RequestMode(1);
}

/* @implements 0x0077d0 us _ZN8Sequence13CTitleModeJob3f_3Ei
   WHAT IT DOES: Runs the state handler the script names. */
void Sequence::CTitleModeJob::f_3(int i)
{
    (this->*states[i])();
}

/* @implements 0x007838 us _ZN8Sequence13CTitleModeJob3f_4Ev
   WHAT IT DOES: Queues event 5. */
void Sequence::CTitleModeJob::f_4()
{
    queue.Push(5);
}

/* @implements 0x007868 us _ZN8Sequence13CTitleModeJobD1Ev
   WHAT IT DOES: The destructor, which has nothing to release. */
/* @implements 0x007878 us _ZN8Sequence13CTitleModeJobD0Ev
   WHAT IT DOES: The deleting destructor: destroys the job and frees its memory. */
