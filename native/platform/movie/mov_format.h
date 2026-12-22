/* mov_format.h: a movie as the converter stores it.
 *
 * The blob "movie/<name>" (the disc's file name without .pmf) is a MovHead, then `pictures` MovUnits
 * in decoding order, then the H.264 stream, byte for byte the disc's own: Annex B, one access unit
 * after another without a gap. The sound is not in it: every sound stream of the movie is a track of
 * its own, "movie/<name>/sound0" and on (AudTrackHead in rr_audio.h). The first sample of each belongs
 * to the first moment of the first picture.
 */
#ifndef MOV_FORMAT_H
#define MOV_FORMAT_H

#include "rr/rr_types.h"

enum {
    MOV_CLOCK = 90000,      /* pts count this many to the second */
    MOV_KEY   = 1           /* MovUnit.flags: decoding can start here (an IDR picture) */
};

typedef struct MovHead {
    char     magic[4];      /* "RRM1" */
    uint32_t head_size;     /* sizeof(MovHead) */
    uint32_t width, height;
    uint32_t pictures;      /* access units; each is one picture */
    uint32_t picture_time;  /* 3003: 30000/1001 pictures a second */
    uint32_t sounds;        /* sound streams */
    uint32_t max_unit;      /* bytes of the longest access unit */
    uint64_t video_size;    /* bytes of the H.264 stream */
} MovHead;

typedef struct MovUnit {
    uint64_t offset;        /* from the start of the H.264 stream */
    uint32_t size;
    uint32_t flags;         /* MOV_KEY */
    int64_t  pts;           /* when its picture is shown; the first picture shown has 0 */
} MovUnit;

#endif
