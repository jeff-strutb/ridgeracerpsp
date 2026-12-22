/* The deblocking filter (clause 8.7). It runs over the whole picture once all of it is decoded, macroblock
   by macroblock in decoding order: first the upright edges of a macroblock, then the level ones.
   In each edge the current macroblock is on the q side and the earlier sample on the p side. */
#define H264_PRIVATE
#include "h264.h"

#include <stdlib.h>

typedef struct Edge {
    int alpha, beta;
    const uint8_t *tc0;         /* by strength - 1 */
} Edge;

static Edge edge_for(const H264SliceInfo *s, int qp)
{
    int a = h264_clip(qp + s->alpha_offset, 0, 51), b = h264_clip(qp + s->beta_offset, 0, 51);
    return (Edge){ h264_alpha[a], h264_beta[b], h264_tc0[a] };
}

/* One line of samples across an edge; step is the distance from one to the next. */
static inline void filter_luma(uint8_t *q, ptrdiff_t step, int strength, const Edge *e)
{
    int p0 = q[-step], p1 = q[-2 * step], q0 = q[0], q1 = q[step];
    if (abs(p0 - q0) >= e->alpha || abs(p1 - p0) >= e->beta || abs(q1 - q0) >= e->beta)
        return;
    int p2 = q[-3 * step], q2 = q[2 * step];
    bool flat_p = abs(p2 - p0) < e->beta, flat_q = abs(q2 - q0) < e->beta;
    if (strength < 4) {
        int tc0 = e->tc0[strength - 1], tc = tc0 + flat_p + flat_q;
        int delta = h264_clip((((q0 - p0) * 4) + (p1 - q1) + 4) >> 3, -tc, tc);
        if (flat_p)
            q[-2 * step] = (uint8_t)(p1 + h264_clip((p2 + ((p0 + q0 + 1) >> 1) - 2 * p1) >> 1, -tc0, tc0));
        if (flat_q)
            q[step] = (uint8_t)(q1 + h264_clip((q2 + ((p0 + q0 + 1) >> 1) - 2 * q1) >> 1, -tc0, tc0));
        q[-step] = h264_pixel(p0 + delta);
        q[0] = h264_pixel(q0 - delta);
        return;
    }
    bool close = abs(p0 - q0) < (e->alpha >> 2) + 2;
    if (close && flat_p) {
        int p3 = q[-4 * step];
        q[-step] = (uint8_t)((p2 + 2 * p1 + 2 * p0 + 2 * q0 + q1 + 4) >> 3);
        q[-2 * step] = (uint8_t)((p2 + p1 + p0 + q0 + 2) >> 2);
        q[-3 * step] = (uint8_t)((2 * p3 + 3 * p2 + p1 + p0 + q0 + 4) >> 3);
    } else {
        q[-step] = (uint8_t)((2 * p1 + p0 + q1 + 2) >> 2);
    }
    if (close && flat_q) {
        int q3 = q[3 * step];
        q[0] = (uint8_t)((p1 + 2 * p0 + 2 * q0 + 2 * q1 + q2 + 4) >> 3);
        q[step] = (uint8_t)((p0 + q0 + q1 + q2 + 2) >> 2);
        q[2 * step] = (uint8_t)((2 * q3 + 3 * q2 + q1 + q0 + p0 + 4) >> 3);
    } else {
        q[0] = (uint8_t)((2 * q1 + q0 + p1 + 2) >> 2);
    }
}

static inline void filter_chroma(uint8_t *q, ptrdiff_t step, int strength, const Edge *e)
{
    int p0 = q[-step], p1 = q[-2 * step], q0 = q[0], q1 = q[step];
    if (abs(p0 - q0) >= e->alpha || abs(p1 - p0) >= e->beta || abs(q1 - q0) >= e->beta)
        return;
    if (strength < 4) {
        int tc = e->tc0[strength - 1] + 1;
        int delta = h264_clip((((q0 - p0) * 4) + (p1 - q1) + 4) >> 3, -tc, tc);
        q[-step] = h264_pixel(p0 + delta);
        q[0] = h264_pixel(q0 - delta);
    } else {
        q[-step] = (uint8_t)((2 * p1 + p0 + q1 + 2) >> 2);
        q[0] = (uint8_t)((2 * q1 + q0 + p1 + 2) >> 2);
    }
}

/* ---- strength (8.7.2.1) ---- */

static bool mv_differs(const int16_t *a, const int16_t *b, int limit_y)
{
    return abs(a[0] - b[0]) >= 4 || abs(a[1] - b[1]) >= limit_y;
}

/* Whether two 4x4 blocks are predicted from different pictures or with vectors a sample or more apart. */
static bool motion_differs(const H264Motion *a, int blk_a, const H264Motion *b, int blk_b, int limit_y)
{
    int ea = (blk_a >> 3) * 2 + ((blk_a & 3) >> 1), eb = (blk_b >> 3) * 2 + ((blk_b & 3) >> 1);
    int a0 = a->pic[0][ea], a1 = a->pic[1][ea], b0 = b->pic[0][eb], b1 = b->pic[1][eb];
    if (!((a0 == b0 && a1 == b1) || (a0 == b1 && a1 == b0)))
        return true;
    bool straight = mv_differs(a->mv[0][blk_a], b->mv[0][blk_b], limit_y)
                 || mv_differs(a->mv[1][blk_a], b->mv[1][blk_b], limit_y);
    bool crossed = mv_differs(a->mv[0][blk_a], b->mv[1][blk_b], limit_y)
                || mv_differs(a->mv[1][blk_a], b->mv[0][blk_b], limit_y);
    if (a0 == a1)
        return straight && crossed;
    return a0 == b0 ? straight : crossed;
}

typedef struct Side {
    const H264Mb *mb;
    const H264Motion *motion;
} Side;

static Side side(const H264Dec *d, int slot) { return (Side){ &d->mb[slot], &d->cur->motion[slot] }; }

/* Without the intra case. mixed: a field macroblock beside a frame macroblock. */
static int inter_strength(const Side *q, int blk_q, const Side *p, int blk_p, bool mixed)
{
    if (((q->mb->coded >> blk_q) | (p->mb->coded >> blk_p)) & 1)
        return 2;
    if (mixed)
        return 1;
    return motion_differs(q->motion, blk_q, p->motion, blk_p, q->mb->field ? 2 : 4);
}

/* ---- edges ---- */

typedef struct Target {
    const H264SliceInfo *slice;
    uint8_t *dst[3];
    int stride[3];
} Target;

static int chroma_qp(const H264SliceInfo *s, const H264Mb *m, int c)
{
    return h264_chroma_qp[h264_clip(m->qp + s->chroma_qp_offset[c - 1], 0, 51)];
}

/* A whole edge in all three planes. pos: 0, 4, 8 or 12 luma samples into the macroblock. */
static void filter_edge(const Target *t, const H264Mb *q, const H264Mb *p, bool upright, int pos, const int strength[4])
{
    if (!(strength[0] | strength[1] | strength[2] | strength[3]))
        return;
    Edge e = edge_for(t->slice, (q->qp + p->qp + 1) >> 1);
    if (e.alpha) {
        ptrdiff_t across = upright ? 1 : t->stride[0], along = upright ? t->stride[0] : 1;
        uint8_t *s = t->dst[0] + pos * across;
        for (int i = 0; i < 16; i++, s += along)
            if (strength[i >> 2])
                filter_luma(s, across, strength[i >> 2], &e);
    }
    if (pos & 4)
        return;
    for (int c = 1; c < 3; c++) {
        e = edge_for(t->slice, (chroma_qp(t->slice, q, c) + chroma_qp(t->slice, p, c) + 1) >> 1);
        if (!e.alpha)
            continue;
        ptrdiff_t across = upright ? 1 : t->stride[c], along = upright ? t->stride[c] : 1;
        uint8_t *s = t->dst[c] + pos / 2 * across;
        for (int i = 0; i < 8; i++, s += along)
            if (strength[i >> 1])
                filter_chroma(s, across, strength[i >> 1], &e);
    }
}

/* The left edge between a frame pair and a field pair: from row to row another macroblock is on the left. */
static void filter_mixed_left(const H264Dec *d, const Target *t, const Side *q, int left_pair, int row)
{
    int strength[16];
    const H264Mb *left[16];
    for (int y = 0; y < 16; y++) {
        int slot, ly;
        if (q->mb->field) {                 /* every second line of the frame pair */
            int line = 2 * y + (row & 1);
            slot = left_pair + (line >> 4) * d->sps.mb_w;
            ly = line & 15;
        } else {
            slot = left_pair + (y & 1) * d->sps.mb_w;
            ly = (y + (row & 1) * 16) >> 1;
        }
        Side p = side(d, slot);
        left[y] = p.mb;
        strength[y] = q->mb->kind != H264_MB_INTER || p.mb->kind != H264_MB_INTER
            ? 4 : inter_strength(q, (y >> 2) * 4, &p, (ly >> 2) * 4 + 3, true);
        Edge e = edge_for(t->slice, (q->mb->qp + p.mb->qp + 1) >> 1);
        filter_luma(t->dst[0] + y * t->stride[0], 1, strength[y], &e);
    }
    for (int c = 1; c < 3; c++) {
        for (int y = 0; y < 8; y++) {
            /* The luma row whose neighbour is the same macroblock as this chroma row's. */
            int ly = q->mb->field ? 2 * y : (y >> 1) * 4 + (y & 1);
            Edge e = edge_for(t->slice, (chroma_qp(t->slice, q->mb, c) + chroma_qp(t->slice, left[ly], c) + 1) >> 1);
            filter_chroma(t->dst[c] + y * t->stride[c], 1, strength[ly], &e);
        }
    }
}

/* The top edge of a frame macroblock under a field pair: each field of it against its own field above. */
static void filter_top_under_fields(const H264Dec *d, const Target *t, const Side *q, int above_pair)
{
    for (int parity = 0; parity < 2; parity++) {
        Side p = side(d, above_pair + parity * d->sps.mb_w);
        Target lines = *t;
        for (int c = 0; c < 3; c++) {
            lines.dst[c] += parity * t->stride[c];
            lines.stride[c] *= 2;
        }
        int strength[4];
        for (int x = 0; x < 4; x++)
            strength[x] = q->mb->kind != H264_MB_INTER || p.mb->kind != H264_MB_INTER
                ? 3 : inter_strength(q, x, &p, 12 + x, true);
        filter_edge(&lines, q->mb, p.mb, false, 0, strength);
    }
}

static void deblock_mb(H264Dec *d, int x, int row)
{
    int w = d->sps.mb_w, slot = row * w + x;
    Side q = side(d, slot);
    if (q.mb->slice < 0)
        return;
    const H264SliceInfo *slice = &d->slices[q.mb->slice];
    if (slice->disable_deblock == 1)
        return;
    bool mbaff = d->cur->mbaff, field = q.mb->field, intra = q.mb->kind != H264_MB_INTER;

    Target t;
    t.slice = slice;
    for (int c = 0; c < 3; c++) {
        int stride = d->cur->stride[c], size = c ? 8 : 16;
        t.dst[c] = d->cur->plane[c] + x * size
                 + (field ? (row & 1) * stride + (row >> 1) * 2 * size * stride : row * size * stride);
        t.stride[c] = field ? stride * 2 : stride;
    }

    for (int upright = 1; upright >= 0; upright--) {
        for (int e = 0; e < 4; e++) {
            Side p = q;
            bool mixed = false;
            if (e == 0) {                   /* the macroblock's own edge */
                int other;
                if (upright) {
                    if (x == 0)
                        continue;
                    other = slot - 1;
                    mixed = mbaff && d->mb[other].field != field;
                } else if (!mbaff) {
                    other = slot - (field ? 2 * w : w);
                } else if (!field && (row & 1)) {
                    other = slot - w;
                } else {
                    other = ((row & ~1) - 2) * w + x;   /* the pair above */
                    if (other >= 0) {
                        mixed = d->mb[other].field != field;
                        if (!d->mb[other].field)
                            other += w;                 /* its lower macroblock is the nearer one */
                        else if (field)
                            other += (row & 1) * w;
                    }
                }
                if (other < 0 || d->mb[other].slice < 0)
                    continue;
                if (slice->disable_deblock == 2 && d->mb[other].slice != q.mb->slice)
                    continue;
                if (mixed && upright) {
                    filter_mixed_left(d, &t, &q, (row & ~1) * w + x - 1, row);
                    continue;
                }
                if (mixed && !field) {
                    filter_top_under_fields(d, &t, &q, other);
                    continue;
                }
                p = side(d, other);
            }
            int strength[4];
            if (intra || p.mb->kind != H264_MB_INTER) {
                int s = e > 0 ? 3 : upright || !(field || p.mb->field) ? 4 : 3;
                for (int i = 0; i < 4; i++)
                    strength[i] = s;
            } else {
                for (int i = 0; i < 4; i++) {
                    int blk_q = upright ? i * 4 + e : e * 4 + i;
                    int blk_p = upright ? i * 4 + ((e + 3) & 3) : ((e + 3) & 3) * 4 + i;
                    strength[i] = inter_strength(&q, blk_q, &p, blk_p, mixed);
                }
            }
            filter_edge(&t, q.mb, p.mb, upright, e * 4, strength);
        }
    }
}

void h264_deblock_picture(H264Dec *d)
{
    bool wanted = false;
    for (int i = 0; i < d->num_slices; i++)
        wanted = wanted || d->slices[i].disable_deblock != 1;
    if (!wanted)
        return;
    int w = d->sps.mb_w, h = d->sps.mb_h;
    if (d->cur->mbaff) {
        for (int i = 0; i < w * h; i++)     /* pair by pair, the upper macroblock first */
            deblock_mb(d, (i >> 1) % w, (i >> 1) / w * 2 + (i & 1));
        return;
    }
    int first = d->structure == H264_BOTTOM, step = d->structure == H264_FRAME ? 1 : 2;
    for (int row = first; row < h; row += step)
        for (int x = 0; x < w; x++)
            deblock_mb(d, x, row);
}
