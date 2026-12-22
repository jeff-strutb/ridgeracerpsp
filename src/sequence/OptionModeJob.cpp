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

    void StateReturnRallyXScores();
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
    int soundVolumeCh1;
    int soundVolumeCh0;
    int soundVolumeCh2;
    int autoSave;
    int titleMenuFlag;
    bool saved15712;
    int useMiles;
    int padLayout;
    int m472;
    int gamesWon;
    unsigned char name[8];
    int query11Answer;
    int disc;
    int demo;
    bool bonusUnlocked;
    int rallyXScore0;
    int rallyXScore1;
    bool rallyXBonus;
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
    bool powerTickDefault;
};
extern MainLoopJobView *g_mainLoopJob;

/* The front end's screen manager. Its first member is the current screen layer, a polymorphic
   object that is given settings (v2), asked for them (v3) and asked what the player did
   (v10). */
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
        if (t->p)
            t->SwgMovieStep();
    }
    LayerSub movie;
    char m8[453 - 8];
    bool restartRequested;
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
    int rallyXScore0;
    int rallyXScore1;
    int rallyXBonus;
    char p24[15476 - 24];
    int gameCompleted;
    char p15480[15676 - 15480];
    int bonusUnlocked;
    char p15680[15688 - 15680];
    int soundVolumeCh1;
    int soundVolumeCh0;
    int soundVolumeCh2;
    int gamesWon;
    int autoSave;
    int titleMenuFlag;
    int setOnNewGame15712;
    unsigned char name[8];
    int padLayout;
    int useMiles;
    int query11Answer;
    int disc;
    int demo;
    char p15744[15756 - 15744];
    unsigned char gameSaved;
};
extern GameState g_gameSaveData;
extern "C" void GameSaveDataApplySettings(GameState *);

/* The two values the title keeps between modes. */
struct RallyXScores {
    int mode0;
    int mode1;
};
extern RallyXScores g_rallyXHighScores;
extern int g_rallyXBonusEarned;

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
    int demoNumber;
    void SetSequenceNumber(int n);
};
extern CSequence g_sequence;
extern "C" void _ZN9CSequence11ClearRivalsEv(CSequence *);
void StartSequence(CSequence *, int);
int IsSequenceBusy(CSequence *);
void RunSequenceUntilIdle(CSequence *);
void ResetSequence(CSequence *);
int FindNamedData(CSequence *, const char *);

/* The replay being shown, built by the replay code. Its constructor (0x041aa4) belongs to
   that code, so the object is created through a plain block of its size that runs it. */
void SequenceAVPlayer_ctor(void *) __asm__("_ZN7RacePSP17CSequenceAVPlayerC1Ev");
struct CReplayBlock {
    CReplayBlock() { SequenceAVPlayer_ctor(this); }
    char p0[84];
};
class CReplay {
public:
    virtual ~CReplay();
    virtual void v2();
    virtual int v3();
    virtual void v4();
    void StartMovie();
    char p4[24 - 4];
    int endRequested;
    char p28[84 - 28];
};
extern CReplay *g_movieSequence;
extern bool g_movieSkipped;
extern char *g_replayBuffer;

/* The race camera and the sound effects. */
extern char g_avPlayer[];
void StartAvDisc(void *, int);
void StepAvPlayer(void *);
void StopAvPlayer(void *);
void RequestAvStart(void *);
extern char g_menuBgm[];
void StartMenuMusic(void *, int, int);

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
int WasStickInserted(void);
void HandSetupToRules(void);
int GetRulesResult(void);
void AbandonRace(void);
void EndRaceKeepResults(void);
void EndRace(void);
void StartRaceRules(void);
int LoadSetup(void *, int);
void PrepareReplay(void);
void BuildWirelessSequenceView(void);
void SetRivalRecord(int);
void _ZdaPv(void *);
}
int FindFileIndex(const char *name, const char *package);
int GetFileSize(int i);

extern int g_selectedCourse;
extern int g_autoSave;

void OptionMenuData_ctor(void *) __asm__("_ZN6Select15COptionMenuDataC1Ev");
void OptionMenuData_dtor(void *) __asm__("_ZN6Select15COptionMenuDataD1Ev");
void MusicPlayerData_ctor(void *) __asm__("_ZN6Select16CMusicPlayerDataC1Ev");
void MusicPlayerData_dtor(void *) __asm__("_ZN6Select16CMusicPlayerDataD1Ev");
void SaveMenuData_ctor(void *) __asm__("_ZN6Select13CSaveMenuDataC1Ev");
void SaveMenuData_dtor(void *) __asm__("_ZN6Select13CSaveMenuDataD1Ev");

/* The machine and display settings exchanged with the screen. */
struct Options {
    Options() { OptionMenuData_ctor(this); }
    ~Options() { OptionMenuData_dtor(this); }
    void *vt;
    int m4;
    int soundVolumeCh1;
    int soundVolumeCh0;
    int soundVolumeCh2;
    int gamesPlayed;
    int gamesWon;
    bool autoSave;
    bool titleMenuFlag;
    bool saved15712;
    unsigned char name[8];
    char p39[75 - 39];
    signed char useMiles;
    int padLayout;
    int query11Answer;
    char p84[336 - 84];
};

/* A pair of values exchanged with the screen: the demo replay and the sound setting. */
struct PairMsg {
    PairMsg() { MusicPlayerData_ctor(this); }
    ~PairMsg() { MusicPlayerData_dtor(this); }
    void *vt;
    int m4;
    int disc;
    int demo;
};

/* A notice sent to the screen object. */
struct ScreenMsg {
    ScreenMsg() { SaveMenuData_ctor(this); }
    ~ScreenMsg() { SaveMenuData_dtor(this); }
    void *vt;
    int m4;
    bool dataPresent;
    bool stickInserted;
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
    states[0] = &COptionModeJob::StateReturnRallyXScores;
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
    soundVolumeCh1 = g_gameSaveData.soundVolumeCh1;
    soundVolumeCh0 = g_gameSaveData.soundVolumeCh0;
    soundVolumeCh2 = g_gameSaveData.soundVolumeCh2;
    gamesWon = g_gameSaveData.gamesWon;
    autoSave = g_gameSaveData.autoSave;
    titleMenuFlag = g_gameSaveData.titleMenuFlag;
    saved15712 = g_gameSaveData.setOnNewGame15712 != 0;
    for (int i = 0; i < 8; i++)
        name[i] = g_gameSaveData.name[i];
    useMiles = g_gameSaveData.useMiles;
    padLayout = g_gameSaveData.padLayout;
    query11Answer = g_gameSaveData.query11Answer;
    disc = g_gameSaveData.disc;
    demo = g_gameSaveData.demo;
    rallyXScore0 = g_gameSaveData.rallyXScore0;
    rallyXScore1 = g_gameSaveData.rallyXScore1;
    rallyXBonus = g_gameSaveData.rallyXBonus != 0;
    bonusUnlocked = g_gameSaveData.bonusUnlocked != 0;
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
    g_gameSaveData.soundVolumeCh1 = soundVolumeCh1;
    g_gameSaveData.soundVolumeCh0 = soundVolumeCh0;
    g_gameSaveData.soundVolumeCh2 = soundVolumeCh2;
    g_gameSaveData.gamesWon = gamesWon;
    g_gameSaveData.autoSave = autoSave;
    g_gameSaveData.titleMenuFlag = titleMenuFlag;
    g_gameSaveData.setOnNewGame15712 = saved15712;
    for (int i = 0; i < 8; i++)
        g_gameSaveData.name[i] = name[i];
    g_gameSaveData.useMiles = useMiles;
    g_gameSaveData.padLayout = padLayout;
    g_gameSaveData.query11Answer = query11Answer;
    g_gameSaveData.disc = disc;
    g_gameSaveData.demo = demo;
    g_gameSaveData.rallyXScore0 = rallyXScore0;
    g_gameSaveData.rallyXScore1 = rallyXScore1;
    g_gameSaveData.rallyXBonus = rallyXBonus;
    g_gameSaveData.bonusUnlocked = bonusUnlocked;
}

/* @implements 0x013794 us _ZN8Sequence14COptionModeJob23StateReturnRallyXScoresEv
   WHAT IT DOES: State 0: hands the two Rally-X high scores back to the title mini game. */
void Sequence::COptionModeJob::StateReturnRallyXScores()
{
    g_rallyXHighScores.mode0 = rallyXScore0;
    g_rallyXHighScores.mode1 = rallyXScore1;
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
        disc = p.disc;
        demo = p.demo;
        _ZN9CSequence11ClearRivalsEv(&g_sequence);
        if (demo >= 1 && demo <= 6) {
            g_sequence.demoNumber = demo;
            SetReopen(&g_screenManager);
            FinishMenu(&g_screenManager);
            queue.Push(7);
        } else if (demo == 7) {
            queue.Push(6);
        } else if (demo == 8) {
            queue.Push(8);
        }
        break;
    }
    }
    if (g_screenManager.layer->v10(6) == 8 && !save)
        return;
    Options o;
    g_screenManager.layer->v3(&o, 0);
    soundVolumeCh1 = o.soundVolumeCh1;
    soundVolumeCh0 = o.soundVolumeCh0;
    soundVolumeCh2 = o.soundVolumeCh2;
    gamesWon = o.gamesWon;
    autoSave = o.autoSave;
    titleMenuFlag = o.titleMenuFlag;
    saved15712 = o.saved15712;
    for (int i = 0; i < 8; i++)
        name[i] = o.name[i];
    useMiles = o.useMiles;
    padLayout = o.padLayout;
    query11Answer = o.query11Answer;
    PairMsg p;
    g_screenManager.layer->v3(&p, 0);
    disc = p.disc;
    demo = p.demo;
    rallyXScore0 = g_rallyXHighScores.mode0;
    rallyXScore1 = g_rallyXHighScores.mode1;
    bool one = 1;
    if (g_rallyXBonusEarned)
        rallyXBonus = one;
    if (rallyXBonus && g_gameSaveData.gameCompleted)
        bonusUnlocked = one;
    StoreSettings();
    GameSaveDataApplySettings(&g_gameSaveData);
    if (!save)
        queue.Push(2);
    else if (WasStickInserted() || !g_gameSaveData.gameSaved)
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
   camera and sound for it.
   HOW: new CSequenceAVPlayer into g_movieSequence, StartMovie, StartAvDisc for the chosen disc, RequestAvStart
   WAITS: no
   entry: this, disc; exit: g_movieSequence made, g_movieSkipped = 0 */
void Sequence::COptionModeJob::StateReplayStart()
{
    g_movieSequence = (CReplay *)new CReplayBlock;
    g_movieSequence->StartMovie();
    StartAvDisc(g_avPlayer, disc);
    RequestAvStart(g_avPlayer);
    g_movieSkipped = 0;
}

/* @implements 0x013c44 us _ZN8Sequence14COptionModeJob14StateReplayRunEv
   WHAT IT DOES: State 7: runs the replay. A press of the skip button marks it skipped; until
   then the camera keeps playing. Sends event 2 when the replay has finished. */
void Sequence::COptionModeJob::StateReplayRun()
{
    g_mainLoopJob->powerTickDefault = 0;
    if (g_pad[0].PressedCircleOrCross()) {
        g_movieSequence->endRequested = 1;
        g_movieSkipped = 1;
    }
    if (!g_movieSkipped)
        StepAvPlayer(g_avPlayer);
    if (g_movieSequence->v3())
        queue.Push(2);
}

/* @implements 0x013d0c us _ZN8Sequence14COptionModeJob14StateReplayEndEv
   WHAT IT DOES: State 8: stops the replay camera, ends and frees the replay player and fades
   the screen back in.
   HOW: StopAvPlayer, ends and deletes the movie sequence, StartMenuMusic(g_menuBgm, 8, -1)
   WAITS: no
   entry: this; exit: g_movieSequence freed */
void Sequence::COptionModeJob::StateReplayEnd()
{
    StopAvPlayer(g_avPlayer);
    g_movieSequence->v4();
    delete g_movieSequence;
    StartMenuMusic(g_menuBgm, 8, -1);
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
   buffer.
   HOW: when StepReplayLoad says closed: on success LoadSetup of g_replayBuffer, Printf the code, queue event 9 and tell the screens; else StartMenuMusic and event 10; then delete[] the buffer
   WAITS: no
   entry: this; exit: event 9 or 10 queued, g_replayBuffer freed */
void Sequence::COptionModeJob::StateStickReplayLoaded()
{
    if (!StepReplayLoad(&g_memoryStick))
        return;
    if (Succeeded(&g_memoryStick)) {
        int n = LoadSetup(g_replayBuffer, g_memoryStick.loadedSize);
        Printf(g_logBuffer, 4, "ReplayLoad: %d\n", n);
        queue.Push(9);
        SetReopen(&g_screenManager);
        FinishMenu(&g_screenManager);
    } else {
        StartMenuMusic(g_menuBgm, 8, -1);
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
   WHAT IT DOES: State 9: starts the chosen demo sequence.
   HOW: stores the chosen demo in the sequence manager's settings, sets its second value to 1 and StartSequence
   WAITS: no
   entry: this, demo; exit: sequence started */
void Sequence::COptionModeJob::StateDemoStart()
{
    g_sequence.demoNumber = demo;
    g_sequence.SetSequenceNumber(1);
    StartSequence(&g_sequence, 1);
}

/* @implements 0x013f34 us _ZN8Sequence14COptionModeJob13StateDemoLoadEv
   WHAT IT DOES: State 10: keeps the menu screens going while the demo sequence loads; when it
   is ready it unpacks the chosen demo's data, starts it and sends event 2.
   HOW: while the sequence is idle: FindNamedData("Data"), build "Demo<n>", LoadSetup the file's data, SetRivalRecord, queue event 2; every frame ShowLoadingScreen
   WAITS: no
   entry: this, demo; exit: event 2 queued when ready */
void Sequence::COptionModeJob::StateDemoLoad()
{
    if (!IsSequenceBusy(&g_sequence)) {
        int data = FindNamedData(&g_sequence, "Data");
        char name[256];
        sprintf(name, "Demo%d", demo);
        LoadSetup((void *)data, GetFileSize(FindFileIndex("Data", name)));
        SetRivalRecord(demo);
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
        g_selectedCourse = 7;
        RunSequenceUntilIdle(&g_sequence);
        PrepareReplay();
        StartSequence(&g_sequence, 1);
    } else if (!IsSequenceBusy(&g_sequence)) {
        queue.Push(2);
    }
    ShowLoadingScreen(&g_screenManager);
}

/* @implements 0x0140c8 us _ZN8Sequence14COptionModeJob23StateBackToMenuSequenceEv
   WHAT IT DOES: State 16: on its first frame starts the sequence back to the menu; once it is
   ready it reopens the menu screens, restarts the race camera and sends event 2.
   HOW: first frame: BuildWirelessSequenceView and StartSequence; when idle again: RestartLoadingScreen, StartRaceRules, StartAvDisc, RequestAvStart, event 2; otherwise ShowLoadingScreen
   WAITS: no
   entry: this, frames, disc; exit: event 2 queued when ready */
void Sequence::COptionModeJob::StateBackToMenuSequence()
{
    if (frames == 1) {
        BuildWirelessSequenceView();
        StartSequence(&g_sequence, 1);
    } else if (!IsSequenceBusy(&g_sequence)) {
        RestartLoadingScreen(&g_screenManager);
        StartRaceRules();
        StartAvDisc(g_avPlayer, disc);
        RequestAvStart(g_avPlayer);
        queue.Push(2);
        return;
    } else {
        ShowLoadingScreen(&g_screenManager);
        return;
    }
    ShowLoadingScreen(&g_screenManager);
}

/* @implements 0x01419c us _ZN8Sequence14COptionModeJob21StateStickReplayBeginEv
   WHAT IT DOES: State 17: starts the replay shown from the memory stick and sends event 2.
   HOW: HandSetupToRules, clears skipped, queues event 2
   WAITS: no
   entry: this; exit: skipped = 0, event 2 queued */
void Sequence::COptionModeJob::StateStickReplayBegin()
{
    HandSetupToRules();
    skipped = 0;
    queue.Push(2);
}

/* @implements 0x0141f0 us _ZN8Sequence14COptionModeJob19StateStickReplayRunEv
   WHAT IT DOES: State 18: runs the replay from the memory stick. A press of the skip button
   stops the camera and the replay; when the replay has finished it sends event 9 if it was
   skipped and event 2 otherwise.
   HOW: StepAvPlayer; on a circle or cross press marks skipped, AbandonRace, StopAvPlayer; when GetRulesResult is set queues 9 if skipped else 2
   WAITS: no
   entry: this; exit: event 9 or 2 queued when the rules are done */
void Sequence::COptionModeJob::StateStickReplayRun()
{
    StepAvPlayer(g_avPlayer);
    if (g_pad[0].PressedCircleOrCross()) {
        skipped = 1;
        AbandonRace();
        StopAvPlayer(g_avPlayer);
    }
    if (GetRulesResult()) {
        if (skipped == 1)
            queue.Push(9);
        else
            queue.Push(2);
    }
}

/* @implements 0x0142b8 us _ZN8Sequence14COptionModeJob19StateStickReplayEndEv
   WHAT IT DOES: State 19: ends the replay and sends event 2.
   HOW: EndRaceKeepResults, queues event 2
   WAITS: no
   entry: this; exit: event 2 queued */
void Sequence::COptionModeJob::StateStickReplayEnd()
{
    EndRaceKeepResults();
    queue.Push(2);
}

/* @implements 0x014308 us _ZN8Sequence14COptionModeJob20StateStickReplayFreeEv
   WHAT IT DOES: State 20: ends the replay, frees its data, starts the sequence back to the
   menu and sends event 2.
   HOW: EndRaceKeepResults, EndRace, ResetSequence, queues event 2
   WAITS: no
   entry: this; exit: event 2 queued */
void Sequence::COptionModeJob::StateStickReplayFree()
{
    EndRaceKeepResults();
    EndRace();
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
   sends event 10.
   HOW: when StepVerify says finished: event 9 if the stick is not broken and Succeeded, else tells the screen (noStick) and restarts the screen layer, event 10
   WAITS: no
   entry: this; exit: event 9 or 10 queued */
void Sequence::COptionModeJob::StateStickCheckDone()
{
    if (!StepVerify(&g_memoryStick))
        return;
    if (!g_memoryStick.broken && Succeeded(&g_memoryStick)) {
        queue.Push(9);
        return;
    }
    ScreenMsg n;
    n.stickInserted = !g_memoryStick.noStick;
    n.dataPresent = 1;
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
    n.dataPresent = !g_memoryStick.missing;
    n.stickInserted = !g_memoryStick.noStick;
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
    o.autoSave = 0;
    l->v2(&o, 0);
    autoSave = 0;
    g_autoSave = 0;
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
