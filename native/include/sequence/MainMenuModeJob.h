/* MainMenuModeJob.h: the main menu mode. */
#ifndef SEQUENCE_MAINMENUMODEJOB_H
#define SEQUENCE_MAINMENUMODEJOB_H

#include "sequence/ModeJobScript.h"

typedef struct CMainMenuModeJob CMainMenuModeJob;

typedef struct CMainMenuModeJobState {
    void (*run)(CMainMenuModeJob *self);
    int32_t adjust;                     /* always 0 */
} CMainMenuModeJobState;

struct CMainMenuModeJob {
    CModeJob base;
    CMainMenuModeJobState states[9];
};
RR_SIZE32(CMainMenuModeJob, 0xd8);
RR_OFF32(CMainMenuModeJob, states, 0x90);

extern CMainMenuModeJob g_mainMenuModeJob;       /* defined in system/GameModeJob.c */
extern const CModeJobVtbl g_CMainMenuModeJobVtbl;

/* The script: 5 states, and its bytes. */
extern const ScriptRange g_mainMenuScriptRanges[5] RR_DATA(0x1d10cc);
extern const uint8_t g_mainMenuScriptCode[40] RR_DATA(0x1d10e0);

/* What the main menu chose; the race modes start from it. All three start as 1. */
extern int32_t g_selectedCourse;
extern int32_t g_selectedMode;
extern int32_t g_menuChoice;

/* Sets the handlers and the script. */
void CMainMenuModeJob_Init(CMainMenuModeJob *self);
void CMainMenuModeJob_Fini(CMainMenuModeJob *self);
void CMainMenuModeJob_Delete(CMainMenuModeJob *self);
/* Starts the main menu from its first state. */
void CMainMenuModeJob_Begin(CMainMenuModeJob *self);
/* Runs one frame of the main menu unless the game is paused. */
int CMainMenuModeJob_Step(CMainMenuModeJob *self);
/* Nothing to release when the main menu ends. */
void CMainMenuModeJob_End(CMainMenuModeJob *self);
void CMainMenuModeJob_RunState(CMainMenuModeJob *self, int state);
void CMainMenuModeJob_LeaveState(CMainMenuModeJob *self);

/* ---- shared by the states ---- */
/* Hands the screen every setting the main menu shows. */
void CMainMenuModeJob_FillScreenSettings(CMainMenuModeJob *self);
/* ---- the states, by number ---- */
/* 0. Opens the main menu screen. */
void CMainMenuModeJob_StateOpenMenu(CMainMenuModeJob *self);
/* 1. Waits for the screen manager to become ready, then finishes the opening and moves on with event
   2. */
void CMainMenuModeJob_StateWaitScreensReady(CMainMenuModeJob *self);
/* 2. Waits for the script. */
void CMainMenuModeJob_StateIdle2(CMainMenuModeJob *self);
/* 3. The main menu itself. */
void CMainMenuModeJob_StateMenu(CMainMenuModeJob *self);
/* 4. Waits. */
void CMainMenuModeJob_StateIdle4(CMainMenuModeJob *self);
/* 5. Starts saving the settings to the memory stick. */
void CMainMenuModeJob_StateSaveStart(CMainMenuModeJob *self);
/* 6. When the save has finished, tells the screen whether it succeeded, restarts the screen layer and
   sends event 2. */
void CMainMenuModeJob_StateSaveDone(CMainMenuModeJob *self);
/* 7. Waits. */
void CMainMenuModeJob_StateIdle7(CMainMenuModeJob *self);
/* 8. Leaves the main menu for the game mode of the item the player chose (the races, wireless battle,
   save and load, or the options). */
void CMainMenuModeJob_StateLeaveForMode(CMainMenuModeJob *self);

#endif
