/* The start of the game: what platform/ calls once the window, the sound and the data are there. */
#include <stdio.h>
#include <stdlib.h>
#include "rr/rr_os.h"
#include "system/FileIo.h"
#include "system/Language.h"
#include "system/MainLoopJob.h"
#include "system/Startup.h"
#include "system/main.h"

enum { SAVE_TICKS = 120 };              /* the longest wait at the end for a save to be written */

/* @from 0x000478
   Sets the folder the data's loose files are in, with its slash. */
void SetDataDir(const char *dir)
{
    snprintf(g_dataDir, sizeof g_dataDir, "%s", dir);
}

/* @from 0x0006b8 0x0003f0
   Makes the main loop job, starts it, steps it until the player closes the window, and ends it. A
   save that is being written then is finished first. */
int rr_main(void)
{
    int i;

    SetDataDir("Data/");
    InitStatics();
    SelectLanguage(os_language());
    g_mainLoopJob = calloc(1, sizeof *g_mainLoopJob);
    if (!g_mainLoopJob)
        return 1;
    CMainLoopJob_Init(g_mainLoopJob);
    CMainLoopJob_InitSystem(g_mainLoopJob);
    g_mainLoopJob->job = &g_gameModeJob.base;
    CJob_Begin(&g_mainLoopJob->base);
    while (!CJob_Step(&g_mainLoopJob->base))
        ;
    for (i = 0; i < SAVE_TICKS && os_save_status() != OS_DIALOG_NONE; i++)
        CJob_Step(&g_mainLoopJob->base);
    CJob_End(&g_mainLoopJob->base);
    free(g_mainLoopJob);
    g_mainLoopJob = NULL;
    FiniStatics();
    return 0;
}
