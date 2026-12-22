/* CAVLC: the coefficients coded with variable length codes (clause 9.2). The other syntax elements are
   plain Exp-Golomb codes and are read in h264_mb.c. */
#define H264_PRIVATE
#include "h264.h"

#include <string.h>

void h264_cavlc_init(H264Dec *d)
{
    memset(d->token_vlc, 0, sizeof d->token_vlc);
    for (int t = 0; t < 3; t++) {
        for (int total = 0; total <= 16; total++) {
            for (int ones = 0; ones <= 3; ones++) {
                unsigned len = h264_coeff_token_len[t][4 * total + ones];
                if (len == 0)
                    continue;
                unsigned first = (unsigned)h264_coeff_token_bits[t][4 * total + ones] << (16 - len);
                for (unsigned i = 0; i < 1u << (16 - len); i++)
                    d->token_vlc[t][first + i] = (uint16_t)(len << 8 | (unsigned)total << 2 | (unsigned)ones);
            }
        }
    }
}

/* Finds the code that comes next in a small table of lengths and codes. -1: none of them. */
static int read_code(H264Bits *b, const uint8_t *len, const uint8_t *bits, int count)
{
    uint32_t next = h264_peek32(b);
    for (int i = 0; i < count; i++) {
        if (len[i] && next >> (32 - len[i]) == bits[i]) {
            h264_skip(b, len[i]);
            return i;
        }
    }
    return -1;
}

/* The number of coefficients and of trailing ones; nc -1 is chroma DC. */
static int read_token(H264Dec *d, int nc, int *total, int *ones)
{
    H264Bits *b = &d->bits;
    int token;
    if (nc < 0) {
        token = read_code(b, h264_chroma_dc_token_len, h264_chroma_dc_token_bits, 4 * 5);
        if (token < 0)
            return H264_ERR_DATA;
    } else if (nc >= 8) {
        token = (int)h264_u(b, 6);
        token = token == 3 ? 0 : token + 4; /* 0000 11 is none; the others count from one coefficient */
    } else {
        unsigned e = d->token_vlc[nc < 2 ? 0 : nc < 4 ? 1 : 2][h264_peek32(b) >> 16];
        if (e == 0)
            return H264_ERR_DATA;
        h264_skip(b, e >> 8);
        token = e & 0xff;
    }
    *total = token >> 2;
    *ones = token & 3;
    return *ones > *total || b->over ? H264_ERR_DATA : 0;
}

/* Reads one block of at most size coefficients into out, at the raster positions scan gives. Returns the
   number of coefficients or an error. */
static int residual_block(H264Dec *d, int nc, int size, const uint8_t *scan, int16_t *out)
{
    H264Bits *b = &d->bits;
    int total, ones, level[16];
    if (read_token(d, nc, &total, &ones) || total > size)
        return H264_ERR_DATA;
    if (total == 0)
        return 0;

    for (int i = 0; i < ones; i++)
        level[i] = h264_u(b, 1) ? -1 : 1;
    unsigned suffix_len = total > 10 && ones < 3;
    for (int i = ones; i < total; i++) {
        unsigned prefix = 0;
        while (prefix < 16 && !h264_u(b, 1))
            prefix++;
        if (prefix > 15 || b->over)         /* longer ones belong to the High profiles */
            return H264_ERR_DATA;
        int code = (int)(prefix << suffix_len);
        unsigned size_bits = prefix == 14 && suffix_len == 0 ? 4 : prefix == 15 ? 12 : suffix_len;
        code += (int)h264_u(b, size_bits);
        if (prefix == 15 && suffix_len == 0)
            code += 15;
        if (i == ones && ones < 3)
            code += 2;                      /* a first level of one would have been a trailing one */
        level[i] = code & 1 ? -(code + 1) / 2 : (code + 2) / 2;
        if (suffix_len == 0)
            suffix_len = 1;
        int size_now = level[i] < 0 ? -level[i] : level[i];
        if (size_now > 3 << (suffix_len - 1) && suffix_len < 6)
            suffix_len++;
    }

    int zeros = 0;
    if (total < size) {
        zeros = size == 4
            ? read_code(b, h264_chroma_dc_zeros_len[total - 1], h264_chroma_dc_zeros_bits[total - 1], 4)
            : read_code(b, h264_total_zeros_len[total - 1], h264_total_zeros_bits[total - 1], 16);
        if (zeros < 0 || total + zeros > size)
            return H264_ERR_DATA;
    }
    int at = total + zeros - 1;
    for (int i = 0; i < total; i++) {
        out[scan[at]] = (int16_t)level[i];
        int run = 0;
        if (zeros > 0 && i < total - 1) {
            int t = zeros < 7 ? zeros - 1 : 6;
            run = read_code(b, h264_run_len[t], h264_run_bits[t], 15);
            if (run < 0 || run > zeros)
                return H264_ERR_DATA;
        }
        zeros -= run;
        at -= 1 + run;
    }
    return b->over ? H264_ERR_DATA : total;
}

/* 9.2.1: how many coefficients to expect, from the blocks to the left and above. */
static int expected(int a, int b)
{
    if (a >= 0 && b >= 0)
        return (a + b + 1) >> 1;
    return a >= 0 ? a : b >= 0 ? b : 0;
}

static int luma_nc(const H264Dec *d, int blk)
{
    H264Near a = h264_near_left(d, blk), b = h264_near_top(d, blk);
    return expected(a.mb ? a.mb->total[a.blk] : -1, b.mb ? b.mb->total[b.blk] : -1);
}

int h264_cavlc_residual(H264Dec *d)
{
    static const uint8_t dc_scan[4] = { 0, 1, 2, 3 };
    H264Mb *m = d->cur_mb;
    const uint8_t *scan = h264_scan4x4[d->mb_field];
    bool i16 = m->kind == H264_MB_I16x16;
    int r;
    if (i16) {
        r = residual_block(d, luma_nc(d, 0), 16, scan, d->luma_dc);
        if (r < 0)
            return r;
        if (r > 0)
            m->coded |= 1u << H264_CODED_LUMA_DC;
    }
    for (int i = 0; i < 16; i++) {
        if (!((m->cbp >> (i >> 2)) & 1))
            continue;
        int blk = h264_blk_raster[i];
        r = residual_block(d, luma_nc(d, blk), i16 ? 15 : 16, scan + i16, d->coef[blk]);
        if (r < 0)
            return r;
        m->total[blk] = (uint8_t)r;
        if (r > 0) {
            m->coded |= 1u << blk;
            d->coef_blocks |= 1u << blk;
        }
    }
    if (m->cbp >> 4) {
        for (int c = 0; c < 2; c++) {
            r = residual_block(d, -1, 4, dc_scan, d->chroma_dc[c]);
            if (r < 0)
                return r;
            if (r > 0)
                m->coded |= 1u << (H264_CODED_CB_DC + c);
        }
    }
    if (m->cbp >> 4 == 2) {
        for (int i = 0; i < 8; i++) {
            int first = 16 + (i & 4), x = i & 1, y = (i >> 1) & 1;
            int left = -1, top = -1;
            if (x > 0) {
                left = m->total[first + y * 2];
            } else {
                int slot = d->left_slot[8 * y + 1];
                if (slot >= 0)
                    left = d->mb[slot].total[first + (d->left_row[8 * y + 1] >> 3) * 2 + 1];
            }
            if (y > 0)
                top = m->total[first + x];
            else if (d->top_slot >= 0)
                top = d->mb[d->top_slot].total[first + 2 + x];
            r = residual_block(d, expected(left, top), 15, scan + 1, d->coef[16 + i]);
            if (r < 0)
                return r;
            m->total[16 + i] = (uint8_t)r;
            if (r > 0) {
                m->coded |= 1u << (16 + i);
                d->coef_blocks |= 1u << (16 + i);
            }
        }
    }
    return d->bits.over ? H264_ERR_DATA : 0;
}
