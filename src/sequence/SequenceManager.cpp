/* The game's sequence manager (retail 0x00322c to 0x00600c): the single object that runs the
   current game mode (title, menus, races, demo and the test modes) as a state machine of
   member-function handlers, and owns the pools of scene players, sub-players and timers that
   each mode starts and stops in groups ("slots"). Also the small helpers that name the menu
   scene to show for each sequence number. */

#include <stdio.h>
#include <string.h>

namespace DB {
class CDataBase {
public:
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Field(const char *col, const char *row, int idx);
};
}

extern "C" {
void WantPackage(const char *name);
void WantFile(int a, int b);
void BuildWantedList(void);
int WantedBufferSize(void);
void ClearWanted(void);
void GetWantedEntry(int i, int *kind, int *id);
int FindFileInPackage(const char *name, int idx);
void OpenArchive(int);
void CLoadJob5Begin(void *);
void CLoadJob4Step(void *);
void CLoadJob3End(void *);
void CloseArchive(void);
const char *AddLanguageSuffix(const char *name);
void RequestRivalCarScenes(void);
void RequestRivalCarScenesTwice(void);
void RequestPlayerCarFreeScenes(void);
void RequestPlayerCarScenes(void);
void LoadCarTextures(void);
void ShowFreeScene(void);
void ShowScene(void);
void LoadFreeTextures(void);
void LoadEffectTextures(void);
void LoadCourse(void);
void LoadPacePackage(void);
void RaceSoundRequestFreeScenes(void *);
void RaceSoundRequestScenes(void *);
void RaceSoundPlanEngineSamples(void *);
void RaceSoundLoadBanks(void *);
int RaceSoundIsReady(void *);
void RaceSoundEnd(void *);
void RadioInterfaceRequestBanks(void *);
void RadioInterfaceTransferBanks(void *);
int RadioInterfaceAreBanksReady(void *);
void RadioInterfaceFreeBanks(void *);
void CEnvBankRequestFreeScene(void *) __asm__("_ZN8CEnvBank16RequestFreeSceneEv");
void CEnvBankLoad(void *) __asm__("_ZN8CEnvBank4LoadEv");
int CEnvBankIsReady(void *) __asm__("_ZN8CEnvBank7IsReadyEv");
void CEnvBankUnload(void *) __asm__("_ZN8CEnvBank6UnloadEv");
void CDjSoundReleaseLanguageData(void *) __asm__("_ZN8CDjSound19ReleaseLanguageDataEv");
void CDjSoundLoad(void *) __asm__("_ZN8CDjSound4LoadEv");
void CDjSoundFree(void *) __asm__("_ZN8CDjSound4FreeEv");
void ScreenManagerRefreshMainMenu(void *);
void StackHeapCheck(void);
void FlipFrame(void);
void BeginCallList(void);
void ClearScreen(int);
void EndCallList(void);
}

/* A value pair kept per game parameter; only the first word is ever set when clearing. */
struct Param {
    int a;
    int b;
    Param() {}
    Param(int v) : a(v) {}
};

/* A scene player (280 bytes): idx names its entry in the scene table, -1 when unused. */
struct Elem280 {
    int idx;
    char m4[276];
    Elem280() { idx = -1; }
    ~Elem280() { Release(); }
    void Release();
    void Allocate(int id, struct Elem24 *t, int a, int b);
    void Load(unsigned char flag);
    int FindFile(const char *name);
};

/* A sub-player (28 bytes): idx names its entry in the second table, -1 when unused. */
struct Elem28 {
    int idx;
    char m4[24];
    Elem28() { idx = -1; }
    ~Elem28() { Release(); }
    void Release();
    void Allocate(int kind, int id, struct Elem24 *t);
    void Load(unsigned char flag);
    int Data();
};

/* A timer (24 bytes). */
struct Elem24 {
    int m0;
    int m4;
    char m8[16];
    Elem24() { m4 = 0; }
    ~Elem24() {}
    void Init(int length, int start);
    void Free();
    Param Mark(int);
    int Alloc(int t, int b);
    void Release(Param p);
};

/* A group of players started together: the timer it runs on, and the player index ranges. */
struct Slot {
    int timer;
    int b;
    int first;
    int last;
    int subFirst;
    int subLast;
    Param saved;
};

struct SceneEntry {
    const char *name;
    char m4[32];
};

struct SubEntry {
    const char *name;
    char m4[20];
};

extern SceneEntry g_packageTable[];
extern SubEntry g_fileTable[];

class CSequence;
typedef void (CSequence::*Handler)();

class CSequence {
public:
    unsigned char noWait;
    int m4;
    int nextSequence;
    int m12;
    int m16;
    unsigned char m20;
    Param rivals[15];
    int currentSequence;
    int m148;
    int m152;
    Param playerCars[15];
    Param course;
    int demoNumber;
    char m288[44];
    int heapMargin;
    int menuHeapMark;
    unsigned char resetRequested;
    int numActive;
    Elem280 *active[80];
    Elem280 scenePlayers[80];
    Elem28 subPlayers[40];
    Elem24 heaps[16];
    Slot slots[14];
    Handler stepHandler;
    Handler leaveHandler;

    CSequence() : m20(0), numActive(0)
    {
        stepHandler = 0;
        leaveHandler = 0;
        ResetSequence();
    }
    int GetSequenceNumber();
    Param GetRival(int i);
    void SetRival(int i, Param p);

    void EnterMenuSequence();
    void LeaveMenuSequence();
    void EnterStartMenu();
    void EnterStartToMainMenu();
    void SwitchToMainMenuScene();
    void LeaveMainMenu();
    void EnterMainMenu();
    void RestartMenuPlayers();
    void LeaveRunningMenu();
    void EnterTestSequence();
    void StartTestModeScene();
    void StopTestMode();
    void LeaveTestSequence();
    void EnterAltMenuSequence();
    void LeaveAltMenuSequence();
    void EnterSequence3();
    void LeaveSequence3();
    void EnterSingleRace();
    void RememberSingleRaceParams();
    void LeaveSingleRace();
    void EnterTimeAttack();
    void RememberTimeAttackParams();
    void LeaveTimeAttack();
    void EnterSequence6();
    void LeaveSequence6();
    void EnterSequence7();
    void LeaveSequence7();
    void MeasureRaceOpening();
    void StopMainTimer();
    void StartOpeningStage1();
    void StopOpeningStage1();
    void StartOpeningStage2();
    void StopOpeningStage2();
    void StartOpeningStage3();
    void StopOpeningStage3();
    void StartOpeningStages4To6();
    void StopOpeningStages4To6();
    void EnterRace();
    void AdvanceRaceOpening();
    void FinishRaceOpening();
    void RunRaceFinalStages();
    void StartRaceLastEffect();
    void LeaveRace();
    void EnterTitle();
    void LeaveTitle();
    void EnterDemo();
    void LeaveDemo();
    void EnterSequence2();
    void LeaveSequence2();
    void StartSlot(Slot *s);
    void StopSlot(Slot *s);
    void StartSequence(unsigned char wait);
    void SetCurrentSequence();
    int IsSequenceBusy();
    void RunSequenceUntilIdle();
    void RequestReset();
    void ResetSequence();
    void InitEnvironment();
    void StepSequence();
    void ShutdownLoader();
    void AddScenePlayer(Elem280 *e);
    Elem280 *FindScenePlayer(const char *name);
    Elem28 *FindSubPlayer(const char *name);
    int FindNamedData(const char *name);
    void RequestScene(const char *name);
    void RequestScenePart(int a, int b);
};

struct Loader {
    char m0[52];
    struct Queue {
        char m0[12288];
        int head;
        int tail;
        bool Empty() { return tail == head; }
    } queue;
    unsigned char busy;
};

struct Queue2 {
    char m0[2048];
    int head;
    int tail;
    bool Empty() { return tail == head; }
};

extern Loader g_loadJob;
extern Queue2 g_startupFlags;
extern char g_raceSound[];
extern char g_radioInterface[];
extern char g_menuDj[];
extern void *g_envBank;
extern char g_screenManager[];
extern char g_carDataBase[];
extern char g_carBlockName[];
extern char g_raceDataBase[];
extern unsigned char g_cellCopy[];
extern const int s_cellSize[]; /* the database's field sizes by type; [1] is a byte's */

CSequence g_sequence;
char g_courseSceneName[64];
char g_demoSceneName[32];
int g_openingEffectsSize;
int g_openingNextStageSize;
int g_openingRaceStartSize;
int g_openingShowSceneSize;
int g_openingCarScenesSize;
int g_openingPauseMenuSize;

#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* @implements 0x00322c us ShowSequenceMenuScene
   WHAT IT DOES: Shows the menu scene that belongs to the current sequence number (loading,
   start, main, result and pause menus, their wireless variants and the test menus), in the
   console's language. */
void ShowSequenceMenuScene()
{
    switch (g_sequence.GetSequenceNumber()) {
    case 17:
        g_sequence.RequestScene(AddLanguageSuffix("TestMainMenu"));
        break;
    case 9:
        g_sequence.RequestScene(AddLanguageSuffix("Loading"));
        break;
    case 10:
        g_sequence.RequestScene(AddLanguageSuffix("StartMenu"));
        break;
    case 12:
        g_sequence.RequestScene(AddLanguageSuffix("MainMenu"));
        break;
    case 13:
        g_sequence.RequestScene(AddLanguageSuffix("ResultMenu"));
        break;
    case 14:
        g_sequence.RequestScene(AddLanguageSuffix("PauseMenu"));
        break;
    case 15:
        g_sequence.RequestScene(AddLanguageSuffix("WirelessResultMenu"));
        break;
    case 16:
        g_sequence.RequestScene(AddLanguageSuffix("WirelessPauseMenu"));
        break;
    case 18:
        g_sequence.RequestScene(AddLanguageSuffix("TestResultMenu"));
        break;
    case 19:
        g_sequence.RequestScene(AddLanguageSuffix("TestPauseMenu"));
        break;
    }
}

/* @implements 0x003308 us ShowTestCommonScene
   WHAT IT DOES: In the test sequences (20 to 24), shows the scene shared by all test modes. */
void ShowTestCommonScene()
{
    if ((unsigned)(g_sequence.GetSequenceNumber() - 20) < 5)
        g_sequence.RequestScene("TestCommon");
}

/* @implements 0x00335c us ShowTestModeScene
   WHAT IT DOES: In the test sequences, shows the scene of the chosen test mode: title, main
   menu, ridge, single race or time attack. */
void ShowTestModeScene()
{
    switch (g_sequence.GetSequenceNumber()) {
    case 20:
        g_sequence.RequestScene("TestTitle");
        break;
    case 21:
        g_sequence.RequestScene("TestMainMenu2");
        break;
    case 22:
        g_sequence.RequestScene("TestRidge");
        break;
    case 23:
        g_sequence.RequestScene("TestSingle");
        break;
    case 24:
        g_sequence.RequestScene("TestTA");
        break;
    }
}

/* @draft 0x003404 us _Z24RequestCarAndSoundScenesv
   WHAT IT DOES: Prepares the race scenes for the chosen car: looks up the car's course block
   and shows "Course<block>", copies the car's class record, and shows the engine sound scene
   for a plane-type car or for a truck-type car.
   HOW: the block name is copied to its buffer, the scene name is made from it; the class byte
   chooses between the two sound scenes.
   WAITS: no
   entry: nothing; exit: nothing
   DIFFERS: 21 of 74 words, order only: retail has the four kept addresses in front of the first
   call in the order their registers are saved, the call last; here the database's goes first and
   the block name's comes after the call. Retail's first call ends its
   block, as in a function with a cleanup region; a local with an empty destructor makes one but
   leaves its code (one word longer). Naming the buffer in a local before the call, or
   nesting the look-ups in the copies, is further off. */
void RequestCarAndSoundScenes()
{
    char *block = ((DB::CDataBase *)g_carDataBase)->Field("CarGetBlock", (const char *)g_sequence.GetRival(0).a, -1);
    strcpy(g_carBlockName, block);
    sprintf(g_courseSceneName, "Course%s", g_carBlockName);
    g_sequence.RequestScene(g_courseSceneName);
    void *cls = ((DB::CDataBase *)g_carDataBase)->Get("Class", (const char *)g_sequence.GetRival(0).a, 0, 0);
    memcpy(g_cellCopy, cls, s_cellSize[1]);
    if (g_cellCopy[0] == 7)
        g_sequence.RequestScene("SoundCarGetPlane");
    else
        g_sequence.RequestScene("SoundCarGetTruck");
}

/* @implements 0x00352c us _Z18LoadRivalCarScenesv
   WHAT IT DOES: Starts the two effect sets used by the race result screen. */
void LoadRivalCarScenes()
{
    RequestRivalCarScenes();
    RequestRivalCarScenesTwice();
}

/* @implements 0x003550 us _Z22ReleasePlayerCarScenesv
   WHAT IT DOES: Starts one effect set. */
void ReleasePlayerCarScenes()
{
    RequestPlayerCarFreeScenes();
}

/* @implements 0x00356c us _Z19LoadPlayerCarScenesv
   WHAT IT DOES: Starts one effect set. */
void LoadPlayerCarScenes()
{
    RequestPlayerCarScenes();
}

/* @implements 0x003588 us _Z21LoadPlayerCarTexturesv
   WHAT IT DOES: Starts one effect set. */
void LoadPlayerCarTextures()
{
    LoadCarTextures();
}

/* @implements 0x0035a4 us RaceLeftSecondEmptyHook
   WHAT IT DOES: Nothing (an empty hook of the race sequence). */
void RaceLeftSecondEmptyHook()
{
}

/* @implements 0x0035ac us StartRaceObjects
   WHAT IT DOES: Starts the race: the race world, the race controller and the race object. */
void StartRaceObjects()
{
    RaceSoundRequestFreeScenes(g_raceSound);
    RadioInterfaceRequestBanks(g_radioInterface);
    CEnvBankRequestFreeScene(g_envBank);
}

/* @implements 0x0035e4 us RequestNextRaceStage
   WHAT IT DOES: Tells the race world to prepare its next stage. */
void RequestNextRaceStage()
{
    RaceSoundRequestScenes(g_raceSound);
}

/* @implements 0x003604 us FreeCommonEffects
   WHAT IT DOES: Frees the common effects and shows the scene that releases them. */
void FreeCommonEffects()
{
    ShowFreeScene();
    g_sequence.RequestScene("EffectCommon_Free");
}

/* @implements 0x003634 us _Z14StartShowScenev
   WHAT IT DOES: Starts one effect set. */
void StartShowScene()
{
    ShowScene();
}

/* @implements 0x003650 us _Z16LoadRaceTexturesv
   WHAT IT DOES: Starts one effect set and its companion. */
void LoadRaceTextures()
{
    LoadFreeTextures();
    LoadEffectTextures();
}

/* @implements 0x003674 us _Z15StartLoadCoursev
   WHAT IT DOES: Starts one effect set. */
void StartLoadCourse()
{
    LoadCourse();
}

/* @implements 0x003690 us RaceLeftFirstEmptyHook
   WHAT IT DOES: Nothing (an empty hook of the race sequence). */
void RaceLeftFirstEmptyHook()
{
}

/* @implements 0x003698 us SequenceEmptyHook
   WHAT IT DOES: Nothing (an empty hook). The function map merges it into RaceLeftFirstEmptyHook. */
void SequenceEmptyHook()
{
}

static inline bool IsWireless()
{
    return g_cellCopy[0] == 3;
}

/* Tells whether a remembered parameter names a car: the row's name, asked for as the string it is. */
static inline bool smr01NamesCar(const Param &p)
{
    return (const char *const &)p.a != 0;
}

/* @implements 0x0036a0 us _Z13ShowPauseMenuv
   WHAT IT DOES: Copies the record for the current sequence number and shows the pause menu,
   the wireless pause menu when the record says the race is wireless.
   HOW: the manager is named directly each time, so its address for the last call is taken back
   from the course parameter's; the request is written in both arms.
   WAITS: no
   entry: nothing; exit: nothing */
void ShowPauseMenu()
{
    Param p = g_sequence.course;
    void *rec = ((DB::CDataBase *)g_raceDataBase)->Get("SequenceNumber", (const char *)p.a, 0, 0);
    memcpy(g_cellCopy, rec, s_cellSize[1]);
    if (IsWireless())
        g_sequence.RequestScene(AddLanguageSuffix("WirelessPauseMenu"));
    else
        g_sequence.RequestScene(AddLanguageSuffix("PauseMenu"));
}

/* @implements 0x003744 us StartTitleScene
   WHAT IT DOES: Starts the title screen's scene. */
void StartTitleScene()
{
    LoadPacePackage();
}

/* @implements 0x003760 us ShowDemoScene
   WHAT IT DOES: Shows the scene of the demo whose number the manager holds ("Demo<n>"). */
void ShowDemoScene()
{
    sprintf(g_demoSceneName, "Demo%d", g_sequence.demoNumber);
    g_sequence.RequestScene(g_demoSceneName);
}

/* @implements 0x0037b4 us _Z18ShowSequence2Scenev
   WHAT IT DOES: Nothing (an empty hook). */
void ShowSequence2Scene()
{
}

/* @implements 0x0037bc us GetRequestedSceneLength
   WHAT IT DOES: Returns the length in frames of the scenes just requested. */
int GetRequestedSceneLength()
{
    BuildWantedList();
    int r = WantedBufferSize();
    ClearWanted();
    return r;
}

/* @implements 0x0037f0 us GetSingleRaceIntroLength
   WHAT IT DOES: Returns a fixed length for the single race intro timer. */
int GetSingleRaceIntroLength()
{
    return 0x220000;
}

/* @implements 0x0037f8 us GetTimeAttackIntroLength
   WHAT IT DOES: Returns a fixed length for the time attack intro timer. */
int GetTimeAttackIntroLength()
{
    return 0x80000;
}

/* @implements 0x003800 us _Z28LoadPlayerCarScenesGetLengthv
   WHAT IT DOES: Starts an effect set and returns the length of its scenes (never negative). */
int LoadPlayerCarScenesGetLength()
{
    int len = 0;
    LoadPlayerCarScenes();
    int r = GetRequestedSceneLength();
    len = MAX(r, len);
    return len;
}

/* @implements 0x003830 us StartRaceGetLength
   WHAT IT DOES: Starts the race and returns the length of its scenes (never negative). */
int StartRaceGetLength()
{
    int len = 0;
    StartRaceObjects();
    int r = GetRequestedSceneLength();
    len = MAX(r, len);
    return len;
}

/* @implements 0x003860 us PrepareNextRaceStageAndLength
   WHAT IT DOES: Prepares the next race stage and returns the length of its scenes. */
int PrepareNextRaceStageAndLength()
{
    int len = 0;
    RequestNextRaceStage();
    int r = GetRequestedSceneLength();
    len = MAX(r, len);
    return len;
}

/* @implements 0x003890 us _Z32FreeEffectsAndCarScenesGetLengthv
   WHAT IT DOES: Frees the common effects, starts an effect set and returns the length of
   their scenes (never negative). */
int FreeEffectsAndCarScenesGetLength()
{
    int len = 0;
    FreeCommonEffects();
    ReleasePlayerCarScenes();
    int r = GetRequestedSceneLength();
    len = MAX(r, len);
    return len;
}

/* @implements 0x0038c8 us _Z23StartShowSceneGetLengthv
   WHAT IT DOES: Starts an effect set and returns the length of its scenes (never negative). */
int StartShowSceneGetLength()
{
    int len = 0;
    StartShowScene();
    int r = GetRequestedSceneLength();
    len = MAX(r, len);
    return len;
}

/* @implements 0x0038f8 us ShowPauseMenuGetLength
   WHAT IT DOES: Shows the pause menu for the current sequence and returns its length. */
int ShowPauseMenuGetLength()
{
    ShowPauseMenu();
    return GetRequestedSceneLength();
}

/* @implements 0x00391c us EnterMenuSequence
   WHAT IT DOES: Enters a menu sequence: resets everything, starts the menu scene of the
   sequence number on the main timer and runs its players, then waits in LeaveMenuSequence to leave. */
void CSequence::EnterMenuSequence()
{
    ResetSequence();
    ShowSequenceMenuScene();
    heaps[0].Init(GetRequestedSceneLength() + heapMargin, 0);
    slots[1].timer = 0;
    slots[1].b = 0;
    slots[1].first = 0;
    slots[1].subFirst = 0;
    ShowSequenceMenuScene();
    StartSlot(&slots[1]);
    menuHeapMark = heaps[0].Alloc(heapMargin, 0);
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveMenuSequence;
}

/* @implements 0x0039c4 us LeaveMenuSequence
   WHAT IT DOES: Leaves a menu sequence: stops its players and the main timer. */
void CSequence::LeaveMenuSequence()
{
    StopSlot(&slots[1]);
    heaps[0].Free();
    leaveHandler = 0;
}

/* @implements 0x0039fc us EnterStartMenu
   WHAT IT DOES: Enters the start menu: shows the main menu and then the start menu scenes,
   times them, and runs the start menu's players. */
void CSequence::EnterStartMenu()
{
    ResetSequence();
    CDjSoundReleaseLanguageData(g_menuDj);
    int a = GetRequestedSceneLength();
    g_sequence.RequestScene(AddLanguageSuffix("MainMenu"));
    int b = GetRequestedSceneLength();
    heaps[0].Init(MAX(a, b), 0);
    g_sequence.RequestScene(AddLanguageSuffix("StartMenu"));
    heaps[1].Init(GetRequestedSceneLength(), 0);
    slots[0].timer = 1;
    slots[0].b = 0;
    slots[0].first = 0;
    slots[0].subFirst = 0;
    g_sequence.RequestScene(AddLanguageSuffix("StartMenu"));
    StartSlot(&slots[0]);
    stepHandler = 0;
}

/* @implements 0x003af4 us EnterStartToMainMenu
   WHAT IT DOES: Enters sequence 11 (from the start menu into the main menu): unless already
   there, opens the menu controller, runs the players on the first timer and waits in
   SwitchToMainMenuScene. */
void CSequence::EnterStartToMainMenu()
{
    if (currentSequence == 11) {
        stepHandler = 0;
        return;
    }
    slots[1].first = 1;
    slots[1].timer = 0;
    slots[1].b = 0;
    slots[1].subFirst = 0;
    CDjSoundReleaseLanguageData(g_menuDj);
    StartSlot(&slots[1]);
    stepHandler = &CSequence::SwitchToMainMenuScene;
}

/* @implements 0x003b70 us SwitchToMainMenuScene
   WHAT IT DOES: Switches the running menu to the main menu scene and its players, and waits
   in LeaveMainMenu to leave. */
void CSequence::SwitchToMainMenuScene()
{
    CDjSoundLoad(g_menuDj);
    StopSlot(&slots[1]);
    slots[1].first = 1;
    slots[1].timer = 0;
    slots[1].b = 0;
    slots[1].subFirst = 0;
    g_sequence.RequestScene(AddLanguageSuffix("MainMenu"));
    StartSlot(&slots[1]);
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveMainMenu;
}

/* @implements 0x003c10 us LeaveMainMenu
   WHAT IT DOES: Leaves the main menu: closes the menu controller, stops the players and the
   main timer. */
void CSequence::LeaveMainMenu()
{
    CDjSoundFree(g_menuDj);
    StopSlot(&slots[1]);
    heaps[0].Free();
    leaveHandler = 0;
}

/* @implements 0x003c58 us EnterMainMenu
   WHAT IT DOES: Enters the main menu (sequence 12). Coming from sequence 11 it only stops the
   start menu's players and timer. Otherwise it resets, opens the menu controller, times the
   menu scenes and runs the players, then continues in RestartMenuPlayers. */
void CSequence::EnterMainMenu()
{
    if (currentSequence == 11) {
        StopSlot(&slots[0]);
        heaps[1].Free();
        stepHandler = 0;
        return;
    }
    ResetSequence();
    CDjSoundReleaseLanguageData(g_menuDj);
    int a = GetRequestedSceneLength();
    ShowSequenceMenuScene();
    int b = GetRequestedSceneLength();
    heaps[0].Init(MAX(a, b), 0);
    slots[1].timer = 0;
    slots[1].b = 0;
    slots[1].first = 0;
    slots[1].subFirst = 0;
    CDjSoundReleaseLanguageData(g_menuDj);
    StartSlot(&slots[1]);
    stepHandler = &CSequence::RestartMenuPlayers;
}

/* @implements 0x003d30 us RestartMenuPlayers
   WHAT IT DOES: Restarts the menu's players once and waits in LeaveRunningMenu to leave. */
void CSequence::RestartMenuPlayers()
{
    CDjSoundLoad(g_menuDj);
    StopSlot(&slots[1]);
    slots[1].timer = 0;
    slots[1].b = 0;
    slots[1].first = 0;
    slots[1].subFirst = 0;
    ShowSequenceMenuScene();
    StartSlot(&slots[1]);
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveRunningMenu;
}

/* @implements 0x003db4 us LeaveRunningMenu
   WHAT IT DOES: Leaves the menu: closes the menu controller, stops the players and the main
   timer. */
void CSequence::LeaveRunningMenu()
{
    CDjSoundFree(g_menuDj);
    StopSlot(&slots[1]);
    heaps[0].Free();
    leaveHandler = 0;
}

/* @implements 0x003dfc us EnterTestSequence
   WHAT IT DOES: Enters a test sequence (20 to 24). Moving between test sequences only swaps
   the test mode's scene. Otherwise it resets, shows the common test scene on a long timer and
   then switches to the test mode's scene in StartTestModeScene. */
void CSequence::EnterTestSequence()
{
    Elem24 *t = &heaps[0];
    if ((unsigned)(currentSequence - 20) < 5) {
        StopTestMode();
        StartTestModeScene();
        return;
    }
    ResetSequence();
    t->Init(0x800000, 0);
    slots[1].timer = 0;
    slots[1].b = 0;
    slots[1].first = 0;
    slots[1].subFirst = 0;
    ShowTestCommonScene();
    StartSlot(&slots[1]);
    menuHeapMark = t->Alloc(heapMargin, 0);
    stepHandler = &CSequence::StartTestModeScene;
}

/* @implements 0x003eb0 us StartTestModeScene
   WHAT IT DOES: Shows the scene of the chosen test mode on the second timer, synchronised to
   the main timer, runs its players and waits in LeaveTestSequence to leave. */
void CSequence::StartTestModeScene()
{
    slots[2].timer = 1;
    slots[2].b = 0;
    Elem24 *t = &heaps[0];
    slots[2].saved = t->Mark(0);
    ShowTestModeScene();
    int len = GetRequestedSceneLength();
    heaps[1].Init(len, t->Alloc(len, 0));
    ShowTestModeScene();
    slots[2].first = 8;
    slots[2].subFirst = 4;
    StartSlot(&slots[2]);
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveTestSequence;
}

/* @implements 0x003f80 us StopTestMode
   WHAT IT DOES: Stops the test mode's players and timer and restores the main timer. */
void CSequence::StopTestMode()
{
    StopSlot(&slots[2]);
    heaps[1].Free();
    heaps[0].Release(slots[2].saved);
}

/* @implements 0x003fd0 us LeaveTestSequence
   WHAT IT DOES: Leaves a test sequence: stops the test mode and the common test scene. */
void CSequence::LeaveTestSequence()
{
    StopTestMode();
    StopSlot(&slots[1]);
    heaps[0].Free();
    leaveHandler = 0;
}

/* @implements 0x004010 us EnterAltMenuSequence
   WHAT IT DOES: Enters a menu sequence like EnterMenuSequence, leaving through LeaveAltMenuSequence. */
void CSequence::EnterAltMenuSequence()
{
    ResetSequence();
    ShowSequenceMenuScene();
    heaps[0].Init(GetRequestedSceneLength() + heapMargin, 0);
    slots[1].timer = 0;
    slots[1].b = 0;
    slots[1].first = 0;
    slots[1].subFirst = 0;
    ShowSequenceMenuScene();
    StartSlot(&slots[1]);
    menuHeapMark = heaps[0].Alloc(heapMargin, 0);
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveAltMenuSequence;
}

/* @implements 0x0040b8 us LeaveAltMenuSequence
   WHAT IT DOES: Leaves a menu sequence: stops its players and the main timer. */
void CSequence::LeaveAltMenuSequence()
{
    StopSlot(&slots[1]);
    heaps[0].Free();
    leaveHandler = 0;
}

/* @implements 0x0040f0 us EnterSequence3
   WHAT IT DOES: Enters sequence 3: shows the menu scene of the sequence on the second timer
   and runs its players. */
void CSequence::EnterSequence3()
{
    ShowSequenceMenuScene();
    heaps[1].Init(GetRequestedSceneLength(), 0);
    slots[3].timer = 1;
    slots[3].first = 8;
    slots[3].subFirst = 4;
    slots[3].b = 0;
    ShowSequenceMenuScene();
    StartSlot(&slots[3]);
    stepHandler = 0;
}

/* @implements 0x004160 us LeaveSequence3
   WHAT IT DOES: Leaves sequence 3: stops its players and the second timer. */
void CSequence::LeaveSequence3()
{
    StopSlot(&slots[3]);
    heaps[1].Free();
    leaveHandler = 0;
}

/* @implements 0x004198 us _ZN9CSequence15EnterSingleRaceEv
   WHAT IT DOES: Enters the single race (sequence 5). It saves the 14 game parameters and
   clears them; coming from the race setup it stops the old car scenes, from sequence 4 it
   resets. It starts the intro timer and, when a car is chosen, shows the result effects and
   the car's course and sound scenes with that car's parameter in force, then restores the
   parameters and continues in RememberSingleRaceParams.
   HOW: the chosen car is asked for before each of the two slots.
   WAITS: no
   entry: a0 this; exit: the step handler set */
void CSequence::EnterSingleRace()
{
    Param saved[14];
    int i;

    for (i = 0; i < 14; i++) {
        saved[i] = GetRival(i);
        SetRival(i, Param(0));
    }
    if (currentSequence == 5) {
        if (playerCars[0].a) {
            StopSlot(&slots[4]);
            StopSlot(&slots[5]);
        }
    } else {
        if (currentSequence == 4)
            ResetSequence();
        heaps[2].Init(GetSingleRaceIntroLength(), 0);
    }
    if (smr01NamesCar(saved[0])) {
        Slot *s = &slots[5];
        slots[5].timer = 2;
        slots[5].first = 24;
        slots[5].subFirst = 12;
        slots[5].b = 0;
        SetRival(0, saved[0]);
        LoadRivalCarScenes();
        StartSlot(s);
        SetRival(0, Param(0));
    }
    if (saved[0].a) {
        Slot *s = &slots[4];
        slots[4].timer = 2;
        slots[4].first = 48;
        slots[4].subFirst = 24;
        slots[4].b = 0;
        SetRival(0, saved[0]);
        RequestCarAndSoundScenes();
        StartSlot(s);
        SetRival(0, Param(0));
    }
    for (i = 0; i < 14; i++)
        SetRival(i, saved[i]);
    stepHandler = &CSequence::RememberSingleRaceParams;
}

/* @implements 0x0043c8 us RememberSingleRaceParams
   WHAT IT DOES: Remembers the parameters the race was entered with and waits in LeaveSingleRace to
   leave. */
void CSequence::RememberSingleRaceParams()
{
    for (int i = 0; i < 14; i++)
        playerCars[i] = rivals[i];
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveSingleRace;
}

/* @implements 0x004410 us LeaveSingleRace
   WHAT IT DOES: Leaves the single race: stops the car scenes and the intro timer, forgets the
   remembered parameters and leaves through LeaveRunningMenu. */
void CSequence::LeaveSingleRace()
{
    StopSlot(&slots[4]);
    StopSlot(&slots[5]);
    heaps[2].Free();
    for (int i = 0; i < 14; i++)
        playerCars[i] = Param(0);
    leaveHandler = &CSequence::LeaveRunningMenu;
}

/* @implements 0x004484 us EnterTimeAttack
   WHAT IT DOES: Enters the time attack (sequence 4), like EnterSingleRace but with only the result
   effects scenes, and continues in RememberTimeAttackParams. The playerCars[0] word is tested through a pointer
   local: the pointer heuristic outweighs the call heuristic, so dbr fills the beqz slot from
   the fall-through as retail does. */
void CSequence::EnterTimeAttack()
{
    Param saved[14];
    int i;

    for (i = 0; i < 14; i++) {
        saved[i] = GetRival(i);
        SetRival(i, Param(0));
    }
    if (currentSequence == 4) {
        void *q = (void *)playerCars[0].a;
        if (q)
            StopSlot(&slots[5]);
    } else {
        if (currentSequence == 5)
            ResetSequence();
        heaps[2].Init(GetTimeAttackIntroLength(), 0);
    }
    if (saved[0].a) {
        Slot *s = &slots[5];
        slots[5].timer = 2;
        slots[5].first = 24;
        slots[5].subFirst = 12;
        slots[5].b = 0;
        SetRival(0, saved[0]);
        LoadRivalCarScenes();
        StartSlot(s);
        SetRival(0, Param(0));
    }
    for (i = 0; i < 14; i++)
        SetRival(i, saved[i]);
    stepHandler = &CSequence::RememberTimeAttackParams;
}

/* @implements 0x004630 us RememberTimeAttackParams
   WHAT IT DOES: Remembers the parameters the time attack was entered with and waits in
   LeaveTimeAttack to leave. */
void CSequence::RememberTimeAttackParams()
{
    for (int i = 0; i < 14; i++)
        playerCars[i] = rivals[i];
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveTimeAttack;
}

/* @implements 0x004678 us LeaveTimeAttack
   WHAT IT DOES: Leaves the time attack: stops the scenes and the intro timer, forgets the
   remembered parameters and leaves through LeaveRunningMenu. */
void CSequence::LeaveTimeAttack()
{
    Elem24 *t = &heaps[2];
    StopSlot(&slots[5]);
    t->Free();
    for (int i = 0; i < 14; i++)
        playerCars[i] = Param(0);
    leaveHandler = &CSequence::LeaveRunningMenu;
}

/* @implements 0x0046ec us EnterSequence6
   WHAT IT DOES: Enters sequence 6: resets, starts an effect set timed on the main timer and
   runs its players, then waits in LeaveSequence6 to leave. */
void CSequence::EnterSequence6()
{
    ResetSequence();
    ReleasePlayerCarScenes();
    heaps[0].Init(GetRequestedSceneLength(), 0);
    slots[10].timer = 0;
    slots[10].b = 0;
    slots[10].first = 0;
    slots[10].subFirst = 0;
    ReleasePlayerCarScenes();
    StartSlot(&slots[10]);
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveSequence6;
}

/* @implements 0x004770 us LeaveSequence6
   WHAT IT DOES: Leaves sequence 6: stops its players and the main timer. */
void CSequence::LeaveSequence6()
{
    StopSlot(&slots[10]);
    heaps[0].Free();
    leaveHandler = 0;
}

/* @implements 0x0047a8 us EnterSequence7
   WHAT IT DOES: Enters sequence 7, like EnterSequence6 with another effect set, then waits in
   LeaveSequence7 to leave. */
void CSequence::EnterSequence7()
{
    ResetSequence();
    LoadPlayerCarScenes();
    heaps[0].Init(GetRequestedSceneLength(), 0);
    slots[10].timer = 0;
    slots[10].b = 0;
    slots[10].first = 0;
    slots[10].subFirst = 0;
    LoadPlayerCarScenes();
    StartSlot(&slots[10]);
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveSequence7;
}

/* @implements 0x00482c us LeaveSequence7
   WHAT IT DOES: Leaves sequence 7: stops its players and the main timer. */
void CSequence::LeaveSequence7()
{
    StopSlot(&slots[10]);
    heaps[0].Free();
    leaveHandler = 0;
}

/* @implements 0x004864 us MeasureRaceOpening
   WHAT IT DOES: Measures the race's opening: lets the race world prepare, then times each
   stage of the opening (effects, next stage, race start, two more effect sets and the pause
   menu) and starts the main timer on the longest path through them. */
void CSequence::MeasureRaceOpening()
{
    RaceSoundPlanEngineSamples(g_raceSound);
    g_openingEffectsSize = FreeEffectsAndCarScenesGetLength();
    g_openingNextStageSize = PrepareNextRaceStageAndLength();
    g_openingRaceStartSize = StartRaceGetLength();
    g_openingShowSceneSize = StartShowSceneGetLength();
    g_openingCarScenesSize = LoadPlayerCarScenesGetLength();
    g_openingPauseMenuSize = ShowPauseMenuGetLength();
    int len = g_openingEffectsSize;
    len = MAX(g_openingNextStageSize + g_openingRaceStartSize, len);
    len = MAX(g_openingNextStageSize + g_openingShowSceneSize + g_openingCarScenesSize + g_openingPauseMenuSize, len);
    heaps[0].Init(len, 0);
}

/* @implements 0x00493c us StopMainTimer
   WHAT IT DOES: Stops the main timer. */
void CSequence::StopMainTimer()
{
    heaps[0].Free();
}

/* @implements 0x004958 us StartOpeningStage1
   WHAT IT DOES: Starts the first stage of the race opening on the second timer,
   synchronised to the main timer, saving the main timer's state. */
void CSequence::StartOpeningStage1()
{
    slots[6].timer = 1;
    slots[6].b = 0;
    Elem24 *t = &heaps[0];
    slots[6].saved = t->Mark(0);
    int len = g_openingEffectsSize;
    heaps[1].Init(len, t->Alloc(len, 0));
}

/* @implements 0x0049e0 us StopOpeningStage1
   WHAT IT DOES: Stops the first opening stage and restores the main timer. */
void CSequence::StopOpeningStage1()
{
    heaps[1].Free();
    heaps[0].Release(slots[6].saved);
}

/* @implements 0x004a28 us StartOpeningStage2
   WHAT IT DOES: Starts the second stage of the race opening on the second timer. */
void CSequence::StartOpeningStage2()
{
    slots[7].timer = 1;
    slots[7].b = 0;
    Elem24 *t = &heaps[0];
    slots[7].saved = t->Mark(0);
    int len = g_openingNextStageSize;
    heaps[1].Init(len, t->Alloc(len, 0));
}

/* @implements 0x004ab0 us StopOpeningStage2
   WHAT IT DOES: Stops the second opening stage and restores the main timer. */
void CSequence::StopOpeningStage2()
{
    heaps[1].Free();
    heaps[0].Release(slots[7].saved);
}

/* @implements 0x004af8 us StartOpeningStage3
   WHAT IT DOES: Starts the third stage of the race opening on the third timer. */
void CSequence::StartOpeningStage3()
{
    slots[8].timer = 2;
    slots[8].b = 0;
    Elem24 *t = &heaps[0];
    slots[8].saved = t->Mark(0);
    int len = g_openingRaceStartSize;
    heaps[2].Init(len, t->Alloc(len, 0));
}

/* @implements 0x004b80 us StopOpeningStage3
   WHAT IT DOES: Stops the third opening stage and restores the main timer. */
void CSequence::StopOpeningStage3()
{
    heaps[2].Free();
    heaps[0].Release(slots[8].saved);
}

/* @implements 0x004bc8 us StartOpeningStages4To6
   WHAT IT DOES: Starts the last three stages of the race opening on the third, fourth and
   fifth timers. */
void CSequence::StartOpeningStages4To6()
{
    Elem24 *t = &heaps[0];
    slots[9].timer = 2;
    slots[9].b = 0;
    slots[9].saved = t->Mark(0);
    int len = g_openingShowSceneSize;
    heaps[2].Init(len, t->Alloc(len, 0));
    slots[10].timer = 3;
    slots[10].b = 0;
    slots[10].saved = t->Mark(0);
    len = g_openingCarScenesSize;
    heaps[3].Init(len, t->Alloc(len, 0));
    slots[12].timer = 4;
    slots[12].b = 0;
    slots[12].saved = t->Mark(0);
    len = g_openingPauseMenuSize;
    heaps[4].Init(len, t->Alloc(len, 0));
}

/* @implements 0x004cf0 us StopOpeningStages4To6
   WHAT IT DOES: Stops the last three opening stages, restoring the main timer each time. */
void CSequence::StopOpeningStages4To6()
{
    heaps[4].Free();
    heaps[0].Release(slots[12].saved);
    heaps[3].Free();
    heaps[0].Release(slots[10].saved);
    heaps[2].Free();
    heaps[0].Release(slots[9].saved);
}

/* @implements 0x004d88 us EnterRace
   WHAT IT DOES: Enters the race (sequence 8): resets, measures the opening, starts its first
   stage with the common effects and runs its players, then continues in AdvanceRaceOpening. */
void CSequence::EnterRace()
{
    ResetSequence();
    MeasureRaceOpening();
    StartOpeningStage1();
    FreeCommonEffects();
    ReleasePlayerCarScenes();
    slots[6].first = 0;
    slots[6].subFirst = 0;
    StartSlot(&slots[6]);
    stepHandler = &CSequence::AdvanceRaceOpening;
}

/* @implements 0x004df8 us AdvanceRaceOpening
   WHAT IT DOES: Moves the race opening on: ends the first stage, runs the second (the next
   race stage) and the third (the race start), then waits for the race in FinishRaceOpening. */
void CSequence::AdvanceRaceOpening()
{
    LoadRaceTextures();
    LoadPlayerCarTextures();
    StopSlot(&slots[6]);
    StopOpeningStage1();
    StartOpeningStage2();
    RequestNextRaceStage();
    slots[7].first = 0;
    slots[7].subFirst = 0;
    StartSlot(&slots[7]);
    StartOpeningStage3();
    StartRaceObjects();
    slots[8].first = 16;
    slots[8].subFirst = 8;
    StartSlot(&slots[8]);
    stepHandler = &CSequence::FinishRaceOpening;
}

/* @implements 0x004ea0 us FinishRaceOpening
   WHAT IT DOES: Tells the race world, controller and race object that the opening is done,
   then waits in RunRaceFinalStages for all three to be ready. */
void CSequence::FinishRaceOpening()
{
    RaceSoundLoadBanks(g_raceSound);
    RadioInterfaceTransferBanks(g_radioInterface);
    CEnvBankLoad(g_envBank);
    stepHandler = &CSequence::RunRaceFinalStages;
}

/* @implements 0x004efc us RunRaceFinalStages
   WHAT IT DOES: Once the race world, controller and race object are all ready, ends the
   third opening stage and runs the last three (two effect sets and the pause menu), then
   continues in StartRaceLastEffect. */
void CSequence::RunRaceFinalStages()
{
    if (RaceSoundIsReady(g_raceSound) == 1 && RadioInterfaceAreBanksReady(g_radioInterface) && CEnvBankIsReady(g_envBank)) {
        StopSlot(&slots[8]);
        StopOpeningStage3();
        StartOpeningStages4To6();
        StartShowScene();
        slots[9].first = 16;
        slots[9].subFirst = 8;
        StartSlot(&slots[9]);
        LoadPlayerCarScenes();
        slots[10].first = 24;
        slots[10].subFirst = 12;
        StartSlot(&slots[10]);
        ShowPauseMenu();
        slots[12].first = 76;
        slots[12].subFirst = 38;
        StartSlot(&slots[12]);
        stepHandler = &CSequence::StartRaceLastEffect;
    }
}

/* @implements 0x005000 us StartRaceLastEffect
   WHAT IT DOES: Starts the race's last effect set and waits in LeaveRace to leave. */
void CSequence::StartRaceLastEffect()
{
    StartLoadCourse();
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveRace;
}

/* @implements 0x005044 us LeaveRace
   WHAT IT DOES: Leaves the race: ends the race object, controller and world, stops every
   opening stage's players and timers and the main timer. */
void CSequence::LeaveRace()
{
    CEnvBankUnload(g_envBank);
    RadioInterfaceFreeBanks(g_radioInterface);
    RaceSoundEnd(g_raceSound);
    RaceLeftFirstEmptyHook();
    RaceLeftSecondEmptyHook();
    StopSlot(&slots[12]);
    StopSlot(&slots[10]);
    StopSlot(&slots[9]);
    StopSlot(&slots[7]);
    StopOpeningStages4To6();
    StopOpeningStage2();
    StopMainTimer();
    leaveHandler = 0;
}

/* @implements 0x0050ec us EnterTitle
   WHAT IT DOES: Enters the title (sequence 0): resets, shows the title scene on the main
   timer, runs its players and waits in LeaveTitle to leave. */
void CSequence::EnterTitle()
{
    ResetSequence();
    StartTitleScene();
    heaps[0].Init(GetRequestedSceneLength(), 0);
    slots[1].timer = 0;
    slots[1].b = 0;
    slots[1].first = 0;
    slots[1].subFirst = 0;
    StartTitleScene();
    StartSlot(&slots[1]);
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveTitle;
}

/* @implements 0x005170 us LeaveTitle
   WHAT IT DOES: Leaves the title: stops its players and the main timer. */
void CSequence::LeaveTitle()
{
    StopSlot(&slots[1]);
    heaps[0].Free();
    leaveHandler = 0;
}

/* @implements 0x0051a8 us EnterDemo
   WHAT IT DOES: Enters the demo (sequence 1): resets, shows the demo's scene on the main
   timer, runs its players and waits in LeaveDemo to leave. */
void CSequence::EnterDemo()
{
    ResetSequence();
    ShowDemoScene();
    heaps[0].Init(GetRequestedSceneLength(), 0);
    slots[1].timer = 0;
    slots[1].b = 0;
    slots[1].first = 0;
    slots[1].subFirst = 0;
    ShowDemoScene();
    StartSlot(&slots[1]);
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveDemo;
}

/* @implements 0x00522c us LeaveDemo
   WHAT IT DOES: Leaves the demo: stops its players and the main timer. */
void CSequence::LeaveDemo()
{
    StopSlot(&slots[1]);
    heaps[0].Free();
    leaveHandler = 0;
}

/* @implements 0x005264 us EnterSequence2
   WHAT IT DOES: Enters sequence 2: resets, starts its (empty) scene on the main timer, runs
   its players and waits in LeaveSequence2 to leave. */
void CSequence::EnterSequence2()
{
    ResetSequence();
    ShowSequence2Scene();
    heaps[0].Init(GetRequestedSceneLength(), 0);
    slots[13].timer = 0;
    slots[13].b = 0;
    slots[13].first = 0;
    slots[13].subFirst = 0;
    ShowSequence2Scene();
    StartSlot(&slots[13]);
    stepHandler = 0;
    leaveHandler = &CSequence::LeaveSequence2;
}

/* @implements 0x0052e8 us LeaveSequence2
   WHAT IT DOES: Leaves sequence 2: stops its players and the main timer. */
void CSequence::LeaveSequence2()
{
    StopSlot(&slots[13]);
    heaps[0].Free();
    leaveHandler = 0;
}

/* @implements 0x005320 us StartSlot
   WHAT IT DOES: Starts a slot: for each of the 64 requested scenes, takes the next free scene
   player (or sub-player, for a scene with a part) from the slot's ranges, starts it on the
   slot's timer, and records where each range ends.
   HOW: the two end stores are written 'last' then 'subLast': the store of the sub-player index
   is then issued first and the global allocator ranks the sub-player index above this
   (s3 and s4 as retail) because its live range ends earlier.
   WAITS: no
   entry: a0 this, a1 slot; exit: the slot's last and subLast written */
void CSequence::StartSlot(Slot *s)
{
    int i;

    BuildWantedList();
    int n = s->first;
    int m = s->subFirst;
    int timer = s->timer;
    int b = s->b;
    for (i = 0; i < 64; i++) {
        int kind, id;
        GetWantedEntry(i, &kind, &id);
        if (id == 0)
            continue;
        if (kind == 0) {
            scenePlayers[n].Allocate(id, &heaps[timer], b, b);
            scenePlayers[n].Load(noWait);
            n++;
        } else {
            subPlayers[m].Allocate(kind, id, &heaps[timer]);
            subPlayers[m].Load(noWait);
            m++;
        }
    }
    s->last = n;
    s->subLast = m;
    ClearWanted();
}

/* @implements 0x005470 us StopSlot
   WHAT IT DOES: Stops a slot: releases its scene players and sub-players, last first, and
   empties its ranges. */
void CSequence::StopSlot(Slot *s)
{
    int first = s->first;
    int subFirst = s->subFirst;
    int subLast = s->subLast;
    int i;

    for (i = s->last - 1; i >= first; i--)
        scenePlayers[i].Release();
    for (i = subLast - 1; i >= subFirst; i--)
        subPlayers[i].Release();
    s->first = 0;
    s->subFirst = 0;
    s->last = 0;
    s->subLast = 0;
}

/* @implements 0x005554 us _ZN9CSequence13StartSequenceEh
   WHAT IT DOES: Starts the sequence the manager was asked for: picks the entry handler for its
   number. Unless told not to wait, it then steps the sequence until it has finished
   entering. */
void CSequence::StartSequence(unsigned char nowait)
{
    StackHeapCheck();
    noWait = nowait;
    switch (nextSequence) {
    case 9:
        stepHandler = &CSequence::EnterMenuSequence;
        break;
    case 20:
    case 21:
    case 22:
    case 23:
    case 24:
        stepHandler = &CSequence::EnterTestSequence;
        break;
    case 10:
        stepHandler = &CSequence::EnterStartMenu;
        break;
    case 11:
        stepHandler = &CSequence::EnterStartToMainMenu;
        break;
    case 12:
        stepHandler = &CSequence::EnterMainMenu;
        break;
    case 3:
        stepHandler = &CSequence::EnterSequence3;
        break;
    case 5:
        stepHandler = &CSequence::EnterSingleRace;
        break;
    case 4:
        stepHandler = &CSequence::EnterTimeAttack;
        break;
    case 6:
        stepHandler = &CSequence::EnterSequence6;
        break;
    case 7:
        stepHandler = &CSequence::EnterSequence7;
        break;
    case 8:
        stepHandler = &CSequence::EnterRace;
        break;
    case 0:
        stepHandler = &CSequence::EnterTitle;
        break;
    case 1:
        stepHandler = &CSequence::EnterDemo;
        break;
    case 2:
        stepHandler = &CSequence::EnterSequence2;
        break;
    case 13:
    case 14:
    case 15:
    case 16:
    case 17:
    case 18:
    case 19:
        stepHandler = &CSequence::EnterMenuSequence;
        break;
    }
    if (noWait == 0) {
        while (IsSequenceBusy() == 1)
            StepSequence();
    }
}

/* @implements 0x0056c4 us SetCurrentSequence
   WHAT IT DOES: Records the requested sequence as the current one. */
void CSequence::SetCurrentSequence()
{
    currentSequence = nextSequence;
}

/* @implements 0x0056d0 us _ZN9CSequence14IsSequenceBusyEv
   WHAT IT DOES: Returns whether the sequence is still busy: the loader is working or has
   queued requests, or a handler is still pending. */
int CSequence::IsSequenceBusy()
{
    if (g_loadJob.busy || !g_loadJob.queue.Empty() || !g_startupFlags.Empty())
        return 1;
    return stepHandler != 0;
}

/* @implements 0x005720 us _ZN9CSequence20RunSequenceUntilIdleEv
   WHAT IT DOES: Runs the sequence until it is idle, keeping the frame going (step, draw,
   wait for vertical blank, flip) meanwhile. */
void CSequence::RunSequenceUntilIdle()
{
    while (IsSequenceBusy() == 1) {
        StepSequence();
        FlipFrame();
        BeginCallList();
        ClearScreen(7);
        EndCallList();
    }
}

/* @implements 0x00578c us _ZN9CSequence12RequestResetEv
   WHAT IT DOES: Asks for a reset: at once when idle, otherwise marks it to happen when the
   current handler has finished. */
void CSequence::RequestReset()
{
    if (IsSequenceBusy())
        resetRequested = 1;
    else
        ResetSequence();
}

/* @implements 0x0057d0 us _ZN9CSequence13ResetSequenceEv
   WHAT IT DOES: Resets the sequence: stops the sound loader, forgets the current sequence,
   and either runs the pending leave handler or releases every scene player, sub-player and
   timer. */
void CSequence::ResetSequence()
{
    ScreenManagerRefreshMainMenu(g_screenManager);
    currentSequence = -1;
    if (leaveHandler) {
        (this->*leaveHandler)();
    } else {
        int i;
        for (i = 0; i < 80; i++)
            scenePlayers[i].Release();
        for (i = 0; i < 40; i++)
            subPlayers[i].Release();
        for (i = 0; i < 16; i++)
            heaps[i].Free();
    }
}

/* @implements 0x0058b4 us _ZN9CSequence15InitEnvironmentEv
   WHAT IT DOES: Initialises the manager's environment: clears the extra length, sets up the
   scene tables and the loader, and clears all 15 game parameters and their remembered
   copies. */
void CSequence::InitEnvironment()
{
    heapMargin = 0;
    OpenArchive(0);
    CLoadJob5Begin(&g_loadJob);
    for (int i = 0; i < 15; i++) {
        rivals[i] = Param(0);
        playerCars[i] = Param(0);
    }
}

/* @implements 0x005910 us _ZN9CSequence12StepSequenceEv
   WHAT IT DOES: One step of the sequence: when the loaders are idle, runs the pending
   handler; when that finishes the transition, makes the requested sequence current and
   performs a reset that was asked for meanwhile. Then lets the loader run. */
void CSequence::StepSequence()
{
    if (!g_loadJob.busy && g_loadJob.queue.Empty() && g_startupFlags.Empty() && stepHandler) {
        (this->*stepHandler)();
        if (!stepHandler) {
            SetCurrentSequence();
            if (resetRequested) {
                resetRequested = 0;
                ResetSequence();
            }
        }
    }
    CLoadJob4Step(&g_loadJob);
}

/* @implements 0x0059f4 us _ZN9CSequence14ShutdownLoaderEv
   WHAT IT DOES: Shuts the loader and the scene tables down. */
void CSequence::ShutdownLoader()
{
    CLoadJob3End(&g_loadJob);
    CloseArchive();
}

/* @implements 0x005a1c us _ZN9CSequence14AddScenePlayerEP7Elem280
   WHAT IT DOES: Adds an outside scene player to the list searched by name. */
void CSequence::AddScenePlayer(Elem280 *e)
{
    active[numActive++] = e;
}

static inline bool Match(const char *s, const char *name)
{
    for (; *name; s++, name++)
        if (*s != *name)
            break;
    return *name == 0;
}

/* @implements 0x005a38 us _ZN9CSequence15FindScenePlayerEPKc
   WHAT IT DOES: Finds the scene player showing the named scene: first among the manager's
   own players, then among the outside players added to its list. When none matches, the
   original falls off the end without a return; the value left in the result register is
   then the loop's final bound test, 0. */
Elem280 *CSequence::FindScenePlayer(const char *name)
{
    int i;

    for (i = 0; i < 80; i++)
        if (scenePlayers[i].idx != -1 && Match(g_packageTable[scenePlayers[i].idx].name, name))
            break;
    if (i < 80)
        return &scenePlayers[i];
    for (i = 0; i < 80; i++)
        if (active[i]->idx != -1 && Match(g_packageTable[active[i]->idx].name, name))
            break;
    if (i < 80)
        return active[i];
}

/* @implements 0x005b8c us _ZN9CSequence13FindSubPlayerEPKc
   WHAT IT DOES: Finds the sub-player showing the named part. The function map merges it into
   FindScenePlayer. */
Elem28 *CSequence::FindSubPlayer(const char *name)
{
    int i;

    for (i = 0; i < 40; i++)
        if (subPlayers[i].idx != -1 && Match(g_fileTable[subPlayers[i].idx].name, name))
            break;
    return &subPlayers[i];
}

/* @implements 0x005c34 us FindNamedData
   WHAT IT DOES: Sends a named event to the scene player or sub-player that knows it and
   returns its answer, 0 if none does.
   HOW: the 80 scene players first, asked through their package's file list, then the 40
   sub-players, asked by their file's name; one counter serves both searches.
   WAITS: no
   entry: a0 this, a1 name; exit: the data's address or 0 */
int CSequence::FindNamedData(const char *name)
{
    int i;

    for (i = 0; i < 80; i++) {
        if (scenePlayers[i].idx == -1)
            continue;
        if (FindFileInPackage(name, scenePlayers[i].idx) != -1)
            return scenePlayers[i].FindFile(name);
    }
    for (i = 0; i < 40; i++) {
        if (subPlayers[i].idx == -1)
            continue;
        if (strcmp(g_fileTable[subPlayers[i].idx].name, name) == 0)
            return subPlayers[i].Data();
    }
    return 0;
}

/* @implements 0x005d4c us _ZN9CSequence12RequestSceneEPKc
   WHAT IT DOES: Requests the named scene. */
void CSequence::RequestScene(const char *name)
{
    WantPackage(name);
}

/* @implements 0x005d68 us _ZN9CSequence16RequestScenePartEii
   WHAT IT DOES: Requests a scene part by its owner and name. */
void CSequence::RequestScenePart(int a, int b)
{
    WantFile(a, b);
}

/* @implements 0x005d88 us __static_initialization_and_destruction_0
   WHAT IT DOES: Builds the sequence manager at program start and tears it down at exit. */

/* @implements 0x005ea4 us _GLOBAL__I_g_sequence
   WHAT IT DOES: The program-start hook that builds the sequence manager. */

/* @implements 0x005ec4 us _GLOBAL__D_g_sequence
   WHAT IT DOES: The program-exit hook that tears the sequence manager down. */

/* @implements 0x005ee4 us _ZN9CSequenceC1Ev
   WHAT IT DOES: Builds the manager: marks every player free, clears the timers and the
   handlers, and resets. (Defined in the class.) */
