/* SaveLoadModeJob.c: the save and load mode: saves and loads the game from the main menu's page, and
   saves on the way out when the player lets the game save by itself. */
#include <stdlib.h>

#include "mode_int.h"
#include "sequence/SaveLoadModeJob.h"
#include "system/MainLoopJob.h"
#include "system/MsgDialog.h"
#include "system/SaveData.h"

/* What the menu's page answers. */
enum { MENU_SAVE = 5, MENU_LOAD = 6, MENU_LEAVE_SAVING = 8 };
enum { MENU_GROUP_SAVE_LOAD = 9 };

/* How the memory stick's job ended, as events. */
enum { FAILED = 8, SUCCEEDED = 9 };

const CModeJobVtbl g_CSaveLoadModeJobVtbl = {
    { (void (*)(CJob *))CSaveLoadModeJob_Begin, (int (*)(CJob *))CSaveLoadModeJob_Step,
      (void (*)(CJob *))CSaveLoadModeJob_End },
    (void (*)(CModeJob *, int))CSaveLoadModeJob_RunState,
    (void (*)(CModeJob *))CSaveLoadModeJob_LeaveState,
    (void (*)(CModeJob *))CSaveLoadModeJob_Fini,
    (void (*)(CModeJob *))CSaveLoadModeJob_Delete,
};

static void (*const s_states[27])(CSaveLoadModeJob *) = {
    CSaveLoadModeJob_StateIdle0,
    CSaveLoadModeJob_StateAdvance1,
    CSaveLoadModeJob_StateIdle2,
    CSaveLoadModeJob_StateMenu,
    CSaveLoadModeJob_StateIdle4,
    CSaveLoadModeJob_StateSaveStart,
    CSaveLoadModeJob_StateSaveDone,
    CSaveLoadModeJob_StateIdle7,
    CSaveLoadModeJob_StateLoadStart,
    CSaveLoadModeJob_StateLoadDone,
    CSaveLoadModeJob_StateIdle10,
    CSaveLoadModeJob_StateStickCheckStart,
    CSaveLoadModeJob_StateStickCheckDone,
    CSaveLoadModeJob_StateIdle13,
    CSaveLoadModeJob_StateSaveConfirmStart,
    CSaveLoadModeJob_StateSaveConfirmDone,
    CSaveLoadModeJob_StateIdle16,
    CSaveLoadModeJob_StateAutoSaveStart,
    CSaveLoadModeJob_StateAutoSaveDone,
    CSaveLoadModeJob_StateIdle19,
    CSaveLoadModeJob_StateErrorDialogOpen,
    CSaveLoadModeJob_StateErrorDialogWait,
    CSaveLoadModeJob_StateIdle22,
    CSaveLoadModeJob_StateNoticeDialogOpen,
    CSaveLoadModeJob_StateNoticeDialogWait,
    CSaveLoadModeJob_StateIdle25,
    CSaveLoadModeJob_StateExitToMainMenu,
};

/* @from 0x0117fc 0x011b50 */
void CSaveLoadModeJob_Init(CSaveLoadModeJob *self)
{
    self->base.base.vt = &g_CSaveLoadModeJobVtbl.base;
    self->base.queue.head = self->base.queue.tail = 0;
    for (int i = 0; i < 27; i++) {
        self->states[i].run = s_states[i];
        self->states[i].adjust = 0;
    }
    self->base.table = g_saveLoadScriptRanges;
    self->base.code = g_saveLoadScriptCode;
}

/* @from 0x012bf4 */
void CSaveLoadModeJob_Fini(CSaveLoadModeJob *self)
{
    (void)self;
}

/* @from 0x012c04 */
void CSaveLoadModeJob_Delete(CSaveLoadModeJob *self)
{
    CSaveLoadModeJob_Fini(self);
    free(self);
}

/* @from 0x011ea4 */
void CSaveLoadModeJob_Begin(CSaveLoadModeJob *self)
{
    self->autoSave = g_gameSaveData.autoSave;
    mode_restart_script(&self->base);
}

/* @from 0x011ec8 */
int CSaveLoadModeJob_Step(CSaveLoadModeJob *self)
{
    if (!g_mainLoopJob->paused)
        mode_run_script(&self->base);
    switch (self->base.state) {
    case 2:
    case 3:
    case 7:
    case 8:
    case 9:
        break;
    default:
        ScreenMgr_UpdateScreens(&g_screenManager);
        break;
    }
    return 0;
}

/* @from 0x01204c */
void CSaveLoadModeJob_End(CSaveLoadModeJob *self)
{
    g_gameSaveData.autoSave = self->autoSave;
}

/* @from 0x01205c */
void CSaveLoadModeJob_StateIdle0(CSaveLoadModeJob *self)
{
    (void)self;
}

/* @from 0x012064 */
void CSaveLoadModeJob_StateAdvance1(CSaveLoadModeJob *self)
{
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x012094 */
void CSaveLoadModeJob_StateIdle2(CSaveLoadModeJob *self)
{
    (void)self;
}

/* @from 0x01209c
   Saves (event 4), loads (event 5), or, when the player leaves the page saving, checks first that the
   save on the stick is this game's own (event 6); there is nothing to check when a stick was put in
   meanwhile or the game was never saved (event 7). Leaving the page also goes on by itself. */
void CSaveLoadModeJob_StateMenu(CSaveLoadModeJob *self)
{
    switch (menu_take(MENU_TAKE_CHOICE)) {
    case MENU_SAVE:
        mode_push(&self->base, 4);
        break;
    case MENU_LOAD:
        mode_push(&self->base, 5);
        break;
    case MENU_LEAVE_SAVING:
        if (WasStickInserted() || !g_gameSaveData.gameSaved)
            mode_push(&self->base, 7);
        else
            mode_push(&self->base, 6);
        break;
    }
    if (menu_take(MENU_TAKE_GROUP) == MENU_GROUP_SAVE_LOAD)
        return;
    self->autoSave = menu_auto_save();
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x012234 */
void CSaveLoadModeJob_StateIdle4(CSaveLoadModeJob *self)
{
    (void)self;
}

/* @from 0x01223c */
void CSaveLoadModeJob_StateSaveStart(CSaveLoadModeJob *self)
{
    self->autoSave = menu_auto_save();
    g_gameSaveData.autoSave = self->autoSave;
    MemoryStick_StartSave(&g_memoryStick, false);
}

/* @from 0x0122bc */
void CSaveLoadModeJob_StateSaveDone(CSaveLoadModeJob *self)
{
    if (!MemoryStick_StepSave(&g_memoryStick))
        return;
    menu_tell_stick(true);
    mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x0123ac */
void CSaveLoadModeJob_StateIdle7(CSaveLoadModeJob *self)
{
    (void)self;
}

/* @from 0x0123b4 */
void CSaveLoadModeJob_StateLoadStart(CSaveLoadModeJob *self)
{
    (void)self;
    MemoryStick_StartLoad(&g_memoryStick, false);
}

/* @from 0x0123d8
   The options come with the game. A broken save is reported (event 8). */
void CSaveLoadModeJob_StateLoadDone(CSaveLoadModeJob *self)
{
    if (!MemoryStick_StepLoad(&g_memoryStick))
        return;
    menu_tell_stick(!g_memoryStick.missing);
    if (MemoryStick_Succeeded(&g_memoryStick)) {
        COptionMenuData o;

        options_from_game(&o);
        menu_give(&o);
    }
    mode_push(&self->base, g_memoryStick.broken ? FAILED : MODE_EVENT_DONE);
}

/* @from 0x0125dc */
void CSaveLoadModeJob_StateIdle10(CSaveLoadModeJob *self)
{
    (void)self;
}

/* @from 0x0125e4 */
void CSaveLoadModeJob_StateStickCheckStart(CSaveLoadModeJob *self)
{
    (void)self;
    MemoryStick_StartVerify(&g_memoryStick);
}

/* @from 0x012604 */
void CSaveLoadModeJob_StateStickCheckDone(CSaveLoadModeJob *self)
{
    if (!MemoryStick_StepVerify(&g_memoryStick))
        return;
    if (!g_memoryStick.broken && MemoryStick_Succeeded(&g_memoryStick)) {
        mode_push(&self->base, SUCCEEDED);
        return;
    }
    menu_tell_stick(true);
    mode_push(&self->base, FAILED);
}

/* @from 0x012740 */
void CSaveLoadModeJob_StateIdle13(CSaveLoadModeJob *self)
{
    (void)self;
}

/* @from 0x012748 */
void CSaveLoadModeJob_StateSaveConfirmStart(CSaveLoadModeJob *self)
{
    (void)self;
    MemoryStick_StartSave(&g_memoryStick, false);
}

/* @from 0x01276c */
void CSaveLoadModeJob_StateSaveConfirmDone(CSaveLoadModeJob *self)
{
    if (!MemoryStick_StepSave(&g_memoryStick))
        return;
    mode_push(&self->base, MemoryStick_Succeeded(&g_memoryStick) ? SUCCEEDED : FAILED);
}

/* @from 0x012804 */
void CSaveLoadModeJob_StateIdle16(CSaveLoadModeJob *self)
{
    (void)self;
}

/* @from 0x01280c */
void CSaveLoadModeJob_StateAutoSaveStart(CSaveLoadModeJob *self)
{
    self->autoSave = menu_auto_save();
    g_gameSaveData.autoSave = self->autoSave;
    MemoryStick_StartSave(&g_memoryStick, true);
}

/* @from 0x01288c */
void CSaveLoadModeJob_StateAutoSaveDone(CSaveLoadModeJob *self)
{
    if (!MemoryStick_StepSave(&g_memoryStick))
        return;
    menu_tell_stick(!g_memoryStick.missing);
    mode_push(&self->base, MemoryStick_Succeeded(&g_memoryStick) ? SUCCEEDED : FAILED);
}

/* @from 0x01299c */
void CSaveLoadModeJob_StateIdle19(CSaveLoadModeJob *self)
{
    (void)self;
}

/* @from 0x0129a4 */
void CSaveLoadModeJob_StateErrorDialogOpen(CSaveLoadModeJob *self)
{
    (void)self;
    OpenErrorDialog(&g_msgDialog, g_memoryStick.result);
}

/* @from 0x0129cc */
void CSaveLoadModeJob_StateErrorDialogWait(CSaveLoadModeJob *self)
{
    if (StepDialog(&g_msgDialog))
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x012a28 */
void CSaveLoadModeJob_StateIdle22(CSaveLoadModeJob *self)
{
    (void)self;
}

/* @from 0x012a30
   Without a save the game stops saving by itself, and says so. */
void CSaveLoadModeJob_StateNoticeDialogOpen(CSaveLoadModeJob *self)
{
    menu_stop_auto_save();
    self->autoSave = 0;
    OpenMessageDialog(&g_msgDialog, 1);
}

/* @from 0x012ad4 */
void CSaveLoadModeJob_StateNoticeDialogWait(CSaveLoadModeJob *self)
{
    if (StepDialog(&g_msgDialog))
        mode_push(&self->base, MODE_EVENT_DONE);
}

/* @from 0x012b30 */
void CSaveLoadModeJob_StateIdle25(CSaveLoadModeJob *self)
{
    (void)self;
}

/* @from 0x012b38 */
void CSaveLoadModeJob_StateExitToMainMenu(CSaveLoadModeJob *self)
{
    (void)self;
    CGameModeJob_RequestMode(&g_gameModeJob, GAME_MODE_MAIN_MENU);
}

/* @from 0x012b5c */
void CSaveLoadModeJob_RunState(CSaveLoadModeJob *self, int state)
{
    self->states[state].run(self);
}

/* @from 0x012bc4 */
void CSaveLoadModeJob_LeaveState(CSaveLoadModeJob *self)
{
    mode_push(&self->base, MODE_EVENT_LEAVE);
}
