/* MainMenuModeJob.c: the main menu mode: fills the menu, keeps what is changed in it, and starts the
   mode the player chooses. */
#include <stdlib.h>
#include <string.h>

#include "mode_int.h"
#include "sequence/GameSaveData.h"
#include "sequence/MainMenuModeJob.h"
#include "system/MainLoopJob.h"

/* What the menu answers (g_menuChoice). */
enum {
    CHOICE_NONE = 1,
    CHOICE_BUSY = 2,
    CHOICE_TOUR = 3,
    CHOICE_SINGLE_RACE = 4,
    CHOICE_TIME_ATTACK = 5,
    CHOICE_WIRELESS_HOST = 6,
    CHOICE_WIRELESS_JOIN = 7,
    CHOICE_OPTION = 8,
    CHOICE_SAVE_LOAD = 9
};

int32_t g_selectedCourse = 1;
int32_t g_selectedMode = 1;
int32_t g_menuChoice = 1;

const CModeJobVtbl g_CMainMenuModeJobVtbl = {
    { (void (*)(CJob *))CMainMenuModeJob_Begin, (int (*)(CJob *))CMainMenuModeJob_Step,
      (void (*)(CJob *))CMainMenuModeJob_End },
    (void (*)(CModeJob *, int))CMainMenuModeJob_RunState,
    (void (*)(CModeJob *))CMainMenuModeJob_LeaveState,
    (void (*)(CModeJob *))CMainMenuModeJob_Fini,
    (void (*)(CModeJob *))CMainMenuModeJob_Delete,
};

static void (*const s_states[9])(CMainMenuModeJob *) = {
    CMainMenuModeJob_StateOpenMenu,
    CMainMenuModeJob_StateWaitScreensReady,
    CMainMenuModeJob_StateIdle2,
    CMainMenuModeJob_StateMenu,
    CMainMenuModeJob_StateIdle4,
    CMainMenuModeJob_StateSaveStart,
    CMainMenuModeJob_StateSaveDone,
    CMainMenuModeJob_StateIdle7,
    CMainMenuModeJob_StateLeaveForMode,
};

/* @from 0x0078a0 0x0079f4 */
void CMainMenuModeJob_Init(CMainMenuModeJob *self)
{
    self->base.base.vt = &g_CMainMenuModeJobVtbl.base;
    self->base.queue.head = self->base.queue.tail = 0;
    for (int i = 0; i < 9; i++) {
        self->states[i].run = s_states[i];
        self->states[i].adjust = 0;
    }
    self->base.table = g_mainMenuScriptRanges;
    self->base.code = g_mainMenuScriptCode;
}

/* @from 0x008800 */
void CMainMenuModeJob_Fini(CMainMenuModeJob *self)
{
    (void)self;
}

/* @from 0x008810 */
void CMainMenuModeJob_Delete(CMainMenuModeJob *self)
{
    CMainMenuModeJob_Fini(self);
    free(self);
}

/* @from 0x007b48 */
void CMainMenuModeJob_Begin(CMainMenuModeJob *self)
{
    mode_restart_script(&self->base);
}

/* @from 0x007b60 */
int CMainMenuModeJob_Step(CMainMenuModeJob *self)
{
    if (!g_mainLoopJob->paused)
        mode_run_script(&self->base);
    if (self->base.state != 2)
        ScreenMgr_UpdateScreens(&g_screenManager);
    return 0;
}

/* @from 0x007ccc */
void CMainMenuModeJob_End(CMainMenuModeJob *self)
{
    (void)self;
}

/* @from 0x007cd4 */
void CMainMenuModeJob_StateOpenMenu(CMainMenuModeJob *self)
{
    CMainMenuModeJob_FillScreenSettings(self);
}

/* @from 0x007cf0 */
void CMainMenuModeJob_StateWaitScreensReady(CMainMenuModeJob *self)
{
    if (g_screenManager.phase == 4) {
        ScreenMgr_RestartLoadingScreen(&g_screenManager);
        mode_push(&self->base, MODE_EVENT_DONE);
    } else if (self->base.frames >= 2) {
        ScreenMgr_ShowLoadingScreen(&g_screenManager);
    }
}

/* The main menu may count on a saved game and a stick. */
static void set_save_present(void)
{
    CSaveMenuData save;

    CSaveMenuData_Init(&save);
    save.dataPresent = true;
    save.stickInserted = true;
    ScreenMgr_SetSaveMenuData(&g_screenManager, &save);
}

/* The chosen car, course and colour of each kind of race, the music, and what the menu has shown.
   A menu that is open already keeps its kind of race and its page. */
static void fill_choices(void)
{
    const CGameSaveData *g = &g_gameSaveData;
    CMainMenuData a;

    CMainMenuData_Init(&a);
    if (g_screenManager.phase == 4) {
        menu_ask(&a);
        g_selectedMode = a.mode;
        g_selectedCourse = -1;
    }
    a.mode = g_selectedMode;
    a.startPage = g_selectedCourse;
    switch (a.mode) {
    case RACE_KIND_TOUR:
        a.car = g->tourCar;
        a.carColor = g->tourCarColor;
        break;
    case RACE_KIND_SINGLE_RACE:
        a.car = g->singleRaceCar;
        a.course = g->singleRaceCourse;
        a.carColor = g->singleRaceCarColor;
        break;
    case RACE_KIND_TIME_ATTACK:
        a.car = g->timeAttackCar;
        a.course = g->timeAttackCourse;
        a.carColor = g->timeAttackCarColor;
        break;
    case RACE_KIND_WIRELESS:
        a.car = g->wirelessCar;
        a.course = g->wirelessTeam;
        a.carColor = g->wirelessCarColor;
        break;
    }
    a.tour = g->tourNumber;
    a.race = g->tourRace;
    a.customTourMinutes = g->customTourMinutes;
    for (int i = 0; i < 48; i++)
        a.tourFinishShown[i] = g->tourFinishShown[i];
    for (int i = 0; i < 60; i++)
        a.carUnlockShown[i] = g->carUnlockShown[i] != 0;
    /* The saved game has room for two more courses than the menu. */
    for (int i = 0; i < 26; i++)
        a.courseUnlockShown[i] = g->courseUnlockShown[i] != 0;
    for (int i = 0; i < 10; i++)
        a.distancePrizeShown[i] = g->distancePrizeShown[i] != 0;
    switch (g->selectedMode) {
    case RACE_KIND_TOUR:
        a.bgmMenuNo = g->tourBgmMenuNo;
        break;
    case RACE_KIND_SINGLE_RACE:
        a.bgmMenuNo = g->singleRaceBgmMenuNo;
        break;
    case RACE_KIND_TIME_ATTACK:
        a.bgmMenuNo = g->timeAttackBgmMenuNo;
        break;
    case RACE_KIND_WIRELESS:
        a.bgmMenuNo = g->wirelessBgmMenuNo;
        break;
    }
    a.query12Answered = g->query12Answered != 0;
    a.gameCompleted = g->gameCompleted != 0;
    a.showGhost = g->showGhost != 0;
    ScreenMgr_SetMainMenuData(&g_screenManager, &a);
}

static void fill_progress(void)
{
    const CGameSaveData *g = &g_gameSaveData;
    CMainMenuSetData r;

    CMainMenuSetData_Init(&r);
    for (int i = 0; i < 48; i++)
        r.tourProgress[i] = g->tourProgress[i];
    r.bonusUnlocked = g->bonusUnlocked != 0;
    r.distanceMiles = (float)g->distanceDriven / 1609.34f;
    r.gamesPlayed = g->gamesPlayed;
    ScreenMgr_SetMainMenuSetData(&g_screenManager, &r);
}

/* @from 0x007d80 */
void CMainMenuModeJob_FillScreenSettings(CMainMenuModeJob *self)
{
    CWirelessLanSwitchData wireless;
    COptionMenuData options;
    CMusicPlayerData music;

    (void)self;
    fill_choices();
    fill_progress();

    CWirelessLanSwitchData_Init(&wireless);
    wireless.linkUsable = true;
    ScreenMgr_SetWirelessLanSwitch(&g_screenManager, &wireless);

    options_from_game(&options);
    ScreenMgr_SetMainMenuOptions(&g_screenManager, &options);

    CMusicPlayerData_Init(&music);
    music.disc = g_gameSaveData.disc;
    music.track = g_gameSaveData.demo;
    ScreenMgr_SetMusicPlayerData(&g_screenManager, &music);
    ScreenMgr_RequestMenu(&g_screenManager, SCREEN_MAIN_MENU);
}

/* @from 0x00823c */
void CMainMenuModeJob_StateIdle2(CMainMenuModeJob *self)
{
    (void)self;
}

/* A new game: everything as at first but the options, and the name just entered. */
static void start_new_game(void)
{
    CGameSaveData *g = &g_gameSaveData;
    int volume1 = g->soundVolumeCh1;
    int volume0 = g->soundVolumeCh0;
    int volume2 = g->soundVolumeCh2;
    int autoSave = g->autoSave;
    int titleMenuFlag = g->titleMenuFlag;
    int kept15712 = g->setOnNewGame15712;
    int useMiles = g->useMiles;
    int padLayout = g->padLayout;
    COptionMenuData o;

    CGameSaveData_InitNewGame(g);
    g->soundVolumeCh1 = volume1;
    g->soundVolumeCh0 = volume0;
    g->soundVolumeCh2 = volume2;
    g->autoSave = autoSave;
    g->titleMenuFlag = titleMenuFlag;
    g->setOnNewGame15712 = kept15712;
    g->useMiles = useMiles;
    g->padLayout = padLayout;
    CGameSaveData_ApplySettings(g);

    COptionMenuData_Init(&o);
    menu_ask(&o);
    g->autoSave = o.autoSave;
    memcpy(g->name, o.playerName, sizeof g->name);
}

/* @from 0x008244
   The menu runs until its answer is a mode. On the way it may start a new game (event 4: it is saved),
   or hear the code that opens everything. */
void CMainMenuModeJob_StateMenu(CMainMenuModeJob *self)
{
    CMainMenuData s;
    int choice;

    if (menu_take(MENU_TAKE_CHOICE) == 1) {
        start_new_game();
        CMainMenuModeJob_FillScreenSettings(self);
        mode_push(&self->base, 4);
    }
    choice = menu_take(MENU_TAKE_GROUP);
    if (g_menuChoice != choice)
        g_menuChoice = choice;
    if (menu_take(MENU_TAKE_CODE) == 1) {
        CGameSaveData_UnlockAll(&g_gameSaveData);
        set_save_present();
        CMainMenuModeJob_FillScreenSettings(self);
    }
    if (g_menuChoice == CHOICE_NONE || g_menuChoice == CHOICE_BUSY)
        return;

    CMainMenuData_Init(&s);
    menu_ask(&s);
    g_selectedMode = s.mode;
    g_selectedCourse = s.startPage;
    set_save_present();
    g_gameSaveData.autoSave = menu_auto_save();
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x0085a4 */
void CMainMenuModeJob_StateIdle4(CMainMenuModeJob *self)
{
    (void)self;
}

/* @from 0x0085ac */
void CMainMenuModeJob_StateSaveStart(CMainMenuModeJob *self)
{
    (void)self;
    MemoryStick_StartSave(&g_memoryStick, false);
}

/* @from 0x0085d0 */
void CMainMenuModeJob_StateSaveDone(CMainMenuModeJob *self)
{
    if (!MemoryStick_StepSave(&g_memoryStick))
        return;
    menu_tell_stick(true);
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x0086b8 */
void CMainMenuModeJob_StateIdle7(CMainMenuModeJob *self)
{
    (void)self;
}

/* @from 0x0086c0 */
void CMainMenuModeJob_StateLeaveForMode(CMainMenuModeJob *self)
{
    int mode;

    (void)self;
    switch (g_menuChoice) {
    case CHOICE_TOUR:
        mode = GAME_MODE_TOUR;
        break;
    case CHOICE_SINGLE_RACE:
    default:
        mode = GAME_MODE_SINGLE_RACE;
        break;
    case CHOICE_TIME_ATTACK:
        mode = GAME_MODE_TIME_ATTACK;
        break;
    case CHOICE_WIRELESS_HOST:
    case CHOICE_WIRELESS_JOIN:
        mode = GAME_MODE_WIRELESS_BATTLE;
        break;
    case CHOICE_OPTION:
        mode = GAME_MODE_OPTION;
        break;
    case CHOICE_SAVE_LOAD:
        mode = GAME_MODE_SAVE_LOAD;
        break;
    }
    CGameModeJob_RequestMode(&g_gameModeJob, mode);
}

/* @from 0x008768 */
void CMainMenuModeJob_RunState(CMainMenuModeJob *self, int state)
{
    self->states[state].run(self);
}

/* @from 0x0087d0 */
void CMainMenuModeJob_LeaveState(CMainMenuModeJob *self)
{
    mode_push(&self->base, MODE_EVENT_LEAVE);
}
