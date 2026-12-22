/* The main loop job (retail 0x000810 to 0x001570): System::CMainLoopJob, the job main() creates
   and steps. It brings the game up (memory statistics, the display, the loading screen, the
   pad, sound and the data packages), runs one frame per step with catch up frames when the game
   falls behind the display, and tears everything down again at exit. The object file also owns
   the global objects that startup builds and shutdown destroys: the pad, the controller, and six
   data packages. */

#include <string.h>

extern "C" {
int sceDisplayGetCurrentHcount(void);
int sceDisplayGetAccumulatedHcount(void);
unsigned int sceKernelGetSystemTimeLow(void);
int sceKernelPowerTick(int type);
int sceKernelCheckCallback(void);
int sceKernelExitGame(void);
}

void InitGraphics(int size);
void InitTextureMemory(int n);
void InitMatrixStacks(void *p, int a, int b, int c, int d);
void BeginCallList(void);
void SetClearColor(int color);
void EndCallList(void);
int GetLanguage(void);
extern "C" void QueueDebugText(int x, int y, int color, const char *text);
void FlipFrame(void);
void WaitGraphics(void);
void RegisterMemoryStickCallback(void);
void SequenceInitEnvironment(void *p) __asm__("_ZN9CSequence15InitEnvironmentEv");
void StepSequence(void *p);
void ShutSequence(void *p);
void SequenceAddScenePlayer(void *p, void *pack) __asm__("_ZN9CSequence14AddScenePlayerEP7Elem280");
void SoundStart(void *p, void *data) __asm__("_ZN6CSound5StartEPv");
void SoundPushBank(void *p, void *a, void *b, int c, int d) __asm__("_ZN6CSound8PushBankEPvS0_iPt");
void PopAllBanks(void *p);
void UpdateSound(void *p);
const char *AddLanguageSuffix(const char *name);
void StreamManagerCreate(void *p) __asm__("_ZN14CStreamManager6CreateEv");
void StreamDataSetPackHeader(void *p, int a, void *data) __asm__("_ZN6Stream11CStreamData13SetPackHeaderEiPv");
void BgmInit(void *p);
void DeleteStreamManager(void *p);
void RadioInterfaceCreate(void *p, void *a, void *b) __asm__("_ZN5Radio10CInterface6CreateEPvS1_");
void DeleteRadioInterface(void *p);
void SelectReflectionScenery(void);
void SwgHeapInit(int size);
void ScreenMgrInit(void *p) __asm__("_ZN9ScreenMgr4InitEv");
void CountDitherFrame(void);
void ClearScreen(int n);
void StepMovie(void);
void RemoveDiscMapping(void);
void EndNetSession(void *p);
void FinishStreamChannel(int n);
void UpdateNuSound(void);
void ShutGraphics(void);

namespace Ng {
class CJob {
public:
    virtual void Begin() = 0;
    virtual int Step() = 0;
    virtual void End() = 0;
};
}

/* The display timing settings. Their base part is only known by its constructor, at 0x0992fc;
   the compiler supplies the constructor of the whole. */
struct DisplayTimingSettings {
    DisplayTimingSettings();
    int m0[15];
};

struct CDisplayTiming : DisplayTimingSettings {
    /* Inline: the store goes through this, so it is not moved past the stores to other globals. */
    void Reset() { m60 = -1; }
    void DisplayTimingSetStub(int a, int b);
    int m60;
};

/* The pad reader. */
struct CPad {
    void InitPad(int repeatDelay, int repeatRate);
    void ReadPad();
};

/* Heap statistics. */
struct CMemoryStats {
    void InitHeapStats();
    void UpdateHeapStats();
    int m[11];
};

/* The game's pad controller. Its global is an array of one: the shutdown code destroys it with
   an array loop through the virtual destructor. */
namespace Controller {
class CCustomController {
public:
    CCustomController() {}
    virtual void Open(int a, int b, int c) __asm__("_ZN10Controller17CCustomController4OpenEihh");
    virtual ~CCustomController();
    virtual void Update();
    int m4[29];
};
}

/* A data package: one archive file from the disc, whose entries are looked up by name. */
class CPackage {
public:
    CPackage() { package = -1; }
    ~CPackage() { Release(); }
    void Allocate(const char *name, void *heap, int fromTop);
    void Release();
    void LoadPackage(int a);
    void *FindFile(const char *name);
    int package;
    int m4[69];
};

/* The streamed music player. */
struct CStream {
    void *m0;
    void *data;
};

/* A table read from the database package. */
struct CTable {
    /* Returns a pointer (retail ends with move v0,a0); declaring it void changes the scheduling
       of the argument setup around its calls. */
    void *Set(void *data) __asm__("_ZN2DB9CDataBase3SetEPv");
};

/* Global state with a flag set once all startup data is loaded. */
struct CFlags {
    char m0[2056];
    bool loaded;
};

namespace System {
class CMainLoopJob : public Ng::CJob {
public:
    void InitSystem();
    virtual void Begin();
    virtual int Step();
    virtual void End();
    void StartFrameTiming();
    int RunFrame(bool first);
    void SwitchJob(Ng::CJob *next);

    int frame;
    bool setAtStart8;
    bool setAtStart9;
    bool setAtStart10;
    bool pauseMenuOpen;
    bool paused;
    bool clearedAtStart13;
    bool catchUp;
    Ng::CJob *job;
    int m20;
    int m24;
    int frameStartTime;
    bool powerTickDefault;
};
}

extern const char *g_loadingText[];
extern int g_catchUpFrame;
extern int g_startupStage;
extern int g_frameStartHcount;
extern int g_frameStartTime;
extern CFlags g_startupFlags;
extern char g_matrixStackBuffer[];
extern char g_sequence[];
extern char g_sound[];
extern char g_netSession[];
extern CStream g_streamManager;
extern char g_bgm[];
extern char g_radioInterface[];
extern CTable g_courseDataBase;
extern CTable g_carDataBase;
extern CTable g_raceDataBase;
extern CTable g_menuBgmDataBase;
extern char g_screenManager[];
extern CPackage g_menuPackage;
extern int g_debugText;
extern int g_logBuffer;
extern CPad g_padReader;

CDisplayTiming X;
CMemoryStats g_memoryStats;
Controller::CCustomController g_pad[1];
CPackage g_soundCommonPackage;
CPackage g_engineSound;
CPackage g_rallyXCommonPackage;
CPackage g_rallyXBgmPackage;
CPackage g_dataBasePackage;
CPackage g_streamCommonPackage;

/* @implements 0x000810 us _ZN6System12CMainLoopJob10InitSystemEv
   WHAT IT DOES: The first setup when the game starts. It records the heap statistics, sets up
   the memory and the display, clears the screen, and shows NOW LOADING (in the console's
   language, centred) on both display buffers; in German it adds the two dots of the umlaut. */
void System::CMainLoopJob::InitSystem()
{
    const char *msg;
    int w;

    g_memoryStats.InitHeapStats();
    InitGraphics(0x180000);
    InitTextureMemory(1000);
    InitMatrixStacks(g_matrixStackBuffer, 8, 8, 32, 0);
    BeginCallList();
    SetClearColor(0);
    EndCallList();
    msg = g_loadingText[GetLanguage()];
    w = strlen(msg) * 4;
    QueueDebugText(240 - w, 131, -1, msg);
    if (GetLanguage() == 4) {
        QueueDebugText(247 - w, 123, -1, ".");
        QueueDebugText(250 - w, 123, -1, ".");
    }
    FlipFrame();
    BeginCallList();
    SetClearColor(0);
    EndCallList();
    QueueDebugText(240 - w, 131, -1, msg);
    if (GetLanguage() == 4) {
        QueueDebugText(247 - w, 123, -1, ".");
        QueueDebugText(250 - w, 123, -1, ".");
    }
}

/* @implements 0x0009b8 us _ZN6System12CMainLoopJob5BeginEv
   WHAT IT DOES: Starts the game. It clears the job's flags, starts the controller and the pad,
   then loads the sound data for the console's language and registers its banks, the engine
   sounds, the streamed music tables, the course, car, race and menu music databases, the
   Rally-X data and the main menu package, and finally starts the first job. */
void System::CMainLoopJob::Begin()
{
    frame = 0;
    g_startupStage = 1;
    setAtStart8 = true;
    setAtStart9 = true;
    setAtStart10 = true;
    pauseMenuOpen = false;
    paused = false;
    clearedAtStart13 = false;
    catchUp = false;
    g_pad[0].Open(0, 10, 5);
    g_debugText = -1;
    g_logBuffer = -1;
    X.Reset();
    g_padReader.InitPad(10, 5);
    X.DisplayTimingSetStub(256, 8);
    RegisterMemoryStickCallback();
    SequenceInitEnvironment(g_sequence);
    g_startupFlags.loaded = false;
    g_startupStage = 2;

    int lang = GetLanguage();
    switch (lang) {
    case 2: g_soundCommonPackage.Allocate("SoundCommonHD_Fr", 0, 0); break;
    case 3: g_soundCommonPackage.Allocate("SoundCommonHD_Sp", 0, 0); break;
    case 4: g_soundCommonPackage.Allocate("SoundCommonHD_Ge", 0, 0); break;
    case 5: g_soundCommonPackage.Allocate("SoundCommonHD_It", 0, 0); break;
    default: g_soundCommonPackage.Allocate("SoundCommonHD_En", 0, 0); break;
    }
    g_soundCommonPackage.LoadPackage(0);
    SoundStart(g_sound, g_soundCommonPackage.FindFile("SndCnfg"));
    {
        CPackage bd;
        switch (lang) {
        case 2: bd.Allocate("SoundCommonBD_Fr", 0, 0); break;
        case 3: bd.Allocate("SoundCommonBD_Sp", 0, 0); break;
        case 4: bd.Allocate("SoundCommonBD_Ge", 0, 0); break;
        case 5: bd.Allocate("SoundCommonBD_It", 0, 0); break;
        default: bd.Allocate("SoundCommonBD_En", 0, 0); break;
        }
        bd.LoadPackage(0);
        SoundPushBank(g_sound, g_soundCommonPackage.FindFile("System"), bd.FindFile("System"), 0, 0);
        SoundPushBank(g_sound, g_soundCommonPackage.FindFile("RallyX"), bd.FindFile("RallyX"), 0, 0);
        SoundPushBank(g_sound, g_soundCommonPackage.FindFile("M_PLAYER"), bd.FindFile("M_PLAYER"), 0, 0);
        bd.Release();
    }
    g_startupStage = 3;
    SequenceAddScenePlayer(g_sequence, &g_soundCommonPackage);
    g_engineSound.Allocate("EngineSoundData", 0, 0);
    StreamManagerCreate(&g_streamManager);
    g_streamCommonPackage.Allocate("StreamCommon", 0, 0);
    g_streamCommonPackage.LoadPackage(0);
    StreamDataSetPackHeader(g_streamManager.data, 0, g_streamCommonPackage.FindFile("BgmHeader"));
    BgmInit(g_bgm);
    void *tbl = g_streamCommonPackage.FindFile("DjTbl");
    RadioInterfaceCreate(g_radioInterface, tbl, g_streamCommonPackage.FindFile("DjDrive"));
    g_startupStage = 4;
    g_dataBasePackage.Allocate("DB", 0, 0);
    g_dataBasePackage.LoadPackage(0);
    g_courseDataBase.Set(g_dataBasePackage.FindFile("Course"));
    g_carDataBase.Set(g_dataBasePackage.FindFile("Car"));
    g_raceDataBase.Set(g_dataBasePackage.FindFile("Race"));
    g_menuBgmDataBase.Set(g_dataBasePackage.FindFile("MenuBgm"));
    SelectReflectionScenery();
    SwgHeapInit(0x100000);
    ScreenMgrInit(g_screenManager);
    g_rallyXCommonPackage.Allocate("RallyXCommon", 0, 0);
    g_rallyXBgmPackage.Allocate("RallyX_BGM", 0, 0);
    g_menuPackage.Allocate(AddLanguageSuffix("MainMenuSwg"), 0, 0);
    g_startupFlags.loaded = true;
    job->Begin();
}

/* @implements 0x000f08 us _ZN6System12CMainLoopJob16StartFrameTimingEv
   WHAT IT DOES: Marks the start of a frame: it records how far the display is through the
   current scanline count and the system time at which this frame's first line began.
   HOW: reads the display's hcount and the system time and derives the frame's start from them
   WAITS: no
   entry: this; exit: g_frameStartHcount, g_frameStartTime written */
void System::CMainLoopJob::StartFrameTiming()
{
    int line = sceDisplayGetCurrentHcount();
    g_frameStartHcount = sceDisplayGetAccumulatedHcount() - line;
    volatile int now = sceKernelGetSystemTimeLow();
    g_frameStartTime = now - line * 16683 / 286;
}

/* @implements 0x000f7c us _Z12FramePercentv
   WHAT IT DOES: Returns how much of a frame time (as a percentage of 1/60 s) has passed since
   the frame started.
   HOW: (now - g_frameStartTime) * 100 / 16683
   WAITS: no
   entry: none; exit: percent of a frame */
float FramePercent(void)
{
    volatile int now = sceKernelGetSystemTimeLow();
    return (float)(now - g_frameStartTime) * 100.0f / 16683.0f;
}

/* @implements 0x000fcc us _Z8IsBehindi
   WHAT IT DOES: Tells whether the display has already passed the given number of frames since
   this frame started (less a few scanlines of slack), that is whether the game is behind.
   HOW: compares the hcount elapsed since the frame start with frames * 286 - 5
   WAITS: no
   entry: frames; exit: nonzero when the display is ahead */
int IsBehind(int frames)
{
    return sceDisplayGetAccumulatedHcount() - g_frameStartHcount > frames * 286 - 5;
}

/* @implements 0x001014 us _Z13FramesElapsedv
   WHAT IT DOES: Returns how many frames have passed since this frame started, counting a frame
   once 201 of its 286 scanlines have gone.
   HOW: elapsed hcount divided by 286, rounding up once 201 lines of the frame have passed
   WAITS: no
   entry: none; exit: frames elapsed */
int FramesElapsed(void)
{
    int t, z;
    t = sceDisplayGetAccumulatedHcount();
    t -= g_frameStartHcount;
    t -= sceDisplayGetCurrentHcount();
    z = t % 286 < 201;
    return t / 286 + (z == 0);
}

/* @implements 0x001088 us _Z17FrameMicrosecondsv
   WHAT IT DOES: Returns the time since the frame started in microseconds.
   HOW: FramePercent times 166.83
   WAITS: no
   entry: none; exit: microseconds since the frame start */
int FrameMicroseconds(void)
{
    return (int)(FramePercent() * 166.83f);
}

/* @implements 0x0010b8 us _ZN6System12CMainLoopJob4StepEv
   WHAT IT DOES: Runs one display frame of the game. It waits for the display, runs a normal
   frame, then, while the display has already moved past the frames done, runs up to two more
   frames without drawing to catch up. The main loop never ends from here.
   HOW: FlipFrame, RunFrame(true), then up to two more RunFrame(false) while IsBehind
   WAITS: no
   entry: this; exit: 0 (never ends); g_catchUpFrame written */
int System::CMainLoopJob::Step()
{
    int n;

    FlipFrame();
    sceKernelGetSystemTimeLow();
    n = 0;
    RunFrame(true);
    g_catchUpFrame = 1;
    do {
        sceKernelGetSystemTimeLow();
        n++;
        if (!IsBehind(g_catchUpFrame))
            return 0;
        RunFrame(false);
        g_catchUpFrame++;
    } while (n < 3);
    return 0;
}

/* @implements 0x001154 us _ZN6System12CMainLoopJob8RunFrameEb
   WHAT IT DOES: Runs one game frame. A first frame of a display frame starts the frame timing
   and the draw lists; a catch up frame skips drawing. It reads the pad and the controller,
   steps the current job, keeps the console awake, and updates sound, the heap statistics and
   the sound banks, then counts the frame.
   HOW: on a full frame times the frame, counts dither and records the clear call list; reads the pad, updates the controller, steps the movie (full frame) and the current job, ticks the power timer, steps the sequence, heap statistics and sound, waits for the graphics
   WAITS: no
   entry: this, first; exit: 0; frame counted */
int System::CMainLoopJob::RunFrame(bool first)
{
    powerTickDefault = true;
    catchUp = !first;
    if (!catchUp) {
        StartFrameTiming();
        frameStartTime = sceKernelGetSystemTimeLow();
        CountDitherFrame();
        BeginCallList();
        ClearScreen(7);
        EndCallList();
    }
    g_padReader.ReadPad();
    {
        Controller::CCustomController *pad = g_pad;
        pad->Update();
    }
    if (!catchUp)
        StepMovie();
    job->Step();
    if (powerTickDefault)
        sceKernelPowerTick(0);
    else
        sceKernelPowerTick(1);
    StepSequence(g_sequence);
    g_memoryStats.UpdateHeapStats();
    UpdateSound(g_sound);
    FramePercent();
    WaitGraphics();
    FramePercent();
    frame++;
    return 0;
}

/* @implements 0x00127c us _ZN6System12CMainLoopJob3EndEv
   WHAT IT DOES: Shuts the game down. It ends the current job, then undoes each startup stage
   that was reached: the display, the sound, the streamed music and the sound banks. It lets
   the system run its callbacks for 300 more frames and then exits the game.
   HOW: ends the job, then undoes each start up stage by g_startupStage, waits 300 frames of callbacks and exits the game
   WAITS: no
   entry: this, g_startupStage; exit: does not return */
void System::CMainLoopJob::End()
{
    int i;

    if (job) {
        job->End();
        job = 0;
    }
    RemoveDiscMapping();
    if (g_startupStage > 0)
        EndNetSession(g_netSession);
    if (g_startupStage >= 2)
        ShutSequence(g_sequence);
    if (g_startupStage >= 4) {
        DeleteRadioInterface(g_radioInterface);
        DeleteStreamManager(&g_streamManager);
    }
    if (g_startupStage >= 3) {
        FinishStreamChannel(0);
        PopAllBanks(g_sound);
        UpdateNuSound();
    }
    for (i = 0; i < 300; i++) {
        sceKernelCheckCallback();
        FlipFrame();
    }
    ShutGraphics();
    sceKernelExitGame();
}

/* @implements 0x001380 us SwitchJob
   WHAT IT DOES: Switches to another job: ends the current one, then starts the new one.
   HOW: ends the current job, stores the new one and begins it
   WAITS: no
   entry: this, next; exit: job = next */
void System::CMainLoopJob::SwitchJob(Ng::CJob *next)
{
    job->End();
    job = next;
    job->Begin();
}

/* @implements 0x0013d0 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, builds the display timing block, the controller and the six data
   packages (each starting with no file); at shutdown, releases the packages and destroys the
   controller. */

/* @implements 0x001514 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x001534 us _GLOBAL__D_
   WHAT IT DOES: The shutdown entry for this file's static data. */

/* @implements 0x001554 us _ZN14CDisplayTimingC1Ev
   (the compiler emits it outside .text, in a link once section)
   WHAT IT DOES: The display timing block's constructor as the startup code calls it. */
