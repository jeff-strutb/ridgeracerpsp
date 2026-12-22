/* mixer.c: the 32 voices, the four channels and the output.
 *
 * A grain of 256 samples is mixed at a time, under a lock that the game's setters take for a moment:
 * so whatever the game sets holds from the start of the next grain, as with the original's
 * synthesiser, which was stepped grain by grain. Envelopes run once per sample in the
 * synthesiser's integers. Samples are read at the voice's pitch through a windowed sinc, whose
 * cut-off follows the pitch upwards; at pitch 1.0 they pass through untouched.
 */
#include "audio/aud_int.h"
#include "host/host.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

/* ---- the resampler ---- */
enum { TAPS = 16, BEFORE = 7, PHASES = 256, BANKS = 17 };
static float g_sinc[BANKS][PHASES + 1][TAPS];

static double bessel0(double x)
{
    double sum = 1.0, term = 1.0;

    for (int k = 1; k < 32; k++) {
        term *= (x / (2.0 * k)) * (x / (2.0 * k));
        sum += term;
    }
    return sum;
}

/* bank b is for pitches up to 2 ^ (b / 8) */
static void build_sinc(void)
{
    const double pi = 3.14159265358979323846, beta = 7.0;

    for (int b = 0; b < BANKS; b++) {
        double cut = pow(2.0, -b / 8.0);

        for (int p = 0; p <= PHASES; p++) {
            double sum = 0.0, h[TAPS];

            for (int k = 0; k < TAPS; k++) {
                double x = k - BEFORE - (double)p / PHASES, w = x / 8.0;
                double s = fabs(x) < 1e-9 ? cut : sin(pi * cut * x) / (pi * x);

                h[k] = fabs(w) < 1.0 ? s * bessel0(beta * sqrt(1.0 - w * w)) / bessel0(beta) : 0.0;
                sum += h[k];
            }
            for (int k = 0; k < TAPS; k++) g_sinc[b][p][k] = (float)(h[k] / sum);
        }
    }
    /* whole samples at pitch 1.0 and below are exactly the samples */
    for (int k = 0; k < TAPS; k++) {
        g_sinc[0][0][k] = k == BEFORE ? 1.0f : 0.0f;
        g_sinc[0][PHASES][k] = k == BEFORE + 1 ? 1.0f : 0.0f;
    }
}

static int sinc_bank(double ratio)
{
    int b = ratio <= 1.0 ? 0 : (int)ceil(log2(ratio) * 8.0 - 1e-9);

    return b > BANKS - 1 ? BANKS - 1 : b;
}

/* ---- voices ---- */
enum { SRC_NONE, SRC_PCM, SRC_NOISE, SRC_TRACK };
typedef struct Source {
    int            kind;
    const int16_t *pcm;
    uint32_t       frames;
    int32_t        loop_start;
    uint32_t       loop_end;
    AudTrack      *track;
    int            side;
    int            noise;
} Source;

enum { ENV_OFF, ENV_KEY, ENV_UP, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE };
enum { KEY_DELAY = 32 };        /* samples between a key on and the first of the attack */

typedef struct Voice {
    /* set by the game */
    Source   next;              /* from the next key on */
    int      pitch;
    int      vol[4];            /* left, right, send left, send right */
    int      rate[4], curve[4]; /* attack, decay, sustain, release */
    int      sustain_level;
    uint8_t  key_on, key_off, stop, paused;

    /* running */
    Source   src;
    uint8_t  on, looped;
    int      env, delay;
    int64_t  height;
    uint64_t pos;               /* the sample at or before the listener */
    uint32_t frac;              /* and how far after it, in 2^-32 */
    float    now[4];            /* the volumes as heard, 1.0 = full */
    uint32_t noise_level;
    int      noise_timer;
} Voice;

typedef struct Channel {
    AudTrack *track;
    uint64_t  pos;
    uint32_t  frac;
    uint8_t   paused, stop_after;
    int       vol[2];
    float     now[2];
    float     level, target, step;      /* the fade: per grain */
} Channel;

static host_mutex *g_lock;
static Voice    g_voice[AUD_VOICES];
static Channel  g_chan[AUD_CHANNELS];
static Reverb  *g_reverb;
static int      g_rev_type = AUD_REV_OFF, g_rev_l, g_rev_r, g_dry = 1, g_wet;
static int      g_ready, g_device;
static float    g_out_volume = 1.0f, g_out_now = 1.0f;
static _Atomic int      g_suspended;
static _Atomic uint32_t g_end_flags = 0xffffffffu;
static _Atomic uint64_t g_samples;

enum { FLAG_RING = 1024 };
static _Atomic uint32_t g_flag_ring[FLAG_RING];
static _Atomic uint64_t g_flag_write;
static uint64_t         g_flag_read;

static float g_grain[AUD_GRAIN * 2];
static int   g_grain_left;

void aud_lock(void) { host_mutex_lock(g_lock); }
void aud_unlock(void) { host_mutex_unlock(g_lock); }

/* ---- the envelope ---- */
static int64_t env_walk(int64_t h, int curve, int rate)
{
    int64_t d;

    switch (curve) {
    case AUD_CURVE_LINEAR_INC:
        return h + rate;
    case AUD_CURVE_LINEAR_DEC:
        return h - rate;
    case AUD_CURVE_LINEAR_BENT:         /* slower over the last quarter */
        return h + (h <= (int64_t)AUD_ENV_MAX * 3 / 4 ? rate : rate / 4);
    case AUD_CURVE_EXP_DEC:
        d = h - AUD_ENV_MAX;
        d += (-d * rate) >> 32;
        return d + AUD_ENV_MAX - ((int64_t)rate + 3) / 4;
    case AUD_CURVE_EXP_INC:
        d = h - AUD_ENV_MAX;
        d += (-d * rate) >> 32;
        return d + 0x4000 + AUD_ENV_MAX;
    default:                            /* DIRECT */
        return rate;
    }
}

/* The heights of the next n samples into e. Returns how many there are before the voice is off. */
static int env_run(Voice *v, float *e, int n)
{
    for (int i = 0; i < n; i++) {
        if (v->env == ENV_OFF) return i;
        e[i] = (float)v->height * (1.0f / AUD_ENV_MAX);
        switch (v->env) {
        case ENV_UP:
            v->height = env_walk(v->height, v->curve[0], v->rate[0]);
            if (v->height >= AUD_ENV_MAX || v->height < 0) v->env = ENV_DECAY;
            break;
        case ENV_DECAY:
            v->height = env_walk(v->height, v->curve[1], v->rate[1]);
            if (v->height < v->sustain_level) v->env = ENV_SUSTAIN;
            break;
        case ENV_SUSTAIN:
            v->height = env_walk(v->height, v->curve[2], v->rate[2]);
            if (v->height <= 0) v->env = ENV_RELEASE;
            break;
        case ENV_RELEASE:
            v->height = env_walk(v->height, v->curve[3], v->rate[3]);
            if (v->height <= 0) v->env = ENV_OFF;
            break;
        }
        if (v->height > AUD_ENV_MAX) v->height = AUD_ENV_MAX;
        if (v->height < 0) v->height = 0;
    }
    return n;
}

/* ---- reading a source ---- */
/* sample i of a PCM source, i counted through its loop */
static float pcm_at(const Voice *v, int64_t i)
{
    const Source *s = &v->src;
    int64_t end = s->loop_end;

    if (s->loop_start >= 0) {
        int64_t from = s->loop_start, len = end - from;

        if (v->looped) while (i < from) i += len;
        if (i >= end) i = from + (i - from) % len;
    }
    return i < 0 || i >= end ? 0.0f : (float)s->pcm[i];
}

static float window(const float *x, const float *a, const float *b, float t)
{
    float p = 0.0f, q = 0.0f;

    for (int k = 0; k < TAPS; k++) {
        p += x[k] * a[k];
        q += x[k] * b[k];
    }
    return p + (q - p) * t;
}

/* the sample at x[BEFORE] + frac, through filter bank b */
static inline float interpolate(const float *x, int b, uint32_t frac)
{
    uint32_t phase = frac >> 24;

    return window(x, g_sinc[b][phase], g_sinc[b][phase + 1], (float)(frac & 0xffffff) * (1.0f / 16777216.0f));
}

/* Up to n samples of a PCM voice into out. Returns how many there were before its end. */
static int run_pcm(Voice *v, float *out, int n)
{
    const Source *s = &v->src;
    uint64_t step = (uint64_t)v->pitch << 20;
    int bank = sinc_bank(v->pitch / (double)AUD_PITCH_ONE);
    float x[TAPS];

    for (int i = 0; i < n; i++) {
        uint64_t f;

        if (v->pos >= s->loop_end) {
            uint32_t len;

            if (s->loop_start < 0) return i;
            len = s->loop_end - (uint32_t)s->loop_start;
            v->pos = (uint32_t)s->loop_start + (v->pos - s->loop_end) % len;
            v->looped = 1;
        }
        if (v->frac == 0 && bank == 0) {
            out[i] = (float)s->pcm[v->pos];
        } else {
            if (!v->looped && v->pos >= BEFORE && v->pos + TAPS - BEFORE <= s->loop_end) {
                const int16_t *p = s->pcm + v->pos - BEFORE;
                for (int k = 0; k < TAPS; k++) x[k] = (float)p[k];
            } else {
                for (int k = 0; k < TAPS; k++) x[k] = pcm_at(v, (int64_t)v->pos - BEFORE + k);
            }
            out[i] = interpolate(x, bank, v->frac);
        }
        f = v->frac + step;
        v->pos += f >> 32;
        v->frac = (uint32_t)f;
    }
    return n;
}

/* Up to n samples of a track from *pos into out, one side or (side 2) both interleaved. Returns how
   many there are; fewer when the track has ended (*ended set) or the decoder is late. */
static int run_track(AudTrack *t, uint64_t *pos, uint32_t *frac, uint64_t step, int side, float *out, int n,
                     int *ended)
{
    int complete = atomic_load_explicit(&t->complete, memory_order_acquire);
    uint64_t written = atomic_load_explicit(&t->written, memory_order_acquire);
    int bank = sinc_bank((double)step / 4294967296.0);
    int first = side == 1, last = side == 0 ? 0 : 1, wide = last - first + 1, i;
    float x[TAPS];

    *ended = 0;
    for (i = 0; i < n; i++) {
        uint64_t f;

        if (*pos >= written || (!complete && *pos + TAPS - BEFORE > written)) {
            *ended = complete && *pos >= written;
            break;
        }
        for (int c = first; c <= last; c++) {
            if (*frac == 0 && bank == 0) {
                out[i * wide + c - first] = (float)t->ring[*pos & (AUD_RING - 1)][c];
            } else {
                for (int k = 0; k < TAPS; k++) {
                    int64_t at = (int64_t)*pos - BEFORE + k;
                    x[k] = at < 0 || (uint64_t)at >= written ? 0.0f : (float)t->ring[at & (AUD_RING - 1)][c];
                }
                out[i * wide + c - first] = interpolate(x, bank, *frac);
            }
        }
        f = *frac + step;
        *pos += f >> 32;
        *frac = (uint32_t)f;
    }
    if (*pos < t->grain_floor) t->grain_floor = *pos;
    return i;
}

/* the first PlayStation's noise: a shift register clocked by the frequency setting */
static void run_noise(Voice *v, float *out, int n)
{
    int shift = v->src.noise >> 2, step = (v->src.noise & 3) + 4;

    for (int i = 0; i < n; i++) {
        uint32_t l = v->noise_level;

        out[i] = (float)(int16_t)l;
        v->noise_timer -= step;
        if (v->noise_timer < 0) {
            uint32_t parity = (l >> 15 ^ l >> 12 ^ l >> 11 ^ l >> 10 ^ 1) & 1;
            v->noise_level = (l << 1 | parity) & 0xffff;
            v->noise_timer += 0x20000 >> shift;
            if (v->noise_timer < 0) v->noise_timer += 0x20000 >> shift;
        }
    }
}

/* ---- a grain ---- */
/* A volume reaches what was set within the grain's first 64 samples, so a step does not click. */
enum { RAMP = 64 };

static void voice_off(Voice *v)
{
    v->on = 0;
    v->env = ENV_OFF;
    v->height = 0;
}

static void mix_voice(Voice *v, float *dry, float *send)
{
    float s[AUD_GRAIN], e[AUD_GRAIN], step[4], goal[4];
    int at = 0, n, ended = 0;

    if (v->stop) {
        v->stop = 0;
        voice_off(v);
    }
    if (v->key_on) {
        v->key_on = 0;
        v->src = v->next;
        v->on = v->src.kind != SRC_NONE;
        v->looped = 0;
        v->pos = 0;
        v->frac = 0;
        v->height = 0;
        v->env = ENV_UP;
        v->delay = KEY_DELAY;
        v->noise_level = 1;
        v->noise_timer = 0;
        for (int k = 0; k < 4; k++) v->now[k] = (float)v->vol[k] * (1.0f / AUD_VOL_ONE);
    }
    if (v->key_off) {
        v->key_off = 0;
        if (v->on) v->env = ENV_RELEASE;
    }
    if (!v->on) return;
    if (v->paused) {
        if (v->src.kind == SRC_TRACK && v->pos < v->src.track->grain_floor) v->src.track->grain_floor = v->pos;
        return;
    }

    if (v->delay) {                         /* less than a grain */
        at = v->delay;
        v->delay = 0;
    }
    n = env_run(v, e + at, AUD_GRAIN - at);
    switch (v->src.kind) {
    case SRC_PCM: {
        int got = run_pcm(v, s + at, n);
        ended = got < n || (v->src.loop_start < 0 && v->pos >= v->src.loop_end);
        n = got;
        break;
    }
    case SRC_TRACK: {
        AudTrack *t = v->src.track;
        n = run_track(t, &v->pos, &v->frac, (uint64_t)v->pitch << 20, v->src.side, s + at, n, &ended);
        atomic_store_explicit(&t->heard, v->pos, memory_order_release);
        if (ended) atomic_store_explicit(&t->ended, 1, memory_order_release);
        break;
    }
    case SRC_NOISE:
        run_noise(v, s + at, n);
        break;
    }

    for (int k = 0; k < 4; k++) {
        goal[k] = (float)v->vol[k] * (1.0f / AUD_VOL_ONE);
        step[k] = (goal[k] - v->now[k]) * (1.0f / RAMP);
    }
    for (int i = at; i < at + n; i++) {
        float x = s[i] * e[i] * (1.0f / 32768.0f);
        float p = i < RAMP ? (float)(i + 1) : (float)RAMP;

        dry[i * 2]      += x * (v->now[0] + step[0] * p);
        dry[i * 2 + 1]  += x * (v->now[1] + step[1] * p);
        send[i * 2]     += x * (v->now[2] + step[2] * p);
        send[i * 2 + 1] += x * (v->now[3] + step[3] * p);
    }
    for (int k = 0; k < 4; k++) v->now[k] = goal[k];
    if (ended || v->env == ENV_OFF) voice_off(v);
}

static void mix_channel(Channel *c, float *out)
{
    float s[AUD_GRAIN * 2], goal[2], step[2];
    AudTrack *t = c->track;
    int n, ended;

    if (!t) return;
    if (c->paused) {
        if (c->pos < t->grain_floor) t->grain_floor = c->pos;
        return;
    }
    if (c->step != 0.0f) {
        c->level += c->step;
        if (c->step > 0.0f ? c->level >= c->target : c->level <= c->target) {
            c->level = c->target;
            c->step = 0.0f;
        }
    }
    n = run_track(t, &c->pos, &c->frac, ((uint64_t)t->head.rate << 32) / AUD_RATE, 2, s, AUD_GRAIN, &ended);
    for (int k = 0; k < 2; k++) {
        goal[k] = (float)c->vol[k] * (1.0f / AUD_CHAN_VOL_ONE) * c->level;
        step[k] = (goal[k] - c->now[k]) * (1.0f / AUD_GRAIN);
    }
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 2; k++)
            out[i * 2 + k] += s[i * 2 + k] * (1.0f / 32768.0f) * (c->now[k] + step[k] * (float)(i + 1));
    for (int k = 0; k < 2; k++) c->now[k] = goal[k];
    atomic_store_explicit(&t->heard, c->pos, memory_order_release);
    if (ended) atomic_store_explicit(&t->ended, 1, memory_order_release);
    if (ended || (c->stop_after && c->step == 0.0f)) c->track = NULL;
}

static inline float clip(float v)
{
    return v > 1.0f ? 1.0f : v < -1.0f ? -1.0f : v;
}

static void mix_grain(float *out)
{
    float dry[AUD_GRAIN * 2] = { 0 }, send[AUD_GRAIN * 2] = { 0 };
    AudTrack *playing[AUD_VOICES + AUD_CHANNELS];
    uint32_t flags = 0;
    uint64_t w;
    int nplaying = 0;

    /* the tracks somebody reads, once each: what lies before the slowest reader is done with */
    for (int i = 0; i < AUD_VOICES + AUD_CHANNELS; i++) {
        AudTrack *t = NULL;
        int j;

        if (i >= AUD_VOICES) {
            t = g_chan[i - AUD_VOICES].track;
        } else {
            Voice *v = &g_voice[i];
            const Source *s = v->key_on ? &v->next : v->on ? &v->src : NULL;
            if (s && s->kind == SRC_TRACK) t = s->track;
        }
        for (j = 0; j < nplaying && playing[j] != t; j++) {}
        if (t && j == nplaying) {
            playing[nplaying++] = t;
            t->grain_floor = UINT64_MAX;
        }
    }

    for (int i = 0; i < AUD_VOICES; i++) {
        mix_voice(&g_voice[i], dry, send);
        if (!g_voice[i].on) flags |= 1u << i;
    }
    memset(out, 0, sizeof(float) * AUD_GRAIN * 2);
    if (g_dry)
        for (int i = 0; i < AUD_GRAIN * 2; i++) out[i] = dry[i];
    if (g_wet)
        reverb_run(g_reverb, send, out, AUD_GRAIN, (float)g_rev_l * (1.0f / AUD_VOL_ONE),
                   (float)g_rev_r * (1.0f / AUD_VOL_ONE));
    /* the synthesiser hands 16-bit samples on: its own sum stops at full scale */
    for (int i = 0; i < AUD_GRAIN * 2; i++) out[i] = clip(out[i]);
    for (int i = 0; i < AUD_CHANNELS; i++) mix_channel(&g_chan[i], out);

    for (int i = 0; i < nplaying; i++)
        if (playing[i]->grain_floor != UINT64_MAX)
            atomic_store_explicit(&playing[i]->kept, playing[i]->grain_floor, memory_order_release);

    for (int i = 0; i < AUD_GRAIN; i++) {
        float g = g_out_now + (g_out_volume - g_out_now) * (float)(i + 1) * (1.0f / AUD_GRAIN);
        out[i * 2] = clip(out[i * 2]) * g;
        out[i * 2 + 1] = clip(out[i * 2 + 1]) * g;
    }
    g_out_now = g_out_volume;

    atomic_store(&g_end_flags, flags);
    w = atomic_load_explicit(&g_flag_write, memory_order_relaxed);
    atomic_store_explicit(&g_flag_ring[w % FLAG_RING], flags, memory_order_relaxed);
    atomic_store_explicit(&g_flag_write, w + 1, memory_order_release);
    atomic_fetch_add(&g_samples, AUD_GRAIN);
}

/* the host's callback; also aud_pump */
static void render(float *lr, int frames, void *user)
{
    (void)user;
    if (atomic_load(&g_suspended)) {
        memset(lr, 0, sizeof(float) * 2 * (size_t)frames);
        return;
    }
    while (frames > 0) {
        int n;

        if (g_grain_left == 0) {
            aud_lock();
            mix_grain(g_grain);
            aud_unlock();
            g_grain_left = AUD_GRAIN;
        }
        n = frames < g_grain_left ? frames : g_grain_left;
        memcpy(lr, g_grain + (AUD_GRAIN - g_grain_left) * 2, sizeof(float) * 2 * (size_t)n);
        lr += n * 2;
        frames -= n;
        g_grain_left -= n;
    }
}

/* ---- the output ---- */
/* RR_WAV=FILE: the sound goes to that file, 16 bits, in place of the speakers. */
static FILE *g_wav;

static void wav_open(const char *name)
{
    static const uint8_t head[44] = { 'R', 'I', 'F', 'F', 0xff, 0xff, 0xff, 0x7f, 'W', 'A', 'V', 'E', 'f', 'm', 't',
                                      ' ', 16, 0, 0, 0, 1, 0, 2, 0, AUD_RATE & 255, AUD_RATE >> 8 & 255, 0, 0,
                                      AUD_RATE * 4 & 255, AUD_RATE * 4 >> 8 & 255, AUD_RATE * 4 >> 16 & 255, 0,
                                      4, 0, 16, 0, 'd', 'a', 't', 'a', 0xff, 0xff, 0xff, 0x7f };

    g_wav = fopen(name, "wb");
    if (g_wav) fwrite(head, 1, sizeof head, g_wav);
}

int aud_init(void)
{
    if (g_ready) return 1;
    if (!g_lock) g_lock = host_mutex_new();     /* for good: a track may be closed after the mixer */
    build_sinc();
    g_reverb = reverb_new();
    if (!g_lock || !g_reverb) return 0;
    memset(g_voice, 0, sizeof g_voice);
    memset(g_chan, 0, sizeof g_chan);
    g_ready = 1;
    for (int i = 0; i < AUD_VOICES; i++) {      /* as the synthesiser's set up leaves a voice */
        g_voice[i].pitch = AUD_PITCH_ONE;
        aud_voice_adsr_simple(i, 15, 24512);
    }
    aud_tracks_start();
    if (getenv("RR_WAV")) wav_open(getenv("RR_WAV"));
    else g_device = host_audio_open(AUD_RATE, render, NULL);
    if (!g_device && !g_wav) fprintf(stderr, "sound: no output device, playing silently\n");
    return 1;
}

void aud_shutdown(void)
{
    if (!g_ready) return;
    if (g_device) host_audio_close();
    g_device = 0;
    if (g_wav) fclose(g_wav);
    g_wav = NULL;
    aud_tracks_stop();
    g_ready = 0;
    reverb_free(g_reverb);
    g_reverb = NULL;
}

void aud_pump(void)
{
    float lr[AUD_RATE / 60 * 2];
    int16_t out[AUD_RATE / 60 * 2];

    if (!g_ready || g_device) return;
    render(lr, AUD_RATE / 60, NULL);
    if (!g_wav) return;
    for (int i = 0; i < AUD_RATE / 60 * 2; i++) out[i] = (int16_t)lrintf(clip(lr[i]) * 32767.0f);
    fwrite(out, sizeof out[0], AUD_RATE / 60 * 2, g_wav);
}

void aud_suspend(int on)
{
    atomic_store(&g_suspended, on != 0);
}

/* The setters. Each is one short stay under the lock. */
#define SET(stmt) do { if (!g_ready) aud_init(); aud_lock(); stmt; aud_unlock(); } while (0)
#define VOICE(ch, stmt) \
    do { if ((unsigned)(ch) < AUD_VOICES) { Voice *v = &g_voice[ch]; SET(stmt); } } while (0)
#define CHAN(ch, stmt) \
    do { if ((unsigned)(ch) < AUD_CHANNELS) { Channel *c = &g_chan[ch]; SET(stmt); } } while (0)

void aud_set_output_volume(float v)
{
    SET(g_out_volume = v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v);
}

/* ---- voices ---- */
void aud_voice_pcm(int ch, const int16_t *pcm, uint32_t frames, int32_t loop_start, uint32_t loop_end)
{
    Source s = { .kind = SRC_PCM, .pcm = pcm, .frames = frames };

    if (loop_end == 0 || loop_end > frames) loop_end = frames;
    if (loop_start >= 0 && (uint32_t)loop_start >= loop_end) loop_start = -1;
    s.loop_start = loop_start;
    s.loop_end = loop_start >= 0 ? loop_end : frames;
    if (!pcm || frames == 0) s.kind = SRC_NONE;
    VOICE(ch, v->next = s);
}

void aud_voice_noise(int ch, int freq)
{
    Source s = { .kind = SRC_NOISE, .noise = freq & 63 };

    VOICE(ch, v->next = s);
}

void aud_voice_track(int ch, AudTrack *t, int side)
{
    Source s = { .kind = t ? SRC_TRACK : SRC_NONE, .track = t, .side = side ? 1 : 0 };

    VOICE(ch, v->next = s);
}

void aud_voice_pitch(int ch, int pitch)
{
    pitch = pitch < 0 ? 0 : pitch > AUD_PITCH_MAX ? AUD_PITCH_MAX : pitch;
    VOICE(ch, v->pitch = pitch);
}

static int limit_vol(int v)
{
    return v > AUD_VOL_ONE ? AUD_VOL_ONE : v < -AUD_VOL_ONE ? -AUD_VOL_ONE : v;
}

void aud_voice_volume(int ch, int l, int r, int send_l, int send_r)
{
    VOICE(ch, (v->vol[0] = limit_vol(l), v->vol[1] = limit_vol(r),
               v->vol[2] = limit_vol(send_l), v->vol[3] = limit_vol(send_r)));
}

/* Rates of the packed envelope: linear and exponential ones of seven bits. */
static int rate7(int n, int top)
{
    int r;

    n &= 0x7f;
    if (n == 0x7f) return 0;
    r = (7 - (n & 3)) << top >> (n >> 2);
    return r ? r : 1;
}

void aud_voice_adsr_simple(int ch, int adsr1, int adsr2)
{
    static const uint8_t sustain_curve[4] = {
        AUD_CURVE_LINEAR_INC, AUD_CURVE_LINEAR_DEC, AUD_CURVE_LINEAR_BENT, AUD_CURVE_EXP_DEC
    };
    int rate[4], curve[4], level, n;

    adsr1 &= 0xffff;
    adsr2 &= 0xffff;
    curve[0] = adsr1 & 0x8000 ? AUD_CURVE_LINEAR_BENT : AUD_CURVE_LINEAR_INC;
    rate[0] = rate7(adsr1 >> 8, 26);
    curve[1] = AUD_CURVE_EXP_DEC;
    n = adsr1 >> 4 & 15;
    rate[1] = n == 0 ? 0x7fffffff : (int)(0x80000000u >> n);
    level = ((adsr1 & 15) + 1) << 26;
    curve[2] = sustain_curve[adsr2 >> 14];
    rate[2] = rate7(adsr2 >> 6, curve[2] == AUD_CURVE_EXP_DEC ? 24 : 26);
    curve[3] = adsr2 & 0x20 ? AUD_CURVE_EXP_DEC : AUD_CURVE_LINEAR_DEC;
    n = adsr2 & 31;
    if (n == 31) rate[3] = 0;
    else if (curve[3] == AUD_CURVE_LINEAR_DEC) rate[3] = n == 30 ? 0x40000000 : n == 29 ? 1 : 0x10000000 >> n;
    else rate[3] = n == 0 ? 0x7fffffff : (int)(0x80000000u >> n);
    VOICE(ch, (memcpy(v->rate, rate, sizeof rate), memcpy(v->curve, curve, sizeof curve),
               v->sustain_level = level));
}

static void set_four(int *to, int which, int a, int d, int s, int r)
{
    if (which & AUD_ENV_ATTACK) to[0] = a;
    if (which & AUD_ENV_DECAY) to[1] = d;
    if (which & AUD_ENV_SUSTAIN) to[2] = s;
    if (which & AUD_ENV_RELEASE) to[3] = r;
}

void aud_voice_adsr(int ch, int which, int attack, int decay, int sustain, int release)
{
    VOICE(ch, set_four(v->rate, which, attack, decay, sustain, release));
}

void aud_voice_adsr_mode(int ch, int which, int attack, int decay, int sustain, int release)
{
    VOICE(ch, set_four(v->curve, which, attack, decay, sustain, release));
}

void aud_voice_sustain_level(int ch, int level)
{
    VOICE(ch, v->sustain_level = level);
}

void aud_voices_key_on(uint32_t mask)
{
    SET(for (int i = 0; i < AUD_VOICES; i++)
            if (mask >> i & 1) {
                g_voice[i].key_on = 1;
                g_voice[i].key_off = 0;
                g_voice[i].stop = 0;
            });
}

void aud_voice_key_on(int ch)
{
    if ((unsigned)ch < AUD_VOICES) aud_voices_key_on(1u << ch);
}

void aud_voice_key_off(int ch)
{
    VOICE(ch, v->key_off = 1);
}

void aud_voice_stop(int ch)
{
    VOICE(ch, (v->stop = 1, v->key_on = 0, v->key_off = 0));
}

void aud_voice_pause(uint32_t mask, int on)
{
    SET(for (int i = 0; i < AUD_VOICES; i++) if (mask >> i & 1) g_voice[i].paused = on != 0);
}

uint32_t aud_end_flags(void)
{
    return atomic_load(&g_end_flags);
}

int aud_voice_envelope(int ch)
{
    int h = 0;

    VOICE(ch, h = (int)v->height);
    return h;
}

int aud_grains(uint32_t *flags, int max)
{
    uint64_t w = atomic_load_explicit(&g_flag_write, memory_order_acquire);
    int n = 0;

    /* a grain may be written while the oldest are read: stay clear of its place */
    if (w - g_flag_read > FLAG_RING - 8) g_flag_read = w - (FLAG_RING - 8);
    while (n < max && g_flag_read < w)
        flags[n++] = atomic_load_explicit(&g_flag_ring[g_flag_read++ % FLAG_RING], memory_order_relaxed);
    return n;
}

uint64_t aud_samples_played(void)
{
    return atomic_load(&g_samples);
}

/* ---- the reverb ---- */
void aud_reverb_type(int type)
{
    SET((g_rev_type = type, reverb_type(g_reverb, type)));
}

void aud_reverb_param(int delay, int feedback)
{
    SET(reverb_param(g_reverb, delay, feedback));
}

void aud_reverb_volume(int l, int r)
{
    SET((g_rev_l = limit_vol(l), g_rev_r = limit_vol(r)));
}

void aud_reverb_on(int dry, int wet)
{
    SET((g_dry = dry != 0, g_wet = wet != 0));
}

/* ---- channels ---- */
void aud_chan_play(int chan, AudTrack *t)
{
    CHAN(chan, {
        c->track = t;
        c->pos = 0;
        c->frac = 0;
        c->paused = 0;
        c->stop_after = 0;
        c->vol[0] = c->vol[1] = AUD_CHAN_VOL_ONE;
        c->level = c->target = 1.0f;
        c->step = 0.0f;
        c->now[0] = c->now[1] = 1.0f;
    });
}

void aud_chan_stop(int chan)
{
    CHAN(chan, c->track = NULL);
}

void aud_chan_pause(int chan, int on)
{
    CHAN(chan, c->paused = on != 0);
}

static int limit_chan(int v)
{
    return v < 0 ? 0 : v > AUD_CHAN_VOL_ONE ? AUD_CHAN_VOL_ONE : v;
}

void aud_chan_volume(int chan, int l, int r)
{
    CHAN(chan, {
        c->vol[0] = limit_chan(l);
        c->vol[1] = limit_chan(r);
        if (c->pos == 0) {              /* not heard yet: starts at this volume */
            c->now[0] = (float)c->vol[0] * (1.0f / AUD_CHAN_VOL_ONE) * c->level;
            c->now[1] = (float)c->vol[1] * (1.0f / AUD_CHAN_VOL_ONE) * c->level;
        }
    });
}

void aud_chan_fade(int chan, float target, int ms, int stop)
{
    float grains = (float)ms * AUD_RATE / (1000.0f * AUD_GRAIN);

    CHAN(chan, {
        c->target = target;
        c->stop_after = stop != 0;
        c->step = grains > 1.0f ? (target - c->level) / grains : target - c->level;
    });
}

int aud_chan_playing(int chan)
{
    int on = 0;

    CHAN(chan, on = c->track != NULL);
    return on;
}

void aud_detach(AudTrack *t)
{
    for (int i = 0; i < AUD_VOICES; i++) {
        Voice *v = &g_voice[i];

        if (v->src.kind == SRC_TRACK && v->src.track == t) {
            voice_off(v);
            v->src.kind = SRC_NONE;
        }
        if (v->next.kind == SRC_TRACK && v->next.track == t) {
            v->next.kind = SRC_NONE;
            v->key_on = 0;
        }
    }
    for (int i = 0; i < AUD_CHANNELS; i++)
        if (g_chan[i].track == t) g_chan[i].track = NULL;
}
