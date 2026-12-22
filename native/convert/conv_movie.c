/* conv_movie.c: the disc's movies. Build time only.
 *
 * A .pmf file is a 2048 byte header and an MPEG program stream with one H.264 stream and one or more
 * ATRAC3plus streams. The H.264 stream is copied out of its packets as it is, and only an index of its
 * pictures is added (platform/movie/mov_format.h). The sound is decoded once and kept lossless like
 * the music (conv_stream.c).
 */
#include "conv_media.h"
#include "movie/mov_format.h"
#include <stdio.h>
#include <stdlib.h>

enum {
    ID_PACK = 0xba, ID_END = 0xb9, ID_PRIVATE1 = 0xbd, ID_VIDEO = 0xe0, ID_VIDEO_LAST = 0xef,
    MAX_SOUNDS = 16,            /* private stream 1 numbers its ATRAC3plus streams 0 .. 15 */
    SOUND_UNIT = 2048,          /* samples of one ATRAC3plus frame */
    SOUND_HEAD = 8              /* in front of each: 0F D0, the format, four bytes of nothing */
};

typedef struct Bytes { uint8_t *p; size_t n, cap; } Bytes;

typedef struct Stamp { size_t from, to; int64_t pts; } Stamp;   /* a video packet that has a time */

typedef struct Film {
    const char *name;
    Bytes    video, sound[MAX_SOUNDS];
    int64_t  sound_pts[MAX_SOUNDS];     /* of the first frame, -1: the stream is not there */
    Stamp   *stamp;
    int      stamps;
    MovUnit *unit;
    MovHead  head;
    int64_t  first_pts;                 /* of the first picture shown */
} Film;

static void *grow(RrConv *c, void *p, size_t size)
{
    if (!(p = realloc(p, size))) rrc_fail(c, "out of memory");
    return p;
}

static void add(RrConv *c, Bytes *b, const uint8_t *p, size_t n)
{
    if (b->n + n > b->cap) {
        b->cap = (b->n + n) * 2;
        b->p = grow(c, b->p, b->cap);
    }
    if (n) memcpy(b->p + b->n, p, n);
    b->n += n;
}

static uint32_t be16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t be32(const uint8_t *p) { return be16(p) << 16 | be16(p + 2); }

static int64_t stamp_of(const uint8_t *p)
{
    return (int64_t)(p[0] >> 1 & 7) << 30 | (int64_t)p[1] << 22 | (int64_t)(p[2] >> 1) << 15
         | (int64_t)p[3] << 7 | p[4] >> 1;
}

/* Goes over the packets and hands each one's contents to take. */
typedef void PacketFn(RrConv *c, Film *f, int id, const uint8_t *p, size_t n, int64_t pts);

static void each_packet(RrConv *c, Film *f, const uint8_t *file, size_t size, PacketFn *take)
{
    size_t at, end;

    if (size < 2048 || memcmp(file, "PSMF", 4) != 0) rrc_fail(c, "%s is no PSMF movie", f->name);
    at = be32(file + 8);
    end = at + be32(file + 12);
    if (at < 16 || end > size) rrc_fail(c, "%s is cut off", f->name);
    while (at + 4 <= end) {
        const uint8_t *p = file + at;
        size_t n, skip;
        int64_t pts = -1;

        if (p[0] || p[1] || p[2] != 1) rrc_fail(c, "%s has no packet at byte %zu", f->name, at);
        if (p[3] == ID_END) { at += 4; continue; }
        if (p[3] == ID_PACK) {
            if (at + 14 > end) rrc_fail(c, "%s ends inside a pack", f->name);
            at += 14 + (p[13] & 7);
            continue;
        }
        if (at + 6 > end || at + 6 + (n = be16(p + 4)) > end)
            rrc_fail(c, "%s ends inside a packet", f->name);
        at += 6 + n;
        if (p[3] != ID_PRIVATE1 && (p[3] < ID_VIDEO || p[3] > ID_VIDEO_LAST)) continue;
        if (n < 3 || (p[6] & 0xc0) != 0x80 || (skip = 3 + (size_t)p[8]) > n)
            rrc_fail(c, "%s has a wrong packet before byte %zu", f->name, at);
        if (p[7] & 0x80 && p[8] >= 5) pts = stamp_of(p + 9);
        take(c, f, p[3], p + 6 + skip, n - skip, pts);
    }
}

static void take_streams(RrConv *c, Film *f, int id, const uint8_t *p, size_t n, int64_t pts)
{
    if (id == ID_PRIVATE1) {
        int k = n >= 4 ? p[0] : -1;

        if (k < 0 || k >= MAX_SOUNDS) rrc_fail(c, "%s has a sound stream that is not ATRAC3plus", f->name);
        if (f->sound_pts[k] < 0) {
            if (pts < 0) rrc_fail(c, "sound %d of %s has no time", k, f->name);
            f->sound_pts[k] = pts;
        }
        add(c, &f->sound[k], p + 4, n - 4);
        return;
    }
    if (id != ID_VIDEO) rrc_fail(c, "%s has more than one picture stream", f->name);
    if (pts >= 0) {
        if (f->stamps % 256 == 0) f->stamp = grow(c, f->stamp, sizeof *f->stamp * (size_t)(f->stamps + 256));
        f->stamp[f->stamps++] = (Stamp){ f->video.n, f->video.n + n, pts };
    }
    add(c, &f->video, p, n);
}

/* ---- the pictures of the H.264 stream ---- */

/* The bits of a NAL unit's start, without the bytes that only keep start codes apart. */
typedef struct Bits { uint8_t b[80]; unsigned n, at; } Bits;

static void bits_open(Bits *s, const uint8_t *p, size_t n)
{
    int zeros = 0;

    memset(s, 0, sizeof *s);
    for (size_t i = 0; i < n && s->n < sizeof s->b; i++) {
        if (zeros >= 2 && p[i] == 3) { zeros = 0; continue; }
        zeros = p[i] ? 0 : zeros + 1;
        s->b[s->n++] = p[i];
    }
}

static uint32_t bits(Bits *s, int n)
{
    uint32_t v = 0;

    for (; n > 0; n--, s->at++)
        v = v << 1 | (s->at < s->n * 8 ? s->b[s->at >> 3] >> (7 - (s->at & 7)) & 1 : 0);
    return v;
}

static uint32_t golomb(Bits *s)
{
    int zeros = 0;

    while (zeros < 31 && s->at < s->n * 8 && !bits(s, 1)) zeros++;
    return (1u << zeros) - 1 + bits(s, zeros);
}

/* order: 0 the slices carry the picture's place, 2 pictures are shown as they are decoded */
typedef struct Sequence { int known, frame_num_bits, order, order_bits; uint32_t w, h; } Sequence;

static void read_sequence(RrConv *c, const Film *f, const uint8_t *nal, size_t n, Sequence *q)
{
    Bits s;
    uint32_t profile, w, h;

    bits_open(&s, nal + 1, n - 1);
    profile = bits(&s, 8);
    bits(&s, 16);
    golomb(&s);
    if (profile != 66 && profile != 77 && profile != 88)
        rrc_fail(c, "%s has H.264 profile %u, which no movie of the game has", f->name, profile);
    q->frame_num_bits = (int)golomb(&s) + 4;
    q->order = (int)golomb(&s);
    if (q->order != 0 && q->order != 2)
        rrc_fail(c, "%s counts its pictures in a way no movie of the game does", f->name);
    q->order_bits = q->order == 0 ? (int)golomb(&s) + 4 : 0;
    golomb(&s);
    bits(&s, 1);
    w = (golomb(&s) + 1) * 16;
    h = (golomb(&s) + 1) * 16;
    if (!bits(&s, 1)) rrc_fail(c, "%s is interlaced, which no movie of the game is", f->name);
    bits(&s, 1);
    if (bits(&s, 1)) {
        uint32_t l = golomb(&s), r = golomb(&s), t = golomb(&s), b = golomb(&s);
        w -= (l + r) * 2;
        h -= (t + b) * 2;
    }
    if (q->known && (q->w != w || q->h != h)) rrc_fail(c, "%s changes its size", f->name);
    q->w = w;
    q->h = h;
    q->known = 1;
}

/* The next start code from at: where its unit begins (the zero byte before it included, which is part
   of it) and where the NAL behind it does. Returns 0 at the end. */
static int next_nal(const uint8_t *p, size_t n, size_t at, size_t *code, size_t *nal)
{
    for (; at + 3 < n; at++)
        if (p[at] == 0 && p[at + 1] == 0 && p[at + 2] == 1) {
            *code = at > 0 && p[at - 1] == 0 ? at - 1 : at;
            *nal = at + 3;
            return 1;
        }
    return 0;
}

/* Finds the access units (each opens with a delimiter) and when each one's picture is shown: its
   place, from the picture order count of its slices or as it comes, times picture_time. */
static void index_pictures(RrConv *c, Film *f)
{
    const uint8_t *p = f->video.p;
    const size_t n = f->video.n;
    Sequence q = { 0 };
    size_t at = 0, code, nal;
    int32_t order_msb = 0, order_lsb = 0;       /* of the last picture others refer to */
    uint32_t count = 0, group = 0, u = 0;       /* group: pictures before the last IDR picture */
    int sliced = 0;
    uint8_t *seen;

    f->first_pts = -1;
    while (next_nal(p, n, at, &code, &nal)) {
        const int type = p[nal] & 31;

        at = nal;
        if (type == 9) {
            if (count && !sliced) rrc_fail(c, "%s has an empty picture", f->name);
            if (count % 1024 == 0) f->unit = grow(c, f->unit, sizeof *f->unit * (count + 1024));
            if (!count && code) rrc_fail(c, "%s does not start with a picture", f->name);
            f->unit[count++] = (MovUnit){ .offset = code };
            sliced = 0;
        } else if (!count) {
            rrc_fail(c, "%s does not start with a picture", f->name);
        } else if (type == 7) {
            read_sequence(c, f, p + nal, n - nal, &q);
        } else if ((type == 1 || type == 5) && !sliced) {
            MovUnit *unit = &f->unit[count - 1];
            int32_t lsb, msb;
            Bits s;

            if (!q.known) rrc_fail(c, "%s has a picture before its format", f->name);
            sliced = 1;
            if (type == 5) unit->flags = MOV_KEY;
            if (q.order == 2) {
                unit->pts = count - 1;          /* its number for now */
                continue;
            }
            bits_open(&s, p + nal + 1, n - nal - 1);
            golomb(&s);                         /* first macroblock, slice type, picture parameters */
            golomb(&s);
            golomb(&s);
            bits(&s, q.frame_num_bits);
            if (type == 5) {
                golomb(&s);
                order_msb = order_lsb = 0;
                group = count - 1;
            }
            lsb = (int32_t)bits(&s, q.order_bits);
            msb = order_msb;
            if (lsb < order_lsb && order_lsb - lsb >= 1 << (q.order_bits - 1)) msb += 1 << q.order_bits;
            else if (lsb > order_lsb && lsb - order_lsb > 1 << (q.order_bits - 1)) msb -= 1 << q.order_bits;
            if (p[nal] & 0x60) {
                order_msb = msb;
                order_lsb = lsb;
            }
            if ((msb + lsb) & 1) rrc_fail(c, "%s has a picture out of order", f->name);
            unit->pts = (int64_t)group + (msb + lsb) / 2;
        } else if (type == 2 || type == 3 || type == 4) {
            rrc_fail(c, "%s has its pictures in parts, which no movie of the game does", f->name);
        }
    }
    if (!count || !sliced || !(f->unit[0].flags & MOV_KEY)) rrc_fail(c, "%s has no pictures", f->name);

    /* every place taken once, and the times of the packets agree */
    seen = calloc(count, 1);
    if (!seen) rrc_fail(c, "out of memory");
    memcpy(f->head.magic, "RRM1", 4);
    f->head.head_size = sizeof f->head;
    f->head.width = q.w;
    f->head.height = q.h;
    f->head.pictures = count;
    f->head.picture_time = 3003;
    f->head.video_size = n;
    for (uint32_t i = 0; i < count; i++) {
        MovUnit *unit = &f->unit[i];

        if (unit->pts < 0 || unit->pts >= count || seen[unit->pts]++)
            rrc_fail(c, "%s has a picture out of order", f->name);
        unit->pts *= f->head.picture_time;
        unit->size = (uint32_t)((i + 1 < count ? unit[1].offset : n) - unit->offset);
        if (unit->size > f->head.max_unit) f->head.max_unit = unit->size;
    }
    free(seen);
    for (int i = 0; i < f->stamps; i++) {
        while (u < count && f->unit[u].offset < f->stamp[i].from) u++;
        if (u == count || f->unit[u].offset >= f->stamp[i].to) continue;
        if (f->first_pts < 0) f->first_pts = f->stamp[i].pts - f->unit[u].pts;
        if (f->stamp[i].pts - f->unit[u].pts != f->first_pts)
            rrc_fail(c, "%s shows picture %u at another time than its place", f->name, u);
    }
    if (f->first_pts < 0) rrc_fail(c, "%s has no times", f->name);
}

/* ---- the sound ---- */

static void conv_sound(RrConv *c, const Film *f, int k, int number)
{
    const Bytes *s = &f->sound[k];
    char what[64];
    uint32_t size, frames, channels, rate, skip;
    uint8_t *oma, *track;
    size_t track_size;
    int16_t *pcm;
    MediaTrack t = { 0 };

    snprintf(what, sizeof what, "%s/sound%d", f->name, number);
    if (s->n < SOUND_HEAD || s->p[0] != 0x0f || s->p[1] != 0xd0) rrc_fail(c, "%s is not ATRAC3plus", what);
    size = ((be16(s->p + 2) & 0x3ff) + 1) * 8;
    channels = s->p[2] >> 2 & 7;
    rate = s->p[2] >> 5 == 1 ? 44100 : s->p[2] >> 5 == 2 ? 48000 : 0;
    frames = (uint32_t)(s->n / (size + SOUND_HEAD));
    if (channels < 1 || channels > 2 || !rate || s->n % (size + SOUND_HEAD))
        rrc_fail(c, "%s has a wrong format", what);

    /* as an OpenMG file: its header, then the frames without theirs */
    oma = calloc(1, 96 + (size_t)frames * size);
    if (!oma) rrc_fail(c, "out of memory");
    memcpy(oma, "EA3\1\0\x60\xff\xff", 8);
    oma[32] = 1;                                /* ATRAC3plus */
    oma[34] = s->p[2];
    oma[35] = s->p[3];
    for (uint32_t i = 0; i < frames; i++) {
        const uint8_t *from = s->p + (size_t)i * (size + SOUND_HEAD);

        if (memcmp(from, s->p, 4) != 0) rrc_fail(c, "%s changes its format", what);
        memcpy(oma + 96 + (size_t)i * size, from + SOUND_HEAD, size);
    }
    pcm = media_decode_at3(c, what, "oma", oma, 96 + (size_t)frames * size, channels, frames);
    free(oma);

    /* The sound starts one frame before the picture, and the game's player threw that frame away: from
       there on it is the decoder's output to the end. */
    skip = (uint32_t)(((f->first_pts - f->sound_pts[k]) * rate + MOV_CLOCK / 2) / MOV_CLOCK);
    if (f->sound_pts[k] > f->first_pts || skip != SOUND_UNIT || frames < 2)
        rrc_fail(c, "%s does not start one frame before the picture", what);
    t.name = what;
    t.pcm = pcm + (size_t)skip * channels;
    t.frames = t.length = t.loop_end = frames * SOUND_UNIT - skip;
    t.channels = channels;
    t.rate = rate;
    t.loop_point = t.loop_start = -1;
    t.volume = 1000;
    t.pan = 64;
    track = media_track(c, &t, &track_size);
    free(pcm);
    snprintf(what, sizeof what, "movie/%s/sound%d", f->name, number);
    rrc_blob_begin(c, what);
    rrc_blob_write(c, track, track_size);
    rrc_blob_end(c);
    free(track);
}

/* ---- one movie ---- */

static void write_packet(RrConv *c, Film *f, int id, const uint8_t *p, size_t n, int64_t pts)
{
    (void)pts;
    if (id != ID_VIDEO) return;
    /* straight from the disc's packets, and the same bytes the index was made from */
    if (f->head.video_size - f->video.n < n || memcmp(f->video.p + f->video.n, p, n) != 0)
        rrc_fail(c, "the pictures of %s differ from the disc's", f->name);
    rrc_blob_write(c, p, n);
    f->video.n += n;
}

static void conv_movie(RrConv *c, const char *name, const uint8_t *file, size_t size)
{
    Film f = { .name = name };
    char blob[64];
    uint64_t at = 0;

    for (int k = 0; k < MAX_SOUNDS; k++) f.sound_pts[k] = -1;
    each_packet(c, &f, file, size, take_streams);
    index_pictures(c, &f);
    for (int k = 0; k < MAX_SOUNDS; k++) f.head.sounds += f.sound_pts[k] >= 0;

    snprintf(blob, sizeof blob, "movie/%s", name);
    rrc_blob_begin(c, blob);
    rrc_blob_write(c, &f.head, sizeof f.head);
    rrc_blob_write(c, f.unit, sizeof *f.unit * f.head.pictures);
    f.video.n = 0;
    each_packet(c, &f, file, size, write_packet);
    rrc_blob_end(c);
    for (uint32_t i = 0; i < f.head.pictures; at += f.unit[i++].size)
        if (f.unit[i].offset != at) rrc_fail(c, "the pictures of %s have a gap", name);
    if (f.video.n != f.head.video_size || at != f.head.video_size)
        rrc_fail(c, "the pictures of %s are not all there", name);

    for (int k = 0, number = 0; k < MAX_SOUNDS; k++) {
        if (f.sound_pts[k] >= 0) conv_sound(c, &f, k, number++);
        free(f.sound[k].p);
    }
    free(f.video.p);
    free(f.stamp);
    free(f.unit);
}

/* g_movieFileNames, without namcomuseum.pmf: the disc does not have it. */
void rrc_conv_movies(RrConv *c)
{
    static const char *const names[] = {
        "opening", "introduction", "intro_eng", "intro_fre", "intro_spa", "intro_ger", "intro_ita",
        "e3", "rage", "r4", "rave", "ending",
    };

    for (int i = 0; i < (int)RR_COUNT(names); i++) {
        char path[96];
        size_t size;
        uint8_t *file;

        printf("\rmovie %2d of %d  ", i + 1, (int)RR_COUNT(names));
        fflush(stdout);
        snprintf(path, sizeof path, "PSP_GAME/USRDIR/Data/Movie/%s.pmf", names[i]);
        file = rrc_disc_load(c, path, &size);
        if (!file) rrc_fail(c, "the disc has no %s", path);
        conv_movie(c, names[i], file, size);
        free(file);
    }
    printf("\r%40s\r", "");
}
