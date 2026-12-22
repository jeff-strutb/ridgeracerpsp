/* SaveLoadModeJob.h: the save and load mode. */
#ifndef SEQUENCE_SAVELOADMODEJOB_H
#define SEQUENCE_SAVELOADMODEJOB_H

#include "sequence/ModeJobScript.h"

typedef struct CSaveLoadModeJob CSaveLoadModeJob;

typedef struct CSaveLoadModeJobState {
    void (*run)(CSaveLoadModeJob *self);
    int32_t adjust;                     /* always 0 */
} CSaveLoadModeJobState;

struct CSaveLoadModeJob {
    CModeJob base;
    CSaveLoadModeJobState states[27];
    int32_t autoSave;
};
RR_SIZE32(CSaveLoadModeJob, 0x16c);
RR_OFF32(CSaveLoadModeJob, states, 0x90);
RR_OFF32(CSaveLoadModeJob, autoSave, 0x168);

extern CSaveLoadModeJob g_saveLoadModeJob;       /* defined in system/GameModeJob.c */
extern const CModeJobVtbl g_CSaveLoadModeJobVtbl;

/* The script: 11 states, and its bytes. */
extern const ScriptRange g_saveLoadScriptRanges[11] RR_DATA(0x1d146c);
extern const uint8_t g_saveLoadScriptCode[144] RR_DATA(0x1d1498);

/* Sets the handlers and the script. */
void CSaveLoadModeJob_Init(CSaveLoadModeJob *self);
void CSaveLoadModeJob_Fini(CSaveLoadModeJob *self);
void CSaveLoadModeJob_Delete(CSaveLoadModeJob *self);
/* Starts the mode from its first state, with the saved option value. */
void CSaveLoadModeJob_Begin(CSaveLoadModeJob *self);
/* Runs one frame of the save and load menu unless the game is paused. */
int CSaveLoadModeJob_Step(CSaveLoadModeJob *self);
/* Leaves the mode, keeping the option value it may have changed. */
void CSaveLoadModeJob_End(CSaveLoadModeJob *self);
void CSaveLoadModeJob_RunState(CSaveLoadModeJob *self, int state);
void CSaveLoadModeJob_LeaveState(CSaveLoadModeJob *self);

/* ---- the states, by number ---- */
/* 0. Waits for the script. */
void CSaveLoadModeJob_StateIdle0(CSaveLoadModeJob *self);
/* 1. Sends the script event 2. */
void CSaveLoadModeJob_StateAdvance1(CSaveLoadModeJob *self);
/* 2. Waits for the script. */
void CSaveLoadModeJob_StateIdle2(CSaveLoadModeJob *self);
/* 3. The save and load menu itself. */
void CSaveLoadModeJob_StateMenu(CSaveLoadModeJob *self);
/* 4. Waits for the script. */
void CSaveLoadModeJob_StateIdle4(CSaveLoadModeJob *self);
/* 5. Takes the auto save option from the screen and starts saving the game to the memory stick with
   the confirm dialog. */
void CSaveLoadModeJob_StateSaveStart(CSaveLoadModeJob *self);
/* 6. When the save has finished, tells the screen whether it succeeded, restarts the screen layer and
   sends event 2. */
void CSaveLoadModeJob_StateSaveDone(CSaveLoadModeJob *self);
/* 7. Waits for the script. */
void CSaveLoadModeJob_StateIdle7(CSaveLoadModeJob *self);
/* 8. Starts loading the game from the memory stick with the confirm dialog. */
void CSaveLoadModeJob_StateLoadStart(CSaveLoadModeJob *self);
/* 9. When the load dialog has closed, tells the screen what it found and restarts the screen layer. */
void CSaveLoadModeJob_StateLoadDone(CSaveLoadModeJob *self);
/* 10. Waits for the script. */
void CSaveLoadModeJob_StateIdle10(CSaveLoadModeJob *self);
/* 11. Starts checking the memory stick before a save. */
void CSaveLoadModeJob_StateStickCheckStart(CSaveLoadModeJob *self);
/* 12. When the memory stick check is done, sends event 9 if the stick can be written. */
void CSaveLoadModeJob_StateStickCheckDone(CSaveLoadModeJob *self);
/* 13. Waits for the script. */
void CSaveLoadModeJob_StateIdle13(CSaveLoadModeJob *self);
/* 14. Starts saving the game to the memory stick with the confirm dialog. */
void CSaveLoadModeJob_StateSaveConfirmStart(CSaveLoadModeJob *self);
/* 15. When the memory stick access is done, sends event 9 on success and event 8 on failure. */
void CSaveLoadModeJob_StateSaveConfirmDone(CSaveLoadModeJob *self);
/* 16. Waits for the script. */
void CSaveLoadModeJob_StateIdle16(CSaveLoadModeJob *self);
/* 17. Takes the auto save option from the screen and starts an automatic save of the game to the
   memory stick. */
void CSaveLoadModeJob_StateAutoSaveStart(CSaveLoadModeJob *self);
/* 18. When the save has finished, tells the screen how it went, restarts the screen layer and sends
   event 9 on success and event 8 on failure. */
void CSaveLoadModeJob_StateAutoSaveDone(CSaveLoadModeJob *self);
/* 19. Waits for the script. */
void CSaveLoadModeJob_StateIdle19(CSaveLoadModeJob *self);
/* 20. Opens the system message dialog for the memory stick error. */
void CSaveLoadModeJob_StateErrorDialogOpen(CSaveLoadModeJob *self);
/* 21. Sends event 2 when the message dialog closes. */
void CSaveLoadModeJob_StateErrorDialogWait(CSaveLoadModeJob *self);
/* 22. Waits for the script. */
void CSaveLoadModeJob_StateIdle22(CSaveLoadModeJob *self);
/* 23. Clears the option value on the screen and in the mode, and opens the system message dialog with
   message 1. */
void CSaveLoadModeJob_StateNoticeDialogOpen(CSaveLoadModeJob *self);
/* 24. Sends event 2 when the message dialog closes. */
void CSaveLoadModeJob_StateNoticeDialogWait(CSaveLoadModeJob *self);
/* 25. Waits for the script. */
void CSaveLoadModeJob_StateIdle25(CSaveLoadModeJob *self);
/* 26. Leaves for the main menu. */
void CSaveLoadModeJob_StateExitToMainMenu(CSaveLoadModeJob *self);

#endif
