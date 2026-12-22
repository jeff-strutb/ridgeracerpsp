/* conv_media.h: what the converters of music and movies share. Build time only. */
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

/* The samples as a FLAC stream, in malloc'd memory; NULL without memory (conv_flac.c). md5: of the samples. */
uint8_t *media_flac(const int16_t *pcm, uint32_t frames, uint32_t channels, uint32_t rate, const uint8_t md5[16],
                    size_t *size);

/* Calls piece(ctx, 0) to piece(ctx, n - 1), several at once on several processors, and returns when all are
   done. A piece may not stop the conversion (rrc_fail) and writes only what is its own (conv_threads.c). */
void media_share_out(void (*piece)(void *ctx, int i), void *ctx, int n);

/* Decodes a whole ATRAC3plus file (ext: "at3" for a RIFF file, "oma" for an OpenMG one) to 16 bits:
   everything the decoder gives, from its very first sample, 2048 per unit. malloc'd, interleaved.
   units is how many units the file holds; another number of samples stops the conversion.
   conv_at3.c, or the builder's own. */
int16_t *media_decode_at3(RrConv *c, const char *what, const char *ext, const void *file, size_t size,
                          uint32_t channels, uint32_t units);

#endif
