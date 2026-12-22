/* MainLoopJob.h: the job main() creates and steps, and the display timing block. */
#ifndef SYSTEM_MAINLOOPJOB_H
#define SYSTEM_MAINLOOPJOB_H

#include "rr/rr_types.h"
#include "system/GameModeJob.h"         /* CJob */
#include "system/LoadJob.h"             /* CPackage */

/* System::CMainLoopJob. */
typedef struct CMainLoopJob {
    CJob base;
    int32_t frame;                      /* frames run */
    bool setAtStart8, setAtStart9, setAtStart10;
    bool pauseMenuOpen;
    bool paused;                        /* the play time stops counting */
    bool clearedAtStart13;
    bool catchUp;                       /* a tick run without drawing; the save dialog waits. Always false
                                           here: every tick is recorded, and os_frame_wait returns
                                           at once while the game is behind */
    CJob *job;                          /* the one it steps: the game mode job */
    int32_t unk_14, unk_18;
    int32_t frameStartTime;
    bool powerTickDefault;
} CMainLoopJob;
RR_SIZE32(CMainLoopJob, 0x24);
RR_OFF32(CMainLoopJob, job, 0x10);
RR_OFF32(CMainLoopJob, frameStartTime, 0x1c);

extern CMainLoopJob *g_mainLoopJob;
extern const CJobVtbl g_CMainLoopJobVtbl;

void CMainLoopJob_Init(CMainLoopJob *self);             /* sets the vtable; the job is made in main */
void CMainLoopJob_InitSystem(CMainLoopJob *self);       /* memory, display, the NOW LOADING screen */
void CMainLoopJob_Begin(CMainLoopJob *self);            /* the startup loads; starts the first job */
int  CMainLoopJob_Step(CMainLoopJob *self);             /* one tick: FlipFrame, then RunFrame */
void CMainLoopJob_End(CMainLoopJob *self);
void CMainLoopJob_StartFrameTiming(CMainLoopJob *self);
int  CMainLoopJob_RunFrame(CMainLoopJob *self, bool first);
void CMainLoopJob_SwitchJob(CMainLoopJob *self, CJob *next);
/* The pad's controller and the packages this file owns, for Startup.c. */
void MainLoopJob_InitStatics(void);
void MainLoopJob_FiniStatics(void);

/* Time since the frame began. */
float FramePercent(void);               /* percent of 1/60 s */
int   IsBehind(int frames);
int   FramesElapsed(void);
int   FrameMicroseconds(void);

/* The display timing settings: kept, never read. */
typedef struct DisplayTimingSettings {
    int32_t settings[15];
} DisplayTimingSettings;
RR_SIZE32(DisplayTimingSettings, 0x3c);
typedef struct CDisplayTiming {
    DisplayTimingSettings base;
    int32_t resetValue60;
} CDisplayTiming;
RR_SIZE32(CDisplayTiming, 0x40);
void DisplayTimingSettings_Init(DisplayTimingSettings *self);
void CDisplayTiming_Init(CDisplayTiming *self);
void CDisplayTiming_DisplayTimingSetStub(CDisplayTiming *self, int a, int b);
void CDisplayTiming_DisplayTimingEmptyHook(CDisplayTiming *self);
void CDisplayTiming_DisplayTimingSecondEmptyHook(CDisplayTiming *self);

/* The seven NOW LOADING texts, by language. */
extern const char *const g_loadingText[7] RR_DATA(0x1b8be0);

extern int32_t g_catchUpFrame;
extern int32_t g_startupStage;          /* how far the startup got: what the end has to undo */
extern int32_t g_frameStartHcount, g_frameStartTime;
extern CDisplayTiming g_displayTiming;
extern CPackage g_soundCommonPackage, g_engineSound, g_rallyXCommonPackage, g_rallyXBgmPackage;
extern CPackage g_dataBasePackage, g_streamCommonPackage;

#endif
