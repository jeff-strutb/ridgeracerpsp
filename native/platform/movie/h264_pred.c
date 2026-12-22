/* Samples: intra prediction (8.3), the inverse transforms (8.5) and motion compensation (8.4.2). */
#define H264_PRIVATE
#include "h264.h"

#include <string.h>

static void fill(uint8_t *dst, int stride, int w, int h, int v)
{
    for (int y = 0; y < h; y++)
        memset(dst + y * stride, v, (size_t)w);
}

static void copy_row_down(uint8_t *dst, int stride, int w, int h)
{
    for (int y = 0; y < h; y++)
        memcpy(dst + y * stride, dst - stride, (size_t)w);
}

static void copy_column_right(uint8_t *dst, int stride, int w, int h)
{
    for (int y = 0; y < h; y++)
        memset(dst + y * stride, dst[y * stride - 1], (size_t)w);
}

static int sum_top(const uint8_t *dst, int stride, int n)
{
    int sum = 0;
    for (int x = 0; x < n; x++)
        sum += dst[x - stride];
    return sum;
}

static int sum_left(const uint8_t *dst, int stride, int n)
{
    int sum = 0;
    for (int y = 0; y < n; y++)
        sum += dst[y * stride - 1];
    return sum;
}

/* ---- intra 4x4 (8.3.1.2) ---- */

static int avg2(int a, int b) { return (a + b + 1) >> 1; }
static int avg3(const int *p) { return (p[-1] + 2 * p[0] + p[1] + 2) >> 2; }

bool h264_intra4x4(uint8_t *dst, int stride, int mode, bool left, bool top, bool topright, bool topleft)
{
    /* The samples around the block as one line: up the left side, the corner, along the top. */
    int line[13] = { 0 }, *corner = line + 4, *t = corner + 1;
    if (left)
        for (int y = 0; y < 4; y++)
            corner[-1 - y] = dst[y * stride - 1];
    if (topleft)
        *corner = dst[-stride - 1];
    if (top)
        for (int x = 0; x < 8; x++)
            t[x] = x < 4 || topright ? dst[x - stride] : t[3];

    switch (mode) {
    case 0:                                 /* vertical */
        if (!top)
            return false;
        copy_row_down(dst, stride, 4, 4);
        return true;
    case 1:                                 /* horizontal */
        if (!left)
            return false;
        copy_column_right(dst, stride, 4, 4);
        return true;
    case 2: {                               /* DC */
        int v = 128;
        if (left && top)
            v = (sum_left(dst, stride, 4) + sum_top(dst, stride, 4) + 4) >> 3;
        else if (left)
            v = (sum_left(dst, stride, 4) + 2) >> 2;
        else if (top)
            v = (sum_top(dst, stride, 4) + 2) >> 2;
        fill(dst, stride, 4, 4, v);
        return true;
    }
    case 3:                                 /* diagonal down left */
    case 7:                                 /* vertical left */
        if (!top)
            return false;
        break;
    case 4:                                 /* diagonal down right */
    case 5:                                 /* vertical right */
    case 6:                                 /* horizontal down */
        if (!top || !left || !topleft)
            return false;
        break;
    case 8:                                 /* horizontal up */
        if (!left)
            return false;
        break;
    default:
        return false;
    }

    for (int y = 0; y < 4; y++) {
        for (int x = 0; x < 4; x++) {
            int v = 0, i;
            switch (mode) {
            case 3:
                v = x + y == 6 ? (t[6] + 3 * t[7] + 2) >> 2 : avg3(t + x + y + 1);
                break;
            case 4:
                v = avg3(corner + x - y);
                break;
            case 5:
                i = x - (y >> 1);
                if (2 * x - y < -1)
                    v = avg3(corner + 1 - y);
                else
                    v = (2 * x - y) & 1 ? avg3(corner + i) : avg2(corner[i], corner[i + 1]);
                break;
            case 6:
                i = y - (x >> 1);
                if (2 * y - x < -1)
                    v = avg3(corner + x - 1);
                else
                    v = (2 * y - x) & 1 ? avg3(corner - i) : avg2(corner[-i], corner[-i - 1]);
                break;
            case 7:
                i = x + (y >> 1);
                v = y & 1 ? avg3(t + i + 1) : avg2(t[i], t[i + 1]);
                break;
            case 8:
                i = y + (x >> 1);           /* counted down the left side: corner[-1 - i] */
                if (x + 2 * y > 5)
                    v = corner[-4];
                else if (x + 2 * y == 5)
                    v = (corner[-3] + 3 * corner[-4] + 2) >> 2;
                else
                    v = x & 1 ? avg3(corner - 2 - i) : avg2(corner[-1 - i], corner[-2 - i]);
                break;
            }
            dst[y * stride + x] = (uint8_t)v;
        }
    }
    return true;
}

/* ---- intra 16x16 and chroma (8.3.3, 8.3.4) ---- */

/* A plane through the edges. half is 8 for luma and 4 for chroma. */
static void plane(uint8_t *dst, int stride, int half)
{
    const uint8_t *top = dst - stride;
    int size = half * 2, h = 0, v = 0;
    for (int i = 1; i <= half; i++) {
        h += i * (top[half - 1 + i] - top[half - 1 - i]);
        v += i * (dst[(half - 1 + i) * stride - 1] - dst[(half - 1 - i) * stride - 1]);
    }
    int b = half == 8 ? (5 * h + 32) >> 6 : (34 * h + 32) >> 6;
    int c = half == 8 ? (5 * v + 32) >> 6 : (34 * v + 32) >> 6;
    int a = 16 * (dst[(size - 1) * stride - 1] + top[size - 1]);
    /* The last step of the sums above reads the corner; write only now. */
    for (int y = 0; y < size; y++)
        for (int x = 0; x < size; x++)
            dst[y * stride + x] = h264_pixel((a + b * (x - half + 1) + c * (y - half + 1) + 16) >> 5);
}

bool h264_intra16x16(uint8_t *dst, int stride, int mode, bool left, bool top, bool topleft)
{
    switch (mode) {
    case 0:
        if (!top)
            return false;
        copy_row_down(dst, stride, 16, 16);
        return true;
    case 1:
        if (!left)
            return false;
        copy_column_right(dst, stride, 16, 16);
        return true;
    case 2: {
        int v = 128;
        if (left && top)
            v = (sum_left(dst, stride, 16) + sum_top(dst, stride, 16) + 16) >> 5;
        else if (left)
            v = (sum_left(dst, stride, 16) + 8) >> 4;
        else if (top)
            v = (sum_top(dst, stride, 16) + 8) >> 4;
        fill(dst, stride, 16, 16, v);
        return true;
    }
    case 3:
        if (!left || !top || !topleft)
            return false;
        plane(dst, stride, 8);
        return true;
    }
    return false;
}

/* left: whether the upper and the lower half of the column to the left can be used. */
bool h264_intra_chroma(uint8_t *dst, int stride, int mode, const bool left[2], bool top, bool topleft)
{
    switch (mode) {
    case 0: {                               /* DC, for each 4x4 block by itself */
        int value[4];
        for (int i = 0; i < 4; i++) {
            int x = i & 1, y = i >> 1;
            const uint8_t *p = dst + y * 4 * stride;
            bool use_left = left[y], use_top = top;
            if (x != y) {                   /* these two take one side, the nearer one if they can */
                if (x == 1 && top)
                    use_left = false;
                else if (y == 1 && left[1])
                    use_top = false;
            }
            int sl = use_left ? sum_left(p, stride, 4) : 0;
            int st = use_top ? sum_top(dst + x * 4, stride, 4) : 0;
            value[i] = use_left && use_top ? (sl + st + 4) >> 3 : use_left || use_top ? (sl + st + 2) >> 2 : 128;
        }
        for (int i = 0; i < 4; i++)
            fill(dst + (i >> 1) * 4 * stride + (i & 1) * 4, stride, 4, 4, value[i]);
        return true;
    }
    case 1:
        if (!left[0] || !left[1])
            return false;
        copy_column_right(dst, stride, 8, 8);
        return true;
    case 2:
        if (!top)
            return false;
        copy_row_down(dst, stride, 8, 8);
        return true;
    case 3:
        if (!left[0] || !left[1] || !top || !topleft)
            return false;
        plane(dst, stride, 4);
        return true;
    }
    return false;
}

/* ---- transforms ---- */

/* normAdjust (8.5.9), for positions with both coordinates even, both odd, and the others. */
static const uint8_t level_scale[6][3] = {
    { 10, 16, 13 }, { 11, 18, 14 }, { 13, 20, 16 }, { 14, 23, 18 }, { 16, 25, 20 }, { 18, 29, 23 },
};

/* Scales the levels of a block, transforms them and adds the result. dc_ready: the first one was scaled
   with the other DCs. Clears coef. */
void h264_add_4x4(uint8_t *dst, int stride, int16_t *coef, int qp, bool dc_ready)
{
    const uint8_t *scale = level_scale[qp % 6];
    int c[16];
    for (int i = 0; i < 16; i++) {
        int x = i & 1, y = (i >> 2) & 1;
        /* A valid stream's products fit in 16 bits. */
        c[i] = (int16_t)(coef[i] * scale[x & y ? 1 : x | y ? 2 : 0] * (1 << (qp / 6)));
    }
    if (dc_ready)
        c[0] = coef[0];
    memset(coef, 0, 16 * sizeof *coef);

    for (int i = 0; i < 16; i += 4) {
        int e = c[i] + c[i + 2], f = c[i] - c[i + 2];
        int g = (c[i + 1] >> 1) - c[i + 3], h = c[i + 1] + (c[i + 3] >> 1);
        c[i] = e + h;
        c[i + 1] = f + g;
        c[i + 2] = f - g;
        c[i + 3] = e - h;
    }
    for (int i = 0; i < 4; i++) {
        int e = c[i] + c[i + 8], f = c[i] - c[i + 8];
        int g = (c[i + 4] >> 1) - c[i + 12], h = c[i + 4] + (c[i + 12] >> 1);
        int out[4] = { e + h, f + g, f - g, e - h };
        for (int y = 0; y < 4; y++)
            dst[y * stride + i] = h264_pixel(dst[y * stride + i] + ((out[y] + 32) >> 6));
    }
}

/* 8.5.10: the DCs of an intra 16x16 macroblock, in raster order of the blocks. */
void h264_luma_dc(int16_t dc[16], int qp, int16_t coef[16][16])
{
    int f[16];
    for (int i = 0; i < 16; i += 4) {
        int a = dc[i] + dc[i + 1], b = dc[i] - dc[i + 1], c = dc[i + 2] + dc[i + 3], e = dc[i + 2] - dc[i + 3];
        f[i] = a + c;
        f[i + 1] = a - c;
        f[i + 2] = b - e;
        f[i + 3] = b + e;
    }
    int scale = 16 * level_scale[qp % 6][0], shift = qp / 6;
    for (int i = 0; i < 4; i++) {
        int a = f[i] + f[i + 4], b = f[i] - f[i + 4], c = f[i + 8] + f[i + 12], e = f[i + 8] - f[i + 12];
        int out[4] = { a + c, a - c, b - e, b + e };
        for (int y = 0; y < 4; y++) {
            int v = out[y] * scale;
            v = shift >= 6 ? v * (1 << (shift - 6)) : (v + (1 << (5 - shift))) >> (6 - shift);
            coef[y * 4 + i][0] = (int16_t)v;
        }
    }
    memset(dc, 0, 16 * sizeof *dc);
}

/* 8.5.11 */
void h264_chroma_dc(int16_t dc[4], int qp, int16_t coef[4][16])
{
    int a = dc[0] + dc[1], b = dc[0] - dc[1], c = dc[2] + dc[3], e = dc[2] - dc[3];
    int f[4] = { a + c, b + e, a - c, b - e };
    for (int i = 0; i < 4; i++) {
        int64_t v = (int64_t)f[i] * (16 * level_scale[qp % 6][0]) * (1 << (qp / 6));
        coef[i][0] = (int16_t)(v >> 5);
    }
    memset(dc, 0, 4 * sizeof *dc);
}

/* ---- motion compensation ---- */

typedef struct Plane {
    const uint8_t *p;
    int stride, w, h;
} Plane;

static Plane ref_plane(H264Ref r, int c)
{
    Plane s = { r.pic->plane[c], r.pic->stride[c], r.pic->mb_w * (c ? 8 : 16), r.pic->mb_h * (c ? 8 : 16) };
    if (r.structure != H264_FRAME) {
        if (r.structure == H264_BOTTOM)
            s.p += s.stride;
        s.stride *= 2;
        s.h /= 2;
    }
    return s;
}

/* The w x h samples from (x, y) on. Where that leaves the picture its edge goes on: such a block is put
   together in buf (stride 24). */
static const uint8_t *fetch(const Plane *s, int x, int y, int w, int h, uint8_t *buf, int *stride)
{
    if (x >= 0 && y >= 0 && x + w <= s->w && y + h <= s->h) {
        *stride = s->stride;
        return s->p + y * s->stride + x;
    }
    for (int j = 0; j < h; j++) {
        const uint8_t *row = s->p + h264_clip(y + j, 0, s->h - 1) * s->stride;
        for (int i = 0; i < w; i++)
            buf[j * 24 + i] = row[h264_clip(x + i, 0, s->w - 1)];
    }
    *stride = 24;
    return buf;
}

static inline int tap6(int a, int b, int c, int d, int e, int f) { return a - 5 * b + 20 * c + 20 * d - 5 * e + f; }

/* Half-sample values between two columns, between two rows, and in the middle of four samples. */
static void half_h(uint8_t *out, const uint8_t *s, int stride, int w, int h)
{
    for (int y = 0; y < h; y++, s += stride, out += 16)
        for (int x = 0; x < w; x++)
            out[x] = h264_pixel((tap6(s[x - 2], s[x - 1], s[x], s[x + 1], s[x + 2], s[x + 3]) + 16) >> 5);
}

static void half_v(uint8_t *out, const uint8_t *s, int stride, int w, int h)
{
    for (int y = 0; y < h; y++, s += stride, out += 16)
        for (int x = 0; x < w; x++)
            out[x] = h264_pixel((tap6(s[x - 2 * stride], s[x - stride], s[x], s[x + stride], s[x + 2 * stride],
                                      s[x + 3 * stride]) + 16) >> 5);
}

static void half_hv(uint8_t *out, const uint8_t *s, int stride, int w, int h)
{
    int16_t rows[21][16];
    s -= 2 * stride;
    for (int y = 0; y < h + 5; y++, s += stride)
        for (int x = 0; x < w; x++)
            rows[y][x] = (int16_t)tap6(s[x - 2], s[x - 1], s[x], s[x + 1], s[x + 2], s[x + 3]);
    for (int y = 0; y < h; y++, out += 16)
        for (int x = 0; x < w; x++)
            out[x] = h264_pixel((tap6(rows[y][x], rows[y + 1][x], rows[y + 2][x], rows[y + 3][x], rows[y + 4][x],
                                      rows[y + 5][x]) + 512) >> 10);
}

static void average(uint8_t *out, const uint8_t *with, int stride, int w, int h)
{
    for (int y = 0; y < h; y++, out += 16, with += stride)
        for (int x = 0; x < w; x++)
            out[x] = (uint8_t)((out[x] + with[x] + 1) >> 1);
}

/* 8.4.2.2.1. (x, y) in quarter samples. out has a stride of 16. */
static void predict_luma(uint8_t *out, const Plane *ref, int x, int y, int w, int h)
{
    uint8_t buf[24 * 21], other[16 * 16];
    int fx = x & 3, fy = y & 3, stride;
    const uint8_t *s = fetch(ref, (x >> 2) - 2, (y >> 2) - 2, w + 5, h + 5, buf, &stride) + 2 * stride + 2;

    if (fx == 0 && fy == 0) {
        for (int j = 0; j < h; j++)
            memcpy(out + 16 * j, s + j * stride, (size_t)w);
    } else if (fy == 0) {
        half_h(out, s, stride, w, h);
        if (fx != 2)
            average(out, s + (fx == 3), stride, w, h);
    } else if (fx == 0) {
        half_v(out, s, stride, w, h);
        if (fy != 2)
            average(out, s + (fy == 3) * stride, stride, w, h);
    } else if (fx == 2 && fy == 2) {
        half_hv(out, s, stride, w, h);
    } else if (fx == 2) {                   /* the middle and the half above or below it */
        half_hv(out, s, stride, w, h);
        half_h(other, s + (fy == 3) * stride, stride, w, h);
        average(out, other, 16, w, h);
    } else if (fy == 2) {                   /* the middle and the half to its left or right */
        half_hv(out, s, stride, w, h);
        half_v(other, s + (fx == 3), stride, w, h);
        average(out, other, 16, w, h);
    } else {                                /* the diagonal between two halves */
        half_h(out, s + (fy == 3) * stride, stride, w, h);
        half_v(other, s + (fx == 3), stride, w, h);
        average(out, other, 16, w, h);
    }
}

/* 8.4.2.2.2. (x, y) in eighths. */
static void predict_chroma(uint8_t *out, const Plane *ref, int x, int y, int w, int h)
{
    uint8_t buf[24 * 9];
    int fx = x & 7, fy = y & 7, stride;
    const uint8_t *s = fetch(ref, x >> 3, y >> 3, w + 1, h + 1, buf, &stride);
    int a = (8 - fx) * (8 - fy), b = fx * (8 - fy), c = (8 - fx) * fy, e = fx * fy;
    for (int j = 0; j < h; j++, s += stride, out += 16)
        for (int i = 0; i < w; i++)
            out[i] = (uint8_t)((a * s[i] + b * s[i + 1] + c * s[i + stride] + e * s[i + stride + 1] + 32) >> 6);
}

static void put_one(uint8_t *dst, int stride, const uint8_t *p, int w, int h)
{
    for (int y = 0; y < h; y++)
        memcpy(dst + y * stride, p + y * 16, (size_t)w);
}

static void put_average(uint8_t *dst, int stride, const uint8_t *p, const uint8_t *q, int w, int h)
{
    for (int y = 0; y < h; y++, dst += stride, p += 16, q += 16)
        for (int x = 0; x < w; x++)
            dst[x] = (uint8_t)((p[x] + q[x] + 1) >> 1);
}

static void put_weighted(uint8_t *dst, int stride, const uint8_t *p, int w, int h, int log2_wd, int weight, int offset)
{
    int round = log2_wd ? 1 << (log2_wd - 1) : 0;
    for (int y = 0; y < h; y++, dst += stride, p += 16)
        for (int x = 0; x < w; x++)
            dst[x] = h264_pixel(((p[x] * weight + round) >> log2_wd) + offset);
}

static void put_weighted2(uint8_t *dst, int stride, const uint8_t *p, const uint8_t *q, int w, int h, int log2_wd,
                          int w0, int w1, int offset)
{
    int round = 1 << log2_wd;
    for (int y = 0; y < h; y++, dst += stride, p += 16, q += 16)
        for (int x = 0; x < w; x++)
            dst[x] = h264_pixel(((p[x] * w0 + q[x] * w1 + round) >> (log2_wd + 1)) + offset);
}

/* Predicts the w x h luma samples at (x, y) of the current macroblock and the chroma that goes with them,
   with the motion of 4x4 block blk. */
static void predict_part(H264Dec *d, int blk, int x, int y, int w, int h)
{
    const H264Motion *m = d->cur_motion;
    bool field_pair = d->cur->mbaff && d->mb_field;
    int b8 = (blk >> 3) * 2 + ((blk & 3) >> 1);
    int row = d->mb_field ? d->mb_y >> 1 : d->mb_y;     /* in the field or frame the macroblock belongs to */
    uint8_t pred[2][3][16 * 16];
    H264Ref ref[2];
    int idx[2];
    bool used[2];

    for (int l = 0; l < 2; l++) {
        idx[l] = m->ref[l][b8];
        used[l] = idx[l] >= 0;
        if (!used[l])
            continue;
        ref[l] = field_pair ? d->field_list[d->mb_y & 1][l][idx[l]] : d->list[l][idx[l]];
        if (ref[l].pic->broken) {
            d->cur->broken = true;
            if (!d->recovering)
                d->has_error = true;
        }
        int mx = m->mv[l][blk][0], my = m->mv[l][blk][1];
        Plane s = ref_plane(ref[l], 0);
        predict_luma(pred[l][0], &s, (d->mb_x * 16 + x) * 4 + mx, (row * 16 + y) * 4 + my, w, h);
        /* Chroma of the other parity lies a quarter sample higher or lower (Table 8-9). */
        if (ref[l].structure != H264_FRAME)
            my += 2 * ((d->mb_y & 1) - (ref[l].structure == H264_BOTTOM));
        for (int c = 1; c < 3; c++) {
            s = ref_plane(ref[l], c);
            predict_chroma(pred[l][c], &s, (d->mb_x * 8 + x / 2) * 8 + mx, (row * 8 + y / 2) * 8 + my, w / 2, h / 2);
        }
    }

    bool both = used[0] && used[1];
    bool explicit_weights = d->sh.type == H264_SLICE_P ? d->pps.weighted_pred : d->pps.weighted_bipred == 1;
    int implicit0 = 32, implicit1 = 32;
    if (both && d->sh.type == H264_SLICE_B && d->pps.weighted_bipred == 2) {
        int scale;                          /* 8.4.2.3.1: by distance in time */
        if (!(ref[1].pic->ref_long & ref[1].structure) && h264_time_scale(h264_mb_poc(d), ref[0], ref[1], &scale)
            && (scale >> 2) >= -64 && (scale >> 2) <= 128) {
            implicit0 = 64 - (scale >> 2);
            implicit1 = scale >> 2;
        }
    }

    for (int c = 0; c < 3; c++) {
        int shift = c ? 1 : 0, stride = d->dst_stride[c], pw = w >> shift, ph = h >> shift;
        uint8_t *dst = d->dst[c] + (y >> shift) * stride + (x >> shift);
        const uint8_t *p = pred[used[0] ? 0 : 1][c];
        if (explicit_weights) {
            int log2_wd = c ? d->sh.chroma_log2_wd : d->sh.luma_log2_wd;
            const H264Weight *w0 = &d->sh.weight[0][used[0] ? idx[0] >> field_pair : 0];
            const H264Weight *w1 = &d->sh.weight[1][used[1] ? idx[1] >> field_pair : 0];
            if (both) {
                put_weighted2(dst, stride, pred[0][c], pred[1][c], pw, ph, log2_wd, w0->w[c], w1->w[c],
                              (w0->o[c] + w1->o[c] + 1) >> 1);
            } else {
                const H264Weight *one = used[0] ? w0 : w1;
                put_weighted(dst, stride, p, pw, ph, log2_wd, one->w[c], one->o[c]);
            }
        } else if (both && implicit0 != 32) {
            put_weighted2(dst, stride, pred[0][c], pred[1][c], pw, ph, 5, implicit0, implicit1, 0);
        } else if (both) {
            put_average(dst, stride, pred[0][c], pred[1][c], pw, ph);
        } else {
            put_one(dst, stride, p, pw, ph);
        }
    }
}

static bool same_mv(const H264Motion *m, int a, int b)
{
    return m->mv[0][a][0] == m->mv[0][b][0] && m->mv[0][a][1] == m->mv[0][b][1]
        && m->mv[1][a][0] == m->mv[1][b][0] && m->mv[1][a][1] == m->mv[1][b][1];
}

/* Predicts the macroblock from cur_motion in the largest pieces that move as one: however it was coded,
   the samples come out the same. */
void h264_predict_inter(H264Dec *d)
{
    const H264Motion *m = d->cur_motion;
    bool whole = true, whole8[4];
    for (int i = 0; i < 4; i++) {
        int blk = (i >> 1) * 8 + (i & 1) * 2;
        whole8[i] = same_mv(m, blk, blk + 1) && same_mv(m, blk, blk + 4) && same_mv(m, blk, blk + 5);
        whole = whole && whole8[i] && same_mv(m, 0, blk) && m->ref[0][i] == m->ref[0][0] && m->ref[1][i] == m->ref[1][0];
    }
    if (whole) {
        predict_part(d, 0, 0, 0, 16, 16);
        return;
    }
    for (int i = 0; i < 4; i++) {
        int x = (i & 1) * 2, y = (i >> 1) * 2;
        if (whole8[i]) {
            predict_part(d, y * 4 + x, x * 4, y * 4, 8, 8);
            continue;
        }
        for (int k = 0; k < 4; k++) {
            int bx = x + (k & 1), by = y + (k >> 1);
            predict_part(d, by * 4 + bx, bx * 4, by * 4, 4, 4);
        }
    }
}
