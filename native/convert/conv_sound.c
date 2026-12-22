/* conv_sound.c: the sound files. A bank's header becomes a BankHeader with its tones, a bank's samples
 * a BankData (sound/SoundBank.h); the other files of the sound packages hold numbers or text and are
 * taken as they are.
 *
 * The samples are the disc's, decoded from its 4-bit coding exactly as the PSP's sound chip does it:
 * the same integers, rounding and clamping. Nothing else happens to them: each keeps its own rate,
 * level, length and loop. */
#include <stdlib.h>

#include "rr/rr_pack.h"
#include "sound/SoundBank.h"
#include "sound/SoundFiles.h"
#include "conv.h"

enum { BLOCK_FRAMES = 28 };
enum { FLAG_END = 1, FLAG_REPEAT = 2, FLAG_LOOP_START = 4 };    /* DiscAdpcmBlock.flags */

/* The decoder's memory: the two samples before. */
typedef struct Adpcm {
    int32_t s1, s2;
} Adpcm;

static int16_t *decode_block(RrConv *c, const RrcFile *in, Adpcm *a, const DiscAdpcmBlock *b, int16_t *out)
{
    static const int8_t coef[5][2] = {{0, 0}, {60, 0}, {115, -52}, {98, -55}, {122, -60}};
    int shift = b->shift_filter & 15, filter = b->shift_filter >> 4;
    int i;

    if (filter > 4)
        rrc_fail(c, "%s/%s: a sample block with filter %d", in->package, in->name, filter);
    for (i = 0; i < BLOCK_FRAMES; i++) {
        int nibble = i & 1 ? b->data[i / 2] >> 4 : b->data[i / 2] & 15;
        int32_t s = (int16_t)(uint16_t)(nibble << 12) >> shift;

        s += (a->s1 * coef[filter][0] + a->s2 * coef[filter][1]) >> 6;
        s = s < -32768 ? -32768 : s > 32767 ? 32767 : s;
        a->s2 = a->s1;
        a->s1 = s;
        *out++ = (int16_t)s;
    }
    return out;
}

/* Sample memory that grows. */
typedef struct Pcm {
    int16_t *p;
    size_t n, cap;
} Pcm;

static int16_t *pcm_room(RrConv *c, Pcm *b, size_t frames)
{
    if (b->n + frames > b->cap) {
        b->cap = (b->n + frames) * 2;
        b->p = realloc(b->p, b->cap * sizeof *b->p);
        if (!b->p)
            rrc_fail(c, "out of memory");
    }
    return b->p + b->n;
}

/* Decodes blocks behind what is in b. */
static void decode_run(RrConv *c, const RrcFile *in, Adpcm *a, const DiscAdpcmBlock *b, int blocks, Pcm *out)
{
    int16_t *p = pcm_room(c, out, (size_t)blocks * BLOCK_FRAMES);
    int i;

    for (i = 0; i < blocks; i++)
        p = decode_block(c, in, a, &b[i], p);
    out->n += (size_t)blocks * BLOCK_FRAMES;
}

/* Decodes one sample of n blocks, the last with its end flag, and sets everything but pcm.

   At the jump back the chip keeps the decoder's memory, so the loop sounds a little different the
   second time than the first, until the difference has died away. The loop is therefore decoded
   again from the state at its end, until it ends in a state it has ended in before: from there on
   everything repeats (every pass alike, but for two stray blocks no tone plays, which take turns).
   What the repeat has in common with the samples before it is not kept twice: the loop closes as
   early as it can. */
static void decode_sample(RrConv *c, const RrcFile *in, const DiscAdpcmBlock *b, int n, BankSample *s, Pcm *out)
{
    enum { PASSES = 64 };
    size_t base = out->n, frames, repeat;
    Adpcm a = {0, 0}, end[PASSES];
    int loop = 0, pass, back = 0, i;

    for (i = 0; i < n; i++)
        if (b[i].flags & FLAG_LOOP_START)
            loop = i;
    decode_run(c, in, &a, b, n, out);
    s->length = (uint32_t)n * BLOCK_FRAMES;
    if (!(b[n - 1].flags & FLAG_REPEAT)) {
        s->loopPoint = s->loopStart = -1;
        s->loopEnd = 0;
        s->frames = s->length;
        return;
    }
    s->loopPoint = loop * BLOCK_FRAMES;
    for (pass = 0; back == 0; pass++) {
        if (pass == PASSES)
            rrc_fail(c, "%s/%s: the loop of the sample at %u never settles", in->package, in->name, s->start);
        end[pass] = a;
        decode_run(c, in, &a, b + loop, n - loop, out);
        for (i = 0; i <= pass; i++)
            if (a.s1 == end[i].s1 && a.s2 == end[i].s2)
                back = pass + 1 - i;
    }
    frames = out->n - base;
    repeat = (size_t)back * (size_t)(n - loop) * BLOCK_FRAMES;
    while (frames > s->length && frames > repeat && out->p[base + frames - 1] == out->p[base + frames - 1 - repeat])
        frames--;
    s->frames = s->loopEnd = (uint32_t)frames;
    s->loopStart = (int32_t)(frames - repeat);
    out->n = base + frames;
}

/* A file of samples: they follow each other, each up to a block with the end flag. */
static void *convert_samples(RrConv *c, const RrcFile *in)
{
    const DiscAdpcmBlock *b = (const DiscAdpcmBlock *)(const void *)in->data;
    int blocks = (int)(in->size / sizeof *b);
    BankData *data = RRC_NEW(c, BankData);
    Pcm out = {0};
    BankSample *s;
    size_t *first;
    int16_t *pcm;
    int count = 0, start = 0, i;

    for (i = 0; i < blocks; i++)
        count += b[i].flags & FLAG_END;
    if (in->size % sizeof *b != 0 || count == 0 || !(b[blocks - 1].flags & FLAG_END))
        rrc_fail(c, "%s/%s is no file of samples", in->package, in->name);
    s = RRC_ARRAY(c, BankSample, count);
    first = calloc((size_t)count, sizeof *first);
    if (!first)
        rrc_fail(c, "out of memory");
    count = 0;
    for (i = 0; i < blocks; i++) {
        if (!(b[i].flags & FLAG_END))
            continue;
        s[count].start = (uint32_t)(start * sizeof *b);
        first[count] = out.n;
        decode_sample(c, in, b + start, i + 1 - start, &s[count], &out);
        start = i + 1;
        count++;
    }
    pcm = rrc_memdup(c, out.p, out.n * sizeof *pcm, 16);
    for (i = 0; i < count; i++)
        RRC_SET(c, s[i].pcm, pcm + first[i]);
    data->size = in->size;
    data->count = count;
    RRC_SET(c, data->samples, s);
    free(first);
    free(out.p);
    return data;
}

/* A bank's header. The tones are the disc's; the address of the sample, which the game fills in when
   it loads the bank, is as wide as the machine's here, so they are longer. */
static void *convert_bank_header(RrConv *c, const RrcFile *in)
{
    const DiscBankHeader *h = (const DiscBankHeader *)(const void *)in->data;
    int is3d = h->magic[1] == '3';
    uint32_t params = (uint32_t)(sizeof *h + h->count * sizeof(DiscBankTone));
    const uint8_t *tones = conv_at(c, in, sizeof *h, h->count * sizeof(DiscBankTone));
    BankHeader *out;
    BankTone *t;
    int i;

    _Static_assert(sizeof(BankHeader) == sizeof(DiscBankHeader), "the headers are alike");
    if (h->count > BANK_TONES)
        rrc_fail(c, "%s/%s has %d tones", in->package, in->name, h->count);
    out = rrc_alloc(c, sizeof *out + h->count * (sizeof *t + (is3d ? sizeof(Sound3DParams) : 0)), 16);
    memcpy(out, h, sizeof *out);
    t = BankHeader_Tones(out);
    for (i = 0; i < h->count; i++, t++) {
        DiscBankTone d;

        memcpy(&d, tones + i * sizeof d, sizeof d);
        memcpy(t, d.head, sizeof d.head);
        t->size = d.size;
        t->start = d.start;
        memcpy(t->unk_40, d.tail, sizeof t->unk_40);
        memcpy(t->unk_48, d.tail + sizeof t->unk_40, sizeof t->unk_48);
    }
    if (is3d)
        memcpy(BankHeader_Params3D(out), conv_at(c, in, params, h->count * sizeof(Sound3DParams)),
               h->count * sizeof(Sound3DParams));
    return out;
}

void *rrc_conv_sound(RrConv *c, const RrcFile *in)
{
    if (in->kind == RR_KIND_SOUND_DATA && strncmp(in->package, "WallSound_", 10) != 0)
        return convert_samples(c, in);
    if (in->size >= sizeof(DiscBankHeader) && (memcmp(in->data, "PHD", 3) == 0 || memcmp(in->data, "P3D", 3) == 0))
        return convert_bank_header(c, in);
    if (strcmp(in->name, "SndCnfg") == 0) {     /* a text: ended with a 0 for its reader */
        char *text = rrc_alloc(c, (size_t)in->size + 1, 1);

        memcpy(text, in->data, in->size);
        return text;
    }
    return rrc_memdup(c, in->data, in->size, 16);
}
