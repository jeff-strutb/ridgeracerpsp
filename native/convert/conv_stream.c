/* conv_stream.c: the music into lossless tracks. Build time only.
 *
 * The race music is Data/Sound/bgm_nps_pack.bin: thirty NPSF files, each a 2048 byte header and
 * 4-bit ADPCM, left and right in turns of 2048 bytes. It is decoded here, exactly as the sound
 * chip does it. The jingles inside RRP.DAT are ATRAC3plus in RIFF files, which the ffmpeg program
 * decodes. From the 16-bit samples on nothing is changed: they are stored as FLAC, which ffmpeg
 * writes, and every track is decoded again with the game's own decoder and compared, sample by
 * sample, before it goes into rrdata.bin.
 */
#if !defined(_WIN32)
#define _GNU_SOURCE
#endif
#include "conv_media.h"
#include "audio/flac.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#if defined(_WIN32)
#include <process.h>
#define getpid _getpid
#else
#include <unistd.h>
#endif

static void *need(RrConv *c, void *p)
{
    if (!p) rrc_fail(c, "out of memory");
    return p;
}

/* ---- the ffmpeg program ---- */
/* It is "ffmpeg" on the path, or what $FFMPEG names. */

static void temp_name(char *out, size_t n, const char *ext)
{
    const char *dir = getenv("TMPDIR");
    static int count;

    if (!dir || !*dir) dir = getenv("TEMP");
#if defined(_WIN32)
    if (!dir || !*dir) dir = ".";
#else
    if (!dir || !*dir) dir = "/tmp";
#endif
    snprintf(out, n, "%s/rrconvert-%d-%d.%s", dir, (int)getpid(), count++, ext);
}

/* s as one word of a command line */
static void put_word(char *out, size_t n, const char *s)
{
    size_t at = strlen(out);
#if defined(_WIN32)
    snprintf(out + at, n - at, " \"%s\"", s);
#else
    if (at + 3 < n) { out[at++] = ' '; out[at++] = '\''; }
    for (; *s && at + 6 < n; s++) {
        if (*s == '\'') { memcpy(out + at, "'\\''", 4); at += 4; }
        else out[at++] = *s;
    }
    if (at + 1 < n) out[at++] = '\'';
    out[at] = 0;
#endif
}

/* ffmpeg [before] -i in [after] out */
static int run_ffmpeg(const char *before, const char *in, const char *after, const char *out)
{
    const char *program = getenv("FFMPEG");
    char cmd[4096] = "", line[4200];

    put_word(cmd, sizeof cmd, program && *program ? program : "ffmpeg");
    snprintf(cmd + strlen(cmd), sizeof cmd - strlen(cmd), " -nostdin -v error -y %s -i", before);
    put_word(cmd, sizeof cmd, in);
    snprintf(cmd + strlen(cmd), sizeof cmd - strlen(cmd), " %s", after);
    put_word(cmd, sizeof cmd, out);
#if defined(_WIN32)
    snprintf(line, sizeof line, "\"%s\"", cmd + 1);     /* cmd.exe takes the outer pair off */
#else
    snprintf(line, sizeof line, "%s", cmd + 1);
#endif
    return system(line) == 0;
}

static void write_file(RrConv *c, const char *path, const void *p, size_t n)
{
    FILE *f = fopen(path, "wb");

    if (!f || fwrite(p, 1, n, f) != n || fclose(f) != 0)
        rrc_fail(c, "%s cannot be written: is the disk full?", path);
}

static uint8_t *read_file(RrConv *c, const char *path, size_t *size)
{
    FILE *f = fopen(path, "rb");
    size_t cap = 1 << 20, n = 0, got;
    uint8_t *p = need(c, malloc(cap));

    if (!f) rrc_fail(c, "ffmpeg left no %s", path);
    while ((got = fread(p + n, 1, cap - n, f)) > 0) {
        n += got;
        if (n == cap) p = need(c, realloc(p, cap *= 2));
    }
    fclose(f);
    *size = n;
    return p;
}

static void no_ffmpeg(RrConv *c, const char *what)
{
    rrc_fail(c, "ffmpeg could not convert %s. The build needs the ffmpeg program for the music and the "
                "movies' sound: put it on the path or its place into $FFMPEG, or build with --no-media", what);
}

int16_t *media_decode_at3(RrConv *c, const char *what, const char *ext, const void *file, size_t size,
                          uint32_t channels, uint32_t units)
{
    char in[1024], out[1024];
    size_t n, count = (size_t)units * 2048 * channels;
    uint8_t *raw;
    int16_t *pcm;

    temp_name(in, sizeof in, ext);
    temp_name(out, sizeof out, "f32");
    write_file(c, in, file, size);
    /* the decoder's own float samples; they become 16-bit here, so there is no dither anywhere.
       asetpts only counts the samples anew, for the raw file's writer to be content */
    if (!run_ffmpeg("", in, "-map 0:a:0 -af asetpts=N -c:a pcm_f32le -f f32le", out)) {
        remove(in);
        remove(out);
        no_ffmpeg(c, what);
    }
    raw = read_file(c, out, &n);
    remove(in);
    remove(out);
    if (n != count * sizeof(float))
        rrc_fail(c, "%s decodes to %zu samples, not the %zu it holds", what, n / sizeof(float) / channels,
                 count / channels);
    pcm = need(c, malloc(count * sizeof *pcm + 1));
    for (size_t i = 0; i < count; i++) {
        long v = lrintf(rrc_f32(raw + i * 4) * 32768.0f);
        pcm[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
    }
    free(raw);
    return pcm;
}

/* ---- MD5 (RFC 1321), as FLAC has it in its header ---- */
typedef struct Md5 { uint32_t h[4]; uint64_t n; uint8_t part[64]; } Md5;

static void md5_block(uint32_t h[4], const uint8_t *p)
{
    static const uint8_t turn[4][4] = { { 7, 12, 17, 22 }, { 5, 9, 14, 20 }, { 4, 11, 16, 23 }, { 6, 10, 15, 21 } };
    static uint32_t k[64];
    uint32_t a = h[0], b = h[1], d = h[3], e = h[2];

    if (!k[0])
        for (int i = 0; i < 64; i++) k[i] = (uint32_t)(int64_t)(fabs(sin(i + 1.0)) * 4294967296.0);
    for (int i = 0; i < 64; i++) {
        uint32_t f, t;
        int g, s = turn[i / 16][i % 4];

        switch (i / 16) {
        case 0:  f = (b & e) | (~b & d); g = i; break;
        case 1:  f = (d & b) | (~d & e); g = (5 * i + 1) & 15; break;
        case 2:  f = b ^ e ^ d;          g = (3 * i + 5) & 15; break;
        default: f = e ^ (b | ~d);       g = (7 * i) & 15; break;
        }
        t = a + f + k[i] + rrc_u32(p + g * 4);
        a = d;
        d = e;
        e = b;
        b += t << s | t >> (32 - s);
    }
    h[0] += a;
    h[1] += b;
    h[2] += e;
    h[3] += d;
}

static void md5(const void *data, size_t n, uint8_t out[16])
{
    uint32_t h[4] = { 0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476 };
    const uint8_t *p = data;
    uint8_t last[128] = { 0 };
    size_t left = n & 63, pad = left < 56 ? 64 : 128;
    uint64_t bits = (uint64_t)n * 8;

    for (size_t i = 0; i + 64 <= n; i += 64) md5_block(h, p + i);
    memcpy(last, p + n - left, left);
    last[left] = 0x80;
    memcpy(last + pad - 8, &bits, 8);
    for (size_t i = 0; i < pad; i += 64) md5_block(h, last + i);
    memcpy(out, h, 16);
}

/* ---- tracks ---- */

uint8_t *media_track(RrConv *c, const MediaTrack *in, size_t *size)
{
    char raw[1024], out[1024], opts[160];
    size_t bytes = (size_t)in->frames * in->channels * 2, n, at, table;
    uint32_t blocks, max_bytes = 0, done = 0, i = 0;
    int32_t *pcm[2];
    uint64_t *index;
    uint8_t sum[16], *flac, *track;
    AudTrackHead h;
    FlacInfo info;

    temp_name(raw, sizeof raw, "pcm");
    temp_name(out, sizeof out, "flac");
    write_file(c, raw, in->pcm, bytes);
    snprintf(opts, sizeof opts, "-f s16le -ar %u -ac %u", in->rate, in->channels);
    if (!run_ffmpeg(opts, raw, "-map_metadata -1 -fflags +bitexact -flags:a +bitexact -c:a flac "
                               "-sample_fmt s16 -compression_level 8 -f flac", out)) {
        remove(raw);
        remove(out);
        no_ffmpeg(c, in->name);
    }
    flac = read_file(c, out, &n);
    remove(raw);
    remove(out);

    /* what the stream says of itself */
    at = flac_read_info(flac, n, &info);
    md5(in->pcm, bytes, sum);
    if (!at || info.bits != 16 || info.channels != in->channels || info.rate != in->rate
        || info.frames != in->frames || memcmp(info.md5, sum, 16) != 0)
        rrc_fail(c, "the FLAC file of %s does not hold the samples it was made from", in->name);

    /* and what it holds: every sample back, and where each frame begins */
    blocks = (in->frames + info.max_block - 1) / info.max_block;
    table = ((size_t)blocks + 1) * sizeof *index;
    index = need(c, malloc(table));
    pcm[0] = need(c, malloc(sizeof(int32_t) * info.max_block * 2));
    pcm[1] = pcm[0] + info.max_block;
    while (at < n && i < blocks) {
        const int16_t *want = in->pcm + (size_t)done * in->channels;
        FlacFrame f;

        if (!flac_decode_frame(&info, flac + at, n - at, pcm, &f) || f.first != done
            || f.channels != in->channels || f.block > in->frames - done
            || (f.block != info.max_block && done + f.block != in->frames))
            rrc_fail(c, "the FLAC file of %s is broken at sample %u", in->name, done);
        for (uint32_t k = 0; k < f.block; k++)
            for (uint32_t ch = 0; ch < in->channels; ch++)
                if (pcm[ch][k] != want[k * in->channels + ch])
                    rrc_fail(c, "the FLAC file of %s differs at sample %u", in->name, done + k);
        index[i++] = at;
        if (f.size > max_bytes) max_bytes = (uint32_t)f.size;
        at += f.size;
        done += f.block;
    }
    if (done != in->frames || i != blocks || at != n)
        rrc_fail(c, "the FLAC file of %s has %u samples, not %u", in->name, done, in->frames);
    index[blocks] = at;

    memset(&h, 0, sizeof h);
    memcpy(h.magic, "RRT1", 4);
    h.head_size = sizeof h;
    snprintf(h.name, sizeof h.name, "%s", in->name);
    h.rate = in->rate;
    h.channels = in->channels;
    h.frames = in->frames;
    h.length = in->length;
    h.loop_point = in->loop_point;
    h.loop_start = in->loop_start;
    h.loop_end = in->loop_end;
    h.volume = in->volume;
    h.bus_a = in->bus_a;
    h.bus_b = in->bus_b;
    h.send = in->send;
    h.pan = in->pan;
    h.block = info.max_block;
    h.blocks = blocks;
    h.max_bytes = max_bytes;
    h.flac_size = n;
    memcpy(h.md5, sum, 16);

    *size = sizeof h + table + n;
    track = need(c, malloc(*size));
    memcpy(track, &h, sizeof h);
    memcpy(track + sizeof h, index, table);
    memcpy(track + sizeof h + table, flac, n);
    free(index);
    free(pcm[0]);
    free(flac);
    return track;
}

/* ---- the jingles in RRP.DAT ---- */
/* A RIFF file of ATRAC3plus. "fact" has the length and how many samples of the encoder's lead-in come
   before the first; the decoder itself is 368 samples late on top of that. A "smpl" loop counts
   samples with the lead-in: the two that loop, the Rally-X tunes, repeat as a whole. */
enum { UNIT = 2048, DECODER_DELAY = 368 };

void *rrc_conv_stream(RrConv *c, const RrcFile *in)
{
    const uint8_t *p = in->data, *fmt = NULL, *fact = NULL, *smpl = NULL;
    uint32_t data_size = 0, fact_size = 0, smpl_size = 0, channels, unit, units, lead, length, at = 12;
    char name[40];
    MediaTrack t = { 0 };
    int16_t *pcm;
    uint8_t *track;
    size_t size;
    void *root;

    if (strncmp(in->package, "MenuDj_", 7) == 0) {      /* the DJ's three files are sound banks */
        RrcFile bank = *in;
        bank.kind = RR_KIND_SOUND_DATA;
        return rrc_conv_sound(c, &bank);
    }
    snprintf(name, sizeof name, "%s/%s", in->package, in->name);
    if (in->size < 12 || memcmp(p, "RIFF", 4) != 0 || memcmp(p + 8, "WAVE", 4) != 0)
        rrc_fail(c, "%s is no RIFF file", name);
    while (at + 8 <= in->size) {
        const uint8_t *chunk = p + at;
        uint32_t n = rrc_u32(chunk + 4);

        if (n > in->size - at - 8) rrc_fail(c, "%s ends inside a chunk", name);
        if (memcmp(chunk, "fmt ", 4) == 0 && n >= 16) fmt = chunk + 8;
        if (memcmp(chunk, "fact", 4) == 0) { fact = chunk + 8; fact_size = n; }
        if (memcmp(chunk, "smpl", 4) == 0) { smpl = chunk + 8; smpl_size = n; }
        if (memcmp(chunk, "data", 4) == 0) { data_size = n; break; }
        at += 8 + n + (n & 1);
    }
    if (!fmt || !data_size || fact_size < 8 || rrc_u32(fmt + 4) != AUD_RATE)
        rrc_fail(c, "%s is not the ATRAC3plus the game has", name);
    channels = rrc_u16(fmt + 2);
    unit = rrc_u16(fmt + 12);
    if (channels < 1 || channels > 2 || unit == 0) rrc_fail(c, "%s has a wrong format", name);
    units = data_size / unit;
    length = rrc_u32(fact);
    lead = rrc_u32(fact + 4) + DECODER_DELAY;
    if (lead > units * UNIT || length > units * UNIT - lead) rrc_fail(c, "%s is shorter than it says", name);

    pcm = media_decode_at3(c, name, "at3", p, in->size, channels, units);
    t.name = name;
    t.pcm = pcm + (size_t)lead * channels;
    t.frames = t.length = length;
    t.channels = channels;
    t.rate = AUD_RATE;
    t.loop_point = t.loop_start = -1;
    t.loop_end = length;
    t.volume = 1000;
    t.pan = 64;
    if (smpl_size >= 36 + 24 && rrc_u32(smpl + 28) > 0) {
        const uint32_t from = rrc_u32(smpl + 36 + 8), last = rrc_u32(smpl + 36 + 12);
        const uint32_t skip = lead - DECODER_DELAY;

        if (from < skip || last < from || last - skip >= length) rrc_fail(c, "%s has a wrong loop", name);
        t.loop_point = t.loop_start = (int32_t)(from - skip);
        t.loop_end = last - skip + 1;
        t.length = t.loop_end;
    }
    track = media_track(c, &t, &size);
    free(pcm);
    root = rrc_memdup(c, track, size, 16);
    free(track);
    return root;
}

/* ---- the race music ---- */
/* A block of 16 bytes is 28 samples: shift and filter, a flag byte (never used in the music), then
   4-bit steps, the low half first. */
typedef struct Adpcm { int s1, s2; } Adpcm;

static void adpcm_block(Adpcm *a, const uint8_t *b, int16_t *out, int stride)
{
    static const int8_t filter[5][2] = { { 0, 0 }, { 60, 0 }, { 115, -52 }, { 98, -55 }, { 122, -60 } };
    const int8_t *f = filter[b[0] >> 4 > 4 ? 0 : b[0] >> 4];
    int shift = b[0] & 15;

    for (int i = 0; i < 28; i++) {
        int step = (int8_t)(i & 1 ? b[2 + i / 2] & 0xf0 : (b[2 + i / 2] & 15) << 4) * 256 >> shift;
        int v = step + ((a->s1 * f[0] + a->s2 * f[1]) >> 6);

        v = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
        a->s2 = a->s1;
        a->s1 = v;
        out[i * stride] = (int16_t)v;
    }
}

enum { HEAD = 2048, BLOCK = 16, PER_BLOCK = 28 };

static void conv_bgm(RrConv *c, int number, uint64_t at, uint64_t end)
{
    uint8_t head[HEAD], *data;
    char blob[16], name[64];
    uint32_t length, channels, turn, blocks, from, more, rate;
    size_t size, track_size;
    int32_t loop;
    Adpcm state[2] = { { 0, 0 } }, first[2] = { { 0, 0 } };
    MediaTrack t = { 0 };
    int16_t *pcm;
    uint8_t *track;

    if (at + HEAD > end || rrc_disc_read(c, at, head, HEAD) != HEAD || memcmp(head, "NPSF", 4) != 0)
        rrc_fail(c, "music %d is not where its table says", number);
    length = rrc_u32(head + 8);         /* bytes of one channel */
    channels = rrc_u32(head + 12);
    turn = rrc_u32(head + 16);
    loop = rrc_s32(head + 20);          /* a sample */
    rate = rrc_u32(head + 24);
    memcpy(name, head + 52, sizeof name - 1);
    name[sizeof name - 1] = 0;
    if (channels != 2 || turn == 0 || turn % BLOCK || length == 0 || length % BLOCK || rate != AUD_RATE)
        rrc_fail(c, "music %d (%s) has a wrong header", number, name);
    size = (size_t)((length + turn - 1) / turn) * turn * 2;
    if (at + HEAD + size > end) rrc_fail(c, "music %d (%s) is cut off", number, name);
    data = need(c, malloc(size));
    if (rrc_disc_read(c, at + HEAD, data, size) != size) rrc_fail(c, "music %d (%s) is cut off", number, name);

    blocks = length / BLOCK;
    from = loop < 0 ? blocks : ((uint32_t)loop + PER_BLOCK - 1) / PER_BLOCK;    /* as the stream code rounds it */
    if (from > blocks) rrc_fail(c, "music %d (%s) has a wrong loop", number, name);
    pcm = need(c, malloc((size_t)(blocks + (blocks - from)) * PER_BLOCK * 2 * sizeof *pcm));
#define SRC(b, ch) (data + (size_t)((b) * BLOCK / turn * 2 + (ch)) * turn + (b) * BLOCK % turn)
    for (uint32_t b = 0; b < blocks; b++)
        for (int ch = 0; ch < 2; ch++) {
            if (b == from) first[ch] = state[ch];
            adpcm_block(&state[ch], SRC(b, ch), pcm + (size_t)b * PER_BLOCK * 2 + ch, 2);
        }
    /* The chip decodes on over the jump back with the state the end left behind: the passage after
       the jump, up to where that has died away and the samples are the first time's again. */
    for (more = 0; from + more < blocks; more++) {
        if (memcmp(state, first, sizeof state) == 0) break;
        for (int ch = 0; ch < 2; ch++) {
            int16_t gone[PER_BLOCK];
            adpcm_block(&state[ch], SRC(from + more, ch), pcm + (size_t)(blocks + more) * PER_BLOCK * 2 + ch, 2);
            adpcm_block(&first[ch], SRC(from + more, ch), gone, 1);
        }
    }
#undef SRC
    free(data);

    t.name = name;
    t.pcm = pcm;
    t.length = blocks * PER_BLOCK;
    t.frames = t.loop_end = t.length + more * PER_BLOCK;
    t.channels = 2;
    t.rate = rate;
    t.loop_point = t.loop_start = -1;
    if (from < blocks) {
        t.loop_point = (int32_t)(from * PER_BLOCK);
        t.loop_start = t.loop_point + (int32_t)(more * PER_BLOCK);
    }
    t.volume = rrc_s32(head + 28);
    t.bus_a = rrc_s32(head + 32);
    t.bus_b = rrc_s32(head + 36);
    t.send = rrc_s32(head + 40);
    t.pan = rrc_s32(head + 48);
    track = media_track(c, &t, &track_size);
    snprintf(blob, sizeof blob, "bgm/%02d", number);
    rrc_blob_begin(c, blob);
    rrc_blob_write(c, track, track_size);
    rrc_blob_end(c);
    free(track);
    free(pcm);
}

void rrc_conv_streams(RrConv *c)
{
    uint64_t pack, size;
    RrcFile table;
    int count;

    if (!rrc_disc_find(c, "PSP_GAME/USRDIR/Data/Sound/bgm_nps_pack.bin", &pack, &size))
        rrc_fail(c, "the disc has no music");
    /* the table of nuCPackFile: the count, and each file's sector */
    if (!rrc_archive_file(c, "StreamCommon", "BgmHeader", &table) || table.size < 16)
        rrc_fail(c, "the music has no table");
    count = rrc_s32(table.data + 4);
    if (count < 1 || count > 99 || (uint32_t)count > (table.size - 16) / 4) rrc_fail(c, "the music's table is wrong");
    for (int i = 0; i < count; i++) {
        uint64_t at = (uint64_t)rrc_u32(table.data + 16 + i * 4) << 11;

        printf("\rmusic %2d of %d  ", i + 1, count);
        fflush(stdout);
        conv_bgm(c, i, pack + at, pack + size);
    }
    printf("\r%40s\r", "");
}
