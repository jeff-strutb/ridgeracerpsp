/* What is loaded for what the game shows: frees one sequence's scenes and loads the next one's. */
#include "sequence/SequenceManager.h"

#include <stdio.h>
#include <string.h>

#include "race/CarData.h"
#include "race/CourseData.h"
#include "race/RaceEffects.h"
#include "rr/rr_gfx.h"
#include "sequence/RacePace.h"
#include "sequence/ScreenManager.h"
#include "sound/DjSound.h"
#include "sound/EnvBank.h"
#include "sound/Environ.h"
#include "sound/RaceSound.h"
#include "sound/RadioInterface.h"
#include "system/Graphics.h"
#include "system/GraphicsDraw.h"
#include "system/Language.h"

#define COUNT(a) ((int)(sizeof(a) / sizeof(a)[0]))

CSequence g_sequence;
char g_courseSceneName[64];
char g_demoSceneName[32];
int32_t g_openingEffectsSize;
int32_t g_openingNextStageSize;
int32_t g_openingRaceStartSize;
int32_t g_openingShowSceneSize;
int32_t g_openingCarScenesSize;
int32_t g_openingPauseMenuSize;

static const DbRow NO_ROW;

/* The cars of a sequence that are remembered while it is loaded; the fifteenth never is. */
enum { SHOWN_CARS = 14 };

static int Max(int a, int b) { return a > b ? a : b; }

static void Request(const char *name) { CSequence_RequestScene(&g_sequence, name); }
/* Asks for a scene that every language has its own of. */
static void RequestInLanguage(const char *name) { Request(AddLanguageSuffix(name)); }

/* ---- the scenes of each sequence ---- */

/* @from 0x00322c */
void ShowSequenceMenuScene(void)
{
    switch (CSequence_GetSequenceNumber(&g_sequence)) {
    case SEQUENCE_TEST_MAIN_MENU:       RequestInLanguage("TestMainMenu"); break;
    case SEQUENCE_LOADING_MENU:         RequestInLanguage("Loading"); break;
    case SEQUENCE_START_MENU:           RequestInLanguage("StartMenu"); break;
    case SEQUENCE_MAIN_MENU:            RequestInLanguage("MainMenu"); break;
    case SEQUENCE_RESULT_MENU:          RequestInLanguage("ResultMenu"); break;
    case SEQUENCE_PAUSE_MENU:           RequestInLanguage("PauseMenu"); break;
    case SEQUENCE_WIRELESS_RESULT_MENU: RequestInLanguage("WirelessResultMenu"); break;
    case SEQUENCE_WIRELESS_PAUSE_MENU:  RequestInLanguage("WirelessPauseMenu"); break;
    case SEQUENCE_TEST_RESULT_MENU:     RequestInLanguage("TestResultMenu"); break;
    case SEQUENCE_TEST_PAUSE_MENU:      RequestInLanguage("TestPauseMenu"); break;
    }
}

static bool IsTest(int sequence)
{
    return sequence >= SEQUENCE_TEST_TITLE && sequence <= SEQUENCE_TEST_TIME_ATTACK;
}

/* @from 0x003308
   The scene all test modes share. */
void ShowTestCommonScene(void)
{
    if (IsTest(CSequence_GetSequenceNumber(&g_sequence)))
        Request("TestCommon");
}

/* @from 0x00335c
   The scene of the test mode chosen. */
void ShowTestModeScene(void)
{
    switch (CSequence_GetSequenceNumber(&g_sequence)) {
    case SEQUENCE_TEST_TITLE:       Request("TestTitle"); break;
    case 21:                        Request("TestMainMenu2"); break;
    case 22:                        Request("TestRidge"); break;
    case 23:                        Request("TestSingle"); break;
    case SEQUENCE_TEST_TIME_ATTACK: Request("TestTA"); break;
    }
}

/* @from 0x003404
   Cars of class 7 are the plane, and have its sound; all others come on the truck. */
void RequestCarAndSoundScenes(void)
{
    const char *car = CSequence_GetRival(&g_sequence, 0).name;

    snprintf(g_sceneName, sizeof g_sceneName, "%s", CDataBase_Field(&g_carDataBase, "CarGetBlock", car, -1));
    snprintf(g_courseSceneName, sizeof g_courseSceneName, "Course%.50s", g_sceneName);
    Request(g_courseSceneName);
    if (*CDataBase_Get(&g_carDataBase, "Class", car, 0, 0) == 7)
        Request("SoundCarGetPlane");
    else
        Request("SoundCarGetTruck");
}

/* @from 0x00352c */
void LoadRivalCarScenes(void)
{
    RequestRivalScenes();
    RequestEachRivalSceneTwice();
}

/* @from 0x003550 */
void ReleasePlayerCarScenes(void) { RequestCarFreeScenes(); }

/* @from 0x00356c */
void LoadPlayerCarScenes(void) { RequestPlayerCarScenes(); }

/* @from 0x003588 */
void LoadPlayerCarTextures(void) { LoadCarTextures(); }

/* @from 0x0035a4
   Nothing. */
void RaceLeftSecondEmptyHook(void) {}

/* @from 0x0035ac */
void StartRaceObjects(void)
{
    CRaceSound_RequestFreeScenes(&g_raceSound);
    CRadioInterface_RequestBanks(&g_radioInterface);
    CEnvBank_RequestFreeScene(g_environ.bank);
}

/* @from 0x0035e4 */
void RequestNextRaceStage(void) { CRaceSound_RequestScenes(&g_raceSound); }

/* @from 0x003604 */
void FreeCommonEffects(void)
{
    ShowFreeScene();
    Request("EffectCommon_Free");
}

/* @from 0x003634 */
void StartShowScene(void) { ShowScene(); }

/* @from 0x003650 */
void LoadRaceTextures(void)
{
    LoadFreeTextures();
    CRaceEffects_LoadTextures(&g_raceEffects);
}

/* @from 0x003674 */
void StartLoadCourse(void) { LoadCourse(); }

/* @from 0x003690
   Nothing. */
void RaceLeftFirstEmptyHook(void) {}

/* @from 0x003698
   Nothing. */
void SequenceEmptyHook(void) {}

/* @from 0x0036a0 */
void ShowPauseMenu(void)
{
    if (*CDataBase_Get(&g_raceDataBase, "SequenceNumber", g_sequence.race.name, 0, 0) == 3)
        RequestInLanguage("WirelessPauseMenu");
    else
        RequestInLanguage("PauseMenu");
}

/* @from 0x003744 */
void StartTitleScene(void) { LoadPacePackage(); }

/* @from 0x003760 */
void ShowDemoScene(void)
{
    snprintf(g_demoSceneName, sizeof g_demoSceneName, "Demo%d", (int)g_sequence.demoNumber);
    Request(g_demoSceneName);
}

/* @from 0x0037b4
   Nothing. */
void ShowSequence2Scene(void) {}

/* @from 0x0037bc */
int GetRequestedSceneLength(void)
{
    BuildWantedList();
    int size = WantedBufferSize();
    ClearWanted();
    return size;
}

/* @from 0x0037f0 */
int GetSingleRaceIntroLength(void) { return 0x220000; }

/* @from 0x0037f8 */
int GetTimeAttackIntroLength(void) { return 0x80000; }

/* @from 0x003800 */
int LoadPlayerCarScenesGetLength(void)
{
    LoadPlayerCarScenes();
    return Max(GetRequestedSceneLength(), 0);
}

/* @from 0x003830 */
int StartRaceGetLength(void)
{
    StartRaceObjects();
    return Max(GetRequestedSceneLength(), 0);
}

/* @from 0x003860 */
int PrepareNextRaceStageAndLength(void)
{
    RequestNextRaceStage();
    return Max(GetRequestedSceneLength(), 0);
}

/* @from 0x003890 */
int FreeEffectsAndCarScenesGetLength(void)
{
    FreeCommonEffects();
    ReleasePlayerCarScenes();
    return Max(GetRequestedSceneLength(), 0);
}

/* @from 0x0038c8 */
int StartShowSceneGetLength(void)
{
    StartShowScene();
    return Max(GetRequestedSceneLength(), 0);
}

/* @from 0x0038f8 */
int ShowPauseMenuGetLength(void)
{
    ShowPauseMenu();
    return GetRequestedSceneLength();
}

/* ---- entering and leaving ---- */

static void Then(CSequence *self, void (*step)(CSequence *)) { self->stepHandler.run = step; }
static void OnLeave(CSequence *self, void (*leave)(CSequence *)) { self->leaveHandler.run = leave; }

/* Points a slot at a heap and at the first of the loaders it may use. */
static SequenceSlot *PlaceSlot(CSequence *self, int slot, int heap, int first, int subFirst)
{
    SequenceSlot *s = &self->slots[slot];

    s->timer = heap;
    s->b = 0;
    s->first = first;
    s->subFirst = subFirst;
    return s;
}

/* Cuts a heap for a slot from the main heap, and notes how the main heap was. */
static void CutHeap(CSequence *self, int slot, int heap, int size)
{
    SequenceSlot *s = &self->slots[slot];

    s->timer = heap;
    s->b = 0;
    s->saved = StackHeapMark(&self->heaps[0], 0);
    StackHeapInit(&self->heaps[heap], size, StackHeapAlloc(&self->heaps[0], size, 0));
}

/* Gives it back. */
static void ReturnHeap(CSequence *self, int slot, int heap)
{
    StackHeapFree(&self->heaps[heap]);
    StackHeapRelease(&self->heaps[0], self->slots[slot].saved);
}

/* Leaves a sequence that has one slot in the main heap. */
static void LeaveSlot(CSequence *self, int slot)
{
    CSequence_StopSlot(self, &self->slots[slot]);
    StackHeapFree(&self->heaps[0]);
    OnLeave(self, NULL);
}

/* Loads what one of the functions above asks for into the main heap, as the whole sequence. */
static void EnterSlot(CSequence *self, int slot, void (*request)(void), void (*leave)(CSequence *))
{
    CSequence_ResetSequence(self);
    request();
    StackHeapInit(&self->heaps[0], GetRequestedSceneLength(), NULL);
    SequenceSlot *s = PlaceSlot(self, slot, 0, 0, 0);
    request();
    CSequence_StartSlot(self, s);
    Then(self, NULL);
    OnLeave(self, leave);
}

/* The menu of the sequence's number, and room beside it. */
static void EnterMenu(CSequence *self, void (*leave)(CSequence *))
{
    CSequence_ResetSequence(self);
    ShowSequenceMenuScene();
    StackHeapInit(&self->heaps[0], GetRequestedSceneLength() + self->heapMargin, NULL);
    SequenceSlot *s = PlaceSlot(self, 1, 0, 0, 0);
    ShowSequenceMenuScene();
    CSequence_StartSlot(self, s);
    StackHeapAlloc(&self->heaps[0], self->heapMargin, 0);
    Then(self, NULL);
    OnLeave(self, leave);
}

/* @from 0x00391c */
void CSequence_EnterMenuSequence(CSequence *self) { EnterMenu(self, CSequence_LeaveMenuSequence); }

/* @from 0x0039c4 */
void CSequence_LeaveMenuSequence(CSequence *self) { LeaveSlot(self, 1); }

/* @from 0x0039fc
   The main heap is made big enough for the main menu, which will take the start menu's place. */
void CSequence_EnterStartMenu(CSequence *self)
{
    CSequence_ResetSequence(self);
    CDjSound_ReleaseLanguageData(&g_menuDj);
    int voice = GetRequestedSceneLength();
    RequestInLanguage("MainMenu");
    int menu = GetRequestedSceneLength();
    StackHeapInit(&self->heaps[0], Max(voice, menu), NULL);
    RequestInLanguage("StartMenu");
    StackHeapInit(&self->heaps[1], GetRequestedSceneLength(), NULL);
    SequenceSlot *s = PlaceSlot(self, 0, 1, 0, 0);
    RequestInLanguage("StartMenu");
    CSequence_StartSlot(self, s);
    Then(self, NULL);
}

/* @from 0x003af4
   First the voices of the menu; they go into the sound system and make room for the menu. */
void CSequence_EnterStartToMainMenu(CSequence *self)
{
    if (self->currentSequence == SEQUENCE_START_TO_MAIN_MENU) {
        Then(self, NULL);
        return;
    }
    SequenceSlot *s = PlaceSlot(self, 1, 0, 1, 0);
    CDjSound_ReleaseLanguageData(&g_menuDj);
    CSequence_StartSlot(self, s);
    Then(self, CSequence_SwitchToMainMenuScene);
}

/* @from 0x003b70 */
void CSequence_SwitchToMainMenuScene(CSequence *self)
{
    CDjSound_Load(&g_menuDj);
    CSequence_StopSlot(self, &self->slots[1]);
    SequenceSlot *s = PlaceSlot(self, 1, 0, 1, 0);
    RequestInLanguage("MainMenu");
    CSequence_StartSlot(self, s);
    Then(self, NULL);
    OnLeave(self, CSequence_LeaveMainMenu);
}

/* @from 0x003c10 */
void CSequence_LeaveMainMenu(CSequence *self)
{
    CDjSound_Free(&g_menuDj);
    LeaveSlot(self, 1);
}

/* @from 0x003c58
   After sequence 11 the menu is there already and only the start menu goes. */
void CSequence_EnterMainMenu(CSequence *self)
{
    if (self->currentSequence == SEQUENCE_START_TO_MAIN_MENU) {
        CSequence_StopSlot(self, &self->slots[0]);
        StackHeapFree(&self->heaps[1]);
        Then(self, NULL);
        return;
    }
    CSequence_ResetSequence(self);
    CDjSound_ReleaseLanguageData(&g_menuDj);
    int voice = GetRequestedSceneLength();
    ShowSequenceMenuScene();
    int menu = GetRequestedSceneLength();
    StackHeapInit(&self->heaps[0], Max(voice, menu), NULL);
    SequenceSlot *s = PlaceSlot(self, 1, 0, 0, 0);
    CDjSound_ReleaseLanguageData(&g_menuDj);
    CSequence_StartSlot(self, s);
    Then(self, CSequence_RestartMenuPlayers);
}

/* @from 0x003d30
   The voices are in the sound system: the menu takes their place. */
void CSequence_RestartMenuPlayers(CSequence *self)
{
    CDjSound_Load(&g_menuDj);
    CSequence_StopSlot(self, &self->slots[1]);
    SequenceSlot *s = PlaceSlot(self, 1, 0, 0, 0);
    ShowSequenceMenuScene();
    CSequence_StartSlot(self, s);
    Then(self, NULL);
    OnLeave(self, CSequence_LeaveRunningMenu);
}

/* @from 0x003db4 */
void CSequence_LeaveRunningMenu(CSequence *self)
{
    CDjSound_Free(&g_menuDj);
    LeaveSlot(self, 1);
}

/* @from 0x003dfc
   From one test mode to another only the mode's own scene changes. */
void CSequence_EnterTestSequence(CSequence *self)
{
    if (IsTest(self->currentSequence)) {
        CSequence_StopTestMode(self);
        CSequence_StartTestModeScene(self);
        return;
    }
    CSequence_ResetSequence(self);
    StackHeapInit(&self->heaps[0], 0x800000, NULL);
    SequenceSlot *s = PlaceSlot(self, 1, 0, 0, 0);
    ShowTestCommonScene();
    CSequence_StartSlot(self, s);
    StackHeapAlloc(&self->heaps[0], self->heapMargin, 0);
    Then(self, CSequence_StartTestModeScene);
}

/* @from 0x003eb0 */
void CSequence_StartTestModeScene(CSequence *self)
{
    ShowTestModeScene();
    CutHeap(self, 2, 1, GetRequestedSceneLength());
    ShowTestModeScene();
    CSequence_StartSlot(self, PlaceSlot(self, 2, 1, 8, 4));
    Then(self, NULL);
    OnLeave(self, CSequence_LeaveTestSequence);
}

/* @from 0x003f80 */
void CSequence_StopTestMode(CSequence *self)
{
    CSequence_StopSlot(self, &self->slots[2]);
    ReturnHeap(self, 2, 1);
}

/* @from 0x003fd0 */
void CSequence_LeaveTestSequence(CSequence *self)
{
    CSequence_StopTestMode(self);
    LeaveSlot(self, 1);
}

/* @from 0x004010 */
void CSequence_EnterAltMenuSequence(CSequence *self) { EnterMenu(self, CSequence_LeaveAltMenuSequence); }

/* @from 0x0040b8 */
void CSequence_LeaveAltMenuSequence(CSequence *self) { LeaveSlot(self, 1); }

/* @from 0x0040f0
   Beside what is loaded: nothing is freed for it. */
void CSequence_EnterSequence3(CSequence *self)
{
    ShowSequenceMenuScene();
    StackHeapInit(&self->heaps[1], GetRequestedSceneLength(), NULL);
    SequenceSlot *s = PlaceSlot(self, 3, 1, 8, 4);
    ShowSequenceMenuScene();
    CSequence_StartSlot(self, s);
    Then(self, NULL);
}

/* @from 0x004160 */
void CSequence_LeaveSequence3(CSequence *self)
{
    CSequence_StopSlot(self, &self->slots[3]);
    StackHeapFree(&self->heaps[1]);
    OnLeave(self, NULL);
}

/* Takes the cars asked for out of the manager, for the scenes to be asked for one car at a time. */
static void TakeRivals(CSequence *self, DbRow out[SHOWN_CARS])
{
    for (int i = 0; i < SHOWN_CARS; i++) {
        out[i] = CSequence_GetRival(self, i);
        CSequence_SetRival(self, i, NO_ROW);
    }
}

static void PutRivalsBack(CSequence *self, const DbRow in[SHOWN_CARS])
{
    for (int i = 0; i < SHOWN_CARS; i++)
        CSequence_SetRival(self, i, in[i]);
}

/* Loads the scenes of one car. */
static void LoadShownCar(CSequence *self, int slot, int first, int subFirst, DbRow car, void (*request)(void))
{
    SequenceSlot *s = PlaceSlot(self, slot, 2, first, subFirst);

    CSequence_SetRival(self, 0, car);
    request();
    CSequence_StartSlot(self, s);
    CSequence_SetRival(self, 0, NO_ROW);
}

static void RememberCars(CSequence *self)
{
    for (int i = 0; i < SHOWN_CARS; i++)
        self->rememberedRivals[i] = self->rivals[i];
}

static void ForgetCars(CSequence *self)
{
    for (int i = 0; i < SHOWN_CARS; i++)
        self->rememberedRivals[i] = NO_ROW;
}

/* @from 0x004198 */
void CSequence_EnterSingleRace(CSequence *self)
{
    DbRow cars[SHOWN_CARS];

    TakeRivals(self, cars);
    if (self->currentSequence == SEQUENCE_SINGLE_RACE) {
        if (self->rememberedRivals[0].name) {
            CSequence_StopSlot(self, &self->slots[4]);
            CSequence_StopSlot(self, &self->slots[5]);
        }
    } else {
        if (self->currentSequence == SEQUENCE_TIME_ATTACK)
            CSequence_ResetSequence(self);
        StackHeapInit(&self->heaps[2], GetSingleRaceIntroLength(), NULL);
    }
    if (cars[0].name) {
        LoadShownCar(self, 5, 24, 12, cars[0], LoadRivalCarScenes);
        LoadShownCar(self, 4, 48, 24, cars[0], RequestCarAndSoundScenes);
    }
    PutRivalsBack(self, cars);
    Then(self, CSequence_RememberSingleRaceParams);
}

/* @from 0x0043c8 */
void CSequence_RememberSingleRaceParams(CSequence *self)
{
    RememberCars(self);
    Then(self, NULL);
    OnLeave(self, CSequence_LeaveSingleRace);
}

/* @from 0x004410
   The menu underneath stays, and is left next. */
void CSequence_LeaveSingleRace(CSequence *self)
{
    CSequence_StopSlot(self, &self->slots[4]);
    CSequence_StopSlot(self, &self->slots[5]);
    StackHeapFree(&self->heaps[2]);
    ForgetCars(self);
    OnLeave(self, CSequence_LeaveRunningMenu);
}

/* @from 0x004484 */
void CSequence_EnterTimeAttack(CSequence *self)
{
    DbRow cars[SHOWN_CARS];

    TakeRivals(self, cars);
    if (self->currentSequence == SEQUENCE_TIME_ATTACK) {
        if (self->rememberedRivals[0].name)
            CSequence_StopSlot(self, &self->slots[5]);
    } else {
        if (self->currentSequence == SEQUENCE_SINGLE_RACE)
            CSequence_ResetSequence(self);
        StackHeapInit(&self->heaps[2], GetTimeAttackIntroLength(), NULL);
    }
    if (cars[0].name)
        LoadShownCar(self, 5, 24, 12, cars[0], LoadRivalCarScenes);
    PutRivalsBack(self, cars);
    Then(self, CSequence_RememberTimeAttackParams);
}

/* @from 0x004630 */
void CSequence_RememberTimeAttackParams(CSequence *self)
{
    RememberCars(self);
    Then(self, NULL);
    OnLeave(self, CSequence_LeaveTimeAttack);
}

/* @from 0x004678
   The menu underneath stays, and is left next. */
void CSequence_LeaveTimeAttack(CSequence *self)
{
    CSequence_StopSlot(self, &self->slots[5]);
    StackHeapFree(&self->heaps[2]);
    ForgetCars(self);
    OnLeave(self, CSequence_LeaveRunningMenu);
}

/* @from 0x0046ec */
void CSequence_EnterSequence6(CSequence *self)
{
    EnterSlot(self, 10, ReleasePlayerCarScenes, CSequence_LeaveSequence6);
}

/* @from 0x004770 */
void CSequence_LeaveSequence6(CSequence *self) { LeaveSlot(self, 10); }

/* @from 0x0047a8 */
void CSequence_EnterSequence7(CSequence *self)
{
    EnterSlot(self, 10, LoadPlayerCarScenes, CSequence_LeaveSequence7);
}

/* @from 0x00482c */
void CSequence_LeaveSequence7(CSequence *self) { LeaveSlot(self, 10); }

/* ---- the race ---- */

/* @from 0x004864 */
void CSequence_MeasureRaceOpening(CSequence *self)
{
    CRaceSound_PlanEngineSamples(&g_raceSound);
    g_openingEffectsSize = FreeEffectsAndCarScenesGetLength();
    g_openingNextStageSize = PrepareNextRaceStageAndLength();
    g_openingRaceStartSize = StartRaceGetLength();
    g_openingShowSceneSize = StartShowSceneGetLength();
    g_openingCarScenesSize = LoadPlayerCarScenesGetLength();
    g_openingPauseMenuSize = ShowPauseMenuGetLength();
    int size = g_openingEffectsSize;
    size = Max(g_openingNextStageSize + g_openingRaceStartSize, size);
    size = Max(g_openingNextStageSize + g_openingShowSceneSize + g_openingCarScenesSize + g_openingPauseMenuSize, size);
    StackHeapInit(&self->heaps[0], size, NULL);
}

/* @from 0x00493c */
void CSequence_StopMainTimer(CSequence *self) { StackHeapFree(&self->heaps[0]); }

/* @from 0x004958
   The textures of the course, the effects and the cars. */
void CSequence_StartOpeningStage1(CSequence *self) { CutHeap(self, 6, 1, g_openingEffectsSize); }

/* @from 0x0049e0 */
void CSequence_StopOpeningStage1(CSequence *self) { ReturnHeap(self, 6, 1); }

/* @from 0x004a28
   The race's sound scenes, which stay for the race. */
void CSequence_StartOpeningStage2(CSequence *self) { CutHeap(self, 7, 1, g_openingNextStageSize); }

/* @from 0x004ab0 */
void CSequence_StopOpeningStage2(CSequence *self) { ReturnHeap(self, 7, 1); }

/* @from 0x004af8
   The banks of the engines, the speech and the ambience. */
void CSequence_StartOpeningStage3(CSequence *self) { CutHeap(self, 8, 2, g_openingRaceStartSize); }

/* @from 0x004b80 */
void CSequence_StopOpeningStage3(CSequence *self) { ReturnHeap(self, 8, 2); }

/* @from 0x004bc8
   The course, the cars and the pause menu, which stay for the race. */
void CSequence_StartOpeningStages4To6(CSequence *self)
{
    CutHeap(self, 9, 2, g_openingShowSceneSize);
    CutHeap(self, 10, 3, g_openingCarScenesSize);
    CutHeap(self, 12, 4, g_openingPauseMenuSize);
}

/* @from 0x004cf0 */
void CSequence_StopOpeningStages4To6(CSequence *self)
{
    ReturnHeap(self, 12, 4);
    ReturnHeap(self, 10, 3);
    ReturnHeap(self, 9, 2);
}

/* @from 0x004d88 */
void CSequence_EnterRace(CSequence *self)
{
    CSequence_ResetSequence(self);
    CSequence_MeasureRaceOpening(self);
    CSequence_StartOpeningStage1(self);
    FreeCommonEffects();
    ReleasePlayerCarScenes();
    CSequence_StartSlot(self, PlaceSlot(self, 6, 1, 0, 0));
    Then(self, CSequence_AdvanceRaceOpening);
}

/* @from 0x004df8
   The textures are in: takes them out of their scenes, frees these and loads the sounds. */
void CSequence_AdvanceRaceOpening(CSequence *self)
{
    LoadRaceTextures();
    LoadPlayerCarTextures();
    CSequence_StopSlot(self, &self->slots[6]);
    CSequence_StopOpeningStage1(self);
    CSequence_StartOpeningStage2(self);
    RequestNextRaceStage();
    CSequence_StartSlot(self, PlaceSlot(self, 7, 1, 0, 0));
    CSequence_StartOpeningStage3(self);
    StartRaceObjects();
    CSequence_StartSlot(self, PlaceSlot(self, 8, 2, 16, 8));
    Then(self, CSequence_FinishRaceOpening);
}

/* @from 0x004ea0
   Gives the banks to the sound system. */
void CSequence_FinishRaceOpening(CSequence *self)
{
    CRaceSound_LoadBanks(&g_raceSound);
    CRadioInterface_TransferBanks(&g_radioInterface);
    CEnvBank_Load(g_environ.bank);
    Then(self, CSequence_RunRaceFinalStages);
}

/* @from 0x004efc */
void CSequence_RunRaceFinalStages(CSequence *self)
{
    if (CRaceSound_IsReady(&g_raceSound) != 1 || !CRadioInterface_AreBanksReady(&g_radioInterface) ||
        !CEnvBank_IsReady(g_environ.bank))
        return;
    CSequence_StopSlot(self, &self->slots[8]);
    CSequence_StopOpeningStage3(self);
    CSequence_StartOpeningStages4To6(self);
    StartShowScene();
    CSequence_StartSlot(self, PlaceSlot(self, 9, 2, 16, 8));
    LoadPlayerCarScenes();
    CSequence_StartSlot(self, PlaceSlot(self, 10, 3, 24, 12));
    ShowPauseMenu();
    CSequence_StartSlot(self, PlaceSlot(self, 12, 4, 76, 38));
    Then(self, CSequence_StartRaceLastEffect);
}

/* @from 0x005000
   Builds the course from its files. */
void CSequence_StartRaceLastEffect(CSequence *self)
{
    StartLoadCourse();
    Then(self, NULL);
    OnLeave(self, CSequence_LeaveRace);
}

/* @from 0x005044 */
void CSequence_LeaveRace(CSequence *self)
{
    CEnvBank_Unload(g_environ.bank);
    CRadioInterface_ReleaseBanks(&g_radioInterface);
    CRaceSound_End(&g_raceSound);
    RaceLeftFirstEmptyHook();
    RaceLeftSecondEmptyHook();
    CSequence_StopSlot(self, &self->slots[12]);
    CSequence_StopSlot(self, &self->slots[10]);
    CSequence_StopSlot(self, &self->slots[9]);
    CSequence_StopSlot(self, &self->slots[7]);
    CSequence_StopOpeningStages4To6(self);
    CSequence_StopOpeningStage2(self);
    CSequence_StopMainTimer(self);
    OnLeave(self, NULL);
}

/* @from 0x0050ec */
void CSequence_EnterTitle(CSequence *self) { EnterSlot(self, 1, StartTitleScene, CSequence_LeaveTitle); }

/* @from 0x005170 */
void CSequence_LeaveTitle(CSequence *self) { LeaveSlot(self, 1); }

/* @from 0x0051a8 */
void CSequence_EnterDemo(CSequence *self) { EnterSlot(self, 1, ShowDemoScene, CSequence_LeaveDemo); }

/* @from 0x00522c */
void CSequence_LeaveDemo(CSequence *self) { LeaveSlot(self, 1); }

/* @from 0x005264 */
void CSequence_EnterSequence2(CSequence *self)
{
    EnterSlot(self, 13, ShowSequence2Scene, CSequence_LeaveSequence2);
}

/* @from 0x0052e8 */
void CSequence_LeaveSequence2(CSequence *self) { LeaveSlot(self, 13); }

/* ---- the manager ---- */

/* @from 0x005320
   Notes in the slot where its loaders end. */
void CSequence_StartSlot(CSequence *self, SequenceSlot *s)
{
    StackHeap *heap = &self->heaps[s->timer];
    int n = s->first;
    int m = s->subFirst;

    BuildWantedList();
    for (int i = 0; i < COUNT(g_wantedList); i++) {
        const char *file, *package;

        GetWantedEntry(i, &file, &package);
        if (!package)
            continue;
        if (!file) {
            CPackage_Allocate(&self->scenePlayers[n], package, heap, s->b);
            CPackage_Load(&self->scenePlayers[n], self->noWait);
            n++;
        } else {
            FileLoaderAllocate(&self->subPlayers[m], file, 0, heap, 0);
            FileLoaderLoad(&self->subPlayers[m], self->noWait);
            m++;
        }
    }
    s->last = n;
    s->subLast = m;
    ClearWanted();
}

/* @from 0x005470
   The last first. */
void CSequence_StopSlot(CSequence *self, SequenceSlot *s)
{
    for (int i = s->last - 1; i >= s->first; i--)
        CPackage_Release(&self->scenePlayers[i]);
    for (int i = s->subLast - 1; i >= s->subFirst; i--)
        FileLoaderRelease(&self->subPlayers[i]);
    s->first = 0;
    s->subFirst = 0;
    s->last = 0;
    s->subLast = 0;
}

/* @from 0x005554 */
void CSequence_StartSequence(CSequence *self, bool nowait)
{
    static void (*const enter[])(CSequence *) = {
        CSequence_EnterTitle, CSequence_EnterDemo, CSequence_EnterSequence2, CSequence_EnterSequence3,
        CSequence_EnterTimeAttack, CSequence_EnterSingleRace, CSequence_EnterSequence6, CSequence_EnterSequence7,
        CSequence_EnterRace, CSequence_EnterMenuSequence, CSequence_EnterStartMenu, CSequence_EnterStartToMainMenu,
        CSequence_EnterMainMenu, CSequence_EnterMenuSequence, CSequence_EnterMenuSequence, CSequence_EnterMenuSequence,
        CSequence_EnterMenuSequence, CSequence_EnterMenuSequence, CSequence_EnterMenuSequence,
        CSequence_EnterMenuSequence, CSequence_EnterTestSequence, CSequence_EnterTestSequence,
        CSequence_EnterTestSequence, CSequence_EnterTestSequence, CSequence_EnterTestSequence,
    };

    gfx_cut();
    self->noWait = nowait;
    if (self->nextSequence >= 0 && self->nextSequence < COUNT(enter))
        Then(self, enter[self->nextSequence]);
    if (!nowait)
        while (CSequence_IsSequenceBusy(self))
            CSequence_StepSequence(self);
}

/* @from 0x0056c4 */
void CSequence_SetCurrentSequence(CSequence *self) { self->currentSequence = self->nextSequence; }

static bool IsLoading(void) { return g_loadJob.busy || g_loadJob.head != g_loadJob.tail; }

/* @from 0x0056d0 */
int CSequence_IsSequenceBusy(CSequence *self) { return IsLoading() || self->stepHandler.run; }

/* @from 0x005720 */
void CSequence_RunSequenceUntilIdle(CSequence *self)
{
    while (CSequence_IsSequenceBusy(self)) {
        CSequence_StepSequence(self);
        FlipFrame();
        BeginCallList();
        ClearScreen(7);
        EndCallList();
    }
}

/* @from 0x00578c */
void CSequence_RequestReset(CSequence *self)
{
    if (CSequence_IsSequenceBusy(self))
        self->resetRequested = 1;
    else
        CSequence_ResetSequence(self);
}

/* @from 0x0057d0 */
void CSequence_ResetSequence(CSequence *self)
{
    ScreenMgr_NotifyScreenChange(&g_screenManager);
    self->currentSequence = -1;
    if (self->leaveHandler.run) {
        self->leaveHandler.run(self);
        return;
    }
    for (int i = 0; i < COUNT(self->scenePlayers); i++)
        CPackage_Release(&self->scenePlayers[i]);
    for (int i = 0; i < COUNT(self->subPlayers); i++)
        FileLoaderRelease(&self->subPlayers[i]);
    for (int i = 0; i < COUNT(self->heaps); i++)
        StackHeapFree(&self->heaps[i]);
}

/* @from 0x0058b4 */
void CSequence_InitEnvironment(CSequence *self)
{
    self->heapMargin = 0;
    OpenArchive();
    CLoadJob_Begin(&g_loadJob);
    CSequence_ClearRivals(self);
}

/* @from 0x005910
   When nothing is loading, does the next step; after the last one the sequence is the current one, and
   a reset asked for meanwhile is made. */
void CSequence_StepSequence(CSequence *self)
{
    if (!IsLoading() && self->stepHandler.run) {
        self->stepHandler.run(self);
        if (!self->stepHandler.run) {
            CSequence_SetCurrentSequence(self);
            if (self->resetRequested) {
                self->resetRequested = 0;
                CSequence_ResetSequence(self);
            }
        }
    }
    CLoadJob_Step(&g_loadJob);
}

/* @from 0x0059f4 */
void CSequence_ShutdownLoader(CSequence *self)
{
    CLoadJob_End(&g_loadJob);
    CloseArchive();
}

/* @from 0x005a1c */
void CSequence_AddScenePlayer(CSequence *self, CPackage *e)
{
    if (self->numActive < COUNT(self->active))
        self->active[self->numActive++] = e;
}

/* The beginning of the name is enough. */
static bool StartsWith(const char *s, const char *start) { return strncmp(s, start, strlen(start)) == 0; }

/* @from 0x005a38
   NULL when nobody has it. */
CPackage *CSequence_FindScenePlayer(CSequence *self, const char *name)
{
    for (int i = 0; i < COUNT(self->scenePlayers); i++) {
        CPackage *p = &self->scenePlayers[i];
        if (p->package != -1 && StartsWith(g_packageTable[p->package].name, name))
            return p;
    }
    for (int i = 0; i < COUNT(self->active); i++) {
        CPackage *p = self->active[i];
        if (p && p->package != -1 && StartsWith(g_packageTable[p->package].name, name))
            return p;
    }
    return NULL;
}

/* @from 0x005b8c
   NULL when nobody has it. */
FileLoader *CSequence_FindSubPlayer(CSequence *self, const char *name)
{
    for (int i = 0; i < COUNT(self->subPlayers); i++) {
        FileLoader *l = &self->subPlayers[i];
        if (l->file != -1 && StartsWith(g_fileTable[l->file].name, name))
            return l;
    }
    return NULL;
}

/* @from 0x005c34 */
void *CSequence_FindNamedData(CSequence *self, const char *name)
{
    for (int i = 0; i < COUNT(self->scenePlayers); i++) {
        CPackage *p = &self->scenePlayers[i];
        if (p->package != -1 && FindFileInPackage(name, p->package) != -1)
            return CPackage_FindFile(p, name);
    }
    for (int i = 0; i < COUNT(self->subPlayers); i++) {
        FileLoader *l = &self->subPlayers[i];
        if (l->file != -1 && strcmp(g_fileTable[l->file].name, name) == 0)
            return FileLoaderData(l);
    }
    return NULL;
}

/* @from 0x005d4c */
void CSequence_RequestScene(CSequence *self, const char *name) { WantPackage(name); }

/* @from 0x005d68 */
void CSequence_RequestScenePart(CSequence *self, const char *file, const char *package) { WantFile(file, package); }

/* @from 0x005ee4 */
void CSequence_Init(CSequence *self)
{
    memset(self, 0, sizeof *self);
    for (int i = 0; i < COUNT(self->scenePlayers); i++)
        CPackage_Init(&self->scenePlayers[i]);
    for (int i = 0; i < COUNT(self->subPlayers); i++)
        self->subPlayers[i].file = -1;
    CSequence_ResetSequence(self);
}

/* @from 0x005d88 0x005ea4 */
void SequenceManager_InitStatics(void) { CSequence_Init(&g_sequence); }
