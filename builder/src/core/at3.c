/* at3.c: the disc's ATRAC3plus with FFmpeg's decoder, linked in (toolchain/atrac3p.sh), in place of the ffmpeg
 * program a build from source uses (native/convert/conv_at3.c). The samples are the
 * same but for a last bit here and there: the program rounds in another order on some processors. */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <libavcodec/avcodec.h>
#include "conv_media.h"

enum { UNIT = 2048, OMA_HEAD = 96 };

static uint32_t be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }

/* Where the coded units are in the file, and the size of one. */
static int find_units(const char *ext, const uint8_t *p, size_t size, const uint8_t **data, size_t *n, uint32_t *unit)
{
    if (strcmp(ext, "oma") == 0) {
        if (size < OMA_HEAD)
            return 0;
        *unit = ((be16(p + 34) & 0x3ff) + 1) * 8;
        *data = p + OMA_HEAD;
        *n = size - OMA_HEAD;
        return 1;
    }
    *unit = 0;
    for (size_t at = 12; at + 8 <= size;) {             /* a RIFF file */
        uint32_t part = rrc_u32(p + at + 4);
        if (part > size - at - 8)
            return 0;
        if (memcmp(p + at, "fmt ", 4) == 0 && part >= 16)
            *unit = rrc_u16(p + at + 8 + 12);
        if (memcmp(p + at, "data", 4) == 0) {
            *data = p + at + 8;
            *n = part;
            return *unit != 0;
        }
        at += 8 + (size_t)part + (part & 1);
    }
    return 0;
}

int16_t *media_decode_at3(RrConv *c, const char *what, const char *ext, const void *file, size_t size,
                          uint32_t channels, uint32_t units)
{
    const AVCodec *codec = avcodec_find_decoder(AV_CODEC_ID_ATRAC3P);
    AVCodecContext *av = codec ? avcodec_alloc_context3(codec) : NULL;
    AVPacket *packet = av_packet_alloc();
    AVFrame *frame = av_frame_alloc();
    const uint8_t *data = NULL;
    size_t n = 0, count = (size_t)units * UNIT * channels;
    int16_t *pcm = malloc(count * sizeof *pcm + 1);
    uint32_t unit = 0, done = 0;
    int ok = av && packet && frame && pcm && find_units(ext, file, size, &data, &n, &unit);

    if (ok) {
        av->block_align = (int)unit;
        av->sample_rate = 44100;                        /* (it does not look at it) */
        av_channel_layout_default(&av->ch_layout, (int)channels);
        ok = avcodec_open2(av, codec, NULL) == 0;
    }
    for (; ok && done < units && ((size_t)done + 1) * unit <= n; done++) {
        ok = av_new_packet(packet, (int)unit) == 0;     /* (with the room behind it that the decoder reads into) */
        if (!ok)
            break;
        memcpy(packet->data, data + (size_t)done * unit, unit);
        ok = avcodec_send_packet(av, packet) == 0 && avcodec_receive_frame(av, frame) == 0
          && frame->nb_samples == UNIT && frame->format == AV_SAMPLE_FMT_FLTP;
        av_packet_unref(packet);
        for (uint32_t ch = 0; ok && ch < channels; ch++) {
            const float *from = (const float *)frame->extended_data[ch];
            int16_t *to = pcm + (size_t)done * UNIT * channels + ch;
            for (int i = 0; i < UNIT; i++, to += channels) {
                long v = lrintf(from[i] * 32768.0f);
                *to = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
            }
        }
        av_frame_unref(frame);
    }
    av_frame_free(&frame);
    av_packet_free(&packet);
    avcodec_free_context(&av);
    if (!ok || done != units) {
        free(pcm);
        rrc_fail(c, "the sound %s could not be decoded at unit %u of %u", what, done, units);
    }
    return pcm;
}
