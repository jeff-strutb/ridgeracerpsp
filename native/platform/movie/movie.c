/* movie.c: plays the disc's movies. The pictures come out of the H.264 decoder (h264.c), the sound is
   a track on channel 1, and the pictures follow the sound. */
#include "rr/rr_movie.h"
#include "rr/rr_audio.h"
#include "rr/rr_pack.h"
#include "movie/h264.h"
#include "movie/mov_format.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum {
    CHAN = 1,           /* the sound output the game gives its movies */
    TEX = 512,
    STEPS = 2           /* game steps a picture lasts */
};

struct MovieStream {
    MovHead    head;
    MovUnit   *unit;
    uint8_t   *video;
    H264Dec   *dec;
    AudTrack  *sound;
    uint32_t   next;            /* the unit to decode next */
    int        flushed;         /* the decoder was told that there are no more */
    int        shown;           /* number of the picture in the texture, -1: none yet */
    double     clock;           /* game steps since the first picture */
    float      volume;
    int        started, paused, finished, loop;
    GfxTexture tex;
    GfxColor   pixels[TEX * TEX];
};

/* ---- pictures ---- */

static int clamp8(int v) { return v < 0 ? 0 : v > 255 ? 255 : v; }

/* The decoder's picture into the texture. The movies do not name their colours, so they are what the
   PSP takes them for: ITU-R BT.601 with 16..235 levels; one chroma sample colours 2 x 2 pixels. */
static void show_picture(MovieStream *m, const H264Frame *f)
{
    const int bt709 = f->matrix == 1, full = f->full_range;
    const int w = f->width < TEX ? f->width : TEX, h = f->height < TEX ? f->height : TEX;
    /* 16.16 */
    const int black = full ? 0 : 16;
    const int ky = full ? 65536 : 76309;
    const int rv = bt709 ? (full ? 103206 : 117489) : (full ? 91881 : 104597);
    const int gu = bt709 ? (full ? 12276 : 13975) : (full ? 22554 : 25675);
    const int gv = bt709 ? (full ? 30679 : 34925) : (full ? 46802 : 53279);
    const int bu = bt709 ? (full ? 121609 : 138438) : (full ? 116130 : 132201);

    for (int y = 0; y < h; y++) {
        const uint8_t *py = f->y + (ptrdiff_t)y * f->stride_y;
        const uint8_t *pu = f->u + (ptrdiff_t)(y >> 1) * f->stride_c;
        const uint8_t *pv = f->v + (ptrdiff_t)(y >> 1) * f->stride_c;
        GfxColor *out = m->pixels + (size_t)y * TEX;

        for (int x = 0; x < w; x++) {
            const int l = (py[x] - black) * ky + 32768, u = pu[x >> 1] - 128, v = pv[x >> 1] - 128;
            const int r = clamp8((l + rv * v) >> 16);
            const int g = clamp8((l - gu * u - gv * v) >> 16);
            const int b = clamp8((l + bu * u) >> 16);

            out[x] = GFX_RGBA(r, g, b, 255);
        }
        if (w < TEX) out[w] = out[w - 1];       /* what a smoothed right edge reaches into */
    }
    if (h < TEX) memcpy(m->pixels + (size_t)h * TEX, m->pixels + (size_t)(h - 1) * TEX, TEX * sizeof(GfxColor));
    m->tex.version++;
}

static void rewind_pictures(MovieStream *m)
{
    h264_reset(m->dec);
    m->next = 0;
    m->flushed = 0;
    m->shown = -1;
}

/* Decodes up to picture `want` and shows it. Pictures it has to pass over are decoded and not shown. */
static void go_to(MovieStream *m, int want)
{
    const int last = (int)m->head.pictures - 1;

    if (want > last) want = last;
    /* far behind (the program was held up): on from the last key picture before the wanted one */
    if (want - m->shown > 30)
        for (uint32_t i = m->head.pictures; i-- > m->next; )
            if (m->unit[i].flags & MOV_KEY && m->unit[i].pts <= (int64_t)want * m->head.picture_time) {
                if (i > m->next) {
                    h264_reset(m->dec);
                    m->next = i;
                }
                break;
            }
    while (m->shown < want) {
        H264Frame f;

        if (h264_next_frame(m->dec, &f)) {
            m->shown = (int)(f.pts / m->head.picture_time);
            if (m->shown >= want) show_picture(m, &f);
        } else if (m->next < m->head.pictures) {
            const MovUnit *u = &m->unit[m->next++];

            if (h264_decode(m->dec, m->video + u->offset, u->size, u->pts) < 0)
                fprintf(stderr, "movie: picture %u cannot be decoded\n", m->next - 1);
        } else if (!m->flushed) {
            h264_flush(m->dec);
            m->flushed = 1;
        } else {
            m->shown = last;            /* nothing more comes: what is there stays */
        }
    }
}

/* ---- opening ---- */

static int read_all(MovieStream *m, int blob)
{
    const uint64_t size = rr_blob_size(blob);
    size_t table;

    if (rr_blob_read(blob, 0, &m->head, sizeof m->head) != sizeof m->head
        || memcmp(m->head.magic, "RRM1", 4) != 0 || m->head.head_size != sizeof m->head
        || !m->head.pictures || !m->head.picture_time || m->head.width > TEX || m->head.height > TEX)
        return 0;
    table = (size_t)m->head.pictures * sizeof(MovUnit);
    if (size != sizeof m->head + table + m->head.video_size) return 0;
    m->unit = malloc(table);
    m->video = malloc((size_t)m->head.video_size);
    if (!m->unit || !m->video || rr_blob_read(blob, sizeof m->head, m->unit, table) != table
        || rr_blob_read(blob, sizeof m->head + table, m->video, (size_t)m->head.video_size)
               != (size_t)m->head.video_size)
        return 0;
    for (uint32_t i = 0; i < m->head.pictures; i++)
        if (m->unit[i].offset > m->head.video_size || m->unit[i].size > m->head.video_size - m->unit[i].offset)
            return 0;
    return 1;
}

MovieStream *mov_open(const char *name, int sound)
{
    const char *base = name;
    char blob_name[96];
    int blob, n;
    MovieStream *m;

    if (!name) return NULL;
    for (const char *p = name; *p; p++)         /* "Movie/opening.pmf": opening */
        if (*p == '/') base = p + 1;
    n = (int)strcspn(base, ".");
    snprintf(blob_name, sizeof blob_name, "movie/%.*s", n, base);
    blob = rr_blob_find(blob_name);
    if (blob < 0) return NULL;
    m = calloc(1, sizeof *m);
    if (!m) return NULL;
    if (!read_all(m, blob) || !(m->dec = h264_open())) {
        fprintf(stderr, "movie: %s cannot be played\n", name);
        mov_close(m);
        return NULL;
    }
    m->shown = -1;
    m->volume = 1.0f;
    m->tex.w = m->tex.h = TEX;
    m->tex.format = GFX_TEX_RGBA8;
    m->tex.levels = 1;
    m->tex.opaque = 1;
    m->tex.pixels[0] = m->pixels;
    for (int i = 0; i < TEX * TEX; i++) m->pixels[i] = GFX_RGBA(0, 0, 0, 255);
    if (sound && m->head.sounds) {
        snprintf(blob_name, sizeof blob_name, "movie/%.*s/sound0", n, base);
        m->sound = aud_track_open(blob_name);
        if (m->sound) aud_track_cue(m->sound, 0, 0, 0);
    }
    return m;
}

void mov_close(MovieStream *m)
{
    if (!m) return;
    if (m->sound) aud_track_close(m->sound);
    if (m->dec) h264_close(m->dec);
    free(m->unit);
    free(m->video);
    free(m);
}

/* ---- playing ---- */

static void set_volume(const MovieStream *m)
{
    const int v = (int)(m->volume * AUD_CHAN_VOL_ONE);

    if (m->sound && m->started) aud_chan_volume(CHAN, v, v);
}

static void start(MovieStream *m)
{
    m->started = 1;
    m->clock = 0.0;
    if (m->sound) {
        aud_chan_play(CHAN, m->sound);
        set_volume(m);
    }
    go_to(m, 0);
}

/* Whether there is sound to follow: not before the start nor after its end. */
static int sounding(const MovieStream *m)
{
    return m->sound && aud_chan_playing(CHAN);
}

/* The sound's time in game steps: a picture is STEPS of them. */
static double sound_clock(const MovieStream *m)
{
    return (double)aud_track_played(m->sound) / aud_track_head(m->sound)->rate
         * (MOV_CLOCK * (double)STEPS / m->head.picture_time);
}

int mov_step(MovieStream *m)
{
    int want;

    if (!m || m->finished) return 0;
    if (m->paused) return 1;
    if (!m->started) {
        start(m);
        return 1;
    }
    /* The steps count the time, and the sound sets them right: a little at each step, so that every
       picture stays for its two steps, or at once when they are a tenth of a second apart. */
    m->clock += 1.0;
    if (sounding(m)) {
        const double off = sound_clock(m) - m->clock;

        m->clock += fabs(off) > 6.0 ? off : off * 0.05;
        if (m->clock < 0.0) m->clock = 0.0;
    }
    want = (int)(m->clock / STEPS);
    if (want >= (int)m->head.pictures && !sounding(m)) {
        if (!m->loop) {
            mov_stop(m);
            return 0;
        }
        rewind_pictures(m);
        if (m->sound) aud_track_cue(m->sound, 0, 0, 0);
        start(m);
        return 1;
    }
    go_to(m, want);
    return 1;
}

void mov_stop(MovieStream *m)
{
    if (!m || m->finished) return;
    if (m->sound && m->started) aud_chan_stop(CHAN);
    m->finished = 1;
}

int mov_finished(const MovieStream *m) { return !m || m->finished; }

const GfxTexture *mov_texture(const MovieStream *m) { return m && m->started ? &m->tex : NULL; }
int mov_width(const MovieStream *m) { return m ? (int)m->head.width : 0; }
int mov_height(const MovieStream *m) { return m ? (int)m->head.height : 0; }
int mov_ticks(const MovieStream *m) { return m ? (int)m->clock : 0; }
int mov_picture(const MovieStream *m) { return m && m->shown > 0 ? m->shown : 0; }
int mov_picture_count(const MovieStream *m) { return m ? (int)m->head.pictures : 0; }

void mov_draw(const MovieStream *m, GfxList *l)
{
    GfxVtx *v;

    if (!m || !m->started) return;
    v = gfx_vtx(2);
    memset(v, 0, sizeof *v * 2);
    v[1].x = 480.0f;
    v[1].y = 272.0f;
    v[1].u = (float)m->head.width;
    v[1].v = (float)m->head.height;
    v[0].color = v[1].color = GFX_RGBA(255, 255, 255, 255);

    gfx_reset_state(l);
    gfx_disable(l, GFX_BLEND);
    gfx_disable(l, GFX_ALPHA_TEST);
    gfx_disable(l, GFX_COLOR_TEST);
    gfx_disable(l, GFX_DEPTH_TEST);
    gfx_disable(l, GFX_STENCIL_TEST);
    gfx_disable(l, GFX_CULL);
    gfx_disable(l, GFX_FOG);
    gfx_disable(l, GFX_DITHER);
    gfx_depth_write(l, 0);
    gfx_enable(l, GFX_TEXTURE);
    gfx_texture(l, &m->tex);
    gfx_tex_func(l, GFX_TF_REPLACE, 0);
    gfx_tex_double(l, 0);
    gfx_tex_wrap(l, 1, 1);
    gfx_tex_filter(l, GFX_LINEAR, GFX_LINEAR);
    gfx_tex_gen(l, GFX_TG_UV, GFX_TS_UV, 0, 0);
    gfx_draw_2d(l, GFX_SPRITES, GFX_V_UV | GFX_V_COLOR, v, 2);
    gfx_reset_state(l);
}

void mov_pause(MovieStream *m, int on)
{
    if (!m || m->finished || m->paused == (on != 0)) return;
    m->paused = on != 0;
    if (m->sound && m->started) aud_chan_pause(CHAN, m->paused);
}

void mov_set_volume(MovieStream *m, float v)
{
    if (!m) return;
    m->volume = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
    set_volume(m);
}

void mov_set_loop(MovieStream *m, int on)
{
    if (m) m->loop = on != 0;
}
