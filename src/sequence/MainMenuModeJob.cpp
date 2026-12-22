/* The main menu mode job (retail 0x0078a0 to 0x008838): the game
   mode behind the main menu. Like the title job it is a small state machine driven by a
   script: a table of member functions, one per state, and a queue of events for the script.
   The object file runs from the constructors at 0x0078a0 to the destructors at 0x008810. */

extern short g_mainMenuScriptRanges[];
extern unsigned char g_mainMenuScriptCode[];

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
   their vtable slot) run a state handler and send the script its "finished" event. */
class CModeJob : public Ng::CJob {
public:
    virtual void RunState(int);
    virtual void LeaveState();
    int DeliverEvent(int state, int event);
};

/* A queue of sixteen events, read at head and written at tail. */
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

class CMainMenuModeJob : public CModeJob {
public:
    typedef void (CMainMenuModeJob::*State)();

    CMainMenuModeJob();
    virtual ~CMainMenuModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void RunState(int);
    virtual void LeaveState();

    void StateOpenMenu();
    void StateWaitScreensReady();
    void FillScreenSettings();
    void StateIdle2();
    void StateMenu();
    void StateIdle4();
    void StateSaveStart();
    void StateSaveDone();
    void StateIdle7();
    void StateLeaveForMode();

    int sp;
    int pc;
    int stack[10];
    short *table;
    unsigned char *code;
    bool entered;
    int state;
    int frames;
    CStateQueue queue;
    State states[9];
};
}

/* The part of the main loop job this object file reads: a flag byte set while the game is
   paused. */
struct MainLoopJobView {
    char m0[12];
    unsigned char paused;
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
    bool Ready() { return phase == 4; }
};
extern ScreenMgr g_screenManager;

/* The game's settings and progress, as far as this object file reads and writes them. */
struct GameState {
    char p0[14812];
    unsigned int selectedMode;
    int tourChoice[2];
    int singleRaceChoice[3];
    int timeAttackChoice[3];
    int wirelessChoice[3];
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
    unsigned int distanceDriven;
    int gamesPlayed;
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
};
extern GameState g_gameSaveData;

/* The memory stick state. */
struct MemoryStick {
    int result;
    bool noStick;
};
extern MemoryStick g_memoryStick;

extern int g_selectedCourse;
extern int g_selectedMode;
extern int g_menuChoice;

void ShowLoadingScreen(ScreenMgr *);
void RestartLoadingScreen(ScreenMgr *);
void UpdateScreens(ScreenMgr *);
void ScreenMgrSetMainMenuData(ScreenMgr *, void *) __asm__("_ZN9ScreenMgr15SetMainMenuDataERK12MainMenuData");
void ScreenMgrSetMainMenuSetData(ScreenMgr *, void *) __asm__("_ZN9ScreenMgr18SetMainMenuSetDataERK15MainMenuSetData");
void ScreenMgrSetWirelessLanSwitch(ScreenMgr *, void *) __asm__("_ZN9ScreenMgr20SetWirelessLanSwitchERK21WirelessLanSwitchData");
void ScreenMgrSetMainMenuOptions(ScreenMgr *, void *) __asm__("_ZN9ScreenMgr18SetMainMenuOptionsERK14OptionMenuData");
void ScreenMgrSetMusicPlayerData(ScreenMgr *, void *) __asm__("_ZN9ScreenMgr18SetMusicPlayerDataERK15MusicPlayerData");
void ScreenMgrSetSaveMenuData(ScreenMgr *, void *) __asm__("_ZN9ScreenMgr15SetSaveMenuDataERK12SaveMenuData");
void ScreenMgrRequestMenu(ScreenMgr *, int) __asm__("_ZN9ScreenMgr11RequestMenuEi");
extern "C" {
void GameSaveDataUnlockAll(GameState *);
void GameSaveDataInitNewGame(GameState *);
void GameSaveDataApplySettings(GameState *);
}
void StartSave(MemoryStick *, int);
int StepSave(MemoryStick *);
void MainMenuData_ctor(void *) __asm__("_ZN6Select13CMainMenuDataC1Ev");
void MainMenuData_dtor(void *) __asm__("_ZN6Select13CMainMenuDataD1Ev");
void MainMenuSetData_ctor(void *) __asm__("_ZN6Select16CMainMenuSetDataC1Ev");
void MainMenuSetData_dtor(void *) __asm__("_ZN6Select16CMainMenuSetDataD1Ev");
void WirelessLanSwitchData_ctor(void *) __asm__("_ZN6Select22CWirelessLanSwitchDataC1Ev");
void WirelessLanSwitchData_dtor(void *) __asm__("_ZN6Select22CWirelessLanSwitchDataD1Ev");
void OptionMenuData_ctor(void *) __asm__("_ZN6Select15COptionMenuDataC1Ev");
void OptionMenuData_dtor(void *) __asm__("_ZN6Select15COptionMenuDataD1Ev");
void MusicPlayerData_ctor(void *) __asm__("_ZN6Select16CMusicPlayerDataC1Ev");
void MusicPlayerData_dtor(void *) __asm__("_ZN6Select16CMusicPlayerDataD1Ev");
void SaveMenuData_ctor(void *) __asm__("_ZN6Select13CSaveMenuDataC1Ev");
void SaveMenuData_dtor(void *) __asm__("_ZN6Select13CSaveMenuDataD1Ev");

/* The game settings the screen layer edits (built and destroyed by the screen code). */
struct Settings {
    Settings() { MainMenuData_ctor(this); }
    ~Settings() { MainMenuData_dtor(this); }
    void *vt;
    int m4;
    int mode;
    int car;
    int course;
    int carColor;
    int tour;
    int race;
    char p32[132 - 32];
    int customTourMinutes;
    unsigned char tourFinishShown[48];
    unsigned char carUnlockShown[60];
    unsigned char courseUnlockShown[26];
    unsigned char distancePrizeShown[10];
    int startPage;
    int bgmMenuNo;
    unsigned char query12Answered;
    unsigned char gameCompleted;
    unsigned char showGhost;
    char p291[304 - 291];
};

/* The record settings sent to the screen. */
struct Records {
    Records() { MainMenuSetData_ctor(this); }
    ~Records() { MainMenuSetData_dtor(this); }
    void *vt;
    int m4;
    unsigned char tourProgress[48];
    unsigned char bonusUnlocked;
    float distanceMiles;
    int gamesPlayed;
    char p68[80 - 68];
};

/* A one flag notice sent to the screen. */
struct FlagMsg {
    FlagMsg() { WirelessLanSwitchData_ctor(this); }
    ~FlagMsg() { WirelessLanSwitchData_dtor(this); }
    void *vt;
    int m4;
    unsigned char linkUsable;
};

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
    unsigned char autoSave;
    unsigned char titleMenuFlag;
    unsigned char saved15712;
    unsigned char name[8];
    char p39[75 - 39];
    unsigned char useMiles;
    int padLayout;
    char p80[336 - 80];
};

/* A pair of values sent to the screen. */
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

/* @implements 0x0078a0 us _ZN8Sequence16CMainMenuModeJobC2Ev
   WHAT IT DOES: Constructs the main menu mode job: an empty event queue, the table of state
   handlers and the two script tables the main menu runs from.
   HOW: stores one member function pointer per state, then the two script table pointers
   WAITS: no
   entry: this; exit: states[], table, code set */
/* @implements 0x0079f4 us _ZN8Sequence16CMainMenuModeJobC1Ev
   WHAT IT DOES: The same constructor, for a complete object.
   HOW: same as the base object constructor
   WAITS: no
   entry: this; exit: states[], table, code set */
Sequence::CMainMenuModeJob::CMainMenuModeJob()
{
    states[0] = &CMainMenuModeJob::StateOpenMenu;
    states[1] = &CMainMenuModeJob::StateWaitScreensReady;
    states[2] = &CMainMenuModeJob::StateIdle2;
    states[3] = &CMainMenuModeJob::StateMenu;
    states[4] = &CMainMenuModeJob::StateIdle4;
    states[5] = &CMainMenuModeJob::StateSaveStart;
    states[6] = &CMainMenuModeJob::StateSaveDone;
    states[7] = &CMainMenuModeJob::StateIdle7;
    states[8] = &CMainMenuModeJob::StateLeaveForMode;
    table = g_mainMenuScriptRanges;
    code = g_mainMenuScriptCode;
}

/* @implements 0x007b48 us _ZN8Sequence16CMainMenuModeJob5BeginEv
   WHAT IT DOES: Starts the main menu from its first state.
   HOW: clears state, frames and sp and marks the first frame of the state
   WAITS: no
   entry: this; exit: state 0, entered = 1 */
void Sequence::CMainMenuModeJob::Begin()
{
    state = 0;
    frames = 0;
    sp = 0;
    entered = 1;
}

/* @implements 0x007b60 us _ZN8Sequence16CMainMenuModeJob4StepEv
   WHAT IT DOES: Runs one frame of the main menu unless the game is paused. On the first frame
   of a state it sends the script the state's entry event; every frame it sends the update
   event, letting the script react to each queued event, and counts the frames spent in the
   state. Unless the menu is leaving (state 2), it then updates the menu screens.
   HOW: unless paused: on the first frame of a state pushes event 0 and delivers every queued event, then pushes event 1 and does the same, and counts the frame; then UpdateScreens unless the state is 2
   WAITS: no
   entry: this; exit: 0 (never finishes); queue, entered, frames written */
int Sequence::CMainMenuModeJob::Step()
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
    if (state != 2)
        UpdateScreens(&g_screenManager);
    return 0;
}

/* @implements 0x007ccc us _ZN8Sequence16CMainMenuModeJob3EndEv
   WHAT IT DOES: Nothing to release when the main menu ends.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CMainMenuModeJob::End()
{
}

/* @implements 0x007cd4 us _ZN8Sequence16CMainMenuModeJob13StateOpenMenuEv
   WHAT IT DOES: State 0: opens the main menu screen.
   HOW: calls FillScreenSettings
   WAITS: no
   entry: this; exit: the screen has its settings */
void Sequence::CMainMenuModeJob::StateOpenMenu()
{
    FillScreenSettings();
}

/* @implements 0x007cf0 us _ZN8Sequence16CMainMenuModeJob21StateWaitScreensReadyEv
   WHAT IT DOES: State 1: waits for the screen manager to become ready, then finishes the
   opening and moves on with event 2; after two frames of waiting it keeps the manager
   updating.
   HOW: if the screen manager is ready: RestartLoadingScreen and event 2; else after 2 frames ShowLoadingScreen
   WAITS: no
   entry: this, frames; exit: event 2 queued when ready */
void Sequence::CMainMenuModeJob::StateWaitScreensReady()
{
    if (g_screenManager.Ready()) {
        RestartLoadingScreen(&g_screenManager);
        queue.Push(2);
    } else if (frames >= 2) {
        ShowLoadingScreen(&g_screenManager);
    }
}

/* @implements 0x007d80 us _ZN8Sequence16CMainMenuModeJob18FillScreenSettingsEv
   WHAT IT DOES: Hands the screen every setting the main menu shows. When the screen is already
   up, it first takes the current settings back from it and forgets the selected course. It
   then fills in the race settings for the selected mode, the unlocked cars, courses and
   options, the records (distance in miles), the machine and display options and the last two
   values, sends each to the screen and selects page 10. */
void Sequence::CMainMenuModeJob::FillScreenSettings()
{
    Settings a;

    if (g_screenManager.Ready()) {
        g_screenManager.layer->v3(&a, 0);
        g_selectedMode = a.mode;
        g_selectedCourse = -1;
    }
    a.mode = g_selectedMode;
    a.startPage = g_selectedCourse;
    switch (a.mode) {
    case 1:
        a.car = g_gameSaveData.tourChoice[0];
        a.carColor = g_gameSaveData.tourChoice[1];
        break;
    case 2:
        a.car = g_gameSaveData.singleRaceChoice[0];
        a.course = g_gameSaveData.singleRaceChoice[1];
        a.carColor = g_gameSaveData.singleRaceChoice[2];
        break;
    case 3:
        a.car = g_gameSaveData.timeAttackChoice[0];
        a.course = g_gameSaveData.timeAttackChoice[1];
        a.carColor = g_gameSaveData.timeAttackChoice[2];
        break;
    case 4:
        a.car = g_gameSaveData.wirelessChoice[0];
        a.course = g_gameSaveData.wirelessChoice[1];
        a.carColor = g_gameSaveData.wirelessChoice[2];
        break;
    }
    a.tour = g_gameSaveData.tourNumber;
    a.race = g_gameSaveData.tourRace;
    a.customTourMinutes = g_gameSaveData.customTourMinutes;
    for (unsigned int i = 0; i < 48; i++)
        a.tourFinishShown[i] = g_gameSaveData.tourFinishShown[i];
    for (unsigned int i = 0; i < 60; i++)
        a.carUnlockShown[i] = g_gameSaveData.carUnlockShown[i] != 0;
    for (unsigned int i = 0; i < 28; i++)
        a.courseUnlockShown[i] = g_gameSaveData.courseUnlockShown[i] != 0;
    for (unsigned int i = 0; i < 10; i++)
        a.distancePrizeShown[i] = g_gameSaveData.distancePrizeShown[i] != 0;
    switch (g_gameSaveData.selectedMode) {
    case 1:
        a.bgmMenuNo = g_gameSaveData.bgmMenuNos[0];
        break;
    case 2:
        a.bgmMenuNo = g_gameSaveData.bgmMenuNos[1];
        break;
    case 3:
        a.bgmMenuNo = g_gameSaveData.bgmMenuNos[2];
        break;
    case 4:
        a.bgmMenuNo = g_gameSaveData.bgmMenuNos[3];
        break;
    }
    a.query12Answered = g_gameSaveData.query12Answered != 0;
    a.gameCompleted = g_gameSaveData.gameCompleted != 0;
    a.showGhost = g_gameSaveData.showGhost != 0;
    ScreenMgrSetMainMenuData(&g_screenManager, &a);

    Records r;
    for (int i = 0; i < 48; i++)
        r.tourProgress[i] = g_gameSaveData.tourProgress[i];
    r.bonusUnlocked = g_gameSaveData.bonusUnlocked != 0;
    r.distanceMiles = g_gameSaveData.distanceDriven / 1609.34f;
    r.gamesPlayed = g_gameSaveData.gamesPlayed;
    ScreenMgrSetMainMenuSetData(&g_screenManager, &r);

    FlagMsg f;
    f.linkUsable = 1;
    ScreenMgrSetWirelessLanSwitch(&g_screenManager, &f);

    Options o;
    o.soundVolumeCh1 = g_gameSaveData.soundVolumeCh1;
    o.soundVolumeCh0 = g_gameSaveData.soundVolumeCh0;
    o.soundVolumeCh2 = g_gameSaveData.soundVolumeCh2;
    o.gamesPlayed = g_gameSaveData.gamesPlayed;
    o.gamesWon = g_gameSaveData.gamesWon;
    o.autoSave = g_gameSaveData.autoSave != 0;
    o.titleMenuFlag = g_gameSaveData.titleMenuFlag != 0;
    o.saved15712 = g_gameSaveData.setOnNewGame15712 != 0;
    for (int i = 0; i < 8; i++)
        o.name[i] = g_gameSaveData.name[i];
    o.useMiles = g_gameSaveData.useMiles;
    o.padLayout = g_gameSaveData.padLayout;
    ScreenMgrSetMainMenuOptions(&g_screenManager, &o);

    PairMsg m;
    m.disc = g_gameSaveData.disc;
    m.demo = g_gameSaveData.demo;
    ScreenMgrSetMusicPlayerData(&g_screenManager, &m);
    ScreenMgrRequestMenu(&g_screenManager, 10);
}

/* @implements 0x00823c us _ZN8Sequence16CMainMenuModeJob10StateIdle2Ev
   WHAT IT DOES: State 2: nothing to do while the menu runs its opening.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CMainMenuModeJob::StateIdle2()
{
}

/* @implements 0x008244 us _ZN8Sequence16CMainMenuModeJob9StateMenuEv
   WHAT IT DOES: State 3: the main menu itself. When the screen reports request 3, it resets the
   game's settings but keeps the machine and display options, takes the screen's options back,
   shows everything again and sends event 4. It records the menu item the screen reports
   (request 6); on request 9 it reloads part of the game state and shows everything again.
   Unless the item is 1 or 2, it then takes the race settings and options from the screen,
   sends the screen a closing notice and sends event 2. */
void Sequence::CMainMenuModeJob::StateMenu()
{
    if (g_screenManager.layer->v10(3) == 1) {
        int a = g_gameSaveData.soundVolumeCh1;
        int b = g_gameSaveData.soundVolumeCh0;
        int c = g_gameSaveData.soundVolumeCh2;
        int d = g_gameSaveData.autoSave;
        int e = g_gameSaveData.titleMenuFlag;
        int f = g_gameSaveData.setOnNewGame15712;
        int g = g_gameSaveData.useMiles;
        int h = g_gameSaveData.padLayout;
        GameSaveDataInitNewGame(&g_gameSaveData);
        g_gameSaveData.soundVolumeCh1 = a;
        g_gameSaveData.soundVolumeCh0 = b;
        g_gameSaveData.soundVolumeCh2 = c;
        g_gameSaveData.autoSave = d;
        g_gameSaveData.titleMenuFlag = e;
        g_gameSaveData.setOnNewGame15712 = f;
        g_gameSaveData.useMiles = g;
        g_gameSaveData.padLayout = h;
        GameSaveDataApplySettings(&g_gameSaveData);
        Options o;
        g_screenManager.layer->v3(&o, 0);
        g_gameSaveData.autoSave = o.autoSave;
        for (int i = 0; i < 8; i++)
            g_gameSaveData.name[i] = o.name[i];
        FillScreenSettings();
        queue.Push(4);
    }
    int r = g_screenManager.layer->v10(6);
    if (g_menuChoice != r)
        g_menuChoice = r;
    if (g_screenManager.layer->v10(9) == 1) {
        GameSaveDataUnlockAll(&g_gameSaveData);
        {
            ScreenMsg n;
            n.dataPresent = 1;
            n.stickInserted = 1;
            ScreenMgrSetSaveMenuData(&g_screenManager, &n);
        }
        FillScreenSettings();
    }
    if (g_menuChoice == 1)
        return;
    if (g_menuChoice == 2)
        return;
    Settings s;
    g_screenManager.layer->v3(&s, 0);
    g_selectedMode = s.mode;
    g_selectedCourse = s.startPage;
    {
        ScreenMsg n;
        n.dataPresent = 1;
        n.stickInserted = 1;
        ScreenMgrSetSaveMenuData(&g_screenManager, &n);
    }
    {
        Options o;
        g_screenManager.layer->v3(&o, 0);
        g_gameSaveData.autoSave = o.autoSave;
    }
    queue.Push(2);
}

/* @implements 0x0085a4 us _ZN8Sequence16CMainMenuModeJob10StateIdle4Ev
   WHAT IT DOES: State 4: waits.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CMainMenuModeJob::StateIdle4()
{
}

/* @implements 0x0085ac us _ZN8Sequence16CMainMenuModeJob14StateSaveStartEv
   WHAT IT DOES: State 5: starts saving the settings to the memory stick.
   HOW: StartSave with the confirm dialog (argument 0)
   WAITS: no
   entry: this; exit: g_memoryStick busy */
void Sequence::CMainMenuModeJob::StateSaveStart()
{
    StartSave(&g_memoryStick, 0);
}

/* @implements 0x0085d0 us _ZN8Sequence16CMainMenuModeJob13StateSaveDoneEv
   WHAT IT DOES: State 6: when the save has finished, tells the screen whether it succeeded,
   restarts the screen layer and sends event 2. */
void Sequence::CMainMenuModeJob::StateSaveDone()
{
    if (StepSave(&g_memoryStick)) {
        ScreenMsg n;
        n.stickInserted = !g_memoryStick.noStick;
        n.dataPresent = 1;
        g_screenManager.layer->v2(&n, 0);
        g_screenManager.layer->Restart();
        queue.Push(2);
    }
}

/* @implements 0x0086b8 us _ZN8Sequence16CMainMenuModeJob10StateIdle7Ev
   WHAT IT DOES: State 7: waits.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CMainMenuModeJob::StateIdle7()
{
}

/* @implements 0x0086c0 us _ZN8Sequence16CMainMenuModeJob17StateLeaveForModeEv
   WHAT IT DOES: State 8: leaves the main menu for the game mode of the item the player chose
   (the races, wireless battle, save and load, or the options).
   HOW: switch on g_menuChoice: 3 to 2, 4 and others to 3, 5 to 4, 6 and 7 to 5, 8 to 8, 9 to 7
   WAITS: no
   entry: this, g_menuChoice; exit: game mode job asked to switch mode */
void Sequence::CMainMenuModeJob::StateLeaveForMode()
{
    switch (g_menuChoice) {
    case 3:
        g_gameModeJob.RequestMode(2);
        break;
    default:
    case 4:
        g_gameModeJob.RequestMode(3);
        break;
    case 5:
        g_gameModeJob.RequestMode(4);
        break;
    case 6:
    case 7:
        g_gameModeJob.RequestMode(5);
        break;
    case 8:
        g_gameModeJob.RequestMode(8);
        break;
    case 9:
        g_gameModeJob.RequestMode(7);
        break;
    }
}

/* @implements 0x008768 us _ZN8Sequence16CMainMenuModeJob8RunStateEi
   WHAT IT DOES: Runs the handler of the given state.
   HOW: calls states[i] on this
   WAITS: no
   entry: this, state index i; exit: whatever the state does */
void Sequence::CMainMenuModeJob::RunState(int i)
{
    (this->*states[i])();
}

/* @implements 0x0087d0 us _ZN8Sequence16CMainMenuModeJob10LeaveStateEv
   WHAT IT DOES: Queues event 3.
   HOW: pushes script event 3 on the queue
   WAITS: no
   entry: this; exit: event 3 queued */
void Sequence::CMainMenuModeJob::LeaveState()
{
    queue.Push(3);
}

/* @implements 0x008800 us _ZN8Sequence16CMainMenuModeJobD1Ev
   WHAT IT DOES: The destructor, which has nothing to release. */
/* @implements 0x008810 us _ZN8Sequence16CMainMenuModeJobD0Ev
   WHAT IT DOES: The deleting destructor: destroys the job and frees its memory. */
