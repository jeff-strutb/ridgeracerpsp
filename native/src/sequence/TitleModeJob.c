/* TitleModeJob.c: the title mode: the opening, the title and its menu, the hidden Rally-X. */
#include <stdlib.h>

#include "mode_int.h"
#include "sequence/GameSaveData.h"
#include "sequence/RallyX.h"
#include "sequence/TitleModeJob.h"
#include "system/MainLoopJob.h"
#include "system/MsgDialog.h"
#include "system/SaveData.h"

/* CStartMenuData.notice */
enum { NOTICE_NONE = 0, NOTICE_NO_STICK = 1, NOTICE_STICK_FULL = 2 };

enum { SAVE_NEEDS_KB = 700 };

const CModeJobVtbl g_CTitleModeJobVtbl = {
    { (void (*)(CJob *))CTitleModeJob_Begin, (int (*)(CJob *))CTitleModeJob_Step,
      (void (*)(CJob *))CTitleModeJob_End },
    (void (*)(CModeJob *, int))CTitleModeJob_RunState,
    (void (*)(CModeJob *))CTitleModeJob_LeaveState,
    (void (*)(CModeJob *))CTitleModeJob_Fini,
    (void (*)(CModeJob *))CTitleModeJob_Delete,
};

static void (*const s_states[12])(CTitleModeJob *) = {
    CTitleModeJob_TitleState0OpenLayer,
    CTitleModeJob_TitleState1StartTitle,
    CTitleModeJob_TitleState2CheckStickSpace,
    CTitleModeJob_TitleState3StickResult,
    CTitleModeJob_TitleState4StickMessage,
    CTitleModeJob_TitleState5MessageClosed,
    CTitleModeJob_TitleState6Idle,
    CTitleModeJob_TitleState7Idle,
    CTitleModeJob_TitleState8WaitForPlayer,
    CTitleModeJob_TitleState9Idle,
    CTitleModeJob_TitleState10WaitIdle,
    CTitleModeJob_TitleState11ToMainMenu,
};

/* @from 0x006bbc 0x006d6c */
void CTitleModeJob_Init(CTitleModeJob *self)
{
    self->base.base.vt = &g_CTitleModeJobVtbl.base;
    self->base.queue.head = self->base.queue.tail = 0;
    for (int i = 0; i < 12; i++) {
        self->states[i].run = s_states[i];
        self->states[i].adjust = 0;
    }
    self->base.table = g_titleScriptTable;
    self->base.code = g_titleScriptCode;
}

/* @from 0x007868 */
void CTitleModeJob_Fini(CTitleModeJob *self)
{
    (void)self;
}

/* @from 0x007878 */
void CTitleModeJob_Delete(CTitleModeJob *self)
{
    CTitleModeJob_Fini(self);
    free(self);
}

/* @from 0x006f1c */
void CTitleModeJob_Begin(CTitleModeJob *self)
{
    mode_restart_script(&self->base);
}

/* @from 0x006f34 */
int CTitleModeJob_Step(CTitleModeJob *self)
{
    if (!g_mainLoopJob->paused)
        mode_run_script(&self->base);
    ScreenMgr_UpdateScreens(&g_screenManager);
    return 0;
}

/* @from 0x007090
   Keeps what Rally-X has won, and puts back the two high scores the game had when the title began. */
void CTitleModeJob_End(CTitleModeJob *self)
{
    (void)self;
    if (g_rallyXBonusEarned)
        g_gameSaveData.rallyXBonus = 1;
    if (g_gameSaveData.rallyXBonus && g_gameSaveData.gameCompleted)
        g_gameSaveData.bonusUnlocked = 1;
    g_gameSaveData.raceSettingWords[0] = g_rallyXHighScores[0];
    g_gameSaveData.raceSettingWords[1] = g_rallyXHighScores[1];
}

/* @from 0x0070ec */
void CTitleModeJob_TitleState0OpenLayer(CTitleModeJob *self)
{
    CStartMenuData settings;

    (void)self;
    g_rallyXHighScores[0] = g_gameSaveData.raceSettingWords[0];
    g_rallyXHighScores[1] = g_gameSaveData.raceSettingWords[1];
    CStartMenuData_Init(&settings);
    settings.titleMenuFlag = true;
    settings.notice = NOTICE_NONE;
    ScreenMgr_SetStartMenuSettings(&g_screenManager, &settings);
    ScreenMgr_RequestMenu(&g_screenManager, SCREEN_START_MENU);
}

/* @from 0x007178
   A press of START before the title's own time is forgotten. */
void CTitleModeJob_TitleState1StartTitle(CTitleModeJob *self)
{
    if (g_screenManager.phase == 4) {
        menu_take(MENU_TAKE_CHOICE);
        CPackage_Load(&g_rallyXCommonPackage, 1);
        CPackage_Load(&g_rallyXBgmPackage, 1);
        CPackage_Load(&g_engineSound, 1);
        CPackage_Load(&g_menuPackage, 1);
        CSequence_SetSequenceNumber(&g_sequence, SEQUENCE_START_TO_MAIN_MENU);
        CSequence_StartSequence(&g_sequence, true);
        mode_push(&self->base, MODE_EVENT_DONE);
    }
}

/* @from 0x00725c */
void CTitleModeJob_TitleState2CheckStickSpace(CTitleModeJob *self)
{
    self->freeSpaceError = false;
    self->freeKB = GetMemoryStickFreeKB();
    if (self->freeKB < 0) {
        self->freeSpaceError = true;
        self->freeKB = 0;
    }
    MemoryStick_StartLoad(&g_memoryStick, true);
}

/* The title goes on with a notice, and the main menu hears whether there is a saved game. */
static void start_title(int notice)
{
    CStartMenuData settings;

    CStartMenuData_Init(&settings);
    settings.notice = notice;
    settings.titleMenuFlag = g_gameSaveData.titleMenuFlag != 0;
    menu_give(&settings);
    menu_wake();
}

static void tell_main_menu_of_save(void)
{
    CSaveMenuData save;

    CSaveMenuData_Init(&save);
    save.dataPresent = MemoryStick_Succeeded(&g_memoryStick);
    save.stickInserted = true;
    ScreenMgr_SetSaveMenuData(&g_screenManager, &save);
}

/* @from 0x0072b0
   Once the saved game is read (or not): nothing to tell when it was; a notice when the stick could not
   be asked for its space (it then counts as not put in) or has too little of it; and the system's
   message instead (event 4) when the load failed in any other way with no stick put in. */
void CTitleModeJob_TitleState3StickResult(CTitleModeJob *self)
{
    int notice;

    if (!MemoryStick_StepLoad(&g_memoryStick))
        return;
    if (MemoryStick_Succeeded(&g_memoryStick)) {
        notice = NOTICE_NONE;
    } else if (self->freeSpaceError) {
        notice = NOTICE_NO_STICK;
        ClearStickInserted();
    } else if (!g_memoryStick.missing) {
        mode_push(&self->base, 4);
        return;
    } else if (self->freeKB < SAVE_NEEDS_KB) {
        notice = NOTICE_STICK_FULL;
    } else {
        notice = NOTICE_NONE;
    }
    mode_push(&self->base, 3);
    start_title(notice);
    g_gameSaveData.setOnNewGame14808 = 1;
    tell_main_menu_of_save();
}

/* @from 0x0074d0 */
void CTitleModeJob_TitleState4StickMessage(CTitleModeJob *self)
{
    (void)self;
    OpenErrorDialog(&g_msgDialog, g_memoryStick.result);
}

/* @from 0x0074f8 */
void CTitleModeJob_TitleState5MessageClosed(CTitleModeJob *self)
{
    if (!StepDialog(&g_msgDialog))
        return;
    start_title(NOTICE_NONE);
    tell_main_menu_of_save();
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x007630 */
void CTitleModeJob_TitleState6Idle(CTitleModeJob *self)
{
    (void)self;
}

/* @from 0x007638 */
void CTitleModeJob_TitleState7Idle(CTitleModeJob *self)
{
    (void)self;
}

/* @from 0x007640
   START goes to the stick check (event 6). Meanwhile the menu hears when Rally-X's packages and the
   main menu's are in; the script goes on when the menu is over. */
void CTitleModeJob_TitleState8WaitForPlayer(CTitleModeJob *self)
{
    CBaseMenu *menu;

    if (menu_take(MENU_TAKE_CHOICE) == 1) {
        mode_push(&self->base, 6);
        return;
    }
    menu = g_screenManager.layer;
    if (CPackage_FindFile(&g_rallyXBgmPackage, "HIGH"))
        menu->vt->RallyXLoaded(menu);
    if (!CSequence_IsSequenceBusy(&g_sequence))
        menu->vt->LoadingFinished(menu);
    if (g_screenManager.result)
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x007760 */
void CTitleModeJob_TitleState9Idle(CTitleModeJob *self)
{
    (void)self;
}

/* @from 0x007768 */
void CTitleModeJob_TitleState10WaitIdle(CTitleModeJob *self)
{
    if (g_screenManager.phase == 0)
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x0077ac */
void CTitleModeJob_TitleState11ToMainMenu(CTitleModeJob *self)
{
    (void)self;
    CGameModeJob_RequestMode(&g_gameModeJob, GAME_MODE_MAIN_MENU);
}

/* @from 0x0077d0 */
void CTitleModeJob_RunState(CTitleModeJob *self, int state)
{
    self->states[state].run(self);
}

/* @from 0x007838 */
void CTitleModeJob_LeaveState(CTitleModeJob *self)
{
    mode_push(&self->base, 5);
}
