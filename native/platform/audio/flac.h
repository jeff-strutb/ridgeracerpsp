/* flac.h: FLAC decoding, after RFC 9639. The game plays its music, speech and movie sound with it;
 * the converter walks what the encoder wrote with it to index and check it.
 *
 * Everything a stream of up to 24 bits and 8 channels may hold: constant, verbatim, fixed and
 * linear prediction subframes, both Rice codings with every partition order and escaped partitions,
 * wasted bits, left/side, side/right and mid/side stereo, fixed and variable block sizes.
 */
#ifndef FLAC_H
#define FLAC_H

#include <stddef.h>
#include <stdint.h>

enum { FLAC_MAX_CHANNELS = 8, FLAC_MAX_BLOCK = 65535 };

typedef struct FlacInfo {           /* the STREAMINFO block */
    uint32_t min_block, max_block;  /* samples */
    uint32_t min_frame, max_frame;  /* bytes, 0 unknown */
    uint32_t rate, channels, bits;
    uint64_t frames;                /* samples of one channel, 0 unknown */
    uint8_t  md5[16];
} FlacInfo;

typedef struct FlacFrame {
    uint32_t block;                 /* samples of one channel in this frame */
    uint32_t rate, channels, bits;
    uint64_t first;                 /* the number of its first sample */
    size_t   size;                  /* bytes the frame takes */
} FlacFrame;

/* Reads the marker and the metadata blocks at the start of a stream. Returns where the first frame
   begins, or 0 when this is no FLAC stream or n is too short to hold them. */
size_t flac_read_info(const uint8_t *p, size_t n, FlacInfo *info);

/* Decodes the frame that starts at p. out[c] has room for info->max_block samples each. Checks both
   checksums. Returns 1, or 0 for anything that is not a whole, valid frame. */
int flac_decode_frame(const FlacInfo *info, const uint8_t *p, size_t n, int32_t *const *out, FlacFrame *f);

#endif
