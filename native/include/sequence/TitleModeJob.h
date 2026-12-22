/* TitleModeJob.h: the title mode: the opening, the title and its menu, the hidden Rally-X. */
#ifndef SEQUENCE_TITLEMODEJOB_H
#define SEQUENCE_TITLEMODEJOB_H

#include "sequence/ModeJobScript.h"

typedef struct CTitleModeJob CTitleModeJob;

typedef struct CTitleModeJobState {
    void (*run)(CTitleModeJob *self);
    int32_t adjust;                     /* always 0 */
} CTitleModeJobState;

struct CTitleModeJob {
    CModeJob base;
    CTitleModeJobState states[12];
    int32_t freeKB;                     /* what the memory stick has left */
    bool freeSpaceError;
};
RR_SIZE32(CTitleModeJob, 0xf8);
RR_OFF32(CTitleModeJob, states, 0x90);
RR_OFF32(CTitleModeJob, freeKB, 0xf0);

extern CTitleModeJob g_titleModeJob;       /* defined in system/GameModeJob.c */
extern const CModeJobVtbl g_CTitleModeJobVtbl;

/* The script: 7 states, and its bytes. */
extern const ScriptRange g_titleScriptTable[7] RR_DATA(0x1d1074);
extern const uint8_t g_titleScriptCode[60] RR_DATA(0x1d1090);

/* Sets the handlers and the script. */
void CTitleModeJob_Init(CTitleModeJob *self);
void CTitleModeJob_Fini(CTitleModeJob *self);
void CTitleModeJob_Delete(CTitleModeJob *self);
/* Starts the title screen from its first state. */
void CTitleModeJob_Begin(CTitleModeJob *self);
/* Runs one frame of the title screen, unless the game is paused. */
int CTitleModeJob_Step(CTitleModeJob *self);
/* Leaves the title screen. */
void CTitleModeJob_End(CTitleModeJob *self);
void CTitleModeJob_RunState(CTitleModeJob *self, int state);
void CTitleModeJob_LeaveState(CTitleModeJob *self);

/* ---- the states, by number ---- */
/* 0. Saves two game state words, then opens the title screen layer. */
void CTitleModeJob_TitleState0OpenLayer(CTitleModeJob *self);
/* 1. Once the screen reports it is ready, starts the title layer, queues the loading of four
   packages, starts the title music and queues event 2. */
void CTitleModeJob_TitleState1StartTitle(CTitleModeJob *self);
/* 2. Reads the free space on the memory stick in kilobytes (0, with an error flag, when the stick
   cannot be asked), then starts the memory stick check. */
void CTitleModeJob_TitleState2CheckStickSpace(CTitleModeJob *self);
/* 3. When the memory stick check has finished, decides what the title tells the player. */
void CTitleModeJob_TitleState3StickResult(CTitleModeJob *self);
/* 4. Opens the system message dialog about the memory stick. */
void CTitleModeJob_TitleState4StickMessage(CTitleModeJob *self);
/* 5. When the message dialog closes, starts the title layer normally, notifies the screen and queues
   event 2. */
void CTitleModeJob_TitleState5MessageClosed(CTitleModeJob *self);
/* 6. Waits for the script. */
void CTitleModeJob_TitleState6Idle(CTitleModeJob *self);
/* 7. Waits for the script. */
void CTitleModeJob_TitleState7Idle(CTitleModeJob *self);
/* 8. The title waiting for the player. */
void CTitleModeJob_TitleState8WaitForPlayer(CTitleModeJob *self);
/* 9. Waits for the script. */
void CTitleModeJob_TitleState9Idle(CTitleModeJob *self);
/* 10. Queues event 2 once the screen is idle. */
void CTitleModeJob_TitleState10WaitIdle(CTitleModeJob *self);
/* 11. Asks the game mode job to switch to mode 1 (the main menu). */
void CTitleModeJob_TitleState11ToMainMenu(CTitleModeJob *self);

#endif
