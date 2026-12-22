/* flac.c: FLAC decoding, after RFC 9639. */
#include "audio/flac.h"
#include <string.h>

/* ---- bits, most significant first ---- */
typedef struct Bits {
    const uint8_t *p, *end;
    uint64_t acc;               /* the next bits, at the top */
    int      n;                 /* how many of them are there */
    int      over;              /* read past the end */
} Bits;

static void bits_fill(Bits *b)
{
    while (b->n <= 56 && b->p < b->end) {
        b->acc |= (uint64_t)*b->p++ << (56 - b->n);
        b->n += 8;
    }
}

/* n is 0 to 32 */
static uint32_t bits_get(Bits *b, int n)
{
    uint32_t v;

    if (n == 0) return 0;
    if (b->n < n) {
        bits_fill(b);
        if (b->n < n) { b->over = 1; b->acc = 0; b->n = 0; return 0; }
    }
    v = (uint32_t)(b->acc >> (64 - n));
    b->acc <<= n;
    b->n -= n;
    return v;
}

static int32_t bits_signed(Bits *b, int n)
{
    uint32_t v = bits_get(b, n);

    return n ? (int32_t)(v << (32 - n)) >> (32 - n) : 0;
}

/* zeros up to the next one, which is taken too */
static uint32_t bits_unary(Bits *b)
{
    uint32_t q = 0;

    for (;;) {
        int z;

        if (b->n < 32) bits_fill(b);
        if (b->n == 0) { b->over = 1; return q; }
        z = b->acc ? __builtin_clzll(b->acc) : 64;
        if (z < b->n) {
            b->acc = z == 63 ? 0 : b->acc << (z + 1);
            b->n -= z + 1;
            return q + (uint32_t)z;
        }
        q += (uint32_t)b->n;
        b->acc = 0;
        b->n = 0;
    }
}

/* where the reader is, once it stands on a byte */
static const uint8_t *bits_byte(Bits *b)
{
    int skip = b->n & 7;

    b->acc <<= skip;
    b->n -= skip;
    return b->p - b->n / 8;
}

/* ---- checksums ---- */
static uint8_t crc8(const uint8_t *p, size_t n)
{
    unsigned c = 0;

    while (n--) {
        c ^= *p++;
        for (int i = 0; i < 8; i++) c = c & 0x80 ? (c << 1 ^ 0x07) & 0xff : c << 1;
    }
    return (uint8_t)c;
}

/* x^16 + x^15 + x^2 + 1, a nibble at a time */
static uint16_t crc16(const uint8_t *p, size_t n)
{
    static const uint16_t t[16] = {
        0x0000, 0x8005, 0x800f, 0x000a, 0x801b, 0x001e, 0x0014, 0x8011,
        0x8033, 0x0036, 0x003c, 0x8039, 0x0028, 0x802d, 0x8027, 0x0022
    };
    unsigned c = 0;

    while (n--) {
        unsigned v = *p++;
        c = (c << 4 & 0xffff) ^ t[(c >> 12 ^ v >> 4) & 15];
        c = (c << 4 & 0xffff) ^ t[(c >> 12 ^ v) & 15];
    }
    return (uint16_t)c;
}

/* ---- the stream's head ---- */
size_t flac_read_info(const uint8_t *p, size_t n, FlacInfo *info)
{
    size_t at = 4;
    int last = 0, have = 0;

    memset(info, 0, sizeof *info);
    if (n < 4 || memcmp(p, "fLaC", 4) != 0) return 0;
    while (!last) {
        uint32_t size;
        int type;

        if (at + 4 > n) return 0;
        last = p[at] >> 7;
        type = p[at] & 0x7f;
        size = (uint32_t)p[at + 1] << 16 | (uint32_t)p[at + 2] << 8 | p[at + 3];
        at += 4;
        if (type == 0) {
            const uint8_t *s = p + at;

            if (size < 34 || at + 34 > n) return 0;
            info->min_block = (uint32_t)s[0] << 8 | s[1];
            info->max_block = (uint32_t)s[2] << 8 | s[3];
            info->min_frame = (uint32_t)s[4] << 16 | (uint32_t)s[5] << 8 | s[6];
            info->max_frame = (uint32_t)s[7] << 16 | (uint32_t)s[8] << 8 | s[9];
            info->rate = (uint32_t)s[10] << 12 | (uint32_t)s[11] << 4 | s[12] >> 4;
            info->channels = (s[12] >> 1 & 7) + 1u;
            info->bits = ((s[12] & 1u) << 4 | s[13] >> 4) + 1u;
            info->frames = (uint64_t)(s[13] & 15) << 32 | (uint64_t)s[14] << 24 | (uint64_t)s[15] << 16
                         | (uint64_t)s[16] << 8 | s[17];
            memcpy(info->md5, s + 18, 16);
            have = 1;
        }
        at += size;
    }
    return have && at <= n && info->max_block >= 1 ? at : 0;
}

/* ---- subframes ---- */
/* The residual of a predictor of the given order into out[order ..]. */
static int read_residual(Bits *b, int32_t *out, uint32_t block, uint32_t order)
{
    uint32_t method = bits_get(b, 2);
    int pbits = method == 0 ? 4 : 5;
    uint32_t escape = method == 0 ? 15 : 31;
    uint32_t porder = bits_get(b, 4);
    uint32_t parts = 1u << porder, psize = block >> porder;
    uint32_t i = order;

    if (method > 1 || (psize << porder) != block || psize < order) return 0;
    for (uint32_t part = 0; part < parts; part++) {
        uint32_t k = bits_get(b, pbits);
        uint32_t end = (part + 1) * psize;

        if (k == escape) {
            int raw = (int)bits_get(b, 5);
            for (; i < end; i++) out[i] = bits_signed(b, raw);
        } else {
            for (; i < end; i++) {
                uint32_t u = bits_unary(b) << k | bits_get(b, (int)k);
                out[i] = (int32_t)(u >> 1) ^ -(int32_t)(u & 1);
                if (b->over) return 0;
            }
        }
        if (b->over) return 0;
    }
    return 1;
}

static int read_subframe(Bits *b, int32_t *out, uint32_t block, int bits)
{
    uint32_t head = bits_get(b, 8);
    uint32_t type = head >> 1 & 0x3f;
    int wasted = 0;

    if (head & 0x80) return 0;
    if (head & 1) {
        wasted = (int)bits_unary(b) + 1;
        bits -= wasted;
    }
    if (bits < 1 || b->over) return 0;

    if (type == 0) {                                    /* constant */
        int32_t v = bits_signed(b, bits);
        for (uint32_t i = 0; i < block; i++) out[i] = v;
    } else if (type == 1) {                             /* verbatim */
        for (uint32_t i = 0; i < block; i++) out[i] = bits_signed(b, bits);
    } else if (type >= 8 && type <= 12) {               /* fixed prediction */
        uint32_t order = type - 8;

        if (order > block) return 0;
        for (uint32_t i = 0; i < order; i++) out[i] = bits_signed(b, bits);
        if (!read_residual(b, out, block, order)) return 0;
        switch (order) {
        case 1:
            for (uint32_t i = 1; i < block; i++)
                out[i] = (int32_t)((uint32_t)out[i] + (uint32_t)out[i - 1]);
            break;
        case 2:
            for (uint32_t i = 2; i < block; i++)
                out[i] = (int32_t)((uint32_t)out[i] + 2u * (uint32_t)out[i - 1] - (uint32_t)out[i - 2]);
            break;
        case 3:
            for (uint32_t i = 3; i < block; i++)
                out[i] = (int32_t)((uint32_t)out[i] + 3u * (uint32_t)out[i - 1] - 3u * (uint32_t)out[i - 2]
                                   + (uint32_t)out[i - 3]);
            break;
        case 4:
            for (uint32_t i = 4; i < block; i++)
                out[i] = (int32_t)((uint32_t)out[i] + 4u * (uint32_t)out[i - 1] - 6u * (uint32_t)out[i - 2]
                                   + 4u * (uint32_t)out[i - 3] - (uint32_t)out[i - 4]);
            break;
        }
    } else if (type >= 32) {                            /* linear prediction */
        uint32_t order = type - 31;
        int32_t coef[32];
        int precision, shift;

        if (order > block) return 0;
        for (uint32_t i = 0; i < order; i++) out[i] = bits_signed(b, bits);
        precision = (int)bits_get(b, 4) + 1;
        shift = bits_signed(b, 5);
        if (precision == 16 || shift < 0) return 0;
        for (uint32_t i = 0; i < order; i++) coef[i] = bits_signed(b, precision);
        if (!read_residual(b, out, block, order)) return 0;
        for (uint32_t i = order; i < block; i++) {
            const int32_t *h = out + i - 1;
            int64_t sum = 0;

            for (uint32_t j = 0; j < order; j++) sum += (int64_t)coef[j] * h[-(int32_t)j];
            out[i] = (int32_t)((uint32_t)out[i] + (uint32_t)(sum >> shift));
        }
    } else {
        return 0;
    }
    if (wasted)
        for (uint32_t i = 0; i < block; i++) out[i] = (int32_t)((uint32_t)out[i] << wasted);
    return !b->over;
}

/* ---- frames ---- */
int flac_decode_frame(const FlacInfo *info, const uint8_t *p, size_t n, int32_t *const *out, FlacFrame *f)
{
    static const uint32_t rates[12] = {
        0, 88200, 176400, 192000, 8000, 16000, 22050, 24000, 32000, 44100, 48000, 96000
    };
    static const uint8_t sizes[8] = { 0, 8, 12, 0, 16, 20, 24, 32 };
    const uint8_t *q = p + 4, *end = p + n;
    uint32_t bcode, rcode, layout, scode, more;
    uint64_t number;
    Bits b;

    if (n < 10) return 0;
    if (p[0] != 0xff || (p[1] & 0xfe) != 0xf8 || (p[3] & 1)) return 0;
    bcode = p[2] >> 4;
    rcode = p[2] & 15;
    layout = p[3] >> 4;
    scode = p[3] >> 1 & 7;
    if (bcode == 0 || rcode == 15 || layout > 10 || scode == 3) return 0;

    /* the frame's or sample's number, coded as UTF-8 codes a character */
    number = *q++;
    if (number < 0x80) more = 0;
    else if ((number & 0xe0) == 0xc0) { number &= 0x1f; more = 1; }
    else if ((number & 0xf0) == 0xe0) { number &= 0x0f; more = 2; }
    else if ((number & 0xf8) == 0xf0) { number &= 0x07; more = 3; }
    else if ((number & 0xfc) == 0xf8) { number &= 0x03; more = 4; }
    else if ((number & 0xfe) == 0xfc) { number &= 0x01; more = 5; }
    else if (number == 0xfe) { number = 0; more = 6; }
    else return 0;
    if ((size_t)(end - q) < more + 5) return 0;
    while (more--) {
        if ((*q & 0xc0) != 0x80) return 0;
        number = number << 6 | (*q++ & 0x3f);
    }

    if (bcode == 1) f->block = 192;
    else if (bcode <= 5) f->block = 576u << (bcode - 2);
    else if (bcode == 6) f->block = *q++ + 1u;
    else if (bcode == 7) { f->block = ((uint32_t)q[0] << 8 | q[1]) + 1u; q += 2; }
    else f->block = 256u << (bcode - 8);
    if (rcode == 0) f->rate = info->rate;
    else if (rcode < 12) f->rate = rates[rcode];
    else if (rcode == 12) f->rate = *q++ * 1000u;
    else { f->rate = ((uint32_t)q[0] << 8 | q[1]) * (rcode == 14 ? 10u : 1u); q += 2; }
    if (q >= end || crc8(p, (size_t)(q - p)) != *q) return 0;
    q++;

    f->bits = scode ? sizes[scode] : info->bits;
    f->channels = layout < 8 ? layout + 1 : 2;
    f->first = p[1] & 1 ? number : number * info->min_block;
    if (f->bits > 24 || f->block > info->max_block || f->channels > info->channels) return 0;

    b = (Bits){ q, end, 0, 0, 0 };
    for (uint32_t c = 0; c < f->channels; c++) {
        int side = (layout == 8 && c == 1) || (layout == 9 && c == 0) || (layout == 10 && c == 1);
        if (!read_subframe(&b, out[c], f->block, (int)f->bits + side)) return 0;
    }
    q = bits_byte(&b);
    if (end - q < 2 || crc16(p, (size_t)(q - p)) != ((unsigned)q[0] << 8 | q[1])) return 0;
    f->size = (size_t)(q + 2 - p);

    if (layout == 8) {                                  /* left, side */
        for (uint32_t i = 0; i < f->block; i++) out[1][i] = out[0][i] - out[1][i];
    } else if (layout == 9) {                           /* side, right */
        for (uint32_t i = 0; i < f->block; i++) out[0][i] += out[1][i];
    } else if (layout == 10) {                          /* mid, side */
        for (uint32_t i = 0; i < f->block; i++) {
            int32_t s = out[1][i], m = (int32_t)((uint32_t)out[0][i] << 1) | (s & 1);
            out[0][i] = (m + s) >> 1;
            out[1][i] = (m - s) >> 1;
        }
    }
    return 1;
}
