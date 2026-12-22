/* The game mode job: what the main loop steps. It has a job for every mode of the game, steps the
   current one, and changes to another when a mode asks for it. */
#include "rr/rr_os.h"
#include "sequence/GameSaveData.h"
#include "sequence/MainMenuModeJob.h"
#include "sequence/OptionModeJob.h"
#include "sequence/SaveLoadModeJob.h"
#include "sequence/SingleRaceModeJob.h"
#include "sequence/TitleModeJob.h"
#include "sequence/WirelessBattleModeJob.h"
#include "system/GameModeJob.h"
#include "system/MainLoopJob.h"

CGameModeJob g_gameModeJob;
CTitleModeJob g_titleModeJob;
CMainMenuModeJob g_mainMenuModeJob;
CSingleRaceModeJob g_singleRaceModeJob;
CWirelessBattleModeJob g_wirelessBattleModeJob;
COptionModeJob g_optionModeJob;
CSaveLoadModeJob g_saveLoadModeJob;

static void Begin(CJob *self) { CGameModeJob_Begin((CGameModeJob *)self); }
static int  Step(CJob *self)  { return CGameModeJob_Step((CGameModeJob *)self); }
static void End(CJob *self)   { CGameModeJob_End((CGameModeJob *)self); }

const CJobVtbl g_CGameModeJobVtbl = { Begin, Step, End };

/* @from 0x006a58 0x006b7c */
void GameModeJob_InitStatics(void)
{
    CGameModeJob_Init(&g_gameModeJob);
    CTitleModeJob_Init(&g_titleModeJob);
    CMainMenuModeJob_Init(&g_mainMenuModeJob);
    CSingleRaceModeJob_Init(&g_singleRaceModeJob);
    CWirelessBattleModeJob_Init(&g_wirelessBattleModeJob);
    COptionModeJob_Init(&g_optionModeJob);
    CSaveLoadModeJob_Init(&g_saveLoadModeJob);
}

/* @from 0x0067b4 0x0067fc
   No mode yet. The random numbers start from the time; the original took the console's, which had
   run for a while by then, so this takes a number that differs with every start. */
void CGameModeJob_Init(CGameModeJob *self)
{
    self->base.vt = &g_CGameModeJobVtbl;
    self->job = NULL;
    self->clearedAtStart24 = 0;
    self->seed = os_random_seed();
}

/* @from 0x006844
   A new game with its settings, at the title. */
void CGameModeJob_Begin(CGameModeJob *self)
{
    self->clearedAtStart24 = 0;
    self->frames = 0;
    CGameSaveData_InitNewGame(&g_gameSaveData);
    CGameSaveData_ApplySettings(&g_gameSaveData);
    self->job = CGameModeJob_SelectJob(self, 0);
    CJob_Begin(&self->job->base);
}

/* @from 0x0068b0
   A tick of the mode; counts the play time, changes the mode when asked to, and moves the random
   numbers on. */
int CGameModeJob_Step(CGameModeJob *self)
{
    CJob_Step(&self->job->base);
    if (!g_mainLoopJob->paused)
        self->frames++;
    CGameModeJob_SwitchMode(self);
    self->seed = self->seed * 0x19660d + 0x3c6ef35f;
    return 0;
}

/* @from 0x006934 */
void CGameModeJob_End(CGameModeJob *self)
{
    if (self->job) {
        CJob_End(&self->job->base);
        self->job = NULL;
    }
}

/* @from 0x006978
   Makes a mode the current one and gives its job. */
CModeJob *CGameModeJob_SelectJob(CGameModeJob *self, int mode)
{
    self->mode = self->nextMode = mode;
    switch (mode) {
    case 0:
        return &g_titleModeJob.base;
    case 1:
        return &g_mainMenuModeJob.base;
    case 5:
    case 6:
        return &g_wirelessBattleModeJob.base;
    case 7:
        return &g_saveLoadModeJob.base;
    case 8:
        return &g_optionModeJob.base;
    default:                            /* 2, 3 and 4 */
        return &g_singleRaceModeJob.base;
    }
}

/* @from 0x0069ec */
void CGameModeJob_RequestMode(CGameModeJob *self, int mode)
{
    self->nextMode = mode;
}

/* @from 0x0069f4 */
void CGameModeJob_SwitchMode(CGameModeJob *self)
{
    if (self->mode == self->nextMode)
        return;
    CJob_End(&self->job->base);
    self->job = CGameModeJob_SelectJob(self, self->nextMode);
    CJob_Begin(&self->job->base);
}
