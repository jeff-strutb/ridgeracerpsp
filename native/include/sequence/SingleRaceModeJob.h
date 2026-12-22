/* SingleRaceModeJob.h: the race mode: world tours, custom tours, single races and time attack. */
#ifndef SEQUENCE_SINGLERACEMODEJOB_H
#define SEQUENCE_SINGLERACEMODEJOB_H

#include "sequence/ModeJobScript.h"
#include "sequence/MenuData.h"

typedef struct CSingleRaceModeJob CSingleRaceModeJob;

typedef struct CSingleRaceModeJobState {
    void (*run)(CSingleRaceModeJob *self);
    int32_t adjust;                     /* always 0 */
} CSingleRaceModeJobState;

struct CSingleRaceModeJob {
    CModeJob base;
    CSingleRaceModeJobState states[54];
    bool menuRequested;
    int32_t recordTime[336];            /* CGameSaveData.courseRecord and the two after it */
    int32_t recordLapTime[336];
    int32_t recordSplits[3][336][3];
    int32_t selectedCar;
    int32_t carColour;
    int32_t selectedCourse;
    int32_t tour;
    int32_t tourRace;
    int32_t tourCourses[24];
    int32_t tourRaces;
    int32_t customTourMinutes;
    int32_t tourFinishShown[48];
    uint8_t carUnlockShown[60];
    uint8_t courseUnlockShown[28];
    uint8_t distancePrizeShown[10];
    int32_t bgmMenuNo;
    bool query12Answered;
    bool gameCompleted;
    bool showGhost;
    int32_t nitroEndless;
    int32_t tourProgress[48];
    bool bonusUnlocked;
    int32_t distanceDriven;
    int32_t useMiles;
    int32_t unused15996;                /* nothing reads or writes it */
    const char *playerName;
    bool customTour;
    bool customTourDone;
    int32_t randomA;
    int32_t randomB;
    uint8_t *ghostSaveBuffer;
    int32_t ghostSaveSize;
    int32_t ghostSaveFirstEnd;
};
RR_SIZE32(CSingleRaceModeJob, 0x3e9c);
RR_OFF32(CSingleRaceModeJob, states, 0x90);
RR_OFF32(CSingleRaceModeJob, recordTime, 0x244);
RR_OFF32(CSingleRaceModeJob, selectedCar, 0x3c04);
RR_OFF32(CSingleRaceModeJob, useMiles, 0x3e78);
RR_OFF32(CSingleRaceModeJob, playerName, 0x3e80);

extern CSingleRaceModeJob g_singleRaceModeJob;       /* defined in system/GameModeJob.c */
extern const CModeJobVtbl g_CSingleRaceModeJobVtbl;

/* The script: 30 states, and its bytes. */
extern const ScriptRange g_singleRaceScriptTable[30] RR_DATA(0x1d1114);
extern const uint8_t g_singleRaceScriptCode[332] RR_DATA(0x1d118c);

/* The formats of a saved ghost's title and class, by language. */
extern const char *const g_ghostSaveTitleFormat[7] RR_DATA(0x1d12d8);
extern const char *const g_ghostSaveClassFormat[7] RR_DATA(0x1d12f4);

/* The car and the course shown while choosing: their packages load while the menu runs. */
extern bool g_carPreviewLoading;
extern int32_t g_carPreviewRequest;
extern int32_t g_carPreviewLoadingCar;
extern bool g_carPreviewActive;
extern bool g_coursePreviewActive;
extern int32_t g_coursePreviewRequest;
extern int32_t g_coursePreviewLoadingCourse;

extern uint8_t g_newGhostResult;
extern CResultMenuData g_screenRequest;     /* the settings of the result menu */
extern char g_ghostSaveText[256];
extern uint8_t *g_ghostBuffer;

/* Sets the handlers and the script. */
void CSingleRaceModeJob_Init(CSingleRaceModeJob *self);
void CSingleRaceModeJob_Fini(CSingleRaceModeJob *self);
void CSingleRaceModeJob_Delete(CSingleRaceModeJob *self);
/* Starts the single race mode. */
void CSingleRaceModeJob_Begin(CSingleRaceModeJob *self);
/* Runs one frame of the single race mode. */
int CSingleRaceModeJob_Step(CSingleRaceModeJob *self);
/* Leaves the single race mode, handing its settings back to the shared race settings. */
void CSingleRaceModeJob_End(CSingleRaceModeJob *self);
void CSingleRaceModeJob_RunState(CSingleRaceModeJob *self, int state);
void CSingleRaceModeJob_LeaveState(CSingleRaceModeJob *self);

/* ---- shared by the states ---- */
/* Copies the mode's race setup (the per car and per course tables, the chosen course, car and
   options, the unlocked items and the special flags) into the shared race settings, and marks the
   special event as done when it was won. */
void CSingleRaceModeJob_StoreRaceSetup(CSingleRaceModeJob *self);
/* Takes the race setup the player chose on the front end (course, car, options and the unlocked
   items) into the mode. */
void CSingleRaceModeJob_TakeFrontEndSetup(CSingleRaceModeJob *self);
/* ---- the states, by number ---- */
/* 0. Waits for the script. */
void CSingleRaceModeJob_SingleRaceState0Idle(CSingleRaceModeJob *self);
/* 1. Moves straight on to the next step of the script. */
void CSingleRaceModeJob_SingleRaceState1Advance(CSingleRaceModeJob *self);
/* 2. Returns to the main menu mode. */
void CSingleRaceModeJob_SingleRaceState2ReturnToMainMenu(CSingleRaceModeJob *self);
/* 3. Clears the status of the background save and load requests. */
void CSingleRaceModeJob_SingleRaceState3ClearSaveStatus(CSingleRaceModeJob *self);
/* 4. Runs the race setup screens. */
void CSingleRaceModeJob_SingleRaceState4SetupScreens(CSingleRaceModeJob *self);
/* 5. Waits for the script. */
void CSingleRaceModeJob_SingleRaceState5Idle(CSingleRaceModeJob *self);
/* 6. Waits until the front end is idle, then moves on. */
void CSingleRaceModeJob_SingleRaceState6WaitFrontEnd(CSingleRaceModeJob *self);
/* 7. Starts reading the ghost of the chosen course and car class from the memory stick into a new
   half megabyte buffer. */
void CSingleRaceModeJob_SingleRaceState7ReadGhostStart(CSingleRaceModeJob *self);
/* 8. When the ghost data has been read from the memory stick, unpacks it (or, when the read failed,
   falls back to no ghost), frees the read buffer and moves on. */
void CSingleRaceModeJob_SingleRaceState8ReadGhostDone(CSingleRaceModeJob *self);
/* 9. On its first frame, starts the menu screen and its music. */
void CSingleRaceModeJob_SingleRaceState9MenuScreen(CSingleRaceModeJob *self);
/* 10. On its first frame, starts a screen and its music. */
void CSingleRaceModeJob_SingleRaceState10ScreenAndMusic(CSingleRaceModeJob *self);
/* 11. Starts the race scene and moves on. */
void CSingleRaceModeJob_SingleRaceState11StartRaceScene(CSingleRaceModeJob *self);
/* 12. While the race runs, handles the pause request and the end of the race. */
void CSingleRaceModeJob_SingleRaceState12RaceRunning(CSingleRaceModeJob *self);
/* 13. An idle state. */
void CSingleRaceModeJob_SingleRaceState13Idle(CSingleRaceModeJob *self);
/* 14. Runs the pause menu and acts on the choice. */
void CSingleRaceModeJob_SingleRaceState14PauseMenu(CSingleRaceModeJob *self);
/* 15. An idle state. */
void CSingleRaceModeJob_SingleRaceState15Idle(CSingleRaceModeJob *self);
/* 16. Starts the replay on its first frame and, when it ends, closes it and moves on. */
void CSingleRaceModeJob_SingleRaceState16Replay(CSingleRaceModeJob *self);
/* 17. Leaves the race scene, stops the music and moves on. */
void CSingleRaceModeJob_SingleRaceState17LeaveRaceScene(CSingleRaceModeJob *self);
/* 18. Branches on whether the race was finished. */
void CSingleRaceModeJob_SingleRaceState18BranchFinished(CSingleRaceModeJob *self);
/* 19. Starts the result screen and moves on. */
void CSingleRaceModeJob_SingleRaceState19StartResultScreen(CSingleRaceModeJob *self);
/* 20. Starts the replay scene with no replay request pending and moves on. */
void CSingleRaceModeJob_SingleRaceState20StartReplayScene(CSingleRaceModeJob *self);
/* 21. While the replay runs, starts the replay menu when the player presses the button, and when the
   replay ends moves on (to the menu branch if it was requested). */
void CSingleRaceModeJob_SingleRaceState21ReplayRunning(CSingleRaceModeJob *self);
/* 22. Closes the race scene and moves on. */
void CSingleRaceModeJob_SingleRaceState22CloseRaceScene(CSingleRaceModeJob *self);
/* 23. Closes and leaves the race scene, stops the music and moves on. */
void CSingleRaceModeJob_SingleRaceState23LeaveRaceSceneStopMusic(CSingleRaceModeJob *self);
/* 24. Shows the race result. */
void CSingleRaceModeJob_SingleRaceState24Result(CSingleRaceModeJob *self);
/* 25. Waits for the front end to finish its screen, then closes it, allocates a half megabyte buffer
   and builds the race data in it, and moves on. */
void CSingleRaceModeJob_SingleRaceState25BuildRaceData(CSingleRaceModeJob *self);
/* 26. An idle state. */
void CSingleRaceModeJob_SingleRaceState26Idle(CSingleRaceModeJob *self);
/* 27. Runs the menu after the race result. */
void CSingleRaceModeJob_SingleRaceState27ResultMenu(CSingleRaceModeJob *self);
/* 28. An idle state. */
void CSingleRaceModeJob_SingleRaceState28Idle(CSingleRaceModeJob *self);
/* 29. Starts saving the race's ghost to the memory stick, with a title naming the course, the car (and
   its class, unless it is a special car) and the finishing time in minutes, seconds and
   milliseconds, in the console's language. */
void CSingleRaceModeJob_SingleRaceState29SaveGhostStart(CSingleRaceModeJob *self);
/* 30. When the memory stick operation is done, restarts the front end screen and moves on. */
void CSingleRaceModeJob_SingleRaceState30SaveGhostDone(CSingleRaceModeJob *self);
/* 31. An idle state. */
void CSingleRaceModeJob_SingleRaceState31Idle(CSingleRaceModeJob *self);
/* 32. Starts saving the race's ghost into the memory stick slot of the course and car class, with a
   title naming the course, the car (and its class, unless it is a special car) and the winning
   time in minutes, seconds and milliseconds, in the console's language. */
void CSingleRaceModeJob_SingleRaceState32SaveGhostSlotStart(CSingleRaceModeJob *self);
/* 33. When the memory stick operation is done, restarts the front end screen and moves on. */
void CSingleRaceModeJob_SingleRaceState33SaveGhostSlotDone(CSingleRaceModeJob *self);
/* 34. An idle state. */
void CSingleRaceModeJob_SingleRaceState34Idle(CSingleRaceModeJob *self);
/* 35. Starts a memory stick operation. */
void CSingleRaceModeJob_SingleRaceState35StickOpStart(CSingleRaceModeJob *self);
/* 36. When the memory stick operation is done, restarts the front end screen and moves on. */
void CSingleRaceModeJob_SingleRaceState36StickOpDone(CSingleRaceModeJob *self);
/* 37. An idle state. */
void CSingleRaceModeJob_SingleRaceState37Idle(CSingleRaceModeJob *self);
/* 38. Starts a memory stick operation. */
void CSingleRaceModeJob_SingleRaceState38StickOpBegin(CSingleRaceModeJob *self);
/* 39. When the memory stick operation is done, goes on to the error branch if it was cancelled or
   failed, and otherwise to the success branch. */
void CSingleRaceModeJob_SingleRaceState39StickOpResult(CSingleRaceModeJob *self);
/* 40. An idle state. */
void CSingleRaceModeJob_SingleRaceState40Idle(CSingleRaceModeJob *self);
/* 41. Starts saving to the memory stick (first kind of save). */
void CSingleRaceModeJob_SingleRaceState41SaveStart(CSingleRaceModeJob *self);
/* 42. When the save is done, goes on to the success or the error branch. */
void CSingleRaceModeJob_SingleRaceState42SaveDone(CSingleRaceModeJob *self);
/* 43. An idle state. */
void CSingleRaceModeJob_SingleRaceState43Idle(CSingleRaceModeJob *self);
/* 44. Hands the race setup back to the shared settings and decides whether to offer an autosave. */
void CSingleRaceModeJob_SingleRaceState44AutosaveDecision(CSingleRaceModeJob *self);
/* 45. Starts saving to the memory stick (second kind of save). */
void CSingleRaceModeJob_SingleRaceState45SecondSaveStart(CSingleRaceModeJob *self);
/* 46. When the save is done, goes on to the success or the error branch. */
void CSingleRaceModeJob_SingleRaceState46SecondSaveDone(CSingleRaceModeJob *self);
/* 47. An idle state. */
void CSingleRaceModeJob_SingleRaceState47Idle(CSingleRaceModeJob *self);
/* 48. Shows the memory stick's error. */
void CSingleRaceModeJob_SingleRaceState48LinkStart(CSingleRaceModeJob *self);
/* 49. Moves on when the player closes the dialog. */
void CSingleRaceModeJob_SingleRaceState49LinkDone(CSingleRaceModeJob *self);
/* 50. An idle state. */
void CSingleRaceModeJob_SingleRaceState50Idle(CSingleRaceModeJob *self);
/* 51. Without a save the game stops saving by itself, and says so. */
void CSingleRaceModeJob_SingleRaceState51SecondLinkStart(CSingleRaceModeJob *self);
/* 52. Moves on when the player closes the dialog. */
void CSingleRaceModeJob_SingleRaceState52SecondLinkDone(CSingleRaceModeJob *self);
/* 53. An idle state. */
void CSingleRaceModeJob_SingleRaceState53Idle(CSingleRaceModeJob *self);

/* Makes this file's screen request (the original's static constructor); call it once before
   the main loop starts. */
void SingleRaceModeJob_InitStatics(void);

#endif
