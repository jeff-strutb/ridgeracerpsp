/* The option mode job (retail 0x012c2c to 0x014950): the game mode behind the options menu,
   where the player changes the machine and display settings, watches the demo replays and
   loads or saves the settings on the memory stick. Like every mode job it is a state machine:
   a table of 37 member functions, one per state, a queue of state events and a small script
   interpreter (in the base class) that decides the next state. The constructors and Begin
   close the previous object file (0x012c2c to 0x013540, after the save and load mode job's
   inline methods); Step, End and the state handlers fill the next one; the class's inline
   methods emitted out of line (the event sender and the destructors) follow at 0x0148e8. The
   vtable (_ZTVN8Sequence14COptionModeJobE) names Begin, Step, End, the state runner at
   0x014880 and the event sender at 0x0148e8. */

#include <stdio.h>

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
   their vtable slot) run a state handler and send the script an event. */
class CModeJob : public Ng::CJob {
public:
    virtual void RunState(int);
    virtual void LeaveState();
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

class COptionModeJob : public CModeJob {
public:
    typedef void (COptionModeJob::*State)();

    COptionModeJob();
    virtual ~COptionModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void RunState(int);
    virtual void LeaveState();

    void StoreSettings();

    void StateReturnTitleValues();
    void StateAdvance1();
    void StateIdle2();
    void StateMenu();
    void StateIdle4();
    void StateWaitScreensIdle();
    void StateReplayStart();
    void StateReplayRun();
    void StateReplayEnd();
    void StateDemoStart();
    void StateDemoLoad();
    void StateIdle11();
    void StateStickReplayRead();
    void StateStickReplayLoaded();
    void StateIdle14();
    void StateSoundTestStart();
    void StateBackToMenuSequence();
    void StateStickReplayBegin();
    void StateStickReplayRun();
    void StateStickReplayEnd();
    void StateStickReplayFree();
    void StateStickCheckStart();
    void StateStickCheckDone();
    void StateIdle23();
    void StateSaveConfirmStart();
    void StateSaveConfirmDone();
    void StateIdle26();
    void StateAutoSaveStart();
    void StateAutoSaveDone();
    void StateIdle29();
    void StateErrorDialogOpen();
    void StateErrorDialogWait();
    void StateIdle32();
    void StateNoticeDialogOpen();
    void StateNoticeDialogWait();
    void StateIdle35();
    void StateExitToMainMenu();

    int sp;
    int pc;
    int stack[10];
    short *table;
    unsigned char *code;
    bool entered;
    int state;
    int frames;
    CStateQueue queue;
    State states[37];
    int m440;
    int m444;
    int m448;
    int m452;
    int m456;
    bool m460;
    int m464;
    int m468;
    int m472;
    int m476;
    unsigned char m480[8];
    int m488;
    int m492;
    int m496;
    bool m500;
    int m504;
    int m508;
    bool m512;
    bool skipped;
};
}

/* This object file's script tables. */
extern short g_optionScriptRanges[];
extern unsigned char g_optionScriptCode[];

/* The part of the main loop job this object file uses: a flag byte set while the game is
   paused, and the flag that lets the pad skip a replay. */
struct MainLoopJobView {
    char m0[12];
    unsigned char paused;
    char p13[32 - 13];
    bool m32;
};
extern MainLoopJobView *g_mainLoopJob;

/* The front end's screen manager. Its first member is the current screen layer, a polymorphic
   object that is given settings (v2), asked for them (v3) and asked what the player did
   (v10). */
struct LayerSub {
    void *p;
    void f_04b290();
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
        m453 = 1;
        LayerSub *t = &m4;
        if (t->p)
            t->f_04b290();
    }
    LayerSub m4;
    char m8[453 - 8];
    bool m453;
};
struct ScreenMgr {
    CLayer *layer;
    int m4[3];
    int phase;
};
extern ScreenMgr g_screenManager;
void ShowLoadingScreen(ScreenMgr *);
void RestartLoadingScreen(ScreenMgr *);
void FinishMenu(ScreenMgr *);
void SetReopen(ScreenMgr *);
void UpdateScreens(ScreenMgr *);

/* The game's settings, as far as this object file reads and writes them. */
struct GameState {
    int m0[3];
    int m12;
    int m16;
    int m20;
    char p24[15476 - 24];
    int m15476;
    char p15480[15676 - 15480];
    int m15676;
    char p15680[15688 - 15680];
    int m15688;
    int m15692;
    int m15696;
    int m15700;
    int m15704;
    int m15708;
    int m15712;
    unsigned char m15716[8];
    int m15724;
    int m15728;
    int m15732;
    int m15736;
    int m15740;
    char p15744[15756 - 15744];
    unsigned char m15756;
};
extern GameState g_gameSaveData;
void f_01959c(GameState *);

/* The two values the title keeps between modes. */
struct SavedPair {
    int a;
    int b;
};
extern SavedPair g_raceSettingWords;
extern int D_240100;

/* The memory stick state: the last error code, the result flags of the last access and the
   buffer a replay is read into. */
struct MemoryStick {
    int result;
    bool noStick;
    bool full;
    bool missing;
    bool broken;
    int m8[3];
    char *replayData;
    int replaySize;
    int m28;
    int loadedSize;
};
extern MemoryStick g_memoryStick;
int Succeeded(MemoryStick *);
void StartSave(MemoryStick *, int);
int StepSave(MemoryStick *);
void StartReplayLoad(MemoryStick *);
int StepReplayLoad(MemoryStick *);
void StartVerify(MemoryStick *);
int StepVerify(MemoryStick *);

/* The system message dialog. */
extern char g_msgDialog[];
void OpenErrorDialog(void *dialog, int);
void OpenMessageDialog(void *dialog, int);
int StepDialog(void *dialog);

/* The sequence player that runs the demo replays. */
struct CSequence {
    char p0[284];
    int m284;
};
extern CSequence g_sequence;
void f_0030c8(CSequence *, int);
void f_0030f4(CSequence *);
void StartSequence(CSequence *, int);
int IsSequenceBusy(CSequence *);
void RunSequenceUntilIdle(CSequence *);
void ResetSequence(CSequence *);
int f_005c34(CSequence *, const char *);

/* The replay being shown, built by the replay code. Its constructor (0x041aa4) belongs to
   that code, so the object is created through a plain block of its size that runs it. */
void f_041aa4(void *);
struct CReplayBlock {
    CReplayBlock() { f_041aa4(this); }
    char p0[84];
};
class CReplay {
public:
    virtual ~CReplay();
    virtual void v2();
    virtual int v3();
    virtual void v4();
    void f_041b5c();
    char p4[24 - 4];
    int m24;
    char p28[84 - 28];
};
extern CReplay *D_1ee18c;
extern bool D_1ee190;
extern char *g_replayBuffer;

/* The race camera and the sound effects. */
extern char D_245074[];
void f_0981fc(void *, int);
void f_0982c4(void *);
void f_098290(void *);
void f_0983bc(void *);
extern char D_242e14[];
void f_097680(void *, int, int);

/* The pad. */
namespace Controller {
class CCustomController {
public:
    int PressedCircleOrCross();
};
}
extern Controller::CCustomController g_pad[1];

/* The debug log. */
extern char g_logBuffer[];

extern "C" {
void Printf(void *log, int level, const char *fmt, ...);
int f_006018(void);
void f_0160bc(void);
int f_0160fc(void);
void f_016138(void);
void f_0161b8(void);
void f_016220(void);
void f_015ed8(void);
int f_016b28(void *, int);
void f_016fd4(void);
void f_0170a8(void);
void f_017788(int);
void _ZdaPv(void *);
}
int f_00222c(const char *name, const char *package);
int f_0022e4(int i);

extern int D_1d1108;
extern int D_237cc8;

void f_07a558(void *);
void f_07a5d4(void *);
void f_07a744(void *);
void f_07a7c0(void *);
void f_0786b8(void *);
void f_078734(void *);

/* The machine and display settings exchanged with the screen. */
struct Options {
    Options() { f_07a558(this); }
    ~Options() { f_07a5d4(this); }
    void *vt;
    int m4;
    int m8;
    int m12;
    int m16;
    int m20;
    int m24;
    bool m28;
    bool m29;
    bool m30;
    unsigned char m31[8];
    char p39[75 - 39];
    signed char m75;
    int m76;
    int m80;
    char p84[336 - 84];
};

/* A pair of values exchanged with the screen: the demo replay and the sound setting. */
struct PairMsg {
    PairMsg() { f_07a744(this); }
    ~PairMsg() { f_07a7c0(this); }
    void *vt;
    int m4;
    int m8;
    int m12;
};

/* A notice sent to the screen object. */
struct ScreenMsg {
    ScreenMsg() { f_0786b8(this); }
    ~ScreenMsg() { f_078734(this); }
    void *vt;
    int m4;
    bool m8;
    bool m9;
};

namespace System {
class CGameModeJob {
public:
    void RequestMode(int mode);
};
}
extern System::CGameModeJob g_gameModeJob;

/* @implements 0x012c2c us _ZN8Sequence14COptionModeJobC2Ev
   WHAT IT DOES: Constructs the option mode job: an empty state queue, the table of state
   handlers and the two script tables.
   HOW: stores one member function pointer per state, then the two script table pointers
   WAITS: no
   entry: this; exit: states[], table, code set */
/* @implements 0x013048 us _ZN8Sequence14COptionModeJobC1Ev
   WHAT IT DOES: The same constructor, for a complete object.
   HOW: same as the base object constructor
   WAITS: no
   entry: this; exit: states[], table, code set */
Sequence::COptionModeJob::COptionModeJob()
{
    states[0] = &COptionModeJob::StateReturnTitleValues;
    states[1] = &COptionModeJob::StateAdvance1;
    states[2] = &COptionModeJob::StateIdle2;
    states[3] = &COptionModeJob::StateMenu;
    states[4] = &COptionModeJob::StateIdle4;
    states[5] = &COptionModeJob::StateWaitScreensIdle;
    states[6] = &COptionModeJob::StateReplayStart;
    states[7] = &COptionModeJob::StateReplayRun;
    states[8] = &COptionModeJob::StateReplayEnd;
    states[9] = &COptionModeJob::StateDemoStart;
    states[10] = &COptionModeJob::StateDemoLoad;
    states[11] = &COptionModeJob::StateIdle11;
    states[12] = &COptionModeJob::StateStickReplayRead;
    states[13] = &COptionModeJob::StateStickReplayLoaded;
    states[14] = &COptionModeJob::StateIdle14;
    states[15] = &COptionModeJob::StateSoundTestStart;
    states[16] = &COptionModeJob::StateBackToMenuSequence;
    states[17] = &COptionModeJob::StateStickReplayBegin;
    states[18] = &COptionModeJob::StateStickReplayRun;
    states[19] = &COptionModeJob::StateStickReplayEnd;
    states[20] = &COptionModeJob::StateStickReplayFree;
    states[21] = &COptionModeJob::StateStickCheckStart;
    states[22] = &COptionModeJob::StateStickCheckDone;
    states[23] = &COptionModeJob::StateIdle23;
    states[24] = &COptionModeJob::StateSaveConfirmStart;
    states[25] = &COptionModeJob::StateSaveConfirmDone;
    states[26] = &COptionModeJob::StateIdle26;
    states[27] = &COptionModeJob::StateAutoSaveStart;
    states[28] = &COptionModeJob::StateAutoSaveDone;
    states[29] = &COptionModeJob::StateIdle29;
    states[30] = &COptionModeJob::StateErrorDialogOpen;
    states[31] = &COptionModeJob::StateErrorDialogWait;
    states[32] = &COptionModeJob::StateIdle32;
    states[33] = &COptionModeJob::StateNoticeDialogOpen;
    states[34] = &COptionModeJob::StateNoticeDialogWait;
    states[35] = &COptionModeJob::StateIdle35;
    states[36] = &COptionModeJob::StateExitToMainMenu;
    table = g_optionScriptRanges;
    code = g_optionScriptCode;
}

/* @implements 0x013464 us _ZN8Sequence14COptionModeJob5BeginEv
   WHAT IT DOES: Starts the options menu from its first state, with a copy of the settings it
   edits: the machine and display options, the sound and replay settings and the two values
   the title keeps. */
void Sequence::COptionModeJob::Begin()
{
    frames = 0;
    m440 = g_gameSaveData.m15688;
    m444 = g_gameSaveData.m15692;
    m448 = g_gameSaveData.m15696;
    m476 = g_gameSaveData.m15700;
    m452 = g_gameSaveData.m15704;
    m456 = g_gameSaveData.m15708;
    m460 = g_gameSaveData.m15712 != 0;
    for (int i = 0; i < 8; i++)
        m480[i] = g_gameSaveData.m15716[i];
    m464 = g_gameSaveData.m15728;
    m468 = g_gameSaveData.m15724;
    m488 = g_gameSaveData.m15732;
    m492 = g_gameSaveData.m15736;
    m496 = g_gameSaveData.m15740;
    m504 = g_gameSaveData.m12;
    m508 = g_gameSaveData.m16;
    m512 = g_gameSaveData.m20 != 0;
    m500 = g_gameSaveData.m15676 != 0;
    state = 0;
    frames = 0;
    sp = 0;
    entered = 1;
}

/* @implements 0x013540 us _ZN8Sequence14COptionModeJob4StepEv
   WHAT IT DOES: Runs one frame of the options menu unless the game is paused. On the first
   frame of a state it sends the script the state's entry event; every frame it sends the
   update event, letting the script react to each queued event, and counts the frames spent
   in the state. Except while a replay is shown or the menu is waiting, it then updates the
   menu screens.
   HOW: unless paused: on the first frame of a state pushes event 0 and delivers every queued event, then pushes event 1 and does the same, and counts the frame; then UpdateScreens in every state but 4, 7, 15, 16, 17
   WAITS: no
   entry: this; exit: 0 (never finishes); queue, entered, frames written */
int Sequence::COptionModeJob::Step()
{
    int v;

    if (!g_mainLoopJob->paused) {
        if (entered) {
            queue.Push(0);
            while ((v = queue.Pop()) >= 0)
                DeliverEvent(state, v);
        }
        entered = 0;
        queue.Push(1);
        int s = state;
        while ((v = queue.Pop()) >= 0)
            DeliverEvent(s, v);
        frames++;
    }
    switch (state) {
    case 4:
    case 7:
    case 15:
    case 16:
    case 17:
        break;
    default:
        UpdateScreens(&g_screenManager);
        break;
    }
    return 0;
}

/* @implements 0x0136d4 us _ZN8Sequence14COptionModeJob3EndEv
   WHAT IT DOES: Nothing to release when the options menu ends.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::COptionModeJob::End()
{
}

/* @implements 0x0136dc us _ZN8Sequence14COptionModeJob13StoreSettingsEv
   WHAT IT DOES: Writes the edited settings back into the game's settings. */
void Sequence::COptionModeJob::StoreSettings()
{
    g_gameSaveData.m15688 = m440;
    g_gameSaveData.m15692 = m444;
    g_gameSaveData.m15696 = m448;
    g_gameSaveData.m15700 = m476;
    g_gameSaveData.m15704 = m452;
    g_gameSaveData.m15708 = m456;
    g_gameSaveData.m15712 = m460;
    for (int i = 0; i < 8; i++)
        g_gameSaveData.m15716[i] = m480[i];
    g_gameSaveData.m15728 = m464;
    g_gameSaveData.m15724 = m468;
    g_gameSaveData.m15732 = m488;
    g_gameSaveData.m15736 = m492;
    g_gameSaveData.m15740 = m496;
    g_gameSaveData.m12 = m504;
    g_gameSaveData.m16 = m508;
    g_gameSaveData.m20 = m512;
    g_gameSaveData.m15676 = m500;
}

/* @implements 0x013794 us _ZN8Sequence14COptionModeJob22StateReturnTitleValuesEv
   WHAT IT DOES: State 0: hands the two values the title keeps back to it. */
void Sequence::COptionModeJob::StateReturnTitleValues()
{
    g_raceSettingWords.a = m504;
    g_raceSettingWords.b = m508;
}

/* @implements 0x0137b0 us _ZN8Sequence14COptionModeJob13StateAdvance1Ev
   WHAT IT DOES: State 1: sends the script event 2.
   HOW: pushes script event 2 on the queue
   WAITS: no
   entry: this; exit: queue gains event 2 */
void Sequence::COptionModeJob::StateAdvance1()
{
    queue.Push(2);
}

/* @implements 0x0137e0 us _ZN8Sequence14COptionModeJob10StateIdle2Ev
   WHAT IT DOES: State 2: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::COptionModeJob::StateIdle2()
{
}

/* @implements 0x0137e8 us _ZN8Sequence14COptionModeJob9StateMenuEv
   WHAT IT DOES: State 3: the options menu itself. When the player picks a demo replay or the
   sound test, it plays it (event 7 for a replay, 6 and 8 for the others). When the player
   leaves, or asks to save, it takes every setting from the screen, writes them into the game's
   settings and sends event 2; a save goes on with event 4, or with event 5 when the game
   saves automatically or the memory stick is not usable.
   The two flag stores share one constant through a local, which retail loads once. */
void Sequence::COptionModeJob::StateMenu()
{
    bool save = false;
    switch (g_screenManager.layer->v10(3)) {
    case 8:
        save = true;
        break;
    case 9: {
        PairMsg p;
        g_screenManager.layer->v3(&p, 0);
        m492 = p.m8;
        m496 = p.m12;
        f_0030f4(&g_sequence);
        if (m496 >= 1 && m496 <= 6) {
            g_sequence.m284 = m496;
            SetReopen(&g_screenManager);
            FinishMenu(&g_screenManager);
            queue.Push(7);
        } else if (m496 == 7) {
            queue.Push(6);
        } else if (m496 == 8) {
            queue.Push(8);
        }
        break;
    }
    }
    if (g_screenManager.layer->v10(6) == 8 && !save)
        return;
    Options o;
    g_screenManager.layer->v3(&o, 0);
    m440 = o.m8;
    m444 = o.m12;
    m448 = o.m16;
    m476 = o.m24;
    m452 = o.m28;
    m456 = o.m29;
    m460 = o.m30;
    for (int i = 0; i < 8; i++)
        m480[i] = o.m31[i];
    m464 = o.m75;
    m468 = o.m76;
    m488 = o.m80;
    PairMsg p;
    g_screenManager.layer->v3(&p, 0);
    m492 = p.m8;
    m496 = p.m12;
    m504 = g_raceSettingWords.a;
    m508 = g_raceSettingWords.b;
    bool one = 1;
    if (D_240100)
        m512 = one;
    if (m512 && g_gameSaveData.m15476)
        m500 = one;
    StoreSettings();
    f_01959c(&g_gameSaveData);
    if (!save)
        queue.Push(2);
    else if (f_006018() || !g_gameSaveData.m15756)
        queue.Push(5);
    else
        queue.Push(4);
}

/* @implements 0x013b60 us _ZN8Sequence14COptionModeJob10StateIdle4Ev
   WHAT IT DOES: State 4: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::COptionModeJob::StateIdle4()
{
}

/* @implements 0x013b68 us _ZN8Sequence14COptionModeJob20StateWaitScreensIdleEv
   WHAT IT DOES: State 5: sends event 2 once the screen manager is idle.
   HOW: tests the screen manager's phase, pushes event 2 when it is 0
   WAITS: no
   entry: this, g_screenManager; exit: event 2 queued when idle */
void Sequence::COptionModeJob::StateWaitScreensIdle()
{
    if (!g_screenManager.phase)
        queue.Push(2);
}

/* @implements 0x013bac us _ZN8Sequence14COptionModeJob16StateReplayStartEv
   WHAT IT DOES: State 6: creates the replay player for the chosen demo and starts the replay
   camera and sound for it. */
void Sequence::COptionModeJob::StateReplayStart()
{
    D_1ee18c = (CReplay *)new CReplayBlock;
    D_1ee18c->f_041b5c();
    f_0981fc(D_245074, m492);
    f_0983bc(D_245074);
    D_1ee190 = 0;
}

/* @implements 0x013c44 us _ZN8Sequence14COptionModeJob14StateReplayRunEv
   WHAT IT DOES: State 7: runs the replay. A press of the skip button marks it skipped; until
   then the camera keeps playing. Sends event 2 when the replay has finished. */
void Sequence::COptionModeJob::StateReplayRun()
{
    g_mainLoopJob->m32 = 0;
    if (g_pad[0].PressedCircleOrCross()) {
        D_1ee18c->m24 = 1;
        D_1ee190 = 1;
    }
    if (!D_1ee190)
        f_0982c4(D_245074);
    if (D_1ee18c->v3())
        queue.Push(2);
}

/* @implements 0x013d0c us _ZN8Sequence14COptionModeJob14StateReplayEndEv
   WHAT IT DOES: State 8: stops the replay camera, ends and frees the replay player and fades
   the screen back in. */
void Sequence::COptionModeJob::StateReplayEnd()
{
    f_098290(D_245074);
    D_1ee18c->v4();
    delete D_1ee18c;
    f_097680(D_242e14, 8, -1);
}

/* @implements 0x013d84 us _ZN8Sequence14COptionModeJob20StateStickReplayReadEv
   WHAT IT DOES: State 12: allocates a 512 KB buffer and starts reading a replay from the
   memory stick into it.
   HOW: new[] of 0x80000 bytes into g_replayBuffer, hands it to the memory stick, StartReplayLoad
   WAITS: no
   entry: this; exit: g_replayBuffer, g_memoryStick.replayData and replaySize set */
void Sequence::COptionModeJob::StateStickReplayRead()
{
    g_replayBuffer = new char[0x80000];
    g_memoryStick.replayData = g_replayBuffer;
    g_memoryStick.replaySize = 0x80000;
    StartReplayLoad(&g_memoryStick);
}

/* @implements 0x013dc4 us _ZN8Sequence14COptionModeJob22StateStickReplayLoadedEv
   WHAT IT DOES: State 13: when the replay read is done, unpacks the replay and moves on to
   show it (event 9), or fades back in and reports the failure (event 10). Then it frees the
   buffer. */
void Sequence::COptionModeJob::StateStickReplayLoaded()
{
    if (!StepReplayLoad(&g_memoryStick))
        return;
    if (Succeeded(&g_memoryStick)) {
        int n = f_016b28(g_replayBuffer, g_memoryStick.loadedSize);
        Printf(g_logBuffer, 4, "ReplayLoad: %d\n", n);
        queue.Push(9);
        SetReopen(&g_screenManager);
        FinishMenu(&g_screenManager);
    } else {
        f_097680(D_242e14, 8, -1);
        queue.Push(10);
    }
    if (g_replayBuffer)
        _ZdaPv(g_replayBuffer);
}

/* @implements 0x013ee8 us _ZN8Sequence14COptionModeJob11StateIdle14Ev
   WHAT IT DOES: State 14: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::COptionModeJob::StateIdle14()
{
}

/* @implements 0x013ef0 us _ZN8Sequence14COptionModeJob14StateDemoStartEv
   WHAT IT DOES: State 9: starts the chosen demo sequence. */
void Sequence::COptionModeJob::StateDemoStart()
{
    g_sequence.m284 = m496;
    f_0030c8(&g_sequence, 1);
    StartSequence(&g_sequence, 1);
}

/* @implements 0x013f34 us _ZN8Sequence14COptionModeJob13StateDemoLoadEv
   WHAT IT DOES: State 10: keeps the menu screens going while the demo sequence loads; when it
   is ready it unpacks the chosen demo's data, starts it and sends event 2. */
void Sequence::COptionModeJob::StateDemoLoad()
{
    if (!IsSequenceBusy(&g_sequence)) {
        int data = f_005c34(&g_sequence, "Data");
        char name[256];
        sprintf(name, "Demo%d", m496);
        f_016b28((void *)data, f_0022e4(f_00222c("Data", name)));
        f_017788(m496);
        queue.Push(2);
    }
    ShowLoadingScreen(&g_screenManager);
}

/* @implements 0x01400c us _ZN8Sequence14COptionModeJob11StateIdle11Ev
   WHAT IT DOES: State 11: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::COptionModeJob::StateIdle11()
{
}

/* @implements 0x014014 us _ZN8Sequence14COptionModeJob19StateSoundTestStartEv
   WHAT IT DOES: State 15: on its first frame starts the sound test sequence; afterwards it
   sends event 2 once the sequence is ready. It keeps the menu screens going. */
void Sequence::COptionModeJob::StateSoundTestStart()
{
    if (frames == 1) {
        D_1d1108 = 7;
        RunSequenceUntilIdle(&g_sequence);
        f_016fd4();
        StartSequence(&g_sequence, 1);
    } else if (!IsSequenceBusy(&g_sequence)) {
        queue.Push(2);
    }
    ShowLoadingScreen(&g_screenManager);
}

/* @implements 0x0140c8 us _ZN8Sequence14COptionModeJob23StateBackToMenuSequenceEv
   WHAT IT DOES: State 16: on its first frame starts the sequence back to the menu; once it is
   ready it reopens the menu screens, restarts the race camera and sends event 2. */
void Sequence::COptionModeJob::StateBackToMenuSequence()
{
    if (frames == 1) {
        f_0170a8();
        StartSequence(&g_sequence, 1);
    } else if (!IsSequenceBusy(&g_sequence)) {
        RestartLoadingScreen(&g_screenManager);
        f_015ed8();
        f_0981fc(D_245074, m492);
        f_0983bc(D_245074);
        queue.Push(2);
        return;
    } else {
        ShowLoadingScreen(&g_screenManager);
        return;
    }
    ShowLoadingScreen(&g_screenManager);
}

/* @implements 0x01419c us _ZN8Sequence14COptionModeJob21StateStickReplayBeginEv
   WHAT IT DOES: State 17: starts the replay shown from the memory stick and sends event 2. */
void Sequence::COptionModeJob::StateStickReplayBegin()
{
    f_0160bc();
    skipped = 0;
    queue.Push(2);
}

/* @implements 0x0141f0 us _ZN8Sequence14COptionModeJob19StateStickReplayRunEv
   WHAT IT DOES: State 18: runs the replay from the memory stick. A press of the skip button
   stops the camera and the replay; when the replay has finished it sends event 9 if it was
   skipped and event 2 otherwise. */
void Sequence::COptionModeJob::StateStickReplayRun()
{
    f_0982c4(D_245074);
    if (g_pad[0].PressedCircleOrCross()) {
        skipped = 1;
        f_016138();
        f_098290(D_245074);
    }
    if (f_0160fc()) {
        if (skipped == 1)
            queue.Push(9);
        else
            queue.Push(2);
    }
}

/* @implements 0x0142b8 us _ZN8Sequence14COptionModeJob19StateStickReplayEndEv
   WHAT IT DOES: State 19: ends the replay and sends event 2. */
void Sequence::COptionModeJob::StateStickReplayEnd()
{
    f_0161b8();
    queue.Push(2);
}

/* @implements 0x014308 us _ZN8Sequence14COptionModeJob20StateStickReplayFreeEv
   WHAT IT DOES: State 20: ends the replay, frees its data, starts the sequence back to the
   menu and sends event 2. */
void Sequence::COptionModeJob::StateStickReplayFree()
{
    f_0161b8();
    f_016220();
    ResetSequence(&g_sequence);
    queue.Push(2);
}

/* @implements 0x01436c us _ZN8Sequence14COptionModeJob20StateStickCheckStartEv
   WHAT IT DOES: State 21: starts checking the memory stick before a save.
   HOW: StartVerify on the memory stick
   WAITS: no
   entry: this; exit: g_memoryStick busy */
void Sequence::COptionModeJob::StateStickCheckStart()
{
    StartVerify(&g_memoryStick);
}

/* @implements 0x01438c us _ZN8Sequence14COptionModeJob19StateStickCheckDoneEv
   WHAT IT DOES: State 22: when the memory stick check is done, sends event 9 if the stick can
   be written; otherwise it tells the screen about the problem, restarts the screen layer and
   sends event 10. */
void Sequence::COptionModeJob::StateStickCheckDone()
{
    if (!StepVerify(&g_memoryStick))
        return;
    if (!g_memoryStick.broken && Succeeded(&g_memoryStick)) {
        queue.Push(9);
        return;
    }
    ScreenMsg n;
    n.m9 = !g_memoryStick.noStick;
    n.m8 = 1;
    g_screenManager.layer->v2(&n, 0);
    g_screenManager.layer->Restart();
    queue.Push(10);
}

/* @implements 0x0144c8 us _ZN8Sequence14COptionModeJob11StateIdle23Ev
   WHAT IT DOES: State 23: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::COptionModeJob::StateIdle23()
{
}

/* @implements 0x0144d0 us _ZN8Sequence14COptionModeJob21StateSaveConfirmStartEv
   WHAT IT DOES: State 24: starts loading the save data from the memory stick.
   HOW: StartSave with the confirm dialog (argument 0)
   WAITS: no
   entry: this; exit: g_memoryStick busy */
void Sequence::COptionModeJob::StateSaveConfirmStart()
{
    StartSave(&g_memoryStick, 0);
}

/* @implements 0x0144f4 us _ZN8Sequence14COptionModeJob20StateSaveConfirmDoneEv
   WHAT IT DOES: State 25: when the memory stick access is done, sends event 9 on success and
   event 10 on failure.
   HOW: StepSave; once closed pushes event 9 if Succeeded, else event 10
   WAITS: no
   entry: this; exit: event queued when done */
void Sequence::COptionModeJob::StateSaveConfirmDone()
{
    if (!StepSave(&g_memoryStick))
        return;
    if (Succeeded(&g_memoryStick))
        queue.Push(9);
    else
        queue.Push(10);
}

/* @implements 0x01458c us _ZN8Sequence14COptionModeJob11StateIdle26Ev
   WHAT IT DOES: State 26: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::COptionModeJob::StateIdle26()
{
}

/* @implements 0x014594 us _ZN8Sequence14COptionModeJob18StateAutoSaveStartEv
   WHAT IT DOES: State 27: starts saving the game to the memory stick.
   HOW: StartSave in automatic mode (argument 1)
   WAITS: no
   entry: this; exit: g_memoryStick busy */
void Sequence::COptionModeJob::StateAutoSaveStart()
{
    StartSave(&g_memoryStick, 1);
}

/* @implements 0x0145b8 us _ZN8Sequence14COptionModeJob17StateAutoSaveDoneEv
   WHAT IT DOES: State 28: when the save has finished, tells the screen how it went, restarts
   the screen layer and sends event 9 on success and event 10 on failure. */
void Sequence::COptionModeJob::StateAutoSaveDone()
{
    if (!StepSave(&g_memoryStick))
        return;
    ScreenMsg n;
    n.m8 = !g_memoryStick.missing;
    n.m9 = !g_memoryStick.noStick;
    g_screenManager.layer->v2(&n, 0);
    g_screenManager.layer->Restart();
    if (Succeeded(&g_memoryStick))
        queue.Push(9);
    else
        queue.Push(10);
}

/* @implements 0x0146c0 us _ZN8Sequence14COptionModeJob11StateIdle29Ev
   WHAT IT DOES: State 29: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::COptionModeJob::StateIdle29()
{
}

/* @implements 0x0146c8 us _ZN8Sequence14COptionModeJob20StateErrorDialogOpenEv
   WHAT IT DOES: State 30: opens the system message dialog for the memory stick error.
   HOW: OpenErrorDialog with the stick's result code
   WAITS: no
   entry: this, g_memoryStick.result; exit: g_msgDialog open */
void Sequence::COptionModeJob::StateErrorDialogOpen()
{
    OpenErrorDialog(g_msgDialog, g_memoryStick.result);
}

/* @implements 0x0146f0 us _ZN8Sequence14COptionModeJob20StateErrorDialogWaitEv
   WHAT IT DOES: State 31: sends event 2 when the message dialog closes.
   HOW: StepDialog; pushes event 2 once it has closed
   WAITS: no
   entry: this; exit: event 2 queued when closed */
void Sequence::COptionModeJob::StateErrorDialogWait()
{
    if (StepDialog(g_msgDialog))
        queue.Push(2);
}

/* @implements 0x01474c us _ZN8Sequence14COptionModeJob11StateIdle32Ev
   WHAT IT DOES: State 32: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::COptionModeJob::StateIdle32()
{
}

/* @implements 0x014754 us _ZN8Sequence14COptionModeJob21StateNoticeDialogOpenEv
   WHAT IT DOES: State 33: clears the save option on the screen and in the mode, and opens the
   system message dialog with message 1. */
void Sequence::COptionModeJob::StateNoticeDialogOpen()
{
    Options o;
    g_screenManager.layer->v3(&o, 0);
    CLayer *l = g_screenManager.layer;
    o.m28 = 0;
    l->v2(&o, 0);
    m452 = 0;
    D_237cc8 = 0;
    OpenMessageDialog(g_msgDialog, 1);
}

/* @implements 0x0147f8 us _ZN8Sequence14COptionModeJob21StateNoticeDialogWaitEv
   WHAT IT DOES: State 34: sends event 2 when the message dialog closes.
   HOW: StepDialog; pushes event 2 once it has closed
   WAITS: no
   entry: this; exit: event 2 queued when closed */
void Sequence::COptionModeJob::StateNoticeDialogWait()
{
    if (StepDialog(g_msgDialog))
        queue.Push(2);
}

/* @implements 0x014854 us _ZN8Sequence14COptionModeJob11StateIdle35Ev
   WHAT IT DOES: State 35: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::COptionModeJob::StateIdle35()
{
}

/* @implements 0x01485c us _ZN8Sequence14COptionModeJob19StateExitToMainMenuEv
   WHAT IT DOES: State 36: leaves for the main menu.
   HOW: RequestMode(1)
   WAITS: no
   entry: this; exit: game mode job asked to switch to the main menu */
void Sequence::COptionModeJob::StateExitToMainMenu()
{
    g_gameModeJob.RequestMode(1);
}

/* @implements 0x014880 us _ZN8Sequence14COptionModeJob8RunStateEi
   WHAT IT DOES: Runs the state handler the script names.
   HOW: calls states[i] on this
   WAITS: no
   entry: this, state index i; exit: whatever the state does */
void Sequence::COptionModeJob::RunState(int i)
{
    (this->*states[i])();
}

/* @implements 0x0148e8 us _ZN8Sequence14COptionModeJob10LeaveStateEv
   WHAT IT DOES: Sends the script event 3.
   HOW: pushes script event 3 on the queue
   WAITS: no
   entry: this; exit: event 3 queued */
void Sequence::COptionModeJob::LeaveState()
{
    queue.Push(3);
}

/* @implements 0x014918 us _ZN8Sequence14COptionModeJobD1Ev
   WHAT IT DOES: The destructor, which has nothing to release. */
/* @implements 0x014928 us _ZN8Sequence14COptionModeJobD0Ev
   WHAT IT DOES: The deleting destructor: destroys the job and frees its memory. */
