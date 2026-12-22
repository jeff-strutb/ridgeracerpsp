/* CABAC: the arithmetic decoder and the syntax elements coded with it (clause 9.3). */
#define H264_PRIVATE
#include "h264.h"

/* ---- the arithmetic decoder ---- */

int h264_cabac_start(H264Dec *d)
{
    H264Cabac *c = &d->cabac;
    d->bits.pos = (d->bits.pos + 7) & ~(size_t)7;       /* cabac_alignment_one_bit */
    if (d->bits.pos > d->bits.end)
        return H264_ERR_DATA;
    c->range = 510;
    c->offset = h264_u(&d->bits, 9);
    return d->bits.over ? H264_ERR_DATA : 0;
}

static void init_contexts(H264Dec *d)
{
    const int8_t (*init)[2] = h264_cabac_init[d->sh.type == H264_SLICE_I ? 0 : 1 + d->sh.cabac_init_idc];
    for (int i = 0; i < H264_CTX_COUNT; i++) {
        int pre = h264_clip(((init[i][0] * d->sh.qp) >> 4) + init[i][1], 1, 126);
        d->cabac.state[i] = (uint8_t)(pre <= 63 ? (63 - pre) * 2 : (pre - 64) * 2 + 1);
    }
}

int h264_cabac_slice_start(H264Dec *d)
{
    init_contexts(d);
    return h264_cabac_start(d);
}

static inline void renorm(H264Dec *d)
{
    H264Cabac *c = &d->cabac;
    unsigned n = 0;
    while (c->range << n < 256)
        n++;
    if (n) {
        c->range <<= n;
        c->offset = (c->offset << n) | h264_u(&d->bits, n);
    }
}

bool h264_cabac_bit(H264Dec *d, int ctx)
{
    H264Cabac *c = &d->cabac;
    unsigned s = c->state[ctx], state = s >> 1;
    bool bit = s & 1;
    uint32_t lps = h264_cabac_range[state][(c->range >> 6) & 3];
    c->range -= lps;
    if (c->offset >= c->range) {
        c->offset -= c->range;
        c->range = lps;
        c->state[ctx] = (uint8_t)(h264_cabac_next_lps[state] * 2 + (state == 0 ? !bit : bit));
        bit = !bit;
    } else if (state < 62) {
        c->state[ctx] = (uint8_t)(s + 2);
    }
    renorm(d);
    return bit;
}

static bool bypass(H264Dec *d)
{
    H264Cabac *c = &d->cabac;
    c->offset = (c->offset << 1) | h264_u(&d->bits, 1);
    if (c->offset < c->range)
        return false;
    c->offset -= c->range;
    return true;
}

/* The end of a slice, or a PCM macroblock. After a one the bit position is just behind the decoder's last
   bit, which is where the stop bit was or the PCM samples' alignment starts. */
bool h264_cabac_terminate(H264Dec *d)
{
    H264Cabac *c = &d->cabac;
    c->range -= 2;
    if (c->offset >= c->range)
        return true;
    renorm(d);
    return false;
}

/* ---- neighbours ---- */

static const H264Mb *left_mb(const H264Dec *d) { return h264_near_left(d, 0).mb; }
static const H264Mb *top_mb(const H264Dec *d) { return h264_near_top(d, 0).mb; }

/* ---- syntax elements ---- */

bool h264_cabac_skip_flag(H264Dec *d)
{
    const H264Mb *a = left_mb(d), *b = top_mb(d);
    int inc = (a && !a->skip) + (b && !b->skip);
    return h264_cabac_bit(d, (d->sh.type == H264_SLICE_B ? 24 : 11) + inc);
}

/* The pairs to the left and above, whichever kind of macroblock this pair turns out to have. */
bool h264_cabac_field_flag(H264Dec *d)
{
    int pair = (d->mb_y & ~1) * d->sps.mb_w + d->mb_x, inc = 0;
    if (d->mb_x > 0 && d->mb[pair - 1].slice == d->slice_id)
        inc += d->mb[pair - 1].field;
    pair -= 2 * d->sps.mb_w;
    if (pair >= 0 && d->mb[pair].slice == d->slice_id)
        inc += d->mb[pair].field;
    return h264_cabac_bit(d, 70 + inc);
}

/* Table 9-36: intra macroblock types, 0 to 25. In P and B slices they come as a suffix with fewer
   contexts and no look at the neighbours. */
static int intra_mb_type(H264Dec *d, int base, bool suffix)
{
    int c = base;
    if (suffix) {
        if (!h264_cabac_bit(d, c))
            return 0;
    } else {
        const H264Mb *a = left_mb(d), *b = top_mb(d);
        int inc = (a && a->kind != H264_MB_I4x4) + (b && b->kind != H264_MB_I4x4);
        if (!h264_cabac_bit(d, c + inc))
            return 0;
        c += 2;
    }
    if (h264_cabac_terminate(d))
        return 25;
    int more = suffix ? 0 : 1;
    int type = 1 + 12 * h264_cabac_bit(d, c + 1);
    if (h264_cabac_bit(d, c + 2))
        type += 4 + 4 * h264_cabac_bit(d, c + 2 + more);
    type += 2 * h264_cabac_bit(d, c + 3 + more);
    type += h264_cabac_bit(d, c + 3 + 2 * more);
    return type;
}

static int p_mb_type(H264Dec *d)
{
    if (h264_cabac_bit(d, 14))
        return 5 + intra_mb_type(d, 17, true);
    if (!h264_cabac_bit(d, 15))
        return h264_cabac_bit(d, 16) ? 3 : 0;
    return h264_cabac_bit(d, 17) ? 1 : 2;
}

static int b_mb_type(H264Dec *d)
{
    const H264Mb *a = left_mb(d), *b = top_mb(d);
    int inc = (a && !a->direct) + (b && !b->direct);
    if (!h264_cabac_bit(d, 27 + inc))
        return 0;
    if (!h264_cabac_bit(d, 30))
        return 1 + h264_cabac_bit(d, 32);
    int bits = h264_cabac_bit(d, 31) << 3;
    bits |= h264_cabac_bit(d, 32) << 2;
    bits |= h264_cabac_bit(d, 32) << 1;
    bits |= h264_cabac_bit(d, 32);
    if (bits < 8)
        return bits + 3;
    if (bits == 13)
        return 23 + intra_mb_type(d, 32, true);
    if (bits == 14)
        return 11;
    if (bits == 15)
        return 22;
    bits = (bits << 1) | h264_cabac_bit(d, 32);
    return bits - 4;
}

int h264_cabac_mb_type(H264Dec *d)
{
    if (d->sh.type == H264_SLICE_I)
        return intra_mb_type(d, 3, false);
    return d->sh.type == H264_SLICE_P ? p_mb_type(d) : b_mb_type(d);
}

int h264_cabac_sub_mb_type(H264Dec *d)
{
    if (d->sh.type == H264_SLICE_P) {
        if (h264_cabac_bit(d, 21))
            return 0;
        if (!h264_cabac_bit(d, 22))
            return 1;
        return h264_cabac_bit(d, 23) ? 2 : 3;
    }
    if (!h264_cabac_bit(d, 36))
        return 0;
    if (!h264_cabac_bit(d, 37))
        return 1 + h264_cabac_bit(d, 39);
    int type = 3;
    if (h264_cabac_bit(d, 38)) {
        if (h264_cabac_bit(d, 39))
            return 11 + h264_cabac_bit(d, 39);
        type = 7;
    }
    type += 2 * h264_cabac_bit(d, 39);
    type += h264_cabac_bit(d, 39);
    return type;
}

/* Whether the neighbour's reference index counts as above zero. Its number is halved when it counts fields
   and the current macroblock counts frames. */
static bool ref_above_zero(const H264Dec *d, H264Near n, int list)
{
    if (!n.mb)
        return false;
    int ref = n.mb->ref_coded[list][(n.blk >> 3) * 2 + ((n.blk & 3) >> 1)];
    return ref > (d->cur->mbaff && !d->mb_field && n.mb->field ? 1 : 0);
}

int h264_cabac_ref_idx(H264Dec *d, int list, int blk)
{
    int ctx = ref_above_zero(d, h264_near_left(d, blk), list) + 2 * ref_above_zero(d, h264_near_top(d, blk), list);
    int ref = 0;
    while (h264_cabac_bit(d, 54 + ctx)) {
        ctx = (ctx >> 2) + 4;
        if (++ref >= 32)
            return H264_ERR_DATA;
    }
    return ref;
}

static int mvd_size(const H264Dec *d, H264Near n, int list, int comp)
{
    if (!n.mb)
        return 0;
    int v = n.mb->mvd[list][n.blk][comp];
    if (v < 0)
        v = -v;
    if (comp == 1 && d->cur->mbaff && n.mb->field != d->mb_field)
        v = n.mb->field ? v * 2 : v / 2;
    return v;
}

/* Gives H264_BAD_MVD for a value no vector can have. */
int h264_cabac_mvd(H264Dec *d, int list, int blk, int comp)
{
    int base = comp ? 47 : 40;
    int sum = mvd_size(d, h264_near_left(d, blk), list, comp) + mvd_size(d, h264_near_top(d, blk), list, comp);
    if (!h264_cabac_bit(d, base + (sum < 3 ? 0 : sum > 32 ? 2 : 1)))
        return 0;
    int v = 1, ctx = 3;
    while (v < 9 && h264_cabac_bit(d, base + ctx)) {
        v++;
        if (ctx < 6)
            ctx++;
    }
    if (v == 9) {
        int k = 3;
        while (bypass(d)) {
            v += 1 << k;
            if (++k > 16)
                return H264_BAD_MVD;
        }
        while (k--)
            v += bypass(d) << k;
    }
    return bypass(d) ? -v : v;
}

int h264_cabac_intra4x4_mode(H264Dec *d)
{
    if (h264_cabac_bit(d, 68))
        return -1;
    int mode = h264_cabac_bit(d, 69);
    mode |= h264_cabac_bit(d, 69) << 1;
    mode |= h264_cabac_bit(d, 69) << 2;
    return mode;
}

int h264_cabac_chroma_mode(H264Dec *d)
{
    const H264Mb *a = left_mb(d), *b = top_mb(d);
    int inc = (a && a->chroma_mode != 0) + (b && b->chroma_mode != 0);
    if (!h264_cabac_bit(d, 64 + inc))
        return 0;
    if (!h264_cabac_bit(d, 67))
        return 1;
    return h264_cabac_bit(d, 67) ? 3 : 2;
}

int h264_cabac_cbp(H264Dec *d)
{
    int cbp = 0;
    for (int i = 0; i < 4; i++) {
        /* The first 4x4 block of the 8x8 block; the neighbours inside it are the bits just read. */
        int blk = (i >> 1) * 8 + (i & 1) * 2;
        H264Near a = h264_near_left(d, blk), b = h264_near_top(d, blk);
        int inc = 0;
        if (a.mb) {
            int bits = a.mb == d->cur_mb ? cbp : a.mb->cbp;
            inc += !((bits >> ((a.blk >> 3) * 2 + ((a.blk & 3) >> 1))) & 1);
        }
        if (b.mb) {
            int bits = b.mb == d->cur_mb ? cbp : b.mb->cbp;
            inc += 2 * !((bits >> ((b.blk >> 3) * 2 + ((b.blk & 3) >> 1))) & 1);
        }
        cbp |= h264_cabac_bit(d, 73 + inc) << i;
    }
    const H264Mb *a = left_mb(d), *b = top_mb(d);
    int ca = a ? a->cbp >> 4 : 0, cb = b ? b->cbp >> 4 : 0;
    if (h264_cabac_bit(d, 77 + (ca != 0) + 2 * (cb != 0)))
        cbp |= 16 << h264_cabac_bit(d, 81 + (ca == 2) + 2 * (cb == 2));
    return cbp;
}

/* Gives a value outside -26 to 25 for one that is too long. */
int h264_cabac_qp_delta(H264Dec *d)
{
    int ctx = d->last_dqp != 0, v = 0;
    while (h264_cabac_bit(d, 60 + ctx)) {
        ctx = 2 + (ctx >> 1);
        if (++v > 102)
            break;
    }
    return v & 1 ? (v + 1) >> 1 : -(v >> 1);
}

/* ---- coefficients ---- */

/* The kinds of block (ctxBlockCat, Table 9-42) and where the contexts of each start. */
enum { LUMA_DC, LUMA_AC, LUMA_4x4, CHROMA_DC, CHROMA_AC };
static const uint8_t cat_size[5] = { 16, 15, 16, 4, 15 };
static const uint8_t cat_coded[5] = { 0, 4, 8, 12, 16 };
static const uint8_t cat_map[5] = { 0, 15, 29, 44, 47 };
static const uint8_t cat_level[5] = { 0, 10, 20, 30, 39 };

/* coded_block_flag of a neighbour: a missing one counts as coded for an intra macroblock. */
static bool near_coded(const H264Dec *d, const H264Mb *mb, int bit)
{
    return mb ? (mb->coded >> bit) & 1 : d->cur_mb->kind != H264_MB_INTER;
}

/* Reads one block into out, at the raster positions scan gives. bit is its place in H264Mb.coded.
   Returns 1 when it has coefficients, 0 when not, or an error. */
static int residual_block(H264Dec *d, int cat, int bit, bool coded_a, bool coded_b, const uint8_t *scan, int16_t *out)
{
    if (!h264_cabac_bit(d, 85 + cat_coded[cat] + coded_a + 2 * coded_b))
        return 0;
    d->cur_mb->coded |= 1u << bit;

    int sig = (d->mb_field ? 277 : 105) + cat_map[cat];
    int last = (d->mb_field ? 338 : 166) + cat_map[cat];
    int size = cat_size[cat], count = 0, i;
    uint8_t at[16];
    for (i = 0; i < size - 1; i++) {
        int inc = cat == CHROMA_DC && i > 2 ? 2 : i;
        if (h264_cabac_bit(d, sig + inc)) {
            at[count++] = (uint8_t)i;
            if (h264_cabac_bit(d, last + inc))
                break;
        }
    }
    if (i == size - 1)
        at[count++] = (uint8_t)i;           /* the last place needs no flag */

    int base = 227 + cat_level[cat], ones = 0, above = 0;
    int most_above = cat == CHROMA_DC ? 3 : 4;
    while (count--) {
        int v = 1;
        if (h264_cabac_bit(d, base + (above ? 0 : ones < 3 ? 1 + ones : 4))) {
            int ctx = base + 5 + (above < most_above ? above : most_above);
            v = 2;
            while (v < 15 && h264_cabac_bit(d, ctx))
                v++;
            if (v == 15) {
                int k = 0;
                while (bypass(d)) {
                    v += 1 << k;
                    if (++k > 16)
                        return H264_ERR_DATA;
                }
                while (k--)
                    v += bypass(d) << k;
            }
            above++;
        } else {
            ones++;
        }
        out[scan[at[count]]] = (int16_t)(bypass(d) ? -v : v);
    }
    return 1;
}

static int luma_block(H264Dec *d, int blk, bool ac_only)
{
    H264Near a = h264_near_left(d, blk), b = h264_near_top(d, blk);
    int r = residual_block(d, ac_only ? LUMA_AC : LUMA_4x4, blk, near_coded(d, a.mb, a.blk), near_coded(d, b.mb, b.blk),
                           h264_scan4x4[d->mb_field] + ac_only, d->coef[blk]);
    if (r > 0)
        d->coef_blocks |= 1u << blk;
    return r < 0 ? r : 0;
}

int h264_cabac_residual(H264Dec *d)
{
    static const uint8_t dc_scan[4] = { 0, 1, 2, 3 };
    H264Mb *m = d->cur_mb;
    const H264Mb *a = left_mb(d), *b = top_mb(d);
    bool i16 = m->kind == H264_MB_I16x16;
    int r;
    if (i16) {
        r = residual_block(d, LUMA_DC, H264_CODED_LUMA_DC, near_coded(d, a, H264_CODED_LUMA_DC),
                           near_coded(d, b, H264_CODED_LUMA_DC), h264_scan4x4[d->mb_field], d->luma_dc);
        if (r < 0)
            return r;
    }
    for (int i = 0; i < 16; i++) {
        if (((m->cbp >> (i >> 2)) & 1) && (r = luma_block(d, h264_blk_raster[i], i16)) < 0)
            return r;
    }
    if (m->cbp >> 4) {
        for (int c = 0; c < 2; c++) {
            int bit = H264_CODED_CB_DC + c;
            r = residual_block(d, CHROMA_DC, bit, near_coded(d, a, bit), near_coded(d, b, bit), dc_scan, d->chroma_dc[c]);
            if (r < 0)
                return r;
        }
    }
    if (m->cbp >> 4 == 2) {
        for (int blk = 0; blk < 8; blk++) {
            int first = H264_CODED_CB + (blk & 4), x = blk & 1, y = (blk >> 1) & 1;
            const H264Mb *left = m, *top = m;
            int left_bit = first + y * 2, top_bit = first + x;
            if (x == 0) {
                int slot = d->left_slot[8 * y + 1];
                left = slot < 0 ? NULL : &d->mb[slot];
                left_bit = first + (d->left_row[8 * y + 1] >> 3) * 2 + 1;
            }
            if (y == 0) {
                top = b;
                top_bit = first + 2 + x;
            }
            r = residual_block(d, CHROMA_AC, first + y * 2 + x, near_coded(d, left, left_bit),
                               near_coded(d, top, top_bit), h264_scan4x4[d->mb_field] + 1, d->coef[16 + blk]);
            if (r < 0)
                return r;
            if (r > 0)
                d->coef_blocks |= 1u << (16 + blk);
        }
    }
    return d->bits.over ? H264_ERR_DATA : 0;
}
