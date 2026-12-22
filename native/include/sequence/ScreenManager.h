/* ScreenManager.h: opens, feeds, steps and closes the menus. A mode job stores what the menu shows
 * with the Set functions, asks for the menu, and waits for its result. */
#ifndef SEQUENCE_SCREENMANAGER_H
#define SEQUENCE_SCREENMANAGER_H

#include "rr/rr_types.h"
#include "system/LoadJob.h"             /* CPackage */
#include "sequence/MenuData.h"
#include "sequence/MenuMovie.h"         /* the menus themselves */
#include "sequence/EndRoll.h"

/* ScreenMgr.kind: the menus. */
enum {
    SCREEN_START_MENU = 9,
    SCREEN_MAIN_MENU = 10,
    SCREEN_PAUSE_MENU = 11,
    SCREEN_RESULT_MENU = 12,
    SCREEN_WIRELESS_RESULT_MENU = 13,
    SCREEN_ENDING = 14                  /* the result menu with the staff roll */
};

/* ScreenMgr.request */
enum { SCREEN_NO_REQUEST = 6, SCREEN_OPEN = 7, SCREEN_CLOSE = 8 };

typedef struct ScreenMgr {
    CBaseMenu *layer;                   /* the open menu */
    uint8_t packageLoaded;
    uint8_t loadingScreenPending;       /* the loading screen has yet to be given its pictures */
    const void *text;                   /* the message list's text and picture */
    const void *textTex;
    int32_t phase;                      /* 0 closed, 1 to 3 opening, 4 open, 5 closing */
    int32_t request;
    int32_t result;                     /* what the menu answered; 0 while it is open */
    int32_t kind;                       /* SCREEN_* */
    uint8_t reopen;                     /* the menu keeps its movie: it is only shown again */
    uint8_t endRollFinished;
} ScreenMgr;
RR_SIZE32(ScreenMgr, 0x24);
RR_OFF32(ScreenMgr, loadingScreenPending, 0x5);
RR_OFF32(ScreenMgr, phase, 0x10);
RR_OFF32(ScreenMgr, endRollFinished, 0x21);

extern ScreenMgr g_screenManager;
extern CPackage g_menuPackage;          /* the movie and pictures of the loading screen */
extern CPackage g_messagePackage;       /* the messages in the console's language */
extern const void *g_messageText;
extern const void *g_messageTexture;
extern CStartMenu g_startMenu;
extern CMainMenu g_mainMenu;
extern CPauseMenu g_pauseMenu;
extern CResultMenu g_resultMenu;
extern CLoading g_loadingScreen;
extern CEndRoll *g_endRoll;             /* the staff roll while the ending runs */
extern int32_t g_closeWaitFrames;

/* What each menu is given when it opens. */
extern CStartMenuData g_startMenuSettings;
extern CMainMenuData g_mainMenuData;
extern CMainMenuSetData g_mainMenuRecords;
extern CWirelessLanSwitchData g_mainMenuFlags;
extern COptionMenuData g_mainMenuOptions;
extern CMusicPlayerData g_musicPlayerSettings;
extern CSaveMenuData g_saveMenuData;
extern CPauseMenuData g_pauseMenuSettings;
extern CResultMenuData g_resultMenuData;
extern CRaceResultData g_raceResultData;
extern CWirelessRaceResultData g_wirelessRaceResultData;

CMainMenu *GetMainMenu(void);

void ScreenMgr_Init(ScreenMgr *self);
void ScreenMgr_Shutdown(ScreenMgr *self);

/* ---- the loading screen and the messages ---- */
/* The loading screen's package has arrived. */
void ScreenMgr_MarkPackageLoaded(ScreenMgr *self);
void ScreenMgr_ClearPackageLoaded(ScreenMgr *self);
/* A frame of the loading screen. */
void ScreenMgr_ShowLoadingScreen(ScreenMgr *self);
void ScreenMgr_RestartLoadingScreen(ScreenMgr *self);
/* Loads the messages in the console's language, at once. */
void ScreenMgr_LoadMessagePackage(ScreenMgr *self);
void ScreenMgr_ReleaseMessagePackage(ScreenMgr *self);

/* ---- what the next menu shows: each keeps a copy ---- */
void ScreenMgr_SetStartMenuSettings(ScreenMgr *self, const CStartMenuData *d);
void ScreenMgr_SetMainMenuData(ScreenMgr *self, const CMainMenuData *d);
void ScreenMgr_SetMainMenuSetData(ScreenMgr *self, const CMainMenuSetData *d);
void ScreenMgr_SetWirelessLanSwitch(ScreenMgr *self, const CWirelessLanSwitchData *d);
void ScreenMgr_SetMainMenuOptions(ScreenMgr *self, const COptionMenuData *d);
void ScreenMgr_SetMusicPlayerData(ScreenMgr *self, const CMusicPlayerData *d);
void ScreenMgr_SetSaveMenuData(ScreenMgr *self, const CSaveMenuData *d);
void ScreenMgr_SetPauseMenuSettings(ScreenMgr *self, const CPauseMenuData *d);
void ScreenMgr_SetResultMenu(ScreenMgr *self, const CResultMenuData *d);
void ScreenMgr_SetRaceResult(ScreenMgr *self, const CRaceResultData *d);
void ScreenMgr_SetWirelessRaceResult(ScreenMgr *self, const CWirelessRaceResultData *d);

/* ---- a menu's life ---- */
void ScreenMgr_RequestMenu(ScreenMgr *self, int kind);
/* Closes the open menu as if it had answered 1. */
void ScreenMgr_FinishMenu(ScreenMgr *self);
void ScreenMgr_SetReopen(ScreenMgr *self);
/* The main menu, if it is open, hears of a change of screen. */
void ScreenMgr_NotifyScreenChange(ScreenMgr *self);
/* A frame: moves on through the phases as far as it can. */
void ScreenMgr_UpdateScreens(ScreenMgr *self);
/* The steps of UpdateScreens. SetupOpenMenu shows a new picture: it calls gfx_cut. */
void ScreenMgr_OpenMenu(ScreenMgr *self);
void ScreenMgr_SetupOpenMenu(ScreenMgr *self);
void ScreenMgr_GiveMenuSettings(ScreenMgr *self);
int  ScreenMgr_StepMenu(ScreenMgr *self);
void ScreenMgr_CloseMenu(ScreenMgr *self);

/* Makes the menus, the packages and the settings (the original's static constructor); call it once before
   the main loop starts. */
void ScreenManager_InitStatics(void);

#endif
