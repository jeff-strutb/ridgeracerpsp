/* The save and load mode job (retail 0x0117fc to 0x012c2c): the game mode behind the save and
   load menu, which loads, saves and deletes the game's save data on the memory stick. Like
   every mode job it is a state machine: a table of 27 member functions, one per state, a queue
   of state events and a small script interpreter (in the base class) that decides the next
   state. The constructors and Begin come first (0x0117fc to 0x011ec8, after the wireless battle
   mode job's inline functions), then Step and the state handlers, then the class's inline
   methods emitted out of line at 0x012bc4 to 0x012c2c. The vtable
   (_ZTVN8Sequence16CSaveLoadModeJobE) names Begin, Step, End, the state runner at 0x012b5c and
   the event sender at 0x012bc4. */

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

class CSaveLoadModeJob : public CModeJob {
public:
    typedef void (CSaveLoadModeJob::*State)();

    CSaveLoadModeJob();
    virtual ~CSaveLoadModeJob() {}
    virtual void Begin();
    virtual int Step();
    virtual void End();
    virtual void RunState(int);
    virtual void LeaveState();

    void StateIdle0();
    void StateAdvance1();
    void StateIdle2();
    void StateMenu();
    void StateIdle4();
    void StateSaveStart();
    void StateSaveDone();
    void StateIdle7();
    void StateLoadStart();
    void StateLoadDone();
    void StateIdle10();
    void StateStickCheckStart();
    void StateStickCheckDone();
    void StateIdle13();
    void StateSaveConfirmStart();
    void StateSaveConfirmDone();
    void StateIdle16();
    void StateAutoSaveStart();
    void StateAutoSaveDone();
    void StateIdle19();
    void StateErrorDialogOpen();
    void StateErrorDialogWait();
    void StateIdle22();
    void StateNoticeDialogOpen();
    void StateNoticeDialogWait();
    void StateIdle25();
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
    State states[27];
    int autoSave;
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
};
extern ScreenMgr g_screenManager;
void UpdateScreens(ScreenMgr *);

/* The game's settings, as far as this object file reads them. */
struct GameState {
    char p0[15684];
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
};
extern GameState g_gameSaveData;

/* The memory stick state: the last error code and the result flags of the last access. */
struct MemoryStick {
    int result;
    bool noStick;
    bool full;
    bool missing;
    bool broken;
};
extern MemoryStick g_memoryStick;
int Succeeded(MemoryStick *);
void StartSave(MemoryStick *, int);
int StepSave(MemoryStick *);
void StartLoad(MemoryStick *, int);
int StepLoad(MemoryStick *);
void StartVerify(MemoryStick *);
int StepVerify(MemoryStick *);

/* The system message dialog. */
extern char g_msgDialog[];
void OpenErrorDialog(void *dialog, int);
void OpenMessageDialog(void *dialog, int);
int StepDialog(void *dialog);

void OptionMenuData_ctor(void *) __asm__("_ZN6Select15COptionMenuDataC1Ev");
void OptionMenuData_dtor(void *) __asm__("_ZN6Select15COptionMenuDataD1Ev");
void SaveMenuData_ctor(void *) __asm__("_ZN6Select13CSaveMenuDataC1Ev");
void SaveMenuData_dtor(void *) __asm__("_ZN6Select13CSaveMenuDataD1Ev");
void InitSaveMenuData(void *);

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

/* A notice sent to the screen object. */
struct ScreenMsg {
    ScreenMsg() { SaveMenuData_ctor(this); }
    ~ScreenMsg() { SaveMenuData_dtor(this); }
    void *vt;
    int m4;
    bool dataPresent;
    bool stickInserted;
};

extern "C" {
int WasStickInserted(void);
}

extern short g_saveLoadScriptRanges[];
extern unsigned char g_saveLoadScriptCode[];
extern int g_autoSave;
extern unsigned char g_gameSaved;

namespace System {
class CGameModeJob {
public:
    void RequestMode(int mode);
};
}
extern System::CGameModeJob g_gameModeJob;

/* @implements 0x0117fc us _ZN8Sequence16CSaveLoadModeJobC2Ev
   WHAT IT DOES: Constructs the save and load mode job: an empty event queue, the table of
   state handlers and the job's script.
   HOW: stores one member function pointer per state, then the two script table pointers
   WAITS: no
   entry: this; exit: states[], table, code set */
/* @implements 0x011b50 us _ZN8Sequence16CSaveLoadModeJobC1Ev
   WHAT IT DOES: The same constructor, for a complete object.
   HOW: same as the base object constructor
   WAITS: no
   entry: this; exit: states[], table, code set */
Sequence::CSaveLoadModeJob::CSaveLoadModeJob()
{
    states[0] = &CSaveLoadModeJob::StateIdle0;
    states[1] = &CSaveLoadModeJob::StateAdvance1;
    states[2] = &CSaveLoadModeJob::StateIdle2;
    states[3] = &CSaveLoadModeJob::StateMenu;
    states[4] = &CSaveLoadModeJob::StateIdle4;
    states[5] = &CSaveLoadModeJob::StateSaveStart;
    states[6] = &CSaveLoadModeJob::StateSaveDone;
    states[7] = &CSaveLoadModeJob::StateIdle7;
    states[8] = &CSaveLoadModeJob::StateLoadStart;
    states[9] = &CSaveLoadModeJob::StateLoadDone;
    states[10] = &CSaveLoadModeJob::StateIdle10;
    states[11] = &CSaveLoadModeJob::StateStickCheckStart;
    states[12] = &CSaveLoadModeJob::StateStickCheckDone;
    states[13] = &CSaveLoadModeJob::StateIdle13;
    states[14] = &CSaveLoadModeJob::StateSaveConfirmStart;
    states[15] = &CSaveLoadModeJob::StateSaveConfirmDone;
    states[16] = &CSaveLoadModeJob::StateIdle16;
    states[17] = &CSaveLoadModeJob::StateAutoSaveStart;
    states[18] = &CSaveLoadModeJob::StateAutoSaveDone;
    states[19] = &CSaveLoadModeJob::StateIdle19;
    states[20] = &CSaveLoadModeJob::StateErrorDialogOpen;
    states[21] = &CSaveLoadModeJob::StateErrorDialogWait;
    states[22] = &CSaveLoadModeJob::StateIdle22;
    states[23] = &CSaveLoadModeJob::StateNoticeDialogOpen;
    states[24] = &CSaveLoadModeJob::StateNoticeDialogWait;
    states[25] = &CSaveLoadModeJob::StateIdle25;
    states[26] = &CSaveLoadModeJob::StateExitToMainMenu;
    table = g_saveLoadScriptRanges;
    code = g_saveLoadScriptCode;
}

/* @implements 0x011ea4 us _ZN8Sequence16CSaveLoadModeJob5BeginEv
   WHAT IT DOES: Starts the mode from its first state, with the saved option value. */
void Sequence::CSaveLoadModeJob::Begin()
{
    int *p = &g_autoSave;

    frames = 0;
    autoSave = *p;
    entered = 1;
    frames = 0;
    sp = 0;
    state = 0;
}

/* @implements 0x011ec8 us _ZN8Sequence16CSaveLoadModeJob4StepEv
   WHAT IT DOES: Runs one frame of the save and load menu unless the game is paused. On the
   first frame of a state it sends the script the state's entry event; every frame it sends
   the update event, letting the script react to each queued event, and counts the frames
   spent in the state. Except in the states that show the system message dialog or leave the
   mode, it then updates the menu screens.
   HOW: unless paused: on the first frame of a state pushes event 0 and delivers every queued event, then pushes event 1 and does the same, and counts the frame; then UpdateScreens except in states 2, 3, 7, 8, 9
   WAITS: no
   entry: this; exit: 0 (never finishes); queue, entered, frames written */
int Sequence::CSaveLoadModeJob::Step()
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
    case 2:
    case 3:
    case 7:
    case 8:
    case 9:
        break;
    default:
        UpdateScreens(&g_screenManager);
        break;
    }
    return 0;
}

/* @implements 0x01204c us _ZN8Sequence16CSaveLoadModeJob3EndEv
   WHAT IT DOES: Leaves the mode, keeping the option value it may have changed. */
void Sequence::CSaveLoadModeJob::End()
{
    g_autoSave = autoSave;
}

/* @implements 0x01205c us _ZN8Sequence16CSaveLoadModeJob10StateIdle0Ev
   WHAT IT DOES: State 0: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CSaveLoadModeJob::StateIdle0()
{
}

/* @implements 0x012064 us _ZN8Sequence16CSaveLoadModeJob13StateAdvance1Ev
   WHAT IT DOES: State 1: sends the script event 2.
   HOW: pushes script event 2 on the queue
   WAITS: no
   entry: this; exit: event 2 queued */
void Sequence::CSaveLoadModeJob::StateAdvance1()
{
    queue.Push(2);
}

/* @implements 0x012094 us _ZN8Sequence16CSaveLoadModeJob10StateIdle2Ev
   WHAT IT DOES: State 2: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CSaveLoadModeJob::StateIdle2()
{
}

/* @implements 0x01209c us _ZN8Sequence16CSaveLoadModeJob9StateMenuEv
   WHAT IT DOES: State 3: the save and load menu itself. It reacts to the item the player
   chose: load (event 4), save (event 5), or delete, which asks first (event 6) unless the
   game saves automatically or the delete needs no confirmation (event 7). Unless the player
   is leaving, it then keeps the option value the screen shows and sends event 2. */
void Sequence::CSaveLoadModeJob::StateMenu()
{
    switch (g_screenManager.layer->v10(3)) {
    case 5:
        queue.Push(4);
        break;
    case 6:
        queue.Push(5);
        break;
    case 8:
        if (WasStickInserted() || !g_gameSaved)
            queue.Push(7);
        else
            queue.Push(6);
        break;
    }
    if (g_screenManager.layer->v10(6) == 9)
        return;
    Options o;
    g_screenManager.layer->v3(&o, 0);
    autoSave = o.autoSave;
    queue.Push(2);
}

/* @implements 0x012234 us _ZN8Sequence16CSaveLoadModeJob10StateIdle4Ev
   WHAT IT DOES: State 4: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CSaveLoadModeJob::StateIdle4()
{
}

/* @implements 0x01223c us _ZN8Sequence16CSaveLoadModeJob14StateSaveStartEv
   WHAT IT DOES: State 5: takes the auto save option from the screen and starts saving the game to
   the memory stick with the confirm dialog. */
void Sequence::CSaveLoadModeJob::StateSaveStart()
{
    Options o;
    g_screenManager.layer->v3(&o, 0);
    autoSave = o.autoSave;
    g_autoSave = autoSave;
    StartSave(&g_memoryStick, 0);
}

/* @implements 0x0122bc us _ZN8Sequence16CSaveLoadModeJob13StateSaveDoneEv
   WHAT IT DOES: State 6: when the save has finished, tells the screen whether it succeeded,
   restarts the screen layer and sends event 2. */
void Sequence::CSaveLoadModeJob::StateSaveDone()
{
    if (!StepSave(&g_memoryStick))
        return;
    ScreenMsg n;
    InitSaveMenuData(&n);
    n.stickInserted = !g_memoryStick.noStick;
    n.dataPresent = 1;
    g_screenManager.layer->v2(&n, 0);
    g_screenManager.layer->Restart();
    queue.Push(2);
}

/* @implements 0x0123ac us _ZN8Sequence16CSaveLoadModeJob10StateIdle7Ev
   WHAT IT DOES: State 7: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CSaveLoadModeJob::StateIdle7()
{
}

/* @implements 0x0123b4 us _ZN8Sequence16CSaveLoadModeJob14StateLoadStartEv
   WHAT IT DOES: State 8: starts loading the game from the memory stick with the confirm dialog.
   HOW: StartLoad on the memory stick, argument 0
   WAITS: no
   entry: this; exit: g_memoryStick busy */
void Sequence::CSaveLoadModeJob::StateLoadStart()
{
    StartLoad(&g_memoryStick, 0);
}

/* @implements 0x0123d8 us _ZN8Sequence16CSaveLoadModeJob13StateLoadDoneEv
   WHAT IT DOES: State 9: when the load dialog has closed, tells the screen what it found
   and restarts the screen layer. When save data was read, it shows the machine and display
   options again. Then it sends event 8 when the stick needs attention and event 2
   otherwise. */
void Sequence::CSaveLoadModeJob::StateLoadDone()
{
    if (!StepLoad(&g_memoryStick))
        return;
    ScreenMsg n;
    InitSaveMenuData(&n);
    n.dataPresent = !g_memoryStick.missing;
    n.stickInserted = !g_memoryStick.noStick;
    g_screenManager.layer->v2(&n, 0);
    g_screenManager.layer->Restart();
    if (Succeeded(&g_memoryStick)) {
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
        g_screenManager.layer->v2(&o, 0);
    }
    if (g_memoryStick.broken)
        queue.Push(8);
    else
        queue.Push(2);
}

/* @implements 0x0125dc us _ZN8Sequence16CSaveLoadModeJob11StateIdle10Ev
   WHAT IT DOES: State 10: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CSaveLoadModeJob::StateIdle10()
{
}

/* @implements 0x0125e4 us _ZN8Sequence16CSaveLoadModeJob20StateStickCheckStartEv
   WHAT IT DOES: State 11: starts checking the memory stick before a save.
   HOW: StartVerify on the memory stick
   WAITS: no
   entry: this; exit: g_memoryStick busy */
void Sequence::CSaveLoadModeJob::StateStickCheckStart()
{
    StartVerify(&g_memoryStick);
}

/* @implements 0x012604 us _ZN8Sequence16CSaveLoadModeJob19StateStickCheckDoneEv
   WHAT IT DOES: State 12: when the memory stick check is done, sends event 9 if the stick can
   be written; otherwise it tells the screen about the problem, restarts the screen layer and
   sends event 8. */
void Sequence::CSaveLoadModeJob::StateStickCheckDone()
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
    queue.Push(8);
}

/* @implements 0x012740 us _ZN8Sequence16CSaveLoadModeJob11StateIdle13Ev
   WHAT IT DOES: State 13: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CSaveLoadModeJob::StateIdle13()
{
}

/* @implements 0x012748 us _ZN8Sequence16CSaveLoadModeJob21StateSaveConfirmStartEv
   WHAT IT DOES: State 14: starts saving the game to the memory stick with the confirm dialog.
   HOW: StartSave with the confirm dialog (argument 0)
   WAITS: no
   entry: this; exit: g_memoryStick busy */
void Sequence::CSaveLoadModeJob::StateSaveConfirmStart()
{
    StartSave(&g_memoryStick, 0);
}

/* @implements 0x01276c us _ZN8Sequence16CSaveLoadModeJob20StateSaveConfirmDoneEv
   WHAT IT DOES: State 15: when the memory stick access is done, sends event 9 on success and
   event 8 on failure.
   HOW: StepSave; once closed pushes event 9 if Succeeded, else event 8
   WAITS: no
   entry: this; exit: event queued when done */
void Sequence::CSaveLoadModeJob::StateSaveConfirmDone()
{
    if (!StepSave(&g_memoryStick))
        return;
    if (Succeeded(&g_memoryStick))
        queue.Push(9);
    else
        queue.Push(8);
}

/* @implements 0x012804 us _ZN8Sequence16CSaveLoadModeJob11StateIdle16Ev
   WHAT IT DOES: State 16: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CSaveLoadModeJob::StateIdle16()
{
}

/* @implements 0x01280c us _ZN8Sequence16CSaveLoadModeJob18StateAutoSaveStartEv
   WHAT IT DOES: State 17: takes the auto save option from the screen and starts an automatic save
   of the game to the memory stick. */
void Sequence::CSaveLoadModeJob::StateAutoSaveStart()
{
    Options o;
    g_screenManager.layer->v3(&o, 0);
    autoSave = o.autoSave;
    g_autoSave = autoSave;
    StartSave(&g_memoryStick, 1);
}

/* @implements 0x01288c us _ZN8Sequence16CSaveLoadModeJob17StateAutoSaveDoneEv
   WHAT IT DOES: State 18: when the save has finished, tells the screen how it went, restarts
   the screen layer and sends event 9 on success and event 8 on failure. */
void Sequence::CSaveLoadModeJob::StateAutoSaveDone()
{
    if (!StepSave(&g_memoryStick))
        return;
    ScreenMsg n;
    InitSaveMenuData(&n);
    n.dataPresent = !g_memoryStick.missing;
    n.stickInserted = !g_memoryStick.noStick;
    g_screenManager.layer->v2(&n, 0);
    g_screenManager.layer->Restart();
    if (Succeeded(&g_memoryStick))
        queue.Push(9);
    else
        queue.Push(8);
}

/* @implements 0x01299c us _ZN8Sequence16CSaveLoadModeJob11StateIdle19Ev
   WHAT IT DOES: State 19: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CSaveLoadModeJob::StateIdle19()
{
}

/* @implements 0x0129a4 us _ZN8Sequence16CSaveLoadModeJob20StateErrorDialogOpenEv
   WHAT IT DOES: State 20: opens the system message dialog for the memory stick error.
   HOW: OpenErrorDialog with the stick's result code
   WAITS: no
   entry: this, g_memoryStick.result; exit: g_msgDialog open */
void Sequence::CSaveLoadModeJob::StateErrorDialogOpen()
{
    OpenErrorDialog(g_msgDialog, g_memoryStick.result);
}

/* @implements 0x0129cc us _ZN8Sequence16CSaveLoadModeJob20StateErrorDialogWaitEv
   WHAT IT DOES: State 21: sends event 2 when the message dialog closes.
   HOW: StepDialog; pushes event 2 once it has closed
   WAITS: no
   entry: this; exit: event 2 queued when closed */
void Sequence::CSaveLoadModeJob::StateErrorDialogWait()
{
    if (StepDialog(g_msgDialog))
        queue.Push(2);
}

/* @implements 0x012a28 us _ZN8Sequence16CSaveLoadModeJob11StateIdle22Ev
   WHAT IT DOES: State 22: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CSaveLoadModeJob::StateIdle22()
{
}

/* @implements 0x012a30 us _ZN8Sequence16CSaveLoadModeJob21StateNoticeDialogOpenEv
   WHAT IT DOES: State 23: clears the option value on the screen and in the mode, and opens
   the system message dialog with message 1. */
void Sequence::CSaveLoadModeJob::StateNoticeDialogOpen()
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

/* @implements 0x012ad4 us _ZN8Sequence16CSaveLoadModeJob21StateNoticeDialogWaitEv
   WHAT IT DOES: State 24: sends event 2 when the message dialog closes.
   HOW: StepDialog; pushes event 2 once it has closed
   WAITS: no
   entry: this; exit: event 2 queued when closed */
void Sequence::CSaveLoadModeJob::StateNoticeDialogWait()
{
    if (StepDialog(g_msgDialog))
        queue.Push(2);
}

/* @implements 0x012b30 us _ZN8Sequence16CSaveLoadModeJob11StateIdle25Ev
   WHAT IT DOES: State 25: nothing to do.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void Sequence::CSaveLoadModeJob::StateIdle25()
{
}

/* @implements 0x012b38 us _ZN8Sequence16CSaveLoadModeJob19StateExitToMainMenuEv
   WHAT IT DOES: State 26: leaves for the main menu.
   HOW: RequestMode(1)
   WAITS: no
   entry: this; exit: game mode job asked to switch to the main menu */
void Sequence::CSaveLoadModeJob::StateExitToMainMenu()
{
    g_gameModeJob.RequestMode(1);
}

/* @implements 0x012b5c us _ZN8Sequence16CSaveLoadModeJob8RunStateEi
   WHAT IT DOES: Runs the state handler the script names.
   HOW: calls states[i] on this
   WAITS: no
   entry: this, state index i; exit: whatever the state does */
void Sequence::CSaveLoadModeJob::RunState(int i)
{
    (this->*states[i])();
}

/* @implements 0x012bc4 us _ZN8Sequence16CSaveLoadModeJob10LeaveStateEv
   WHAT IT DOES: Sends the script event 3.
   HOW: pushes script event 3 on the queue
   WAITS: no
   entry: this; exit: event 3 queued */
void Sequence::CSaveLoadModeJob::LeaveState()
{
    queue.Push(3);
}

/* @implements 0x012bf4 us _ZN8Sequence16CSaveLoadModeJobD1Ev
   WHAT IT DOES: The destructor, which has nothing to release. */
/* @implements 0x012c04 us _ZN8Sequence16CSaveLoadModeJobD0Ev
   WHAT IT DOES: The deleting destructor: destroys the job and frees its memory. */
