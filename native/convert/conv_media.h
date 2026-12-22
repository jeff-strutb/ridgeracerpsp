/* conv_media.h: what conv_stream.c offers conv_movie.c. Build time only. */
#ifndef RR_CONV_MEDIA_H
#define RR_CONV_MEDIA_H

#include "rr/rr_audio.h"
#include "rr/rr_pack.h"

/* Samples on their way into a track, interleaved. */
typedef struct MediaTrack {
    const char    *name;
    const int16_t *pcm;
    uint32_t       frames, channels, rate;
    uint32_t       length;              /* AudTrackHead has the meaning of all these */
    int32_t        loop_point, loop_start;
    uint32_t       loop_end;
    int32_t        volume, bus_a, bus_b, send, pan;
} MediaTrack;

/* Encodes the samples as FLAC, proves that they come back bit for bit, and returns the whole track
   (AudTrackHead, the frame offsets, the FLAC data) in malloc'd memory. */
uint8_t *media_track(RrConv *c, const MediaTrack *in, size_t *size);

/* Decodes a whole ATRAC3plus file (ext: "at3" for a RIFF file, "oma" for an OpenMG one) to 16 bits:
   everything the decoder gives, from its very first sample, 2048 per unit. malloc'd, interleaved.
   units is how many units the file holds; another number of samples stops the conversion. */
int16_t *media_decode_at3(RrConv *c, const char *what, const char *ext, const void *file, size_t size,
                          uint32_t channels, uint32_t units);

#endif
