/* ScreenManager.c: opens, feeds, steps and closes the menus, and owns them. */
#include <stdlib.h>

#include "rr/rr_gfx.h"
#include "rr/rr_os.h"
#include "sequence/ScreenManager.h"
#include "sequence/SequenceManager.h"
#include "sound/Bgm.h"
#include "sound/MenuBgm.h"
#include "system/DialogFont.h"
#include "system/CustomController.h"
#include "system/Language.h"
#include "system/MoviePlayer.h"

/* ScreenMgr.phase */
enum { PHASE_CLOSED, PHASE_OPEN, PHASE_LOADING, PHASE_SET_UP, PHASE_RUNNING, PHASE_CLOSING };

enum { PAD_START_INPUT = 2, ENDING_MOVIE = 12 };

ScreenMgr g_screenManager;
CPackage g_menuPackage;
CStartMenu g_startMenu;
CMainMenu g_mainMenu;
CPauseMenu g_pauseMenu;
CResultMenu g_resultMenu;
CEndRoll *g_endRoll;
CLoading g_loadingScreen;
CPackage g_messagePackage;
const void *g_messageText;
const void *g_messageTexture;
CStartMenuData g_startMenuSettings;
CMainMenuData g_mainMenuData;
CMainMenuSetData g_mainMenuRecords;
CWirelessLanSwitchData g_mainMenuFlags;
COptionMenuData g_mainMenuOptions;
CMusicPlayerData g_musicPlayerSettings;
CSaveMenuData g_saveMenuData;
CPauseMenuData g_pauseMenuSettings;
CResultMenuData g_resultMenuData;
CRaceResultData g_raceResultData;
CWirelessRaceResultData g_wirelessRaceResultData;
int32_t g_closeWaitFrames;

/* @from 0x017bd4 */
CMainMenu *GetMainMenu(void)
{
    return &g_mainMenu;
}

/* ---- the loading screen and the messages ---- */
/* @from 0x017be0 */
void ScreenMgr_MarkPackageLoaded(ScreenMgr *self)
{
    if (!self->packageLoaded) {
        self->packageLoaded = 1;
        self->loadingScreenPending = 0;
    }
}

/* @from 0x017bfc
   The first time after it was asked for, the loading screen is opened with its movie and pictures. */
void ScreenMgr_ShowLoadingScreen(ScreenMgr *self)
{
    if (self->loadingScreenPending) {
        self->loadingScreenPending = 0;
        const SwgData *movie = CPackage_FindFile(&g_menuPackage, "Swg");
        CLoading_Setup(&g_loadingScreen, movie, CPackage_FindFile(&g_menuPackage, "SwgTex"));
    }
    CBaseMenu_Step(&g_loadingScreen.base);
}

/* @from 0x017c88
   Loading is over: closes the loading screen, and the next one starts from its beginning. */
void ScreenMgr_RestartLoadingScreen(ScreenMgr *self)
{
    self->loadingScreenPending = 1;
    g_loadingScreen.restartRequested = true;
    CLoading_Close(&g_loadingScreen);
}

/* @from 0x017cb8 */
void ScreenMgr_ClearPackageLoaded(ScreenMgr *self)
{
    if (self->packageLoaded)
        self->packageLoaded = 0;
}

/* @from 0x017ccc */
void ScreenMgr_LoadMessagePackage(ScreenMgr *self)
{
    CPackage_Allocate(&g_messagePackage, AddLanguageSuffix("MsgList"), NULL, 0);
    CPackage_Load(&g_messagePackage, 0);
    g_messageText = CPackage_FindFile(&g_messagePackage, "Text");
    g_messageTexture = CPackage_FindFile(&g_messagePackage, "TextTex");
    self->text = g_messageText;
    self->textTex = g_messageTexture;
    SetDialogFont(g_messageText, g_messageTexture);
}

/* @from 0x017d64 */
void ScreenMgr_ReleaseMessagePackage(ScreenMgr *self)
{
    (void)self;
    SetDialogFont(NULL, NULL);
    CPackage_Release(&g_messagePackage);
    g_messageText = NULL;
    g_messageTexture = NULL;
}

/* @from 0x017d94
   No menu and nothing asked for; loads the messages. */
void ScreenMgr_Init(ScreenMgr *self)
{
    self->request = SCREEN_NO_REQUEST;
    self->kind = -1;
    self->phase = PHASE_CLOSED;
    self->result = 0;
    self->packageLoaded = 0;
    self->layer = NULL;
    ScreenMgr_LoadMessagePackage(self);
    ScreenMgr_MarkPackageLoaded(self);
}

/* @from 0x017de0 */
void ScreenMgr_Shutdown(ScreenMgr *self)
{
    self->request = SCREEN_NO_REQUEST;
    self->phase = PHASE_CLOSED;
    self->result = 0;
    ScreenMgr_ClearPackageLoaded(self);
    ScreenMgr_ReleaseMessagePackage(self);
}

/* ---- what the next menu shows ---- */
/* @from 0x017e1c */
void ScreenMgr_SetStartMenuSettings(ScreenMgr *self, const CStartMenuData *d)
{
    (void)self;
    g_startMenuSettings = *d;
}

/* @from 0x017e40 */
void ScreenMgr_SetMainMenuData(ScreenMgr *self, const CMainMenuData *d)
{
    (void)self;
    g_mainMenuData = *d;
}

/* @from 0x018004 */
void ScreenMgr_SetMainMenuSetData(ScreenMgr *self, const CMainMenuSetData *d)
{
    (void)self;
    g_mainMenuRecords = *d;
}

/* @from 0x018070 */
void ScreenMgr_SetWirelessLanSwitch(ScreenMgr *self, const CWirelessLanSwitchData *d)
{
    (void)self;
    g_mainMenuFlags = *d;
}

/* @from 0x01808c */
void ScreenMgr_SetMainMenuOptions(ScreenMgr *self, const COptionMenuData *d)
{
    (void)self;
    g_mainMenuOptions = *d;
}

/* @from 0x0182c0 */
void ScreenMgr_SetMusicPlayerData(ScreenMgr *self, const CMusicPlayerData *d)
{
    (void)self;
    g_musicPlayerSettings = *d;
}

/* @from 0x0182e4 */
void ScreenMgr_SetSaveMenuData(ScreenMgr *self, const CSaveMenuData *d)
{
    (void)self;
    g_saveMenuData = *d;
}

/* @from 0x018308 */
void ScreenMgr_SetPauseMenuSettings(ScreenMgr *self, const CPauseMenuData *d)
{
    (void)self;
    g_pauseMenuSettings = *d;
}

/* @from 0x01833c */
void ScreenMgr_SetResultMenu(ScreenMgr *self, const CResultMenuData *d)
{
    (void)self;
    g_resultMenuData = *d;
}

/* @from 0x018380 */
void ScreenMgr_SetRaceResult(ScreenMgr *self, const CRaceResultData *d)
{
    (void)self;
    g_raceResultData = *d;
}

/* @from 0x0184e8 */
void ScreenMgr_SetWirelessRaceResult(ScreenMgr *self, const CWirelessRaceResultData *d)
{
    (void)self;
    g_wirelessRaceResultData = *d;
}

/* ---- a menu's life ---- */
static void give(ScreenMgr *self, const CMenuData *d)
{
    self->layer->vt->SetSettings(self->layer, d, 0);
}

/* @from 0x018540 */
void ScreenMgr_GiveMenuSettings(ScreenMgr *self)
{
    switch (self->kind) {
    case SCREEN_START_MENU:
        give(self, &g_startMenuSettings.base);
        break;
    case SCREEN_MAIN_MENU:
        give(self, &g_mainMenuData.base);
        give(self, &g_mainMenuRecords.base);
        give(self, &g_mainMenuFlags.base);
        give(self, &g_mainMenuOptions.base);
        give(self, &g_musicPlayerSettings.base);
        give(self, &g_saveMenuData.base);
        break;
    case SCREEN_PAUSE_MENU:
        give(self, &g_pauseMenuSettings.base);
        break;
    case SCREEN_RESULT_MENU:
    case SCREEN_WIRELESS_RESULT_MENU:
    case SCREEN_ENDING:
        give(self, &g_resultMenuData.base);
        give(self, &g_raceResultData.base);
        give(self, &g_wirelessRaceResultData.base);
        break;
    }
}

/* @from 0x01869c
   Makes the menu asked for the open one and starts loading its files. */
void ScreenMgr_OpenMenu(ScreenMgr *self)
{
    switch (self->kind) {
    case SCREEN_START_MENU:
        CSequence_SetSequenceNumber(&g_sequence, SEQUENCE_START_MENU);
        self->layer = &g_startMenu.base;
        break;
    case SCREEN_MAIN_MENU:
        CSequence_SetSequenceNumber(&g_sequence, SEQUENCE_MAIN_MENU);
        self->layer = &g_mainMenu.base;
        break;
    case SCREEN_PAUSE_MENU:
        CSequence_SetSequenceNumber(&g_sequence, SEQUENCE_PAUSE_MENU);
        self->layer = &g_pauseMenu.base;
        break;
    case SCREEN_RESULT_MENU:
    case SCREEN_ENDING:
        CSequence_SetSequenceNumber(&g_sequence, SEQUENCE_RESULT_MENU);
        self->layer = &g_resultMenu.base;
        break;
    case SCREEN_WIRELESS_RESULT_MENU:
        CSequence_SetSequenceNumber(&g_sequence, SEQUENCE_WIRELESS_RESULT_MENU);
        self->layer = &g_resultMenu.base;
        break;
    }
    CSequence_StartSequence(&g_sequence, true);
}

/* The package of a menu, in the console's language. */
static CPackage *menu_package(int kind)
{
    const char *name;

    switch (kind) {
    case SCREEN_START_MENU:
        name = "StartMenu";
        break;
    case SCREEN_MAIN_MENU:
        name = "MainMenu";
        break;
    case SCREEN_PAUSE_MENU:
        name = "PauseMenu";
        break;
    case SCREEN_RESULT_MENU:
    case SCREEN_ENDING:
        name = "ResultMenu";
        break;
    case SCREEN_WIRELESS_RESULT_MENU:
        name = "WirelessResultMenu";
        break;
    default:
        return NULL;
    }
    return CSequence_FindScenePlayer(&g_sequence, AddLanguageSuffix(name));
}

/* @from 0x018784
   The menu's files are in: gives it its movie, pictures and messages, then its settings. The main
   menu's movie lies in the loading screen's package. A menu that kept its movie only gets its
   pictures again, and the music. The ending puts the staff roll and its video over the result menu. */
void ScreenMgr_SetupOpenMenu(ScreenMgr *self)
{
    CPackage *package = menu_package(self->kind);
    CBaseMenu *menu = self->layer;

    gfx_cut();
    if (!self->reopen) {
        const SwgData *movie;

        if (self->kind == SCREEN_MAIN_MENU)
            movie = CPackage_FindFile(&g_menuPackage, "MainSwg");
        else
            movie = CPackage_FindFile(package, "Swg");
        menu->vt->Setup(menu, movie, CPackage_FindFile(package, "SwgTex"));
        CBaseMenu_SetMessageText(menu, g_messageText, g_messageTexture);
    } else {
        menu->vt->SetTextures(menu, CPackage_FindFile(package, "SwgTex"));
        CMenuBgm_Start(&g_menuBgm, 8, -1);
    }
    if (self->kind == SCREEN_ENDING) {
        CBgm_StopAndClear(&g_bgm);
        g_endRoll = calloc(1, sizeof *g_endRoll);
        CEndRoll_Start(g_endRoll, menu);
        StartMovie(ENDING_MOVIE, 1);
        self->endRollFinished = 0;
    }
    if (!self->reopen)
        ScreenMgr_GiveMenuSettings(self);
    self->reopen = 0;
}

/* @from 0x01896c
   A tick of the open menu; what it answers, 0 while the player is still busy. In the ending the staff
   roll runs first, until it is over, START is pressed or the console has slept; once the video has no
   read under way, the ending turns into the plain result menu. */
int ScreenMgr_StepMenu(ScreenMgr *self)
{
    if (self->kind == SCREEN_ENDING) {
        CEndRoll_StepEndRoll(g_endRoll);
        CEndRoll_DrawFrame(g_endRoll);
        if (!self->endRollFinished) {
            os_touch_named(OS_PAD_START);       /* a tap is that, then */
            if (g_endRoll->done || CCustomController_Trig(&g_pad[0], PAD_START_INPUT) || g_resumedFromSleep)
                self->endRollFinished = 1;
        }
        if (!self->endRollFinished || !g_movieDataReady)
            return 0;
        CEndRoll_Stop(g_endRoll);
        free(g_endRoll);
        g_endRoll = NULL;
        StopMovie();
        self->kind = SCREEN_RESULT_MENU;
    }
    return CBaseMenu_Step(self->layer);
}

/* @from 0x018a48 */
void ScreenMgr_CloseMenu(ScreenMgr *self)
{
    if (!self->reopen)
        self->layer->vt->Close(self->layer);
    self->kind = -1;
}

/* @from 0x018abc
   A menu that is open already only gets its settings again. */
void ScreenMgr_RequestMenu(ScreenMgr *self, int kind)
{
    if (self->kind == kind) {
        ScreenMgr_GiveMenuSettings(self);
    } else {
        self->request = SCREEN_OPEN;
        self->kind = kind;
        self->result = 0;
    }
}

/* @from 0x018af8 */
void ScreenMgr_FinishMenu(ScreenMgr *self)
{
    self->request = SCREEN_CLOSE;
}

/* @from 0x018b04 */
void ScreenMgr_SetReopen(ScreenMgr *self)
{
    self->reopen = 1;
}

/* @from 0x018b10 */
void ScreenMgr_NotifyScreenChange(ScreenMgr *self)
{
    if (self->kind == SCREEN_MAIN_MENU)
        CMainMenu_ReleaseCarModel(&g_mainMenu);
}

/* @from 0x018b48
   Waits for a menu to be asked for, opens it, waits for its files, sets it up and runs it until it
   answers or is told to finish. Then, three ticks later at the least and with nothing loading (the
   start menu does not wait for that: it closes while the main menu loads), closes it. */
void ScreenMgr_UpdateScreens(ScreenMgr *self)
{
    for (;;) {
        switch (self->phase) {
        case PHASE_CLOSED:
            if (self->request != SCREEN_OPEN)
                return;
            self->request = SCREEN_NO_REQUEST;
            self->phase = PHASE_OPEN;
            break;
        case PHASE_OPEN:
            ScreenMgr_OpenMenu(self);
            self->phase = PHASE_LOADING;
            break;
        case PHASE_LOADING:
            if (CSequence_IsSequenceBusy(&g_sequence))
                return;
            self->phase = PHASE_SET_UP;
            break;
        case PHASE_SET_UP:
            ScreenMgr_SetupOpenMenu(self);
            self->phase = PHASE_RUNNING;
            break;
        case PHASE_RUNNING:
            if (self->request == SCREEN_CLOSE) {
                self->request = SCREEN_NO_REQUEST;
                self->result = 1;
            } else {
                self->result = ScreenMgr_StepMenu(self);
            }
            if (!self->result)
                return;
            self->phase = PHASE_CLOSING;
            g_closeWaitFrames = 0;
            return;
        case PHASE_CLOSING:
            g_closeWaitFrames++;
            if (CSequence_IsSequenceBusy(&g_sequence) && self->kind != SCREEN_START_MENU)
                return;
            if (g_closeWaitFrames < 3)
                return;
            ScreenMgr_CloseMenu(self);
            self->phase = PHASE_CLOSED;
            break;
        }
    }
}

/* @from 0x018cac */
void ScreenManager_InitStatics(void)
{
    CPackage_Init(&g_menuPackage);
    CStartMenu_Init(&g_startMenu);
    MainMenuConstruct(&g_mainMenu);
    CPauseMenu_Init(&g_pauseMenu);
    CResultMenu_Init(&g_resultMenu);
    CLoading_Init(&g_loadingScreen);
    CPackage_Init(&g_messagePackage);
    CStartMenuData_Init(&g_startMenuSettings);
    CMainMenuData_Init(&g_mainMenuData);
    CMainMenuSetData_Init(&g_mainMenuRecords);
    CWirelessLanSwitchData_Init(&g_mainMenuFlags);
    COptionMenuData_Init(&g_mainMenuOptions);
    CMusicPlayerData_Init(&g_musicPlayerSettings);
    CSaveMenuData_Init(&g_saveMenuData);
    CPauseMenuData_Init(&g_pauseMenuSettings);
    CResultMenuData_Init(&g_resultMenuData);
    CRaceResultData_Init(&g_raceResultData);
    CWirelessRaceResultData_Init(&g_wirelessRaceResultData);
}
