/* Slice data: which macroblocks there are, what is next to each, how each is predicted, and putting it
   together (clauses 6.4, 7.3.4, 7.3.5, 8.3 and 8.4.1). */
#define H264_PRIVATE
#include "h264.h"

#include <stdlib.h>
#include <string.h>

/* ---- neighbours (6.4.12) ---- */

static int usable(const H264Dec *d, int slot, bool in_picture)
{
    return in_picture && slot >= 0 && d->mb[slot].slice == d->slice_id ? slot : -1;
}

/* In a frame without field pairs, or in one field. */
static void find_neighbours_plain(H264Dec *d)
{
    int w = d->sps.mb_w, above = d->slot - (d->structure == H264_FRAME ? w : 2 * w);
    int left = usable(d, d->slot - 1, d->mb_x > 0);
    d->top_slot = usable(d, above, true);
    d->topright_slot = usable(d, above + 1, above >= 0 && d->mb_x < w - 1);
    d->left_slot[0] = usable(d, above - 1, d->mb_x > 0);
    d->left_row[0] = 15;
    for (int y = 0; y < 16; y++) {
        d->left_slot[y + 1] = left;
        d->left_row[y + 1] = (uint8_t)y;
    }
}

/* In an MBAFF frame (Table 6-4), where pairs of frame and of field macroblocks can be side by side. */
static void find_neighbours_mbaff(H264Dec *d)
{
    int w = d->sps.mb_w, lower = d->mb_y & 1, pair = d->slot - lower * w, above = pair - 2 * w;
    int a = usable(d, pair - 1, d->mb_x > 0);
    int b = usable(d, above, true);
    int c = usable(d, above + 1, above >= 0 && d->mb_x < w - 1);
    int e = usable(d, above - 1, d->mb_x > 0);
    int *corner = &d->left_slot[0];
    uint8_t *corner_row = &d->left_row[0];
    *corner_row = 15;

    if (!d->mb_field && lower) {            /* below its own other half */
        d->top_slot = d->slot - w;
        d->topright_slot = -1;
        *corner = a;
        if (a >= 0 && d->mb[a].field) {     /* line 15 of the pair is line 7 of its bottom field */
            *corner = a + w;
            *corner_row = 7;
        }
    } else {
        /* The nearest line above: of the lower macroblock, except that a top field continues a top field. */
        bool top_field = d->mb_field && !lower;
        d->top_slot = b < 0 ? -1 : top_field && d->mb[b].field ? b : b + w;
        d->topright_slot = c < 0 ? -1 : top_field && d->mb[c].field ? c : c + w;
        *corner = e < 0 ? -1 : top_field && d->mb[e].field ? e : e + w;
    }

    bool a_field = a >= 0 && d->mb[a].field;
    for (int y = 0; y < 16; y++) {
        int half, row;
        if (a_field == d->mb_field) {
            half = lower;
            row = y;
        } else if (a_field) {               /* a frame macroblock crosses both fields */
            half = y & 1;
            row = (y + 16 * lower) >> 1;
        } else {                            /* a field macroblock runs down the whole frame pair */
            half = (2 * y + lower) >> 4;
            row = (2 * y + lower) & 15;
        }
        d->left_slot[y + 1] = a < 0 ? -1 : a + half * w;
        d->left_row[y + 1] = (uint8_t)row;
    }
}

H264Near h264_near_left(const H264Dec *d, int blk)
{
    if (blk & 3)
        return (H264Near){ d->cur_mb, d->slot, blk - 1 };
    int slot = d->left_slot[blk + 1];       /* blk is 4 * row, which is also its first line */
    if (slot < 0)
        return (H264Near){ NULL, -1, 0 };
    return (H264Near){ &d->mb[slot], slot, (d->left_row[blk + 1] >> 2) * 4 + 3 };
}

H264Near h264_near_top(const H264Dec *d, int blk)
{
    if (blk >= 4)
        return (H264Near){ d->cur_mb, d->slot, blk - 4 };
    if (d->top_slot < 0)
        return (H264Near){ NULL, -1, 0 };
    return (H264Near){ &d->mb[d->top_slot], d->top_slot, 12 + blk };
}

/* ---- where a macroblock is ---- */

static void go_to(H264Dec *d, int addr)
{
    int w = d->sps.mb_w;
    if (d->cur->mbaff) {
        d->mb_x = (addr >> 1) % w;
        d->mb_y = (addr >> 1) / w * 2 + (addr & 1);
    } else if (d->structure == H264_FRAME) {
        d->mb_x = addr % w;
        d->mb_y = addr / w;
    } else {
        d->mb_x = addr % w;
        d->mb_y = addr / w * 2 + (d->structure == H264_BOTTOM);
    }
    d->slot = d->mb_y * w + d->mb_x;
}

/* Starts the macroblock at the current place as an empty one of the given kind of lines. */
static void begin_mb(H264Dec *d, bool field)
{
    d->mb_field = field;
    if (d->cur->mbaff)
        find_neighbours_mbaff(d);
    else
        find_neighbours_plain(d);

    d->cur_mb = &d->mb[d->slot];
    memset(d->cur_mb, 0, sizeof *d->cur_mb);
    d->cur_mb->slice = d->slice_id;
    d->cur_mb->field = field;
    d->cur_mb->qp = (int8_t)d->qp;

    H264Motion *m = d->cur_motion = &d->cur->motion[d->slot];
    memset(m->mv, 0, sizeof m->mv);
    memset(m->ref, -1, sizeof m->ref);
    memset(m->pic, -1, sizeof m->pic);
    m->field = field;

    for (int c = 0; c < 3; c++) {
        int size = c ? 8 : 16, stride = d->cur->stride[c];
        int line = field ? (d->mb_y >> 1) * 2 * size + (d->mb_y & 1) : d->mb_y * size;
        d->dst[c] = d->cur->plane[c] + line * stride + d->mb_x * size;
        d->dst_stride[c] = field ? 2 * stride : stride;
    }
}

/* ---- motion vector prediction (8.4.1) ---- */

typedef struct Neighbour {
    int ref;                    /* -1: does not use this list, -2: not available */
    int mv[2];
} Neighbour;

static H264Ref ref_of(const H264Dec *d, int list, int idx)
{
    return d->cur->mbaff && d->mb_field ? d->field_list[d->mb_y & 1][list][idx] : d->list[list][idx];
}

static int ref_count(const H264Dec *d, int list)
{
    return d->sh.num_ref_idx[list] << (d->cur->mbaff && d->mb_field);
}

/* What a block next to the current one uses, in the current macroblock's terms: beside a macroblock of the
   other kind, vertical distances and reference numbers count fields instead of frames or the reverse. */
static Neighbour motion_at(const H264Dec *d, int list, int slot, int blk)
{
    Neighbour n = { -2, { 0, 0 } };
    if (slot < 0)
        return n;
    const H264Motion *m = &d->cur->motion[slot];
    n.ref = m->ref[list][(blk >> 3) * 2 + ((blk & 3) >> 1)];
    if (n.ref < 0) {
        n.ref = -1;
        return n;
    }
    n.mv[0] = m->mv[list][blk][0];
    n.mv[1] = m->mv[list][blk][1];
    if (m->field != d->mb_field) {
        if (d->mb_field) {
            n.ref *= 2;
            n.mv[1] /= 2;
        } else {
            n.ref >>= 1;
            n.mv[1] *= 2;
        }
    }
    return n;
}

/* The blocks to the left (a), above (b) and above to the right (c) of the partition that starts at block
   blk and is width blocks wide. Where c is missing the one above to the left stands in. */
static void motion_around(const H264Dec *d, int list, int blk, int width, Neighbour *a, Neighbour *b, Neighbour *c)
{
    int x = blk & 3, y = blk >> 2;
    H264Near left = h264_near_left(d, blk), top = h264_near_top(d, blk);
    *a = motion_at(d, list, left.slot, left.blk);
    *b = motion_at(d, list, top.slot, top.blk);

    int right = x + width;
    if (y == 0)
        *c = right < 4 ? motion_at(d, list, d->top_slot, 12 + right) : motion_at(d, list, d->topright_slot, 12);
    else if (right < 4 && h264_blk_raster[blk - 4 + width] < h264_blk_raster[blk])
        *c = motion_at(d, list, d->slot, blk - 4 + width);
    else
        c->ref = -2;
    if (c->ref != -2)
        return;
    if (x > 0)
        *c = y > 0 ? motion_at(d, list, d->slot, blk - 5) : motion_at(d, list, d->top_slot, 11 + x);
    else
        *c = motion_at(d, list, d->left_slot[4 * y], (d->left_row[4 * y] >> 2) * 4 + 3);
}

static void median_mv(const Neighbour *a, const Neighbour *b, const Neighbour *c, int ref, int mv[2])
{
    const Neighbour *only = NULL;
    if (b->ref == -2 && c->ref == -2 && a->ref != -2) {
        only = a;
    } else {
        int same = (a->ref == ref) + (b->ref == ref) + (c->ref == ref);
        if (same == 1)
            only = a->ref == ref ? a : b->ref == ref ? b : c;
    }
    for (int i = 0; i < 2; i++)
        mv[i] = only ? only->mv[i] : h264_median(a->mv[i], b->mv[i], c->mv[i]);
}

enum { PART_16x16, PART_16x8, PART_8x16, PART_8x8 };

static void predict_mv(const H264Dec *d, int list, int blk, int width, int ref, int shape, int mv[2])
{
    Neighbour a, b, c;
    motion_around(d, list, blk, width, &a, &b, &c);
    const Neighbour *n = NULL;
    if (shape == PART_16x8)
        n = blk == 0 ? &b : &a;
    else if (shape == PART_8x16)
        n = blk == 0 ? &a : &c;
    if (n && n->ref == ref) {
        mv[0] = n->mv[0];
        mv[1] = n->mv[1];
        return;
    }
    median_mv(&a, &b, &c, ref, mv);
}

static void set_ref(H264Dec *d, int list, int b8, int ref)
{
    d->cur_motion->ref[list][b8] = (int8_t)ref;
    d->cur_motion->pic[list][b8] = (int16_t)(ref < 0 ? -1 : h264_ref_id(ref_of(d, list, ref)));
}

static void set_mv(H264Dec *d, int list, int blk, int width, int height, const int mv[2])
{
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int16_t *to = d->cur_motion->mv[list][blk + y * 4 + x];
            to[0] = (int16_t)mv[0];
            to[1] = (int16_t)mv[1];
        }
    }
}

/* 8.4.1.1 */
static void p_skip_motion(H264Dec *d)
{
    Neighbour a, b, c;
    int mv[2] = { 0, 0 };
    motion_around(d, 0, 0, 4, &a, &b, &c);
    bool still = a.ref == -2 || b.ref == -2
              || (a.ref == 0 && a.mv[0] == 0 && a.mv[1] == 0) || (b.ref == 0 && b.mv[0] == 0 && b.mv[1] == 0);
    if (!still)
        median_mv(&a, &b, &c, 0, mv);
    for (int i = 0; i < 4; i++)
        set_ref(d, 0, i, 0);
    set_mv(d, 0, 0, 4, 4, mv);
}

/* ---- direct prediction (8.4.1.2) ---- */

/* What the block at the same place in the first picture of list 1 did. */
typedef struct Colocated {
    int  ref;                   /* -1: intra */
    int  pic;                   /* H264Motion.pic */
    int  mv[2];
    bool field;                 /* a field macroblock */
} Colocated;

static Colocated colocated(const H264Dec *d, int bx, int by)
{
    H264Ref col = ref_of(d, 1, 0);
    const H264Motion *motion = col.pic->motion;
    int w = d->sps.mb_w, upper = (d->mb_y & ~1) * w + d->mb_x, slot = d->slot;
    if (d->mb_field) {
        int parity = col.pic->mbaff ? d->mb_y & 1 : col.structure == H264_BOTTOM;
        slot = upper + parity * w;
        if (!motion[slot].field) {          /* a frame pair: this field macroblock covers both */
            slot = upper + (by >> 1) * w;
            by = (2 * by) & 3;
        }
    } else if (motion[slot].field) {        /* the half of the nearer field's macroblock */
        slot = upper + d->col_parity * w;
        by = 2 * (d->mb_y & 1) + (by >> 1);
    }
    const H264Motion *m = &motion[slot];
    int b8 = (by >> 1) * 2 + (bx >> 1), list = m->ref[0][b8] >= 0 ? 0 : 1;
    Colocated c = { m->ref[list][b8], m->pic[list][b8], { 0, 0 }, m->field };
    if (c.ref >= 0) {
        c.mv[0] = m->mv[list][by * 4 + bx][0];
        c.mv[1] = m->mv[list][by * 4 + bx][1];
    }
    return c;
}

/* The 4x4 block whose co-located one stands for block k of an 8x8 block: with direct_8x8_inference the one
   in the corner of the macroblock. */
static void direct_block(const H264Dec *d, int b8, int k, int *bx, int *by)
{
    if (d->sps.direct_8x8_inference) {
        *bx = (b8 & 1) * 3;
        *by = (b8 >> 1) * 3;
    } else {
        *bx = (b8 & 1) * 2 + (k & 1);
        *by = (b8 >> 1) * 2 + (k >> 1);
    }
}

static int min_positive(int a, int b) { return a >= 0 && b >= 0 ? (a < b ? a : b) : (a > b ? a : b); }

/* parts: which 8x8 blocks are direct. */
static void direct_spatial(H264Dec *d, int parts)
{
    int ref[2], mv[2][2] = { { 0, 0 }, { 0, 0 } };
    for (int l = 0; l < 2; l++) {
        Neighbour a, b, c;
        motion_around(d, l, 0, 4, &a, &b, &c);
        ref[l] = min_positive(a.ref, min_positive(b.ref, c.ref));
        if (ref[l] >= 0)
            median_mv(&a, &b, &c, ref[l], mv[l]);
        else
            ref[l] = -1;
    }
    bool none = ref[0] < 0 && ref[1] < 0;
    if (none)
        ref[0] = ref[1] = 0;
    H264Ref col_ref = ref_of(d, 1, 0);
    bool col_short = !(col_ref.pic->ref_long & col_ref.structure);
    static const int zero[2] = { 0, 0 };

    for (int b8 = 0; b8 < 4; b8++) {
        if (!((parts >> b8) & 1))
            continue;
        set_ref(d, 0, b8, ref[0]);
        set_ref(d, 1, b8, ref[1]);
        if (none)
            continue;                       /* the vectors are zero already */
        for (int k = 0; k < 4; k++) {
            int bx, by, blk = (b8 >> 1) * 8 + (b8 & 1) * 2 + (k >> 1) * 4 + (k & 1);
            direct_block(d, b8, k, &bx, &by);
            bool still = false;             /* what stood still there stays where it is */
            if (col_short && (ref[0] == 0 || ref[1] == 0)) {
                Colocated c = colocated(d, bx, by);
                still = c.ref == 0 && abs(c.mv[0]) <= 1 && abs(c.mv[1]) <= 1;
            }
            for (int l = 0; l < 2; l++) {
                if (ref[l] >= 0)
                    set_mv(d, l, blk, 1, 1, ref[l] == 0 && still ? zero : mv[l]);
            }
        }
    }
}

/* The index in list 0 of the picture the co-located block used, or of its field or frame. */
static int find_col_ref(const H264Dec *d, const Colocated *c)
{
    if (c->ref < 0)
        return 0;
    int id = c->pic;
    if (!d->mb_field)
        id |= H264_FRAME;
    else if (!c->field)
        id = (id & ~3) | (d->mb_y & 1 ? H264_BOTTOM : H264_TOP);
    int n = ref_count(d, 0);
    for (int i = 0; i < n; i++) {
        if (h264_ref_id(ref_of(d, 0, i)) == id)
            return i;
    }
    return 0;                               /* only in a damaged stream */
}

static void direct_temporal(H264Dec *d, int parts)
{
    H264Ref ref1 = ref_of(d, 1, 0);
    int32_t poc = h264_mb_poc(d);
    for (int b8 = 0; b8 < 4; b8++) {
        if (!((parts >> b8) & 1))
            continue;
        for (int k = 0; k < 4; k++) {
            int bx, by, scale, blk = (b8 >> 1) * 8 + (b8 & 1) * 2 + (k >> 1) * 4 + (k & 1);
            direct_block(d, b8, k, &bx, &by);
            Colocated c = colocated(d, bx, by);
            int idx = find_col_ref(d, &c);
            if (k == 0) {
                set_ref(d, 0, b8, idx);
                set_ref(d, 1, b8, 0);
            }
            if (c.field && !d->mb_field)
                c.mv[1] *= 2;
            else if (!c.field && d->mb_field)
                c.mv[1] /= 2;
            int mv0[2] = { c.mv[0], c.mv[1] }, mv1[2] = { 0, 0 };
            if (h264_time_scale(poc, ref_of(d, 0, idx), ref1, &scale)) {
                for (int i = 0; i < 2; i++) {
                    mv0[i] = (scale * c.mv[i] + 128) >> 8;
                    mv1[i] = mv0[i] - c.mv[i];
                }
            }
            set_mv(d, 0, blk, 1, 1, mv0);
            set_mv(d, 1, blk, 1, 1, mv1);
        }
    }
}

static void direct_motion(H264Dec *d, int parts)
{
    if (ref_of(d, 1, 0).pic->broken)
        d->cur->broken = true;
    if (d->sh.direct_spatial)
        direct_spatial(d, parts);
    else
        direct_temporal(d, parts);
}

/* ---- syntax elements that come in either code ---- */

static int read_ref_idx(H264Dec *d, int list, int blk)
{
    int count = ref_count(d, list), ref;
    if (count == 1)
        return 0;
    if (d->pps.cabac)
        ref = h264_cabac_ref_idx(d, list, blk);
    else if (count == 2)
        ref = !h264_u(&d->bits, 1);
    else {
        uint32_t v = h264_ue(&d->bits);
        ref = v < 32 ? (int)v : -1;
    }
    return ref < count ? ref : -1;
}

/* Reads the difference, adds the prediction and stores the vector for the whole partition. */
static int read_mv(H264Dec *d, int list, int blk, int width, int height, int shape)
{
    int ref = d->cur_motion->ref[list][(blk >> 3) * 2 + ((blk & 3) >> 1)], mv[2], diff[2];
    for (int i = 0; i < 2; i++) {
        diff[i] = d->pps.cabac ? h264_cabac_mvd(d, list, blk, i) : h264_se(&d->bits);
        if (diff[i] < -32768 || diff[i] > 32767)
            return H264_ERR_DATA;
    }
    predict_mv(d, list, blk, width, ref, shape, mv);
    mv[0] += diff[0];
    mv[1] += diff[1];
    set_mv(d, list, blk, width, height, mv);
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            d->cur_mb->mvd[list][blk + y * 4 + x][0] = (int16_t)diff[0];
            d->cur_mb->mvd[list][blk + y * 4 + x][1] = (int16_t)diff[1];
        }
    }
    return 0;
}

/* ---- inter macroblocks ---- */

/* Which lists a partition uses: bit 0 list 0, bit 1 list 1. */
enum { L0 = 1, L1 = 2, BI = 3 };

/* Table 7-14, types 1 to 21 */
static const uint8_t b_types[21][3] = {
    { PART_16x16, L0, 0 }, { PART_16x16, L1, 0 }, { PART_16x16, BI, 0 },
    { PART_16x8, L0, L0 }, { PART_8x16, L0, L0 }, { PART_16x8, L1, L1 }, { PART_8x16, L1, L1 },
    { PART_16x8, L0, L1 }, { PART_8x16, L0, L1 }, { PART_16x8, L1, L0 }, { PART_8x16, L1, L0 },
    { PART_16x8, L0, BI }, { PART_8x16, L0, BI }, { PART_16x8, L1, BI }, { PART_8x16, L1, BI },
    { PART_16x8, BI, L0 }, { PART_8x16, BI, L0 }, { PART_16x8, BI, L1 }, { PART_8x16, BI, L1 },
    { PART_16x8, BI, BI }, { PART_8x16, BI, BI },
};

/* Tables 7-17 and 7-18: lists, width and height in 4x4 blocks. Lists 0 is direct. */
static const uint8_t p_sub_types[4][3] = { { L0, 2, 2 }, { L0, 2, 1 }, { L0, 1, 2 }, { L0, 1, 1 } };
static const uint8_t b_sub_types[13][3] = {
    { 0, 1, 1 }, { L0, 2, 2 }, { L1, 2, 2 }, { BI, 2, 2 }, { L0, 2, 1 }, { L0, 1, 2 }, { L1, 2, 1 },
    { L1, 1, 2 }, { BI, 2, 1 }, { BI, 1, 2 }, { L0, 1, 1 }, { L1, 1, 1 }, { BI, 1, 1 },
};

static int read_partitions(H264Dec *d, int shape, const uint8_t lists[2])
{
    int parts = shape == PART_16x16 ? 1 : 2;
    int width = shape == PART_8x16 ? 2 : 4, height = shape == PART_16x8 ? 2 : 4;
    int step = shape == PART_16x8 ? 8 : 2;
    for (int l = 0; l < 2; l++) {
        for (int p = 0; p < parts; p++) {
            if (!((lists[p] >> l) & 1))
                continue;
            int ref = read_ref_idx(d, l, p * step);
            if (ref < 0)
                return H264_ERR_DATA;
            for (int i = 0; i < 4; i++) {
                if (shape == PART_16x16 || (shape == PART_16x8 ? i >> 1 : i & 1) == p) {
                    set_ref(d, l, i, ref);
                    d->cur_mb->ref_coded[l][i] = (int8_t)ref;
                }
            }
        }
    }
    for (int l = 0; l < 2; l++) {
        for (int p = 0; p < parts; p++) {
            if (((lists[p] >> l) & 1) && read_mv(d, l, p * step, width, height, shape))
                return H264_ERR_DATA;
        }
    }
    return 0;
}

static int read_sub_macroblocks(H264Dec *d, bool all_ref0)
{
    const uint8_t *sub[4];
    int direct = 0;
    bool b_slice = d->sh.type == H264_SLICE_B;
    for (int i = 0; i < 4; i++) {
        uint32_t type = d->pps.cabac ? (uint32_t)h264_cabac_sub_mb_type(d) : h264_ue(&d->bits);
        if (type >= (b_slice ? 13 : 4))
            return H264_ERR_DATA;
        sub[i] = b_slice ? b_sub_types[type] : p_sub_types[type];
        if (sub[i][0] == 0)
            direct |= 1 << i;
    }
    if (direct)
        direct_motion(d, direct);
    for (int l = 0; l < 2; l++) {
        for (int i = 0; i < 4; i++) {
            if (!((sub[i][0] >> l) & 1))
                continue;
            int ref = all_ref0 ? 0 : read_ref_idx(d, l, (i >> 1) * 8 + (i & 1) * 2);
            if (ref < 0)
                return H264_ERR_DATA;
            set_ref(d, l, i, ref);
            d->cur_mb->ref_coded[l][i] = (int8_t)ref;
        }
    }
    for (int l = 0; l < 2; l++) {
        for (int i = 0; i < 4; i++) {
            if (!((sub[i][0] >> l) & 1))
                continue;
            int width = sub[i][1], height = sub[i][2];
            for (int y = 0; y < 2; y += height) {
                for (int x = 0; x < 2; x += width) {
                    int blk = (i >> 1) * 8 + (i & 1) * 2 + y * 4 + x;
                    if (read_mv(d, l, blk, width, height, PART_8x8))
                        return H264_ERR_DATA;
                }
            }
        }
    }
    return 0;
}

/* ---- intra macroblocks ---- */

/* Which samples around the macroblock intra prediction may use. */
typedef struct Around {
    bool left[2];               /* beside the upper and the lower half */
    bool top, topright, topleft;
} Around;

static bool intra_usable(const H264Dec *d, int slot)
{
    return slot >= 0 && (!d->pps.constrained_intra_pred || d->mb[slot].kind != H264_MB_INTER);
}

static Around look_around(const H264Dec *d)
{
    Around a;
    for (int i = 0; i < 2; i++) {
        /* Beside a field pair, lines next to each other belong to its two macroblocks in turn. */
        a.left[i] = intra_usable(d, d->left_slot[8 * i + 1]) && intra_usable(d, d->left_slot[8 * i + 2]);
    }
    a.top = intra_usable(d, d->top_slot);
    a.topright = intra_usable(d, d->topright_slot);
    a.topleft = intra_usable(d, d->left_slot[0]);
    return a;
}

/* 8.3.1.1: the mode of a neighbouring block, -1 when it forces DC. */
static int near_intra_mode(const H264Dec *d, H264Near n)
{
    if (!n.mb || (n.mb->kind == H264_MB_INTER && d->pps.constrained_intra_pred))
        return -1;
    return n.mb->kind == H264_MB_I4x4 ? n.mb->intra4x4[n.blk] : 2;
}

static int read_intra4x4_modes(H264Dec *d)
{
    for (int i = 0; i < 16; i++) {
        int blk = h264_blk_raster[i], rem = -1;
        if (d->pps.cabac)
            rem = h264_cabac_intra4x4_mode(d);
        else if (!h264_u(&d->bits, 1))
            rem = (int)h264_u(&d->bits, 3);
        int a = near_intra_mode(d, h264_near_left(d, blk)), b = near_intra_mode(d, h264_near_top(d, blk));
        int mode = a < 0 || b < 0 ? 2 : a < b ? a : b;
        if (rem >= 0)
            mode = rem + (rem >= mode);
        d->cur_mb->intra4x4[blk] = (int8_t)mode;
    }
    return d->bits.over ? H264_ERR_DATA : 0;
}

static int read_pcm(H264Dec *d)
{
    H264Bits *b = &d->bits;
    b->pos = (b->pos + 7) & ~(size_t)7;
    if (b->pos > b->end || b->end - b->pos < 384 * 8) {
        b->over = true;
        return H264_ERR_DATA;
    }
    const uint8_t *from = b->data + (b->pos >> 3);
    for (int c = 0; c < 3; c++) {
        int size = c ? 8 : 16;
        for (int y = 0; y < size; y++, from += size)
            memcpy(d->dst[c] + y * d->dst_stride[c], from, (size_t)size);
    }
    b->pos += 384 * 8;

    H264Mb *m = d->cur_mb;
    m->kind = H264_MB_PCM;
    m->qp = 0;
    m->cbp = 0x2f;
    m->coded = 0x7ffffff;
    memset(m->total, 16, sizeof m->total);
    d->last_dqp = 0;
    return d->pps.cabac ? h264_cabac_start(d) : 0;
}

/* ---- putting it together ---- */

static int chroma_qp(const H264Dec *d, int c)
{
    return h264_chroma_qp[h264_clip(d->qp + d->pps.chroma_qp_offset[c - 1], 0, 51)];
}

static bool predict_and_add_intra4x4(H264Dec *d, const Around *a)
{
    int stride = d->dst_stride[0];
    for (int i = 0; i < 16; i++) {
        int blk = h264_blk_raster[i], x = blk & 3, y = blk >> 2;
        uint8_t *dst = d->dst[0] + y * 4 * stride + x * 4;
        bool left = x > 0 || a->left[y >> 1];
        bool top = y > 0 || a->top;
        bool topright = y == 0 ? (x < 3 ? a->top : a->topright) : x < 3 && h264_blk_raster[blk - 3] < i;
        bool topleft = x > 0 ? top : y > 0 ? a->left[(4 * y - 1) >> 3] : a->topleft;
        if (!h264_intra4x4(dst, stride, d->cur_mb->intra4x4[blk], left, top, topright, topleft))
            return false;
        if ((d->coef_blocks >> blk) & 1)
            h264_add_4x4(dst, stride, d->coef[blk], d->qp, false);
    }
    return true;
}

static void add_luma(H264Dec *d)
{
    bool dc = d->cur_mb->kind == H264_MB_I16x16;
    if (dc && ((d->cur_mb->coded >> H264_CODED_LUMA_DC) & 1))
        h264_luma_dc(d->luma_dc, d->qp, d->coef);
    for (int blk = 0; blk < 16; blk++) {
        if (((d->coef_blocks >> blk) & 1) || (dc && d->coef[blk][0]))
            h264_add_4x4(d->dst[0] + (blk >> 2) * 4 * d->dst_stride[0] + (blk & 3) * 4, d->dst_stride[0],
                         d->coef[blk], d->qp, dc);
    }
}

static void add_chroma(H264Dec *d)
{
    for (int c = 1; c < 3; c++) {
        int first = 16 + 4 * (c - 1), qp = chroma_qp(d, c);
        if ((d->cur_mb->coded >> (H264_CODED_CB_DC + c - 1)) & 1)
            h264_chroma_dc(d->chroma_dc[c - 1], qp, &d->coef[first]);
        for (int i = 0; i < 4; i++) {
            if (((d->coef_blocks >> (first + i)) & 1) || d->coef[first + i][0])
                h264_add_4x4(d->dst[c] + (i >> 1) * 4 * d->dst_stride[c] + (i & 1) * 4, d->dst_stride[c],
                             d->coef[first + i], qp, true);
        }
    }
}

/* mb_qp_delta and the coefficients. */
static int read_residual(H264Dec *d)
{
    d->coef_blocks = 0;
    if (d->cur_mb->cbp == 0 && d->cur_mb->kind != H264_MB_I16x16) {
        d->last_dqp = 0;
        return 0;
    }
    int delta = d->pps.cabac ? h264_cabac_qp_delta(d) : h264_se(&d->bits);
    if (delta < -26 || delta > 25 || d->bits.over)
        return H264_ERR_DATA;
    d->last_dqp = delta;
    d->qp = (d->qp + delta + 52) % 52;
    d->cur_mb->qp = (int8_t)d->qp;
    return d->pps.cabac ? h264_cabac_residual(d) : h264_cavlc_residual(d);
}

static int read_cbp(H264Dec *d, bool intra)
{
    if (d->pps.cabac)
        return h264_cabac_cbp(d);
    uint32_t code = h264_ue(&d->bits);
    return code < 48 ? h264_cbp_code[intra ? 0 : 1][code] : -1;
}

/* type: 0 to 25 as in Table 7-11 */
static int intra_mb(H264Dec *d, int type)
{
    H264Mb *m = d->cur_mb;
    if (type == 25)
        return read_pcm(d);
    m->kind = type == 0 ? H264_MB_I4x4 : H264_MB_I16x16;
    if (type == 0 && read_intra4x4_modes(d))
        return H264_ERR_DATA;
    uint32_t chroma_mode = d->pps.cabac ? (uint32_t)h264_cabac_chroma_mode(d) : h264_ue(&d->bits);
    if (chroma_mode > 3)
        return H264_ERR_DATA;
    m->chroma_mode = (uint8_t)chroma_mode;
    int cbp = type == 0 ? read_cbp(d, true) : (type >= 13 ? 15 : 0) | ((type - 1) / 4 % 3) << 4;
    if (cbp < 0)
        return H264_ERR_DATA;
    m->cbp = (uint8_t)cbp;
    int err = read_residual(d);
    if (err)
        return err;

    Around a = look_around(d);
    if (type == 0) {
        if (!predict_and_add_intra4x4(d, &a))
            return H264_ERR_DATA;
    } else {
        if (!h264_intra16x16(d->dst[0], d->dst_stride[0], (type - 1) & 3, a.left[0] && a.left[1], a.top, a.topleft))
            return H264_ERR_DATA;
        add_luma(d);
    }
    for (int c = 1; c < 3; c++) {
        if (!h264_intra_chroma(d->dst[c], d->dst_stride[c], (int)chroma_mode, a.left, a.top, a.topleft))
            return H264_ERR_DATA;
    }
    add_chroma(d);
    return 0;
}

static int inter_mb(H264Dec *d, int type)
{
    static const uint8_t p_lists[2] = { L0, L0 };
    H264Mb *m = d->cur_mb;
    int err = 0;
    if (d->sh.type == H264_SLICE_P) {
        if (type >= 3)
            err = read_sub_macroblocks(d, type == 4);
        else
            err = read_partitions(d, type == 0 ? PART_16x16 : type == 1 ? PART_16x8 : PART_8x16, p_lists);
    } else if (type == 0) {
        m->direct = true;
        direct_motion(d, 15);
    } else if (type == 22) {
        err = read_sub_macroblocks(d, false);
    } else {
        err = read_partitions(d, b_types[type - 1][0], &b_types[type - 1][1]);
    }
    if (err)
        return err;
    int cbp = read_cbp(d, false);
    if (cbp < 0)
        return H264_ERR_DATA;
    m->cbp = (uint8_t)cbp;
    err = read_residual(d);
    if (err)
        return err;
    h264_predict_inter(d);
    add_luma(d);
    add_chroma(d);
    return 0;
}

static int coded_mb(H264Dec *d)
{
    uint32_t type = d->pps.cabac ? (uint32_t)h264_cabac_mb_type(d) : h264_ue(&d->bits);
    uint32_t inter_types = d->sh.type == H264_SLICE_I ? 0 : d->sh.type == H264_SLICE_P ? 5 : 23;
    if (type > inter_types + 25 || d->bits.over)
        return H264_ERR_DATA;
    int err = type < inter_types ? inter_mb(d, (int)type) : intra_mb(d, (int)(type - inter_types));
    if (err)
        return err;
    return d->bits.over ? H264_ERR_DATA : 0;
}

static void skipped_mb(H264Dec *d)
{
    d->cur_mb->skip = true;
    d->last_dqp = 0;
    if (d->sh.type == H264_SLICE_P) {
        p_skip_motion(d);
    } else {
        d->cur_mb->direct = true;
        direct_motion(d, 15);
    }
    h264_predict_inter(d);
}

/* ---- slice data (7.3.4) ---- */

/* What kind of pair a pair is that does not say: like the one to the left, else the one above. */
static bool inferred_pair_field(const H264Dec *d)
{
    int w = d->sps.mb_w, pair = (d->mb_y & ~1) * w + d->mb_x;
    int near = usable(d, pair - 1, d->mb_x > 0);
    if (near < 0)
        near = usable(d, pair - 2 * w, true);
    return near >= 0 && d->mb[near].field;
}

static bool read_field_flag(H264Dec *d)
{
    return d->pps.cabac ? h264_cabac_field_flag(d) : h264_u(&d->bits, 1);
}

int h264_decode_slice_data(H264Dec *d)
{
    bool mbaff = d->cur->mbaff, cabac = d->pps.cabac;
    int count = d->mb_count >> (d->structure != H264_FRAME);
    if (d->sh.first_mb >= (uint32_t)(count >> mbaff))
        return H264_ERR_DATA;
    int addr = (int)d->sh.first_mb << mbaff;

    d->qp = d->sh.qp;
    d->last_dqp = 0;
    d->skip_run = -1;
    d->coef_blocks = 0;
    memset(d->coef, 0, sizeof d->coef);
    memset(d->luma_dc, 0, sizeof d->luma_dc);
    memset(d->chroma_dc, 0, sizeof d->chroma_dc);
    if (cabac && h264_cabac_slice_start(d))
        return H264_ERR_DATA;

    bool pair_field = d->structure != H264_FRAME;       /* for a whole field picture it never changes */
    bool top_skipped = false, lower_skipped = false;
    for (;; addr++) {
        if (addr >= count)
            return H264_ERR_DATA;
        go_to(d, addr);
        if (d->mb[d->slot].slice >= 0)
            return H264_ERR_DATA;                       /* decoded by an earlier slice */
        bool lower = mbaff && (addr & 1), upper = mbaff && !lower;
        if (upper)
            pair_field = inferred_pair_field(d);
        begin_mb(d, pair_field);

        bool skipped = false;
        if (d->sh.type != H264_SLICE_I && cabac) {
            skipped = lower && top_skipped ? lower_skipped : h264_cabac_skip_flag(d);
            if (skipped && upper) {
                /* Whether the pair is a field pair comes with its lower macroblock if that is coded. The
                   skipped upper one needs to know now. */
                d->cur_mb->skip = true;
                go_to(d, addr + 1);
                if (d->mb[d->slot].slice >= 0) {
                    d->cur_mb->slice = -1;
                    return H264_ERR_DATA;
                }
                find_neighbours_mbaff(d);
                lower_skipped = h264_cabac_skip_flag(d);
                if (!lower_skipped)
                    pair_field = read_field_flag(d);
                go_to(d, addr);
                begin_mb(d, pair_field);
            }
        } else if (d->sh.type != H264_SLICE_I) {
            if (d->skip_run < 0) {
                uint32_t run = h264_ue(&d->bits);
                if (run > (uint32_t)(count - addr) || d->bits.over) {
                    d->cur_mb->slice = -1;
                    return H264_ERR_DATA;
                }
                d->skip_run = (int)run;
            }
            skipped = d->skip_run > 0;
            d->skip_run--;                              /* -1 after the coded one that ends a run */
            if (skipped && upper && d->skip_run == 0 && h264_more_data(&d->bits)) {
                pair_field = read_field_flag(d);
                begin_mb(d, pair_field);
            }
        }

        int err = 0;
        if (skipped) {
            skipped_mb(d);
        } else {
            if (upper) {
                pair_field = read_field_flag(d);
                begin_mb(d, pair_field);
            }
            err = coded_mb(d);
        }
        if (err || d->bits.over) {
            d->cur_mb->slice = -1;
            return H264_ERR_DATA;
        }
        d->mbs_decoded++;

        if (upper)
            top_skipped = skipped;
        if (cabac) {
            if (!upper && h264_cabac_terminate(d))
                return d->bits.over ? H264_ERR_DATA : 0;
        } else if (d->skip_run <= 0 && !h264_more_data(&d->bits)) {
            return d->bits.pos == d->bits.stop && !upper ? 0 : H264_ERR_DATA;
        }
    }
}
