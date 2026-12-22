/* The full-screen movies. One plays at a time; the game asks for it by its number, steps it once a
   tick, and hears when it is over. The introductions carry subtitles, drawn over the picture.

   The console's decoder, with its threads, buffers and memory pool, has no native form: the movies
   are played by rr_movie.h, the picture led by the sound. */
#include <stdio.h>
#include <stdlib.h>
#include "rr/rr_movie.h"
#include "sequence/MenuBase.h"
#include "system/Graphics.h"
#include "system/GraphicsDraw.h"
#include "system/Language.h"
#include "system/MoviePlayer.h"

enum { MOVIE_INTRODUCTION = 1, MOVIE_LAST_INTRODUCTION = 6 };
enum { RUN = 1, RUN_STOP = -10 };
enum { PHASE_STARTING = 0, PHASE_PLAYING = 1, PHASE_FINISHED = 2 };
enum { STATE_NONE = 0, STATE_PLAYING = 1, STATE_JUST_OVER = -1 };

int32_t g_movieRunStatus = RUN;
int32_t g_movieDataReady = 1;           /* a movie never waits for its data here */
int32_t g_movieHasEnded = 1;
int32_t g_movieHasSound = 1;
int32_t g_movieShowSubtitles = 1;
int32_t g_movieError;
int32_t g_moviePhase;
int32_t g_movieState;
int32_t g_movieFramesPlayed;
int32_t g_movieNumber;
CMenuLayer *g_movieTextLayer;
CMoviePlayer *g_moviePlayer;
CMovieHardSub *g_movieHardSub;

static bool HasSubtitles(int movie)
{
    return movie >= MOVIE_INTRODUCTION && movie <= MOVIE_LAST_INTRODUCTION;
}

/* The introduction in the language of the game. */
static int Introduction(void)
{
    switch (GetLanguage()) {
    case LANG_FRENCH:
        return 3;
    case LANG_SPANISH:
        return 4;
    case LANG_GERMAN:
        return 5;
    case LANG_ITALIAN:
        return 6;
    default:
        return 2;
    }
}

/* @from 0x08a71c
   Starts a movie, unless one plays already. */
int StartMovie(int movie, int sound)
{
    if (g_movieState != STATE_JUST_OVER && g_movieState != STATE_NONE)
        return 0;
    g_movieRunStatus = RUN;
    g_movieNumber = movie == MOVIE_INTRODUCTION ? Introduction() : movie;
    g_moviePlayer = calloc(1, sizeof *g_moviePlayer);
    CMoviePlayer_Init(g_moviePlayer, g_movieFileNames[g_movieNumber], sound);
    g_moviePlayer->movie = g_movieNumber;
    g_movieState = STATE_PLAYING;
    return 0;
}

/* @from 0x08a864
   A tick of the movie: 1 while it plays, -1 once when it is over and gone, 0 when there is none. */
int StepMovie(void)
{
    if (g_movieState == STATE_PLAYING && g_moviePlayer) {
        if (CMoviePlayer_Update(g_moviePlayer) == 1) {
            g_movieState = STATE_JUST_OVER;
            if (HasSubtitles(g_movieNumber) && g_movieHardSub) {
                CMovieHardSub_Fini(g_movieHardSub);
                free(g_movieHardSub);
                g_movieHardSub = NULL;
            }
            CMoviePlayer_Fini(g_moviePlayer);
            free(g_moviePlayer);
            g_movieHasEnded = 1;
            g_moviePlayer = NULL;
            return -1;
        }
        if (HasSubtitles(g_movieNumber))
            CMovieHardSub_Draw(g_movieHardSub);
        g_movieFramesPlayed++;
        return 1;
    }
    if (g_movieState == STATE_JUST_OVER)
        g_movieState = STATE_NONE;
    return 0;
}

/* @from 0x08a998
   Ends the movie at its next step. */
void StopMovie(void)
{
    if (g_movieState == STATE_PLAYING)
        g_movieRunStatus = RUN_STOP;
}

/* @from 0x08a9c0 */
int GetMovieState(void)
{
    return g_movieState;
}

/* @from 0x08a9cc 0x08ae24 0x08c3e4 0x08c528
   Opens the movie, on a black screen, with its subtitles. One that is not there is over at once. */
void CMoviePlayer_Init(CMoviePlayer *self, const char *name, int sound)
{
    self->stream = NULL;
    self->frames = 0;
    g_movieHasSound = sound;
    g_movieError = 0;
    g_moviePhase = PHASE_STARTING;
    SwitchPixelFormat(3, 0);
    if (HasSubtitles(g_movieNumber)) {
        g_movieHardSub = calloc(1, sizeof *g_movieHardSub);
        CMovieHardSub_Init(g_movieHardSub);
        CMovieHardSub_Load(g_movieHardSub);
    }
    if (CMoviePlayer_Start(self, name) == -1)
        g_movieError = 1;
    if (g_movieError)
        g_moviePhase = PHASE_FINISHED;
}

/* The picture, whole and as large as the window allows; what is left of the window is black. */
static void DrawPicture(const CMoviePlayer *self)
{
    static const Pos16 whole[2] = { { 0, 0, 0 }, { 480, 272, 0 } };
    GfxList *l = BeginCallList();

    gfx_reset_state(l);
    gfx_object(l, NULL, 0);
    gfx_disable(l, GFX_BLEND);
    gfx_disable(l, GFX_DEPTH_TEST);
    DrawRect2D(whole, GFX_RGBA(0, 0, 0, 255));
    gfx_anchor(l, GFX_ANCHOR_CENTRE);
    mov_draw(self->stream, l);
    EndCallList();
}

/* @from 0x08b27c 0x08b910
   Shows the picture of this tick and counts the subtitles' clock. 1 once the movie is over. */
int CMoviePlayer_Update(CMoviePlayer *self)
{
    if (g_moviePhase == PHASE_STARTING)
        g_moviePhase = PHASE_PLAYING;
    if (g_moviePhase == PHASE_PLAYING) {
        if (g_movieRunStatus != RUN)
            mov_stop(self->stream);
        if (!mov_step(self->stream))
            g_moviePhase = PHASE_FINISHED;
    }
    if (g_moviePhase == PHASE_FINISHED)
        return 1;
    DrawPicture(self);
    self->frames = mov_ticks(self->stream) + 1;
    return 0;
}

/* @from 0x08b32c 0x08b598
   Closes the movie and leaves a black screen. */
void CMoviePlayer_Fini(CMoviePlayer *self)
{
    mov_close(self->stream);
    self->stream = NULL;
    g_moviePhase = PHASE_FINISHED;
    SwitchPixelFormat(1, 0);
}

/* @from 0x08b804
   Opens the movie: 0, or -1 when it is not there. */
int CMoviePlayer_Start(CMoviePlayer *self, const char *name)
{
    self->stream = mov_open(name, g_movieHasSound);
    if (!self->stream)
        fprintf(stderr, "movie: %s is not there\n", name);
    return self->stream ? 0 : -1;
}
