/* track.c: music, speech and movie sound: lossless tracks, read and decoded ahead of the mixer.
 *
 * The converter leaves a track as a header, the offsets of its FLAC frames and the FLAC stream
 * (AudTrackHead in rr_audio.h). An open track has a ring of the next second and a half in the
 * order it will be heard; one worker keeps every ring filled and the mixer reads from them
 * without waiting for anything.
 */
#include "audio/aud_int.h"
#include "host/host.h"
#include "rr/rr_pack.h"
#include <stdio.h>
#include <stdlib.h>

static host_mutex  *g_lock;         /* the list, and every track's decoder */
static host_cond   *g_wake;
static host_thread *g_worker;
static int          g_quit;
static AudTrack    *g_tracks;

/* ---- decoding ---- */
static uint64_t frame_at(const AudTrack *t, uint32_t i)
{
    uint64_t v;

    memcpy(&v, t->index + (size_t)i * 8, 8);
    return v;
}

/* Has FLAC frame i in t->pcm. */
static int have_frame(AudTrack *t, uint32_t i)
{
    uint64_t from, to;
    const uint8_t *p;
    FlacFrame f;

    if (t->have == i) return 1;
    from = frame_at(t, i);
    to = frame_at(t, i + 1);
    if (to <= from || to - from > t->head.max_bytes) return 0;
    if (t->mem) {
        p = t->mem + from;
    } else {
        if (rr_blob_read(t->blob, t->flac_at + from, t->in, (size_t)(to - from)) != to - from) return 0;
        p = t->in;
    }
    t->have = ~0u;
    if (!flac_decode_frame(&t->info, p, (size_t)(to - from), t->pcm, &f)) return 0;
    t->have = i;
    t->have_len = f.block;
    return 1;
}

/* Puts samples pos .. of the frame that holds them into the ring, no more than n. */
static uint32_t put_samples(AudTrack *t, uint32_t n)
{
    uint32_t i = t->pos / t->head.block, skip = t->pos % t->head.block;
    uint64_t w = atomic_load_explicit(&t->written, memory_order_relaxed);
    const int32_t *l, *r;

    if (!have_frame(t, i) || skip >= t->have_len) {
        fprintf(stderr, "sound: track %s cannot be read at sample %u\n", t->head.name, t->pos);
        t->broken = 1;
        return 0;
    }
    if (n > t->have_len - skip) n = t->have_len - skip;
    l = t->pcm[0] + skip;
    r = t->pcm[t->head.channels > 1] + skip;
    for (uint32_t k = 0; k < n; k++) {
        int16_t *d = t->ring[(w + k) & (AUD_RING - 1)];
        d[0] = (int16_t)l[k];
        d[1] = (int16_t)r[k];
    }
    t->pos += n;
    atomic_store_explicit(&t->written, w + n, memory_order_release);
    return n;
}

/* Decodes until the ring holds `ahead` samples the listener has not had, or the play ends. */
static void fill(AudTrack *t, uint32_t ahead)
{
    if (atomic_load(&t->complete)) return;
    for (;;) {
        uint32_t end = t->in_passage ? t->head.loop_end : t->head.length;
        uint64_t kept = atomic_load_explicit(&t->kept, memory_order_acquire);
        uint64_t held = atomic_load_explicit(&t->written, memory_order_relaxed) - kept;

        if (t->broken) {
            atomic_store_explicit(&t->complete, 1, memory_order_release);
            return;
        }
        if (t->pos >= end) {
            if (t->in_passage) {
                t->in_passage = 0;
                t->pos = (uint32_t)t->head.loop_start;
            } else if (t->loops_left == 0) {
                atomic_store_explicit(&t->complete, 1, memory_order_release);
                return;
            } else {
                if (t->loops_left > 0) t->loops_left--;
                if (t->whole) {
                    t->pos = 0;
                } else if (t->head.loop_end > t->head.length) {
                    t->in_passage = 1;
                    t->pos = t->head.length;
                } else {
                    t->pos = (uint32_t)t->head.loop_start;
                }
            }
            continue;
        }
        if (held >= ahead) return;
        put_samples(t, end - t->pos < ahead - (uint32_t)held ? end - t->pos : ahead - (uint32_t)held);
    }
}

/* The whole ring but for what a voice still looks back at. */
enum { AHEAD_FULL = AUD_RING - AUD_RING_BACK, AHEAD_CUE = AUD_RATE };

static void *worker(void *arg)
{
    (void)arg;
    host_thread_interactive();
    host_mutex_lock(g_lock);
    while (!g_quit) {
        for (AudTrack *t = g_tracks; t; t = t->next)
            if (t->ring) fill(t, AHEAD_FULL);
        host_cond_wait(g_wake, g_lock, 100);
    }
    host_mutex_unlock(g_lock);
    return NULL;
}

void aud_tracks_start(void)
{
    if (g_worker) return;
    if (!g_lock) {
        g_lock = host_mutex_new();
        g_wake = host_cond_new();
    }
    g_quit = 0;
    g_worker = host_thread_start(worker, NULL);
}

void aud_tracks_stop(void)
{
    if (!g_worker) return;
    host_mutex_lock(g_lock);
    g_quit = 1;
    host_cond_broadcast(g_wake);
    host_mutex_unlock(g_lock);
    host_thread_join(g_worker);
    g_worker = NULL;
}

/* ---- opening ---- */
static void free_track(AudTrack *t)
{
    free(t->index_own);
    free(t->in);
    free(t->pcm[0]);
    free(t->ring);
    free(t);
}

static int head_ok(const AudTrackHead *h)
{
    return memcmp(h->magic, "RRT1", 4) == 0 && h->head_size == sizeof *h && h->block > 0
        && h->blocks == (h->frames + h->block - 1) / h->block && h->length <= h->frames
        && h->channels >= 1 && h->channels <= 2 && h->rate > 0
        && (h->loop_start < 0 || ((uint32_t)h->loop_start < h->loop_end && h->loop_end <= h->frames
                                  && (uint32_t)h->loop_point < h->length));
}

/* The FLAC stream's own head, the buffers, and into the list. */
static AudTrack *finish_open(AudTrack *t, const uint8_t *flac, size_t n)
{
    uint32_t ch, room;

    if (!flac_read_info(flac, n, &t->info) || t->info.channels != t->head.channels || t->info.bits != 16
        || t->info.max_block < t->head.block) {
        fprintf(stderr, "sound: track %s is damaged\n", t->head.name);
        free_track(t);
        return NULL;
    }
    ch = t->info.channels;
    room = t->info.max_block;
    t->pcm[0] = malloc(sizeof(int32_t) * room * ch);
    t->ring = calloc(AUD_RING, sizeof *t->ring);
    if (!t->mem) t->in = malloc(t->head.max_bytes);
    if (!t->pcm[0] || !t->ring || (!t->mem && !t->in)) {
        free_track(t);
        return NULL;
    }
    for (uint32_t c = 1; c < ch; c++) t->pcm[c] = t->pcm[0] + room * c;
    t->have = ~0u;
    atomic_store(&t->complete, 1);      /* nothing to do before the first cue */
    aud_init();
    host_mutex_lock(g_lock);
    t->next = g_tracks;
    g_tracks = t;
    host_mutex_unlock(g_lock);
    return t;
}

AudTrack *aud_track_open(const char *name)
{
    int blob = rr_blob_find(name);
    AudTrack *t;
    uint8_t *front;
    size_t n, table;

    if (blob < 0) return NULL;
    t = calloc(1, sizeof *t);
    if (!t) return NULL;
    t->blob = blob;
    if (rr_blob_read(blob, 0, &t->head, sizeof t->head) != sizeof t->head || !head_ok(&t->head)) {
        fprintf(stderr, "sound: %s is no track\n", name);
        free(t);
        return NULL;
    }
    table = ((size_t)t->head.blocks + 1) * 8;
    t->index_own = malloc(table);
    if (!t->index_own || rr_blob_read(blob, sizeof t->head, t->index_own, table) != table) {
        free_track(t);
        return NULL;
    }
    t->index = (const uint8_t *)t->index_own;
    t->flac_at = sizeof t->head + table;
    n = (size_t)frame_at(t, 0);         /* everything before the first frame */
    front = malloc(n + 1);
    if (!front || rr_blob_read(blob, t->flac_at, front, n) != n) {
        free(front);
        free_track(t);
        return NULL;
    }
    t = finish_open(t, front, n);
    free(front);
    return t;
}

AudTrack *aud_track_open_bgm(int number)
{
    char name[16];

    if (number < 0) return NULL;
    snprintf(name, sizeof name, "bgm/%02d", number);
    return aud_track_open(name);
}

int aud_bgm_count(void)
{
    static int count = -1;

    if (count < 0) {
        char name[16];
        int n = 0;

        do snprintf(name, sizeof name, "bgm/%02d", n);
        while (rr_blob_find(name) >= 0 && ++n < 100);
        count = n;
    }
    return count;
}

AudTrack *aud_track_open_data(const void *data)
{
    AudTrack *t;

    if (!data) return NULL;
    t = calloc(1, sizeof *t);
    if (!t) return NULL;
    memcpy(&t->head, data, sizeof t->head);
    if (!head_ok(&t->head)) {
        fprintf(stderr, "sound: this data is no track\n");
        free(t);
        return NULL;
    }
    t->blob = -1;
    t->index = (const uint8_t *)data + sizeof t->head;
    t->mem = t->index + ((size_t)t->head.blocks + 1) * 8;
    return finish_open(t, t->mem, (size_t)frame_at(t, 0));
}

void aud_track_close(AudTrack *t)
{
    if (!t) return;
    host_mutex_lock(g_lock);
    for (AudTrack **p = &g_tracks; *p; p = &(*p)->next)
        if (*p == t) { *p = t->next; break; }
    aud_lock();
    aud_detach(t);
    aud_unlock();
    host_mutex_unlock(g_lock);
    free_track(t);
}

const AudTrackHead *aud_track_head(const AudTrack *t)
{
    return &t->head;
}

/* ---- playing ---- */
void aud_track_cue(AudTrack *t, uint32_t start, int loops, int whole)
{
    if (!t) return;
    host_mutex_lock(g_lock);
    aud_lock();
    aud_detach(t);
    aud_unlock();
    if (start > t->head.length) start = t->head.length;
    if (t->head.loop_start < 0 && !whole) loops = 0;
    t->start = start;
    t->loops = loops;
    t->whole = whole;
    t->pos = start;
    t->loops_left = loops;
    t->in_passage = 0;
    t->broken = 0;
    atomic_store(&t->written, 0);
    atomic_store(&t->kept, 0);
    atomic_store(&t->heard, 0);
    atomic_store(&t->ended, 0);
    atomic_store(&t->complete, 0);
    fill(t, AHEAD_CUE);
    host_cond_broadcast(g_wake);
    host_mutex_unlock(g_lock);
}

/* Which sample of the original is the v-th of the play, and after how many jumps. */
static uint32_t locate(const AudTrack *t, uint64_t v, int *loops)
{
    uint64_t at = t->start + v, back, turn;
    uint32_t from = t->whole ? 0 : (uint32_t)t->head.loop_point;

    *loops = 0;
    if (at < t->head.length || t->loops == 0) return at < t->head.length ? (uint32_t)at : t->head.length;
    back = t->head.length - from;
    at -= t->head.length;
    turn = at / back + 1;
    if (t->loops > 0 && turn > (uint64_t)t->loops) {
        *loops = t->loops;
        return t->head.length;
    }
    *loops = (int)turn;
    return from + (uint32_t)(at % back);
}

uint64_t aud_track_played(const AudTrack *t)
{
    return atomic_load_explicit(&((AudTrack *)t)->heard, memory_order_acquire);
}

uint32_t aud_track_position(const AudTrack *t)
{
    int loops;

    return locate(t, aud_track_played(t), &loops);
}

int aud_track_loops(const AudTrack *t)
{
    int loops;

    locate(t, aud_track_played(t), &loops);
    return loops;
}

int aud_track_finished(const AudTrack *t)
{
    return atomic_load(&((AudTrack *)t)->ended);
}
