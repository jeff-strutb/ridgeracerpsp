/* conv_flac.c: a FLAC encoder (RFC 9639) for 16-bit samples, one or two channels. Build time only.
 *
 * Blocks of 4096. Each takes the cheapest of left/right, left/side, side/right and mid/side, and each
 * channel the cheapest of a constant, a fixed predictor of order 0 to 4, linear prediction up to order 12
 * over three windows, or the samples as they are, with partitioned Rice codes for what is left over. Blocks
 * do not depend on each other, so every processor takes some; the stream is the same however many there are. */
#include "conv_media.h"

#include <math.h>
#include <pthread.h>
#include <stdlib.h>

enum { BLOCK = 4096, MAX_PARTS = 256, MAX_LPC = 12, PRECISION = 14, WINDOWS = 3 };
enum { FRAME_ROOM = BLOCK * 2 * 3 + 64 };       /* more than any frame: the samples as they are fit in it */

/* ---- bits ---- */

typedef struct Out { uint8_t *p; size_t n; uint64_t acc; int held; } Out;

static void put(Out *b, uint32_t v, int n)                      /* n <= 32 */
{
    if (n == 0)
        return;
    b->acc = b->acc << n | (n == 32 ? v : v & ((1u << n) - 1));
    b->held += n;
    while (b->held >= 8) {
        b->held -= 8;
        b->p[b->n++] = (uint8_t)(b->acc >> b->held);
    }
}

static void put_unary(Out *b, uint32_t zeros)
{
    for (; zeros >= 32; zeros -= 32)
        put(b, 0, 32);
    put(b, 1, (int)zeros + 1);
}

static uint8_t crc8(const uint8_t *p, size_t n)
{
    uint8_t c = 0;
    while (n--) {
        c ^= *p++;
        for (int k = 0; k < 8; k++)
            c = (uint8_t)(c & 0x80 ? c << 1 ^ 0x07 : c << 1);
    }
    return c;
}

static uint16_t crc16(const uint8_t *p, size_t n)
{
    uint16_t c = 0;
    while (n--) {
        c ^= (uint16_t)(*p++ << 8);
        for (int k = 0; k < 8; k++)
            c = (uint16_t)(c & 0x8000 ? c << 1 ^ 0x8005 : c << 1);
    }
    return c;
}

/* ---- what is left over, as Rice codes ---- */

static uint32_t fold(int32_t r) { return (uint32_t)r << 1 ^ (uint32_t)(r >> 31); }

typedef struct Codes { int order; uint8_t rice[MAX_PARTS]; } Codes;     /* 1 << order partitions */

/* The cost of n values that sum to sum with the parameter k, exact but for the values' low bits: their
   quotients sum to (sum - the remainders) >> k. Good enough to choose by. */
static uint64_t rice_cost(uint64_t sum, uint32_t n, int k)
{
    uint64_t low = (uint64_t)n * ((1u << k) - 1) / 2;
    return (uint64_t)n * (uint32_t)(k + 1) + (sum > low ? (sum - low) >> k : 0);
}

static uint64_t plan_codes(const uint32_t *u, uint32_t n, uint32_t order, Codes *out)
{
    uint64_t sums[MAX_PARTS], best = UINT64_MAX;
    int top = 8;

    while (top > 0 && (n % (1u << top) || (n >> top) <= order))
        top--;
    for (uint32_t k = 0, at = order; k < 1u << top; k++) {
        uint32_t end = (k + 1) * (n >> top);
        uint64_t sum = 0;
        for (; at < end; at++)
            sum += u[at];
        sums[k] = sum;
    }
    for (int p = top; p >= 0; p--) {
        uint32_t parts = 1u << p;
        uint64_t total = 6;
        uint8_t rice[MAX_PARTS];
        for (uint32_t k = 0; k < parts; k++) {
            uint32_t count = (n >> p) - (k ? 0 : order);
            uint64_t least = UINT64_MAX;
            int at = 0;
            while (at < 13 && (uint64_t)count << (at + 1) < sums[k])
                at++;
            for (int r = at; r <= at + 1; r++) {
                uint64_t cost = rice_cost(sums[k], count, r);
                if (cost < least) {
                    least = cost;
                    rice[k] = (uint8_t)r;
                }
            }
            total += 4 + least;
        }
        if (total < best) {
            best = total;
            out->order = p;
            memcpy(out->rice, rice, parts);
        }
        for (uint32_t k = 0; k < parts / 2; k++)
            sums[k] = sums[2 * k] + sums[2 * k + 1];
    }
    return best;
}

static uint64_t exact_cost(const uint32_t *u, uint32_t n, uint32_t order, const Codes *c)
{
    uint64_t total = 6;
    for (uint32_t k = 0, at = order; k < 1u << c->order; k++) {
        uint32_t end = (k + 1) * (n >> c->order);
        total += 4 + (uint64_t)(end - at) * (uint32_t)(c->rice[k] + 1);
        for (; at < end; at++)
            total += u[at] >> c->rice[k];
    }
    return total;
}

/* ---- one channel of a block ---- */

enum { CONSTANT, VERBATIM, FIXED, LPC };
typedef struct Plan {
    int kind, order, shift;
    int32_t coef[MAX_LPC];
    Codes codes;
    uint64_t cost;
    uint32_t u[BLOCK];
} Plan;

typedef struct Work {
    int32_t s[4][BLOCK];                /* left, right, mid, side */
    Plan plan[4], try;
    float x[BLOCK];
} Work;

static void take_if_cheaper(Plan *best, Plan *p, uint32_t n, uint64_t head)
{
    p->cost = head + plan_codes(p->u, n, (uint32_t)p->order, &p->codes);
    if (p->cost >= best->cost + best->cost / 64)
        return;
    p->cost = head + exact_cost(p->u, n, (uint32_t)p->order, &p->codes);
    if (p->cost < best->cost) {
        memcpy(best, p, offsetof(Plan, u));
        memcpy(best->u, p->u, n * sizeof *p->u);
    }
}

static void fixed(const int32_t *x, uint32_t n, int order, uint32_t *u)
{
    for (uint32_t i = (uint32_t)order; i < n; i++) {
        int32_t r = x[i];
        if (order == 1) r = x[i] - x[i - 1];
        if (order == 2) r = x[i] - 2 * x[i - 1] + x[i - 2];
        if (order == 3) r = x[i] - 3 * x[i - 1] + 3 * x[i - 2] - x[i - 3];
        if (order == 4) r = x[i] - 4 * x[i - 1] + 6 * x[i - 2] - 4 * x[i - 3] + x[i - 4];
        u[i] = fold(r);
    }
}

/* The weight of sample i of a window from a to b with cosine slopes of a quarter of its length. */
static float window(int number, uint32_t i, uint32_t n)
{
    uint32_t a = number == 2 ? n / 3 : 0, b = number == 1 ? n - n / 3 : n, slope = (b - a) / 4, d;
    if (i < a || i >= b)
        return 0;
    d = i - a < b - 1 - i ? i - a : b - 1 - i;
    return d >= slope ? 1.0f : (float)(0.5 - 0.5 * cos(3.14159265358979 * (d + 0.5) / slope));
}

static float s_window[WINDOWS][BLOCK];          /* for whole blocks */
static pthread_once_t s_window_once = PTHREAD_ONCE_INIT;
static void make_windows(void)
{
    for (int w = 0; w < WINDOWS; w++)
        for (uint32_t i = 0; i < BLOCK; i++)
            s_window[w][i] = window(w, i, BLOCK);
}

/* The coefficients of the order as 14-bit numbers over 1 << shift. */
static int round_coefs(const double *a, int order, Plan *p)
{
    double largest = 0, over = 0;
    int e;
    for (int i = 0; i < order; i++)
        if (fabs(a[i]) > largest)
            largest = fabs(a[i]);
    if (!(largest > 0))
        return 0;
    frexp(largest, &e);
    p->shift = PRECISION - 1 - e;
    if (p->shift > 15) p->shift = 15;
    if (p->shift < 0) return 0;
    for (int i = 0; i < order; i++) {           /* what rounding takes from one goes to the next */
        const int top = (1 << (PRECISION - 1)) - 1;
        long v;
        over += a[i] * (1 << p->shift);
        v = lround(over);
        v = v > top ? top : v < -top - 1 ? -top - 1 : v;
        over -= (double)v;
        p->coef[i] = (int32_t)v;
    }
    p->order = order;
    return 1;
}

static int predict(const int32_t *x, uint32_t n, const Plan *p, uint32_t *u)
{
    const int order = p->order;
    for (uint32_t i = (uint32_t)order; i < n; i++) {
        int64_t sum = 0, r;
        for (int k = 0; k < order; k++)
            sum += (int64_t)p->coef[k] * x[i - 1 - (uint32_t)k];
        r = x[i] - (sum >> p->shift);
        if (r > 0x3fffffff || r < -0x3fffffff)
            return 0;
        u[i] = fold((int32_t)r);
    }
    return 1;
}

static void linear(Work *w, const int32_t *s, uint32_t n, int bits, Plan *best)
{
    for (int k = 0; k < WINDOWS; k++) {
        double r[MAX_LPC + 1], a[MAX_LPC] = { 0 }, at[MAX_LPC + 1][MAX_LPC], error, least = 0;
        int order = 0, last = 0;

        for (uint32_t i = 0; i < n; i++)
            w->x[i] = (float)s[i] * (n == BLOCK ? s_window[k][i] : window(k, i, n));
        for (int lag = 0; lag <= MAX_LPC; lag++) {
            double sum = 0;
            for (uint32_t i = (uint32_t)lag; i < n; i++)
                sum += (double)w->x[i] * w->x[i - (uint32_t)lag];
            r[lag] = sum;
        }
        if (!(r[0] > 0))
            continue;
        error = r[0];
        for (int m = 0; m < MAX_LPC; m++) {     /* Levinson and Durbin's recursion */
            double c = r[m + 1], t[MAX_LPC], guess;
            for (int i = 0; i < m; i++)
                c -= a[i] * r[m - i];
            c /= error;
            memcpy(t, a, sizeof t);
            for (int i = 0; i < m; i++)
                a[i] = t[i] - c * t[m - 1 - i];
            a[m] = c;
            error *= 1 - c * c;
            memcpy(at[m + 1], a, sizeof a);
            last = m + 1;
            if (!(error > 0))
                break;
            /* the bits a sample would take with this order, and what the order itself costs */
            guess = 0.5 * log2(error / n * 0.5 + 1e-9);
            guess = (guess > 0 ? guess : 0) * (n - (uint32_t)last) + last * (double)(bits + PRECISION);
            if (!order || guess < least) {
                least = guess;
                order = last;
            }
        }
        if (!order)
            order = last;
        w->try.kind = LPC;
        if (round_coefs(at[order], order, &w->try) && predict(s, n, &w->try, w->try.u))
            take_if_cheaper(best, &w->try, n, 8 + 9 + (uint64_t)order * (uint32_t)(bits + PRECISION));
    }
}

static void plan_channel(Work *w, int channel, uint32_t n)
{
    const int32_t *s = w->s[channel];
    const int bits = channel == 3 ? 17 : 16;
    Plan *best = &w->plan[channel];
    uint32_t same = 1;

    while (same < n && s[same] == s[0])
        same++;
    best->kind = same == n ? CONSTANT : VERBATIM;
    best->order = 0;
    best->cost = 8 + (uint64_t)bits * (same == n ? 1 : n);
    if (same == n)
        return;
    for (int order = 0; order <= 4 && (uint32_t)order < n; order++) {
        w->try.kind = FIXED;
        w->try.order = order;
        fixed(s, n, order, w->try.u);
        take_if_cheaper(best, &w->try, n, 8 + (uint64_t)order * (uint32_t)bits);
    }
    if (n > 4 * MAX_LPC)
        linear(w, s, n, bits, best);
}

static void write_channel(Out *b, const Work *w, int channel, uint32_t n)
{
    const int32_t *s = w->s[channel];
    const Plan *p = &w->plan[channel];
    const int bits = channel == 3 ? 17 : 16;

    if (p->kind == CONSTANT || p->kind == VERBATIM) {
        put(b, p->kind == CONSTANT ? 0 : 2, 8);
        for (uint32_t i = 0; i < (p->kind == CONSTANT ? 1 : n); i++)
            put(b, (uint32_t)s[i], bits);
        return;
    }
    put(b, (p->kind == FIXED ? 8u | (uint32_t)p->order : 32u | (uint32_t)(p->order - 1)) << 1, 8);
    for (int i = 0; i < p->order; i++)
        put(b, (uint32_t)s[i], bits);
    if (p->kind == LPC) {
        put(b, PRECISION - 1, 4);
        put(b, (uint32_t)p->shift, 5);
        for (int i = 0; i < p->order; i++)
            put(b, (uint32_t)p->coef[i], PRECISION);
    }
    put(b, 0, 2);
    put(b, (uint32_t)p->codes.order, 4);
    for (uint32_t k = 0, at = (uint32_t)p->order; k < 1u << p->codes.order; k++) {
        uint32_t end = (k + 1) * (n >> p->codes.order);
        const int rice = p->codes.rice[k];
        put(b, (uint32_t)rice, 4);
        for (; at < end; at++) {
            put_unary(b, p->u[at] >> rice);
            put(b, p->u[at], rice);
        }
    }
}

/* ---- a block ---- */

static size_t encode_block(Work *w, const int16_t *pcm, uint32_t n, uint32_t channels, uint32_t number, uint8_t *out)
{
    static const uint8_t pair[4][2] = { { 0, 1 }, { 0, 3 }, { 3, 1 }, { 2, 3 } };
    static const uint8_t code[4] = { 1, 8, 9, 10 };
    Out b = { out, 0, 0, 0 };
    int way = 0;

    for (uint32_t i = 0; i < n; i++) {
        w->s[0][i] = pcm[i * channels];
        if (channels == 2) {
            w->s[1][i] = pcm[i * 2 + 1];
            w->s[2][i] = (w->s[0][i] + w->s[1][i]) >> 1;
            w->s[3][i] = w->s[0][i] - w->s[1][i];
        }
    }
    for (int k = 0; k < (channels == 2 ? 4 : 1); k++)
        plan_channel(w, k, n);
    for (int k = 1; k < 4 && channels == 2; k++)
        if (w->plan[pair[k][0]].cost + w->plan[pair[k][1]].cost
            < w->plan[pair[way][0]].cost + w->plan[pair[way][1]].cost)
            way = k;

    put(&b, 0xfff8, 16);                        /* blocks of one size */
    put(&b, n == BLOCK ? 12 : 7, 4);
    put(&b, 0, 4);                              /* the rate is the stream's */
    put(&b, channels == 2 ? code[way] : 0, 4);
    put(&b, 4 << 1, 4);                         /* 16 bits */
    if (number < 0x80) {
        put(&b, number, 8);
    } else {                                    /* its number, as UTF-8 writes one */
        int more = number < 0x800 ? 1 : number < 0x10000 ? 2 : number < 0x200000 ? 3 : 4;
        put(&b, (0xff00u >> (more + 1) & 0xff) | number >> (6 * more), 8);
        while (more--)
            put(&b, 0x80 | (number >> (6 * more) & 0x3f), 8);
    }
    if (n != BLOCK)
        put(&b, n - 1, 16);
    put(&b, crc8(b.p, b.n), 8);
    write_channel(&b, w, channels == 2 ? pair[way][0] : 0, n);
    if (channels == 2)
        write_channel(&b, w, pair[way][1], n);
    if (b.held)
        put(&b, 0, 8 - b.held);
    put(&b, crc16(b.p, b.n), 16);
    return b.n;
}

/* ---- the stream ---- */

typedef struct Encode {
    const int16_t *pcm;
    uint32_t frames, channels, blocks;
    uint8_t **block;
    size_t *size;
} Encode;

static void encode_piece(void *ctx, int number)
{
    Encode *e = ctx;
    uint32_t i = (uint32_t)number, from = i * BLOCK, n = e->frames - from < BLOCK ? e->frames - from : BLOCK;
    Work *w = malloc(sizeof *w);
    uint8_t *room = malloc(FRAME_ROOM);

    if (w && room) {
        e->size[i] = encode_block(w, e->pcm + (size_t)from * e->channels, n, e->channels, i, room);
        e->block[i] = malloc(e->size[i]);
        if (e->block[i])
            memcpy(e->block[i], room, e->size[i]);
    }
    free(room);
    free(w);
}

uint8_t *media_flac(const int16_t *pcm, uint32_t frames, uint32_t channels, uint32_t rate, const uint8_t md5[16],
                    size_t *size)
{
    Encode e = { .pcm = pcm, .frames = frames, .channels = channels, .blocks = (frames + BLOCK - 1) / BLOCK };
    uint8_t *out = NULL;
    int whole = 1;
    size_t total = 4 + 4 + 34;

    if (!frames || channels < 1 || channels > 2)
        return NULL;
    pthread_once(&s_window_once, make_windows);
    e.block = calloc(e.blocks, sizeof *e.block);
    e.size = calloc(e.blocks, sizeof *e.size);
    if (e.block && e.size) {
        media_share_out(encode_piece, &e, (int)e.blocks);
        for (uint32_t i = 0; i < e.blocks; i++) {
            whole = whole && e.block[i];
            total += e.size[i];
        }
        out = whole ? malloc(total) : NULL;
    }
    if (out) {
        Out b = { out, 0, 0, 0 };
        put(&b, 0x664c6143, 32);                /* "fLaC" */
        put(&b, 0x80, 8);                       /* the only block of its kind: the stream's own */
        put(&b, 34, 24);
        put(&b, BLOCK, 16);
        put(&b, BLOCK, 16);
        put(&b, 0, 24);                         /* the frames' sizes: not said */
        put(&b, 0, 24);
        put(&b, rate, 20);
        put(&b, channels - 1, 3);
        put(&b, 15, 5);
        put(&b, 0, 4);
        put(&b, frames, 32);
        for (int i = 0; i < 16; i++)
            put(&b, md5[i], 8);
        for (uint32_t i = 0; i < e.blocks; i++) {
            memcpy(out + b.n, e.block[i], e.size[i]);
            b.n += e.size[i];
        }
        *size = b.n;
    }
    for (uint32_t i = 0; e.block && i < e.blocks; i++)
        free(e.block[i]);
    free(e.block);
    free(e.size);
    return out;
}
