/* BackToTitle.c: ends whatever the game is doing and begins it again at its title. The original has no way back there; every
   part is ended by what it has for that itself, in the order in which a race or a menu ends by itself. */
#include "system/BackToTitle.h"

#include <stdlib.h>

#include "net/NetSession.h"
#include "rr/rr_gfx.h"
#include "rr/rr_os.h"
#include "sequence/MainMenuModeJob.h"
#include "sequence/OptionModeJob.h"
#include "sequence/RaceSetup.h"
#include "sequence/RallyXSetup.h"
#include "sequence/ScreenManager.h"
#include "sequence/SequenceManager.h"
#include "sequence/SingleRaceModeJob.h"
#include "sequence/TitleModeJob.h"
#include "sound/AvPlayerManager.h"
#include "sound/Bgm.h"
#include "sound/MenuBgm.h"
#include "system/GameModeJob.h"
#include "system/MainLoopJob.h"
#include "system/MoviePlayer.h"
#include "system/Pad.h"

enum { MODE_START = 0, MODE_MAIN_MENU = 1 };  /* the logos; the title is the first page of the main menu */
enum { TITLE_PAGE = 1 };                /* g_selectedCourse, and the menu's MENU_TAKE_GROUP */
enum { TITLE_WAITS = 2 };               /* the title mode's script: the save is read, the logos go by */
enum { MENU_CLOSED = 0, MENU_RUNNING = 4, MENU_CLOSING = 5 };       /* ScreenMgr.phase */

static bool s_skip;                     /* on the way back: the player has seen the logos, */
static bool s_opening;                  /* and the title's opening, a movie */

/* A race that has begun still has its information; one that ended by itself has given it back. */
static void end_race(void)
{
    if (!g_raceSequence)
        return;
    if (g_raceSequence->info)
        EndRaceKeepResults();
    EndRace();
}

/* the music player's movie, among the options */
static void end_movie(void)
{
    if (!g_movieSequence)
        return;
    g_movieSequence->base.vt->End(&g_movieSequence->base);
    g_movieSequence->base.vt->Delete(&g_movieSequence->base);
    g_movieSequence = NULL;
}

static void close_menus(void)
{
    ScreenMgr *m = &g_screenManager;

    if (g_endRoll) {
        CEndRoll_Stop(g_endRoll);
        free(g_endRoll);
        g_endRoll = NULL;
        StopMovie();
    }
    /* one that waits behind a race to be shown again still has its movie, whatever it is counted as */
    if (m->layer && (m->phase == MENU_RUNNING || m->phase == MENU_CLOSING || m->reopen))
        m->layer->vt->Close(m->layer);
    if (!m->loadingScreenPending)
        ScreenMgr_RestartLoadingScreen(m);
    m->layer = NULL;
    m->phase = MENU_CLOSED;
    m->request = SCREEN_NO_REQUEST;
    m->kind = -1;
    m->result = 0;
    m->reopen = 0;
}

static void silence(void)
{
    CBgm_StopAndClear(&g_bgm);
    CMenuBgm_Stop(&g_menuBgm);
    CAvPlayerManager_Stop(&g_avPlayer);
}

static void go_to_title(void)
{
    gfx_cut();
    end_race();
    end_movie();
    if (RallyXRunning())
        RallyXStop();
    CJob_End(&g_gameModeJob.base);      /* the mode, which takes its own screens and the network game with it */
    close_menus();
    silence();
    /* what a sequence has loaded goes in steps, each of which may leave another; the last frees the rest */
    for (int i = 0; i < 8 && g_sequence.leaveHandler.run; i++)
        CSequence_ResetSequence(&g_sequence);
    CSequence_ResetSequence(&g_sequence);
    g_sequence.resetRequested = 0;
    g_mainLoopJob->paused = false;
    g_mainLoopJob->pauseMenuOpen = false;
    g_carPreviewLoading = g_carPreviewActive = g_coursePreviewActive = false;
    g_carPreviewRequest = g_carPreviewLoadingCar = 0;
    g_coursePreviewRequest = g_coursePreviewLoadingCourse = 0;
    g_selectedCourse = g_selectedMode = TITLE_PAGE;
    g_menuChoice = 1;                   /* none */
    s_skip = true;
    s_opening = true;
    CJob_Begin(&g_gameModeJob.base);    /* a new game, whose title reads the saved one */
    os_frame_resync();
}

static int at_title(void)
{
    if (g_gameModeJob.mode == MODE_START)
        return 1;
    if (g_gameModeJob.mode != MODE_MAIN_MENU)
        return 0;
    if (g_screenManager.phase != MENU_RUNNING || !g_screenManager.layer)
        return g_selectedCourse == TITLE_PAGE;
    return g_screenManager.layer->vt->TakeResult(g_screenManager.layer, MENU_TAKE_GROUP) == TITLE_PAGE;
}

void BackToTitle_Step(void)
{
    int here = at_title();

    os_title_here(here);
    if (g_gameModeJob.mode != MODE_START)
        s_skip = false;
    if (s_opening && g_gameModeJob.mode == MODE_MAIN_MENU && g_screenManager.phase == MENU_RUNNING &&
        g_screenManager.layer->moviePlaying) {          /* START ends it, but only from there on */
        g_padReader.pressed |= PAD_START;
        s_opening = g_movieDataReady != 1 || g_movieFramesPlayed < 30;
    }
    if (s_skip && g_titleModeJob.base.state == TITLE_WAITS && g_screenManager.phase == MENU_RUNNING &&
        !CSequence_IsSequenceBusy(&g_sequence)) {       /* all is in: the logos end here */
        g_screenManager.request = SCREEN_CLOSE;
        s_skip = false;
    }
    if (!os_title_requested() || CSequence_IsSequenceBusy(&g_sequence) || (g_endRoll && !g_movieDataReady))
        return;
    os_title_done();
    if (!here)
        go_to_title();
}
