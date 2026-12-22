/* aud_int.h: what the mixer (mixer.c), the track player (track.c) and the reverb (reverb.c) share. */
#ifndef AUD_INT_H
#define AUD_INT_H

#include "rr/rr_audio.h"
#include "audio/flac.h"
#include <stdatomic.h>

/* Samples decoded ahead of the listener: a second and a half. A power of two. */
enum { AUD_RING = 65536, AUD_RING_BACK = 64 };

/* An open track. `ring` holds it in the order it is heard, jumps back already made, so that a
   reader only ever counts upwards: sample v of the play is ring[v % AUD_RING]. */
struct AudTrack {
    AudTrackHead head;

    /* where the data is: in memory, or in a blob */
    const uint8_t *mem;             /* the FLAC data, or NULL */
    int            blob;
    uint64_t       flac_at;         /* the FLAC data in the blob */
    uint64_t      *index_own;       /* blob: the frame offsets, read at open */
    const uint8_t *index;           /* the frame offsets, as stored */
    FlacInfo       info;

    /* the decoder: under the track lock */
    uint8_t  *in;
    int32_t  *pcm[FLAC_MAX_CHANNELS];
    uint32_t  have;                 /* the frame in pcm, ~0 none */
    uint32_t  have_len;
    uint32_t  pos;                  /* the next stored sample to put into the ring */
    int       loops_left;
    int       in_passage;           /* between length and loop_end */
    int       broken;
    AudTrack *next;

    /* the current cue */
    uint32_t start;
    int      whole, loops;

    int16_t (*ring)[2];
    _Atomic uint64_t written;       /* by the decoder */
    _Atomic uint64_t kept;          /* by the mixer: samples before it are no longer needed */
    _Atomic uint64_t heard;         /* by the mixer */
    _Atomic int      complete;      /* written will not grow any more */
    _Atomic int      ended;         /* heard to the end */
    uint64_t         grain_floor;   /* the mixer's own, while it mixes a grain */
};

/* The lock over everything the mixer reads. Held for a grain at most. Taken after the track lock
   when both are needed. */
void aud_lock(void);
void aud_unlock(void);
/* With the lock held: no voice or channel plays t any more. */
void aud_detach(AudTrack *t);

void aud_tracks_start(void);        /* the worker that keeps the rings filled */
void aud_tracks_stop(void);

/* ---- reverb: one grain at a time, both ways interleaved stereo at AUD_RATE ---- */
typedef struct Reverb Reverb;
Reverb *reverb_new(void);
void    reverb_free(Reverb *r);
void    reverb_type(Reverb *r, int type);
void    reverb_param(Reverb *r, int delay, int feedback);
/* adds the wet sound of `in` to out at the two volumes (1.0 = full) */
void    reverb_run(Reverb *r, const float *in, float *out, int frames, float l, float rv);

#endif
