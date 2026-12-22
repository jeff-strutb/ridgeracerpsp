/* MoviePlayer.h: the full-screen movies and their subtitles. (MoviePlayer.cpp, MovieHardSub.cpp.)
 *
 * The decoder is rr_movie.h's. What fed and paced the console's (MovieDisplay.cpp, MovieFile.cpp,
 * MpegFeeder.cpp, CMovieArena, CMovieVpl, the threads) has no native form. */
#ifndef SYSTEM_MOVIEPLAYER_H
#define SYSTEM_MOVIEPLAYER_H

#include "rr/rr_types.h"

enum { MOVIE_COUNT = 13 };
extern const char *const g_movieFileNames[MOVIE_COUNT] RR_DATA(0x1d4700);

typedef struct CMoviePlayer {
    struct MovieStream *stream;         /* mov_open's (rr/rr_movie.h), NULL when it could not be opened */
    int32_t movie;                      /* its number */
    int32_t frames;                     /* the clock of the subtitles: mov_ticks */
} CMoviePlayer;

/* The subtitles of the introduction: messages with the frames they are shown from and to. */
typedef struct CMovieHardSub {
    int32_t start[15], end[15], id[15];
    int32_t count;
    int32_t x, y;
    int32_t oneLineY;                   /* y for a message of a single line */
    int32_t shadowOffset;
    float scale;
    int32_t shadowMode;                 /* 0 none, 1 below, 2 on both sides */
    int32_t fadeFrames;
    float alpha, alphaStep;
} CMovieHardSub;
RR_SIZE32(CMovieHardSub, 0xdc);
RR_OFF32(CMovieHardSub, x, 0xb8);
RR_OFF32(CMovieHardSub, alpha, 0xd4);

/* Movie number 1 is the introduction in the console's language. A movie stops when it is over, or
   when g_movieRunStatus is set to -10. */
int  StartMovie(int movie, int sound);
int  StepMovie(void);                   /* 1 playing, -1 just over, 0 none */
void StopMovie(void);
int  GetMovieState(void);

void CMoviePlayer_Init(CMoviePlayer *self, const char *name, int sound);
void CMoviePlayer_Fini(CMoviePlayer *self);
int  CMoviePlayer_Update(CMoviePlayer *self);   /* draws the picture; 1 once the movie is over */
int  CMoviePlayer_Start(CMoviePlayer *self, const char *name);

void CMovieHardSub_Init(CMovieHardSub *self);
void CMovieHardSub_Fini(CMovieHardSub *self);
int  CMovieHardSub_Load(CMovieHardSub *self);
void CMovieHardSub_Clear(CMovieHardSub *self, char *buf, int n);
int  CMovieHardSub_Draw(CMovieHardSub *self);

extern int32_t g_movieRunStatus;        /* these five are 1 at first */
extern int32_t g_movieDataReady;
extern int32_t g_movieHasEnded;
extern int32_t g_movieHasSound;
extern int32_t g_movieShowSubtitles;
extern int32_t g_movieError;            /* 0, 1 no such movie */
extern int32_t g_moviePhase;            /* 0 starting, 1 playing, 2 finished */
extern int32_t g_movieState;            /* 1 while a movie exists, -1 just after it ended */
extern int32_t g_movieFramesPlayed;
extern int32_t g_movieNumber;
extern struct CMenuLayer *g_movieTextLayer;     /* the menu whose text the subtitles are drawn with */
extern CMoviePlayer *g_moviePlayer;
extern CMovieHardSub *g_movieHardSub;

#endif
