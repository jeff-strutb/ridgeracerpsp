/* SingleRaceModeJob.c: the race mode: setting up a race in the menu, loading and running it, its
   replay, its result and records, and saving afterwards. */
#include <stdio.h>
#include <stdlib.h>

#include "mode_int.h"
#include "rr/rr_os.h"
#include "sequence/InfoBase.h"
#include "sequence/MainMenuModeJob.h"
#include "sequence/RaceSetup.h"
#include "sequence/SingleRaceModeJob.h"
#include "sound/Bgm.h"
#include "system/CustomController.h"
#include "system/Language.h"
#include "system/MainLoopJob.h"
#include "system/MsgDialog.h"
#include "system/SaveData.h"

enum { PAD_START_INPUT = 2, PAD_HOME_INPUT = 0x400000 };

/* The race table's SequenceNumber. */
enum { KIND_TIME_ATTACK = 2, KIND_TOUR = 4, KIND_TOUR_LAST = 5 };

/* What the pause menu answers. */
enum { PAUSE_CONTINUE = 1, PAUSE_RETRY = 2, PAUSE_TO_MENU = 4, PAUSE_RETIRE = 5 };

/* The script's states with a race in them. */
enum { SCRIPT_RACE = 8, SCRIPT_PAUSE = 9 };

/* What the result menu answers. */
enum { RESULT_RETRY = 1, RESULT_TO_CHOICE = 2, RESULT_TO_MENU = 3, RESULT_NEXT_RACE = 4 };

/* CRaceResultData.tourOutcome */
enum { OUTCOME_NOT_QUALIFIED = 0, OUTCOME_TOUR_DONE = 1, OUTCOME_NEXT_RACE = 2 };

/* How the memory stick's job ended, as events. */
enum { SUCCEEDED = 12, FAILED = 18 };

enum { GHOST_SIZE = 0x80000 };

bool g_carPreviewLoading;
int32_t g_carPreviewRequest;
int32_t g_carPreviewLoadingCar;
bool g_carPreviewActive;
bool g_coursePreviewActive;
int32_t g_coursePreviewRequest;
int32_t g_coursePreviewLoadingCourse;
uint8_t g_newGhostResult;
CResultMenuData g_screenRequest;
char g_ghostSaveText[256];
uint8_t *g_ghostBuffer;
static int s_raceWay;                   /* OS_RACE_*: what the player chose in the port's own pause menu */

/* @from 0x00d298 */
void SingleRaceModeJob_InitStatics(void)
{
    CResultMenuData_Init(&g_screenRequest);
}

const CModeJobVtbl g_CSingleRaceModeJobVtbl = {
    { (void (*)(CJob *))CSingleRaceModeJob_Begin, (int (*)(CJob *))CSingleRaceModeJob_Step,
      (void (*)(CJob *))CSingleRaceModeJob_End },
    (void (*)(CModeJob *, int))CSingleRaceModeJob_RunState,
    (void (*)(CModeJob *))CSingleRaceModeJob_LeaveState,
    (void (*)(CModeJob *))CSingleRaceModeJob_Fini,
    (void (*)(CModeJob *))CSingleRaceModeJob_Delete,
};

static void (*const s_states[54])(CSingleRaceModeJob *) = {
    CSingleRaceModeJob_SingleRaceState0Idle,
    CSingleRaceModeJob_SingleRaceState1Advance,
    CSingleRaceModeJob_SingleRaceState2ReturnToMainMenu,
    CSingleRaceModeJob_SingleRaceState3ClearSaveStatus,
    CSingleRaceModeJob_SingleRaceState4SetupScreens,
    CSingleRaceModeJob_SingleRaceState5Idle,
    CSingleRaceModeJob_SingleRaceState6WaitFrontEnd,
    CSingleRaceModeJob_SingleRaceState7ReadGhostStart,
    CSingleRaceModeJob_SingleRaceState8ReadGhostDone,
    CSingleRaceModeJob_SingleRaceState9MenuScreen,
    CSingleRaceModeJob_SingleRaceState10ScreenAndMusic,
    CSingleRaceModeJob_SingleRaceState11StartRaceScene,
    CSingleRaceModeJob_SingleRaceState12RaceRunning,
    CSingleRaceModeJob_SingleRaceState13Idle,
    CSingleRaceModeJob_SingleRaceState14PauseMenu,
    CSingleRaceModeJob_SingleRaceState15Idle,
    CSingleRaceModeJob_SingleRaceState16Replay,
    CSingleRaceModeJob_SingleRaceState17LeaveRaceScene,
    CSingleRaceModeJob_SingleRaceState18BranchFinished,
    CSingleRaceModeJob_SingleRaceState19StartResultScreen,
    CSingleRaceModeJob_SingleRaceState20StartReplayScene,
    CSingleRaceModeJob_SingleRaceState21ReplayRunning,
    CSingleRaceModeJob_SingleRaceState22CloseRaceScene,
    CSingleRaceModeJob_SingleRaceState23LeaveRaceSceneStopMusic,
    CSingleRaceModeJob_SingleRaceState24Result,
    CSingleRaceModeJob_SingleRaceState25BuildRaceData,
    CSingleRaceModeJob_SingleRaceState26Idle,
    CSingleRaceModeJob_SingleRaceState27ResultMenu,
    CSingleRaceModeJob_SingleRaceState28Idle,
    CSingleRaceModeJob_SingleRaceState29SaveGhostStart,
    CSingleRaceModeJob_SingleRaceState30SaveGhostDone,
    CSingleRaceModeJob_SingleRaceState31Idle,
    CSingleRaceModeJob_SingleRaceState32SaveGhostSlotStart,
    CSingleRaceModeJob_SingleRaceState33SaveGhostSlotDone,
    CSingleRaceModeJob_SingleRaceState34Idle,
    CSingleRaceModeJob_SingleRaceState35StickOpStart,
    CSingleRaceModeJob_SingleRaceState36StickOpDone,
    CSingleRaceModeJob_SingleRaceState37Idle,
    CSingleRaceModeJob_SingleRaceState38StickOpBegin,
    CSingleRaceModeJob_SingleRaceState39StickOpResult,
    CSingleRaceModeJob_SingleRaceState40Idle,
    CSingleRaceModeJob_SingleRaceState41SaveStart,
    CSingleRaceModeJob_SingleRaceState42SaveDone,
    CSingleRaceModeJob_SingleRaceState43Idle,
    CSingleRaceModeJob_SingleRaceState44AutosaveDecision,
    CSingleRaceModeJob_SingleRaceState45SecondSaveStart,
    CSingleRaceModeJob_SingleRaceState46SecondSaveDone,
    CSingleRaceModeJob_SingleRaceState47Idle,
    CSingleRaceModeJob_SingleRaceState48LinkStart,
    CSingleRaceModeJob_SingleRaceState49LinkDone,
    CSingleRaceModeJob_SingleRaceState50Idle,
    CSingleRaceModeJob_SingleRaceState51SecondLinkStart,
    CSingleRaceModeJob_SingleRaceState52SecondLinkDone,
    CSingleRaceModeJob_SingleRaceState53Idle,
};

/* @from 0x008838 0x008e04 */
void CSingleRaceModeJob_Init(CSingleRaceModeJob *self)
{
    self->base.base.vt = &g_CSingleRaceModeJobVtbl.base;
    self->base.queue.head = self->base.queue.tail = 0;
    for (int i = 0; i < 54; i++) {
        self->states[i].run = s_states[i];
        self->states[i].adjust = 0;
    }
    self->base.table = g_singleRaceScriptTable;
    self->base.code = g_singleRaceScriptCode;
}

/* @from 0x00d434 */
void CSingleRaceModeJob_Fini(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00d444 */
void CSingleRaceModeJob_Delete(CSingleRaceModeJob *self)
{
    CSingleRaceModeJob_Fini(self);
    free(self);
}

/* @from 0x0093d0
   The mode works on a copy of what it may change; End puts it back. */
void CSingleRaceModeJob_Begin(CSingleRaceModeJob *self)
{
    const CGameSaveData *g = &g_gameSaveData;

    memcpy(self->recordTime, g->courseRecord, sizeof self->recordTime);
    memcpy(self->recordLapTime, g->lapRecord, sizeof self->recordLapTime);
    memcpy(self->recordSplits, g->courseRecordSectors, sizeof self->recordSplits);
    switch (g_selectedMode) {
    case RACE_KIND_TOUR:
        self->selectedCar = g->tourCar;
        self->carColour = g->tourCarColor;
        self->bgmMenuNo = g->tourBgmMenuNo;
        break;
    case RACE_KIND_SINGLE_RACE:
        self->selectedCar = g->singleRaceCar;
        self->selectedCourse = g->singleRaceCourse;
        self->carColour = g->singleRaceCarColor;
        self->bgmMenuNo = g->singleRaceBgmMenuNo;
        break;
    case RACE_KIND_TIME_ATTACK:
        self->selectedCar = g->timeAttackCar;
        self->selectedCourse = g->timeAttackCourse;
        self->carColour = g->timeAttackCarColor;
        self->bgmMenuNo = g->timeAttackBgmMenuNo;
        break;
    }
    self->tour = g->tourNumber;
    self->tourRace = g->tourRace;
    self->customTourMinutes = g->customTourMinutes;
    memcpy(self->tourFinishShown, g->tourFinishShown, sizeof self->tourFinishShown);
    for (int i = 0; i < 60; i++)
        self->carUnlockShown[i] = g->carUnlockShown[i] != 0;
    for (int i = 0; i < 28; i++)
        self->courseUnlockShown[i] = g->courseUnlockShown[i] != 0;
    for (int i = 0; i < 10; i++)
        self->distancePrizeShown[i] = g->distancePrizeShown[i] != 0;
    self->query12Answered = g->query12Answered != 0;
    self->gameCompleted = g->gameCompleted != 0;
    self->showGhost = g->showGhost != 0;
    memcpy(self->tourProgress, g->tourProgress, sizeof self->tourProgress);
    self->bonusUnlocked = g->bonusUnlocked != 0;
    self->distanceDriven = g->distanceDriven;
    self->useMiles = g->useMiles;
    self->playerName = g->name;
    mode_restart_script(&self->base);
}

/* @from 0x00968c
   The race goes on behind the console's own pause: its rules and its pause menu look at that
   themselves. */
int CSingleRaceModeJob_Step(CSingleRaceModeJob *self)
{
    if (!g_mainLoopJob->paused)
        mode_run_script(&self->base);
    switch (self->base.state) {
    case 8:
    case 17:
        if (g_mainLoopJob->paused)
            GetRulesResult();
        break;
    case 9:
        if (g_mainLoopJob->paused)
            StepRaceRulesAndEffects();
        break;
    case 21:
    case 22:
    case 23:
    case 26:
    case 28:
        break;
    default:
        ScreenMgr_UpdateScreens(&g_screenManager);
        break;
    }
    os_race_here((self->base.state == SCRIPT_RACE || self->base.state == SCRIPT_PAUSE) && RaceCanBeLeft());
    return 0;
}

/* @from 0x009868 */
void CSingleRaceModeJob_End(CSingleRaceModeJob *self)
{
    os_race_here(0);
    s_raceWay = OS_RACE_GO_ON;
    CSingleRaceModeJob_StoreRaceSetup(self);
}

/* @from 0x009884 */
void CSingleRaceModeJob_StoreRaceSetup(CSingleRaceModeJob *self)
{
    CGameSaveData *g = &g_gameSaveData;

    memcpy(g->courseRecord, self->recordTime, sizeof g->courseRecord);
    memcpy(g->lapRecord, self->recordLapTime, sizeof g->lapRecord);
    memcpy(g->courseRecordSectors, self->recordSplits, sizeof g->courseRecordSectors);
    g->tourNumber = self->tour;
    g->customTourMinutes = self->customTourMinutes;
    memcpy(g->tourFinishShown, self->tourFinishShown, sizeof g->tourFinishShown);
    for (int i = 0; i < 60; i++)
        g->carUnlockShown[i] = self->carUnlockShown[i];
    for (int i = 0; i < 28; i++)
        g->courseUnlockShown[i] = self->courseUnlockShown[i];
    for (int i = 0; i < 10; i++)
        g->distancePrizeShown[i] = self->distancePrizeShown[i];
    g->query12Answered = self->query12Answered;
    g->gameCompleted = self->gameCompleted;
    memcpy(g->tourProgress, self->tourProgress, sizeof g->tourProgress);
    if (g->rallyXBonus && g->gameCompleted)
        self->bonusUnlocked = true;
    g->bonusUnlocked = self->bonusUnlocked;
    g->distanceDriven = self->distanceDriven;
}

/* @from 0x009a44
   The menu has two courses fewer than the saved game: the original reads the first two of the next
   list in their place, and so they are kept here. */
void CSingleRaceModeJob_TakeFrontEndSetup(CSingleRaceModeJob *self)
{
    CMainMenuData o;

    CMainMenuData_Init(&o);
    menu_ask(&o);
    self->selectedCar = o.car;
    self->selectedCourse = o.course;
    self->carColour = o.carColor;
    self->tour = o.tour;
    self->tourRace = o.race;
    memcpy(self->tourCourses, o.customCourse, sizeof self->tourCourses);
    self->tourRaces = o.customCourseCount;
    self->customTourMinutes = o.customTourMinutes;
    for (int i = 0; i < 48; i++)
        self->tourFinishShown[i] = o.tourFinishShown[i];
    for (int i = 0; i < 60; i++)
        self->carUnlockShown[i] = o.carUnlockShown[i];
    for (int i = 0; i < 26; i++)
        self->courseUnlockShown[i] = o.courseUnlockShown[i];
    self->courseUnlockShown[26] = o.distancePrizeShown[0];
    self->courseUnlockShown[27] = o.distancePrizeShown[1];
    for (int i = 0; i < 10; i++)
        self->distancePrizeShown[i] = o.distancePrizeShown[i];
    self->bgmMenuNo = o.bgmMenuNo;
    self->nitroEndless = o.nitroEndless;
    self->showGhost = o.showGhost;
    self->query12Answered = o.query12Answered;
}

/* @from 0x009bbc */
void CSingleRaceModeJob_SingleRaceState0Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x009bc4 */
void CSingleRaceModeJob_SingleRaceState1Advance(CSingleRaceModeJob *self)
{
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00a940 */
void CSingleRaceModeJob_SingleRaceState2ReturnToMainMenu(CSingleRaceModeJob *self)
{
    (void)self;
    CGameModeJob_RequestMode(&g_gameModeJob, GAME_MODE_MAIN_MENU);
}

/* @from 0x009bf4 */
void CSingleRaceModeJob_SingleRaceState3ClearSaveStatus(CSingleRaceModeJob *self)
{
    (void)self;
    g_carPreviewLoading = false;
    g_carPreviewRequest = 0;
    g_carPreviewLoadingCar = 0;
    g_carPreviewActive = false;
    g_coursePreviewActive = false;
    g_coursePreviewRequest = 0;
    g_coursePreviewLoadingCourse = 0;
}

/* The tours of the menu are 1 to 47; any other number is the player's own tour. */
static bool is_custom_tour(const CSingleRaceModeJob *self)
{
    return self->tour < 1 || self->tour > 47;
}

/* The race of the player's own tour that is due: its course, for the chosen car. */
static void select_custom_race(CSingleRaceModeJob *self)
{
    self->selectedCourse = self->tourRace > 0 ? self->tourCourses[self->tourRace - 1] : self->tourRace;
    SelectSingleRace(self->selectedCourse, self->selectedCar);
}

/* The number of that race for the race to show, 0 for the last. */
static int custom_race_shown(const CSingleRaceModeJob *self)
{
    return self->tourRace < self->tourRaces ? self->tourRace : 0;
}

/* Races with endless nitrous have records of their own. */
static int race_record_slot(const CSingleRaceModeJob *self)
{
    return record_slot(self->selectedCar) + (self->nitroEndless ? 7 * 24 : 0);
}

/* The records the race is run against. */
static void choose_records(const CSingleRaceModeJob *self, int slot)
{
    g_chosenRecordLapTime = self->recordLapTime[slot];
    g_chosenRecordTime = self->recordTime[slot];
}

static void choose_splits(const CSingleRaceModeJob *self, int slot)
{
    for (int i = 0; i < 3; i++)
        memcpy(g_chosenRecordSplits[i], self->recordSplits[i][slot], sizeof g_chosenRecordSplits[i]);
}

/* The files of a won car and of the course it is presented on. */
static void show_won_car(void)
{
    CPackage *course = CSequence_FindScenePlayer(&g_sequence, "Course");
    CCarGetObjMenuData m;

    CCarGetObjMenuData_Init(&m);
    m.file[CAR_GET_CAR_MODEL][0] = CSequence_FindNamedData(&g_sequence, "Mdl");
    m.file[CAR_GET_TEXTURE][0] = CSequence_FindNamedData(&g_sequence, "Tex");
    m.file[CAR_GET_CLUT][0] = CSequence_FindNamedData(&g_sequence, "Clut");
    m.file[CAR_GET_COURSE_MODEL][0] = CPackage_FindFile(course, "Model");
    m.file[CAR_GET_TEX_VRAM][0] = CPackage_FindFile(course, "TexVram");
    m.file[CAR_GET_TEX_MEM][0] = CPackage_FindFile(course, "TexMem");
    m.file[CAR_GET_MAP_CLIP][0] = CPackage_FindFile(course, "MapClip");
    m.file[CAR_GET_EVENT][0] = CPackage_FindFile(course, "Event");
    m.file[CAR_GET_MAP_ENV_C][0] = CPackage_FindFile(course, "MapEnvC");
    m.file[CAR_GET_MAP_ENV_D][0] = CPackage_FindFile(course, "MapEnvD");
    m.file[CAR_GET_MOTION][0] = CPackage_FindFile(course, "Motion");
    m.file[CAR_GET_ROAD_AREA][0] = CPackage_FindFile(course, "RoadArea");
    m.file[CAR_GET_DANMEN][0] = CPackage_FindFile(course, "Danmen");
    m.file[CAR_GET_CAR_MOTION][0] = CPackage_FindFile(course, "CarMotion");
    m.file[CAR_GET_CAMERA_MOTION][0] = CPackage_FindFile(course, "CameraMotion");
    menu_give(&m);
}

/* The presentation of the cars just won, one after another; -1 ends it. */
static void step_won_car(void)
{
    int car = menu_take(MENU_TAKE_WON_CAR);

    if (car == 0 && !g_coursePreviewActive)
        car = g_coursePreviewRequest;
    if (car != 0) {
        g_coursePreviewRequest = car;
        if (!g_coursePreviewActive && !g_carPreviewLoading) {
            if (car == -1) {
                g_coursePreviewRequest = 0;
                g_coursePreviewActive = false;
                CSequence_ResetSequence(&g_sequence);
            } else {
                preview_load(car, SEQUENCE_SINGLE_RACE);
                g_coursePreviewLoadingCourse = car;
                g_coursePreviewActive = true;
            }
        }
    }
    if (g_coursePreviewActive && !CSequence_IsSequenceBusy(&g_sequence)) {
        g_coursePreviewActive = false;
        if (g_coursePreviewLoadingCourse == g_coursePreviewRequest) {
            g_coursePreviewRequest = 0;
            show_won_car();
        }
    }
}

/* @from 0x009c30
   The menu while the player sets up a race. Backing out keeps what was chosen (event 6). Starting
   takes it all, selects the race and fills in what the race is set up from; a time attack first reads
   the course's ghost from the stick (event 5, else 4). */
void CSingleRaceModeJob_SingleRaceState4SetupScreens(CSingleRaceModeJob *self)
{
    static const CarPreview preview = {
        &g_carPreviewLoading, &g_carPreviewRequest, &g_carPreviewLoadingCar, &g_carPreviewActive
    };
    CMainMenuData chosen;
    COptionMenuData options;

    self->randomA = game_random();
    self->randomB = game_random();
    preview_step(&preview);
    step_won_car();

    if (menu_take(MENU_TAKE_CHOICE) == 7)
        menu_wake();
    if (menu_take(MENU_TAKE_GROUP) == 2) {
        CSingleRaceModeJob_TakeFrontEndSetup(self);
        if (is_custom_tour(self))
            self->tour = 1;
        CSingleRaceModeJob_StoreRaceSetup(self);
        mode_push(&self->base, 6);
        return;
    }
    if (!g_screenManager.result)
        return;

    CMainMenuData_Init(&chosen);
    menu_ask(&chosen);
    g_selectedCourse = 2;
    g_selectedMode = chosen.mode;
    CSingleRaceModeJob_TakeFrontEndSetup(self);
    CSequence_ClearRivals(&g_sequence);
    COptionMenuData_Init(&options);
    menu_ask(&options);
    g_chosenEmblem[0] = options.bodyColour[self->selectedCar] - 1;
    g_chosenUseMiles = self->useMiles;
    g_chosenMusicMenu = self->bgmMenuNo;
    g_chosenSeed = game_random();
    g_chosenRivalSeed = game_random();
    self->customTour = false;
    switch (g_selectedMode) {
    case RACE_KIND_TOUR:
        if (is_custom_tour(self)) {
            self->customTour = true;
            select_custom_race(self);
        } else {
            SelectTourRace(self->tour, self->tourRace);
        }
        break;
    case RACE_KIND_SINGLE_RACE:
        SelectSingleRace(self->selectedCourse, self->selectedCar);
        break;
    case RACE_KIND_TIME_ATTACK:
        SelectTimeAttack(self->selectedCourse);
        break;
    }

    choose_records(self, race_record_slot(self));
    choose_splits(self, race_record_slot(self));
    g_chosenPlayers = 1;
    g_chosenCar[0] = self->selectedCar;
    g_chosenCarColour[0] = self->carColour - 1;
    g_chosenCarOption[0] = self->nitroEndless;
    g_chosenCar[1] = 0;
    g_chosenEmblem[1] = -1;
    g_chosenCarColour[1] = 0;
    g_chosenCarOption[1] = 0;
    ClearSecondCarAndGhosts();
    g_chosenMenuAnswer109 = self->showGhost;
    if (self->customTour) {
        g_chosenCustomTourMinutes = self->customTourMinutes;
        g_chosenCustomTourRace = custom_race_shown(self);
    } else {
        g_chosenCustomTourRace = -1;
    }
    g_bgmMenuNo = self->bgmMenuNo;
    if (selected_kind() != KIND_TIME_ATTACK || IsReverseCourse())
        mode_push(&self->base, 4);
    else
        mode_push(&self->base, 5);
}

/* @from 0x00a8f4 */
void CSingleRaceModeJob_SingleRaceState5Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00a8fc */
void CSingleRaceModeJob_SingleRaceState6WaitFrontEnd(CSingleRaceModeJob *self)
{
    if (g_screenManager.phase == 0)
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* The memory stick's slot for the ghost of the chosen course and car class. */
static int ghost_slot(const CSingleRaceModeJob *self)
{
    DbRow course = table_select(&g_courseDataBase, self->selectedCourse);

    return (table_byte(&g_courseDataBase, "SelectNum", course) - 1) * 7 + car_class(self->selectedCar) - 1;
}

/* @from 0x00ca54
   The ghosts have a slot for each course and car class. */
void CSingleRaceModeJob_SingleRaceState7ReadGhostStart(CSingleRaceModeJob *self)
{
    g_ghostBuffer = calloc(1, GHOST_SIZE);
    g_memoryStick.replayData = g_ghostBuffer;
    g_memoryStick.replaySize = GHOST_SIZE;
    MemoryStick_StartGhostLoad(&g_memoryStick, ghost_slot(self));
}

/* @from 0x00ccd4 */
void CSingleRaceModeJob_SingleRaceState8ReadGhostDone(CSingleRaceModeJob *self)
{
    if (!MemoryStick_StepGhostLoad(&g_memoryStick))
        return;
    if (MemoryStick_Succeeded(&g_memoryStick))
        LoadReplayIntoSecondPlayer(g_ghostBuffer, g_memoryStick.loadedSize);
    else
        ClearSecondCarAndGhosts();
    free(g_ghostBuffer);
    g_ghostBuffer = NULL;
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00a964
   Loads what the race needs behind the loading screen; a race kept from before is let go first. */
void CSingleRaceModeJob_SingleRaceState9MenuScreen(CSingleRaceModeJob *self)
{
    if (self->base.frames == 1) {
        CSequence_RunSequenceUntilIdle(&g_sequence);
        BuildRaceSetup();
        CSequence_StartSequence(&g_sequence, true);
    } else if (!CSequence_IsSequenceBusy(&g_sequence)) {
        mode_push(&self->base, MODE_EVENT_DONE);
    }
    ScreenMgr_ShowLoadingScreen(&g_screenManager);
}

/* @from 0x00aa10 */
void CSingleRaceModeJob_SingleRaceState10ScreenAndMusic(CSingleRaceModeJob *self)
{
    if (self->base.frames == 1) {
        BuildOtherCars();
        CSequence_StartSequence(&g_sequence, true);
        ScreenMgr_ShowLoadingScreen(&g_screenManager);
    } else if (!CSequence_IsSequenceBusy(&g_sequence)) {
        ScreenMgr_RestartLoadingScreen(&g_screenManager);
        StartRaceRules();
        mode_push(&self->base, MODE_EVENT_DONE);
    } else {
        ScreenMgr_ShowLoadingScreen(&g_screenManager);
    }
}

/* @from 0x00aac8 */
void CSingleRaceModeJob_SingleRaceState11StartRaceScene(CSingleRaceModeJob *self)
{
    HandSetupToRules();
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00ab18
   START, and leaving the game by HOME, open the pause menu. What was chosen in the port's own goes the same way. */
void CSingleRaceModeJob_SingleRaceState12RaceRunning(CSingleRaceModeJob *self)
{
    if (GetRulesResult()) {
        EndRaceKeepResults();
        if (IsGhostMode()) {
            CBgm_FadeOutGame(&g_bgm);
            mode_push(&self->base, MODE_EVENT_DONE);
        } else {
            CBgm_StopAndClear(&g_bgm);
            mode_push(&self->base, 8);
        }
        return;
    }
    if (TakeStartEvent() == 1) {
        self->bgmMenuNo = g_bgmMenuNo;
        CBgm_StartGame(&g_bgm, g_bgmMenuNo);
    }
    s_raceWay = os_race_take();
    if (s_raceWay || (CCustomController_Trig(&g_pad[0], PAD_START_INPUT | PAD_HOME_INPUT) && IsRaceRunning())) {
        g_mainLoopJob->pauseMenuOpen = true;
        CBgm_PauseMusic(&g_bgm);
        mode_push(&self->base, 7);
    }
}

/* @from 0x00ac54 */
void CSingleRaceModeJob_SingleRaceState13Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00ac5c */
void CSingleRaceModeJob_SingleRaceState14PauseMenu(CSingleRaceModeJob *self)
{
    int answer;

    if (!s_raceWay)
        s_raceWay = os_race_take();
    answer = s_raceWay == OS_RACE_RESTART ? PAUSE_RETRY : s_raceWay == OS_RACE_QUIT ? PAUSE_TO_MENU : StepRaceRulesAndEffects();
    s_raceWay = OS_RACE_GO_ON;
    switch (answer) {
    case PAUSE_CONTINUE:
        g_mainLoopJob->pauseMenuOpen = false;
        CBgm_ResumeMusic(&g_bgm);
        mode_push(&self->base, 6);
        break;
    case PAUSE_RETIRE:
        CStreamBase_Stop(&g_bgm.base);
        mode_push(&self->base, 10);
        break;
    case PAUSE_TO_MENU:
        if (self->customTour)
            self->tour = 1;
        g_selectedCourse = 2;
        CBgm_StopAndClear(&g_bgm);
        mode_push(&self->base, 9);
        break;
    case PAUSE_RETRY:
        CBgm_StopAndClear(&g_bgm);
        mode_push(&self->base, 11);
        break;
    }
}

/* @from 0x00ad84 */
void CSingleRaceModeJob_SingleRaceState15Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00ad8c */
void CSingleRaceModeJob_SingleRaceState16Replay(CSingleRaceModeJob *self)
{
    if (self->base.frames == 1)
        AbandonRace();
    if (GetRulesResult()) {
        EndRaceKeepResults();
        mode_push(&self->base, MODE_EVENT_DONE);
        g_mainLoopJob->pauseMenuOpen = false;
    }
}

/* @from 0x00ae1c */
void CSingleRaceModeJob_SingleRaceState17LeaveRaceScene(CSingleRaceModeJob *self)
{
    EndRace();
    CSequence_ResetSequence(&g_sequence);
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00ae78 */
void CSingleRaceModeJob_SingleRaceState18BranchFinished(CSingleRaceModeJob *self)
{
    mode_push(&self->base, IsGhostMode() ? MODE_EVENT_DONE : 8);
}

/* @from 0x00aee8 */
void CSingleRaceModeJob_SingleRaceState19StartResultScreen(CSingleRaceModeJob *self)
{
    MarkSetupFromReplay();
    CBgm_StartReplay(&g_bgm);
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00af44 */
void CSingleRaceModeJob_SingleRaceState20StartReplayScene(CSingleRaceModeJob *self)
{
    HandSetupToRules();
    self->menuRequested = false;
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00af98 */
void CSingleRaceModeJob_SingleRaceState21ReplayRunning(CSingleRaceModeJob *self)
{
    if (CCustomController_PressedCircleOrCross(&g_pad[0])) {
        self->menuRequested = true;
        AbandonRace();
        CBgm_FadeOutReplay(&g_bgm);
    }
    if (GetRulesResult())
        mode_push(&self->base, self->menuRequested ? 12 : MODE_EVENT_DONE);
}

/* @from 0x00b04c */
void CSingleRaceModeJob_SingleRaceState22CloseRaceScene(CSingleRaceModeJob *self)
{
    EndRaceKeepResults();
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00b09c */
void CSingleRaceModeJob_SingleRaceState23LeaveRaceSceneStopMusic(CSingleRaceModeJob *self)
{
    EndRaceKeepResults();
    EndRace();
    CSequence_ResetSequence(&g_sequence);
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* A race of one of the menu's tours. */
static bool is_tour_kind(int kind)
{
    return kind == KIND_TOUR || kind == KIND_TOUR_LAST;
}

/* What the race does for the tour. Returns whether the game is completed with it. */
static bool judge_tour_race(CSingleRaceModeJob *self, CRaceResultData *m)
{
    CDataBase *races = &g_raceDataBase;
    DbRow race = g_sequence.race;

    self->customTourDone = false;
    if (!is_tour_kind(selected_kind())) {
        if (self->tourRace < self->tourRaces) {
            m->tourOutcome = OUTCOME_NEXT_RACE;
        } else {
            m->tourOutcome = OUTCOME_TOUR_DONE;
            self->customTourDone = true;
        }
        return false;
    }
    m->tourOutcome = OUTCOME_NOT_QUALIFIED;
    if (table_byte(races, "QualifyPos", race) < m->place)
        return false;
    switch (table_byte(races, "TourExtra", race)) {
    case 1:
        m->tourOutcome = OUTCOME_NEXT_RACE;
        if (self->tourProgress[self->tour] < self->tourRace)
            self->tourProgress[self->tour] = self->tourRace;
        return false;
    case 2:
        m->tourOutcome = OUTCOME_TOUR_DONE;
        self->tourProgress[self->tour] = 10;
        return false;
    case 3:                             /* the tour that completes the game */
        m->tourOutcome = OUTCOME_TOUR_DONE;
        self->tourProgress[self->tour] = 10;
        return true;
    }
    return false;
}

/* @from 0x00b100
   Works out the records and the outcome of the race, and opens the result menu: with the ending, when
   it was the last race of the tour that completes the game. */
void CSingleRaceModeJob_SingleRaceState24Result(CSingleRaceModeJob *self)
{
    const RaceResult *race = &g_raceResult;
    int time = race->time[race->me];
    int slot = race_record_slot(self);
    CResultMenuData menu;
    CRaceResultData m;
    bool gameDone;

    CResultMenuData_Init(&menu);
    menu.mode = g_selectedMode;
    menu.useMiles = self->useMiles;
    menu.finished = time > 0;
    menu.ghostSavable = false;
    if (selected_kind() == KIND_TIME_ATTACK && IsNewGhost() && !IsReverseCourse() && !self->nitroEndless) {
        g_newGhostResult = 1;
        menu.ghostSavable = true;
    }
    ScreenMgr_SetResultMenu(&g_screenManager, &menu);

    CRaceResultData_Init(&m);
    m.place = race->me + 1;
    m.car = self->selectedCar;
    m.course = self->selectedCourse;
    m.tour = self->tour;
    m.race = self->tourRace;
    m.raceTime = time / 3;
    for (int i = 0; i < 6; i++)
        m.laps[i] = m.lapMs[i] = 0;
    m.bestLap = -1;
    for (int i = 0; i < 3; i++) {
        int lap = race->best[i];

        m.laps[i] = lap / 3;
        if (lap > 0 && (uint32_t)lap < (uint32_t)self->recordLapTime[slot]) {
            self->recordLapTime[slot] = lap;
            m.bestLap = i + 1;
        }
    }
    for (int i = 0; i < 3; i++)
        m.lapMs[i] = rr_f2i(race->lap[i] * 1000.0f);
    m.average = (int32_t)((uint32_t)(m.lapMs[0] + m.lapMs[1] + m.lapMs[2]) / 3);
    if (race->lap[2] <= 0.0f)
        m.average = 0;
    m.newRecord = time > 0 && (uint32_t)time < (uint32_t)self->recordTime[slot];
    if (m.newRecord) {
        self->recordTime[slot] = time;
        for (int i = 0; i < 3; i++)
            memcpy(self->recordSplits[i][slot], race->rec[i], sizeof race->rec[i]);
    }
    m.record = (int32_t)((uint32_t)self->recordTime[slot] / 3);
    m.text[0] = 0;
    gameDone = judge_tour_race(self, &m);
    if (m.raceTime && (is_tour_kind(selected_kind()) || self->customTour))
        self->distanceDriven += DbShort(table_text(&g_courseDataBase, "SelectLength", selected_course())) * 3;
    m.customTourMinutes = self->customTourMinutes;
    m.customTourRaces = self->tourRaces;
    ScreenMgr_SetRaceResult(&g_screenManager, &m);
    choose_splits(self, slot);
    choose_records(self, slot);
    if (gameDone) {
        self->gameCompleted = true;
        ScreenMgr_RequestMenu(&g_screenManager, SCREEN_ENDING);
    } else {
        ScreenMgr_RequestMenu(&g_screenManager, SCREEN_RESULT_MENU);
    }
}

/* @from 0x00bb14
   The race just run is kept as a replay for as long as the menu is open. */
void CSingleRaceModeJob_SingleRaceState25BuildRaceData(CSingleRaceModeJob *self)
{
    ScreenMgr_ShowLoadingScreen(&g_screenManager);
    if (g_screenManager.phase == 4) {
        ScreenMgr_RestartLoadingScreen(&g_screenManager);
        self->ghostSaveSize = GHOST_SIZE;
        self->ghostSaveBuffer = calloc(1, GHOST_SIZE);
        SaveRaceSetupAndGhosts(self->ghostSaveBuffer, &self->ghostSaveFirstEnd, &self->ghostSaveSize);
        mode_push(&self->base, MODE_EVENT_DONE);
    }
}

/* @from 0x00bbb8 */
void CSingleRaceModeJob_SingleRaceState26Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

static void free_ghost_save(CSingleRaceModeJob *self)
{
    free(self->ghostSaveBuffer);
    self->ghostSaveBuffer = NULL;
}

/* A tour of the player's own that is left before its end is given up. */
static void leave_custom_tour(CSingleRaceModeJob *self)
{
    if (self->customTour && !self->customTourDone)
        self->tour = 1;
}

/* @from 0x00bbc0
   The menu shows the replay (event 16) or saves the replay or the ghost (15, 17), and is left by
   racing again (13), on to the tour's next race (14), or back to the menus (9). */
void CSingleRaceModeJob_SingleRaceState27ResultMenu(CSingleRaceModeJob *self)
{
    CResultMenuData chosen;

    switch (menu_take(MENU_TAKE_CHOICE)) {
    case 1:
        mode_push(&self->base, 16);
        break;
    case 2:
        mode_push(&self->base, 15);
        break;
    case 3:
    case 4:
        mode_push(&self->base, 17);
        break;
    }
    if (!g_screenManager.result)
        return;

    CResultMenuData_Init(&chosen);
    menu_ask(&chosen);
    switch (chosen.mode) {
    case RESULT_RETRY:
        free_ghost_save(self);
        mode_push(&self->base, 13);
        break;
    case RESULT_NEXT_RACE:
        free_ghost_save(self);
        self->tourRace++;
        if (self->customTour) {
            select_custom_race(self);
            g_chosenCustomTourRace = custom_race_shown(self);
        } else {
            SelectTourRace(self->tour, self->tourRace);
        }
        g_chosenMusicMenu = -1;
        choose_records(self, race_record_slot(self));
        mode_push(&self->base, 14);
        break;
    case RESULT_TO_MENU:
        free_ghost_save(self);
        g_selectedCourse = 2;
        leave_custom_tour(self);
        mode_push(&self->base, 9);
        break;
    case RESULT_TO_CHOICE:
        free_ghost_save(self);
        switch (g_selectedMode) {
        case RACE_KIND_TOUR:
            g_selectedCourse = 5;
            break;
        case RACE_KIND_TIME_ATTACK:
            g_selectedCourse = 3;
            break;
        case RACE_KIND_SINGLE_RACE:
        default:
            g_selectedCourse = 4;
            break;
        }
        leave_custom_tour(self);
        mode_push(&self->base, 9);
        break;
    }
}

/* @from 0x00c0bc */
void CSingleRaceModeJob_SingleRaceState28Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* The title of a saved replay or ghost: the course, the car with its class, and the time in
   milliseconds. The special cars have no class to show. */
static void write_ghost_title(const CSingleRaceModeJob *self, DbRow courseRow, int time)
{
    DbRow carRow = table_select(&g_carDataBase, self->selectedCar);
    int carClass = table_byte(&g_carDataBase, "Class", carRow);
    const char *course = table_text(&g_courseDataBase, "CourseName", courseRow);
    const char *car = table_text(&g_carDataBase, "CarFullName", carRow);
    int minutes = time / 60000;
    int seconds = time / 1000 % 60;
    int ms = time % 1000;

    if (carClass == CAR_CLASS_SPECIAL)
        snprintf(g_ghostSaveText, sizeof g_ghostSaveText, g_ghostSaveTitleFormat[GetLanguage()], course, car,
                minutes, seconds, ms);
    else
        snprintf(g_ghostSaveText, sizeof g_ghostSaveText, g_ghostSaveClassFormat[GetLanguage()], course, carClass,
                car, minutes, seconds, ms);
}

/* @from 0x00c0c4
   The replay: the race with both records of input. */
void CSingleRaceModeJob_SingleRaceState29SaveGhostStart(CSingleRaceModeJob *self)
{
    write_ghost_title(self, selected_course(), g_raceResult.time[g_raceResult.me] / 3);
    g_memoryStick.replayData = self->ghostSaveBuffer;
    g_memoryStick.replaySize = self->ghostSaveSize;
    g_memoryStick.replayText = g_ghostSaveText;
    MemoryStick_StartReplaySave(&g_memoryStick);
}

/* @from 0x00c4b4 */
void CSingleRaceModeJob_SingleRaceState30SaveGhostDone(CSingleRaceModeJob *self)
{
    if (MemoryStick_StepReplaySave(&g_memoryStick)) {
        menu_wake();
        mode_push(&self->base, MODE_EVENT_DONE);
    }
}

/* @from 0x00c538 */
void CSingleRaceModeJob_SingleRaceState31Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00c540
   The ghost: the race with the first record only. */
void CSingleRaceModeJob_SingleRaceState32SaveGhostSlotStart(CSingleRaceModeJob *self)
{
    write_ghost_title(self, table_select(&g_courseDataBase, self->selectedCourse), g_raceResult.time[0] / 3);
    g_memoryStick.replayData = self->ghostSaveBuffer;
    g_memoryStick.replaySize = self->ghostSaveFirstEnd;
    g_memoryStick.replayText = g_ghostSaveText;
    MemoryStick_StartGhostSave(&g_memoryStick, ghost_slot(self));
}

/* @from 0x00c9c8 */
void CSingleRaceModeJob_SingleRaceState33SaveGhostSlotDone(CSingleRaceModeJob *self)
{
    if (MemoryStick_StepGhostSave(&g_memoryStick)) {
        menu_wake();
        mode_push(&self->base, MODE_EVENT_DONE);
    }
}

/* @from 0x00ca4c */
void CSingleRaceModeJob_SingleRaceState34Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00cdb0 */
void CSingleRaceModeJob_SingleRaceState35StickOpStart(CSingleRaceModeJob *self)
{
    (void)self;
    MemoryStick_StartFreeSpaceQuery(&g_memoryStick);
}

/* @from 0x00cdd0 */
void CSingleRaceModeJob_SingleRaceState36StickOpDone(CSingleRaceModeJob *self)
{
    if (MemoryStick_StepFreeSpaceQuery(&g_memoryStick)) {
        menu_wake();
        mode_push(&self->base, MODE_EVENT_DONE);
    }
}

/* @from 0x00ce54 */
void CSingleRaceModeJob_SingleRaceState37Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00ce5c */
void CSingleRaceModeJob_SingleRaceState38StickOpBegin(CSingleRaceModeJob *self)
{
    (void)self;
    MemoryStick_StartVerify(&g_memoryStick);
}

/* @from 0x00ce7c */
void CSingleRaceModeJob_SingleRaceState39StickOpResult(CSingleRaceModeJob *self)
{
    if (!MemoryStick_StepVerify(&g_memoryStick))
        return;
    mode_push(&self->base,
            !g_memoryStick.broken && MemoryStick_Succeeded(&g_memoryStick) ? SUCCEEDED : FAILED);
}

/* @from 0x00cf30 */
void CSingleRaceModeJob_SingleRaceState40Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00cf38 */
void CSingleRaceModeJob_SingleRaceState41SaveStart(CSingleRaceModeJob *self)
{
    (void)self;
    MemoryStick_StartSave(&g_memoryStick, false);
}

/* @from 0x00cf5c */
void CSingleRaceModeJob_SingleRaceState42SaveDone(CSingleRaceModeJob *self)
{
    if (!MemoryStick_StepSave(&g_memoryStick))
        return;
    mode_push(&self->base, MemoryStick_Succeeded(&g_memoryStick) ? SUCCEEDED : FAILED);
}

/* @from 0x00cff4 */
void CSingleRaceModeJob_SingleRaceState43Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00cffc
   Nothing new to save (event 20); or a save, first checking that the one on the stick is this game's
   own (event 19), but not when a stick was put in meanwhile or the game was never saved (event 21). */
void CSingleRaceModeJob_SingleRaceState44AutosaveDecision(CSingleRaceModeJob *self)
{
    CSingleRaceModeJob_StoreRaceSetup(self);
    if (!HasUnsavedChanges())
        mode_push(&self->base, 20);
    else if (WasStickInserted() || !g_gameSaveData.gameSaved)
        mode_push(&self->base, 21);
    else
        mode_push(&self->base, 19);
}

/* @from 0x00d0b8 */
void CSingleRaceModeJob_SingleRaceState45SecondSaveStart(CSingleRaceModeJob *self)
{
    (void)self;
    MemoryStick_StartSave(&g_memoryStick, true);
}

/* @from 0x00d0dc */
void CSingleRaceModeJob_SingleRaceState46SecondSaveDone(CSingleRaceModeJob *self)
{
    if (!MemoryStick_StepSave(&g_memoryStick))
        return;
    mode_push(&self->base, MemoryStick_Succeeded(&g_memoryStick) ? SUCCEEDED : FAILED);
}

/* @from 0x00d174 */
void CSingleRaceModeJob_SingleRaceState47Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00d17c */
void CSingleRaceModeJob_SingleRaceState48LinkStart(CSingleRaceModeJob *self)
{
    (void)self;
    OpenErrorDialog(&g_msgDialog, g_memoryStick.result);
}

/* @from 0x00d1a4 */
void CSingleRaceModeJob_SingleRaceState49LinkDone(CSingleRaceModeJob *self)
{
    if (StepDialog(&g_msgDialog))
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00d200 */
void CSingleRaceModeJob_SingleRaceState50Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00d208
   Without a save the game stops saving by itself, and says so. */
void CSingleRaceModeJob_SingleRaceState51SecondLinkStart(CSingleRaceModeJob *self)
{
    (void)self;
    g_gameSaveData.autoSave = 0;
    OpenMessageDialog(&g_msgDialog, 1);
}

/* @from 0x00d234 */
void CSingleRaceModeJob_SingleRaceState52SecondLinkDone(CSingleRaceModeJob *self)
{
    if (StepDialog(&g_msgDialog))
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x00d290 */
void CSingleRaceModeJob_SingleRaceState53Idle(CSingleRaceModeJob *self)
{
    (void)self;
}

/* @from 0x00d39c */
void CSingleRaceModeJob_RunState(CSingleRaceModeJob *self, int state)
{
    self->states[state].run(self);
}

/* @from 0x00d404 */
void CSingleRaceModeJob_LeaveState(CSingleRaceModeJob *self)
{
    mode_push(&self->base, MODE_EVENT_LEAVE);
}
