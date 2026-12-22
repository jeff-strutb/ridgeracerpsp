/* OptionModeJob.h: the option mode: the options, the music player, demos, movies and replays from
   the memory stick. */
#ifndef SEQUENCE_OPTIONMODEJOB_H
#define SEQUENCE_OPTIONMODEJOB_H

#include "sequence/ModeJobScript.h"
#include "sequence/SequenceAVPlayer.h"

typedef struct COptionModeJob COptionModeJob;

typedef struct COptionModeJobState {
    void (*run)(COptionModeJob *self);
    int32_t adjust;                     /* always 0 */
} COptionModeJobState;

struct COptionModeJob {
    CModeJob base;
    COptionModeJobState states[37];
    int32_t soundVolumeCh1;
    int32_t soundVolumeCh0;
    int32_t soundVolumeCh2;
    int32_t autoSave;
    int32_t titleMenuFlag;
    bool saved15712;
    int32_t useMiles;
    int32_t padLayout;
    int32_t unused472;                  /* nothing reads or writes it */
    int32_t gamesWon;
    char name[8];
    int32_t query11Answer;
    int32_t disc;
    int32_t demo;
    bool bonusUnlocked;
    int32_t rallyXScore0;
    int32_t rallyXScore1;
    bool rallyXBonus;
    bool skipped;
};
RR_SIZE32(COptionModeJob, 0x204);
RR_OFF32(COptionModeJob, states, 0x90);
RR_OFF32(COptionModeJob, soundVolumeCh1, 0x1b8);
RR_OFF32(COptionModeJob, gamesWon, 0x1dc);
RR_OFF32(COptionModeJob, name, 0x1e0);
RR_OFF32(COptionModeJob, rallyXBonus, 0x200);

extern COptionModeJob g_optionModeJob;       /* defined in system/GameModeJob.c */
extern const CModeJobVtbl g_COptionModeJobVtbl;

/* The script: 19 states, and its bytes. */
extern const ScriptRange g_optionScriptRanges[19] RR_DATA(0x1d1528);
extern const uint8_t g_optionScriptCode[196] RR_DATA(0x1d1574);

extern CSequenceAVPlayer *g_movieSequence;
extern bool g_movieSkipped;
extern uint8_t *g_replayBuffer;         /* a replay read from the memory stick */

/* Sets the handlers and the script. */
void COptionModeJob_Init(COptionModeJob *self);
void COptionModeJob_Fini(COptionModeJob *self);
void COptionModeJob_Delete(COptionModeJob *self);
/* Starts the options menu from its first state, with a copy of the settings it edits. */
void COptionModeJob_Begin(COptionModeJob *self);
/* Runs one frame of the options menu unless the game is paused. */
int COptionModeJob_Step(COptionModeJob *self);
/* Nothing to release when the options menu ends. */
void COptionModeJob_End(COptionModeJob *self);
void COptionModeJob_RunState(COptionModeJob *self, int state);
void COptionModeJob_LeaveState(COptionModeJob *self);

/* ---- shared by the states ---- */
/* Writes the edited settings back into the game's settings. */
void COptionModeJob_StoreSettings(COptionModeJob *self);
/* ---- the states, by number ---- */
/* 0. Hands the two Rally-X high scores back to the title mini game. */
void COptionModeJob_StateReturnRallyXScores(COptionModeJob *self);
/* 1. Sends the script event 2. */
void COptionModeJob_StateAdvance1(COptionModeJob *self);
/* 2. Waits for the script. */
void COptionModeJob_StateIdle2(COptionModeJob *self);
/* 3. The options menu itself. */
void COptionModeJob_StateMenu(COptionModeJob *self);
/* 4. Waits for the script. */
void COptionModeJob_StateIdle4(COptionModeJob *self);
/* 5. Sends event 2 once the screen manager is idle. */
void COptionModeJob_StateWaitScreensIdle(COptionModeJob *self);
/* 6. Creates the replay player for the chosen demo and starts the replay camera and sound for it. */
void COptionModeJob_StateReplayStart(COptionModeJob *self);
/* 7. Runs the replay. */
void COptionModeJob_StateReplayRun(COptionModeJob *self);
/* 8. Stops the replay camera, ends and frees the replay player and fades the screen back in. */
void COptionModeJob_StateReplayEnd(COptionModeJob *self);
/* 9. Starts the chosen demo sequence. */
void COptionModeJob_StateDemoStart(COptionModeJob *self);
/* 10. Keeps the menu screens going while the demo sequence loads. */
void COptionModeJob_StateDemoLoad(COptionModeJob *self);
/* 11. Waits for the script. */
void COptionModeJob_StateIdle11(COptionModeJob *self);
/* 12. Allocates a 512 KB buffer and starts reading a replay from the memory stick into it. */
void COptionModeJob_StateStickReplayRead(COptionModeJob *self);
/* 13. When the replay read is done, unpacks the replay and moves on to show it (event 9), or fades
   back in and reports the failure (event 10). */
void COptionModeJob_StateStickReplayLoaded(COptionModeJob *self);
/* 14. Waits for the script. */
void COptionModeJob_StateIdle14(COptionModeJob *self);
/* 15. On its first frame starts the sound test sequence. */
void COptionModeJob_StateSoundTestStart(COptionModeJob *self);
/* 16. On its first frame starts the sequence back to the menu. */
void COptionModeJob_StateBackToMenuSequence(COptionModeJob *self);
/* 17. Starts the replay shown from the memory stick and sends event 2. */
void COptionModeJob_StateStickReplayBegin(COptionModeJob *self);
/* 18. Runs the replay from the memory stick. */
void COptionModeJob_StateStickReplayRun(COptionModeJob *self);
/* 19. Ends the replay and sends event 2. */
void COptionModeJob_StateStickReplayEnd(COptionModeJob *self);
/* 20. Ends the replay, frees its data, starts the sequence back to the menu and sends event 2. */
void COptionModeJob_StateStickReplayFree(COptionModeJob *self);
/* 21. Starts checking the memory stick before a save. */
void COptionModeJob_StateStickCheckStart(COptionModeJob *self);
/* 22. When the memory stick check is done, sends event 9 if the stick can be written. */
void COptionModeJob_StateStickCheckDone(COptionModeJob *self);
/* 23. Waits for the script. */
void COptionModeJob_StateIdle23(COptionModeJob *self);
/* 24. Starts saving the game, letting the player confirm. */
void COptionModeJob_StateSaveConfirmStart(COptionModeJob *self);
/* 25. When the memory stick access is done, sends event 9 on success and event 10 on failure. */
void COptionModeJob_StateSaveConfirmDone(COptionModeJob *self);
/* 26. Waits for the script. */
void COptionModeJob_StateIdle26(COptionModeJob *self);
/* 27. Starts saving the game to the memory stick. */
void COptionModeJob_StateAutoSaveStart(COptionModeJob *self);
/* 28. When the save has finished, tells the screen how it went, restarts the screen layer and sends
   event 9 on success and event 10 on failure. */
void COptionModeJob_StateAutoSaveDone(COptionModeJob *self);
/* 29. Waits for the script. */
void COptionModeJob_StateIdle29(COptionModeJob *self);
/* 30. Opens the system message dialog for the memory stick error. */
void COptionModeJob_StateErrorDialogOpen(COptionModeJob *self);
/* 31. Sends event 2 when the message dialog closes. */
void COptionModeJob_StateErrorDialogWait(COptionModeJob *self);
/* 32. Waits for the script. */
void COptionModeJob_StateIdle32(COptionModeJob *self);
/* 33. Clears the save option on the screen and in the mode, and opens the system message dialog with
   message 1. */
void COptionModeJob_StateNoticeDialogOpen(COptionModeJob *self);
/* 34. Sends event 2 when the message dialog closes. */
void COptionModeJob_StateNoticeDialogWait(COptionModeJob *self);
/* 35. Waits for the script. */
void COptionModeJob_StateIdle35(COptionModeJob *self);
/* 36. Leaves for the main menu. */
void COptionModeJob_StateExitToMainMenu(COptionModeJob *self);

#endif
