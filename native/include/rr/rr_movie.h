/* rr_movie.h: the full-screen movies.
 *
 * A movie is opened by the name the game has in g_movieFileNames ("Movie/opening.pmf") and stepped
 * once per game step (1/60 s). Its sound plays on channel 1 of rr_audio.h and leads: the picture
 * shown is the one that belongs to what is being heard. A movie without sound, or opened without
 * it, runs on the steps alone, a picture every two of them, as the original's did.
 */
#ifndef RR_MOVIE_H
#define RR_MOVIE_H

#include "rr/rr_types.h"
#include "rr/rr_gfx.h"

typedef struct MovieStream MovieStream;

/* NULL: no such movie (the game's "Movie/namcomuseum.pmf" is not on the disc either). */
MovieStream *mov_open(const char *name, int sound);
void   mov_close(MovieStream *m);

/* The first call starts it. Returns 1 while the movie plays, 0 once the last picture has had its
   time and the sound is out, or mov_stop was called. A paused movie returns 1. */
int  mov_step(MovieStream *m);
void mov_stop(MovieStream *m);
int  mov_finished(const MovieStream *m);

/* The picture to show, or NULL before the first step: a 512 x 512 texture whose top left
   mov_width x mov_height texels (480 x 272) are the picture. The same texture every time; its
   version changes with the picture. */
const GfxTexture *mov_texture(const MovieStream *m);
int  mov_width(const MovieStream *m);
int  mov_height(const MovieStream *m);
/* Draws the picture over the whole screen, without blending or depth. The state it changes is put
   back to gfx_reset_state's. */
void mov_draw(const MovieStream *m, GfxList *l);

/* What the hard subtitles are timed in (CMoviePlayer::frames): steps of 1/60 s since the first
   picture. With sound it follows the sound. */
int  mov_ticks(const MovieStream *m);
int  mov_picture(const MovieStream *m);           /* the number of the picture shown, from 0 */
int  mov_picture_count(const MovieStream *m);

void mov_pause(MovieStream *m, int on);
void mov_set_volume(MovieStream *m, float v);     /* 0 .. 1; starts at 1 */
void mov_set_loop(MovieStream *m, int on);        /* starts again after the last picture; off at first */

#endif
