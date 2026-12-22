/* reverb.c: the effect unit behind the voices' send volumes.
 *
 * It is the reverberator of the first PlayStation's sound chip, which the PSP's synthesiser kept
 * with its nine rooms: at half the output rate, two reflections per side with a low pass, four
 * comb taps and two all-pass stages over one delay line. Getting down to 22050 Hz and back goes
 * through the chip's own 39 tap half-band filter. The arithmetic is float; stores into the delay
 * line stop at full scale as the chip's do.
 */
#include "audio/aud_int.h"
#include <stdlib.h>

/* A room. Addresses are in units of four samples; the size is in bytes of 16-bit samples. */
typedef struct Room {
    uint32_t size;
    uint16_t dAPF1, dAPF2;
    int16_t  vIIR, vCOMB1, vCOMB2, vCOMB3, vCOMB4, vWALL, vAPF1, vAPF2;
    uint16_t mLSAME, mRSAME, mLCOMB1, mRCOMB1, mLCOMB2, mRCOMB2, dLSAME, dRSAME;
    uint16_t mLDIFF, mRDIFF, mLCOMB3, mRCOMB3, mLCOMB4, mRCOMB4, dLDIFF, dRDIFF;
    uint16_t mLAPF1, mRAPF1, mLAPF2, mRAPF2;
    int16_t  vLIN, vRIN;
} Room;

#define V(x) ((int16_t)(x))
static const Room g_rooms[AUD_REV_COUNT] = {
    [AUD_REV_ROOM] = { 0x26c0,
        0x007d, 0x005b, 0x6d80, 0x54b8, V(0xbed0), 0x0000, 0x0000, V(0xba80), 0x5800, 0x5300,
        0x04d6, 0x0333, 0x03f0, 0x0227, 0x0374, 0x01ef, 0x0334, 0x01b5,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x01b4, 0x0136, 0x00b8, 0x005c, V(0x8000), V(0x8000) },
    [AUD_REV_STUDIO_A] = { 0x1f40,
        0x0033, 0x0025, 0x70f0, 0x4fa8, V(0xbce0), 0x4410, V(0xc0f0), V(0x9c00), 0x5280, 0x4ec0,
        0x03e4, 0x031b, 0x03a4, 0x02af, 0x0372, 0x0266, 0x031c, 0x025d,
        0x025c, 0x018e, 0x022f, 0x0135, 0x01d2, 0x00b7, 0x018f, 0x00b5,
        0x00b4, 0x0080, 0x004c, 0x0026, V(0x8000), V(0x8000) },
    [AUD_REV_STUDIO_B] = { 0x4840,
        0x00b1, 0x007f, 0x70f0, 0x4fa8, V(0xbce0), 0x4510, V(0xbef0), V(0xb4c0), 0x5280, 0x4ec0,
        0x0904, 0x076b, 0x0824, 0x065f, 0x07a2, 0x0616, 0x076c, 0x05ed,
        0x05ec, 0x042e, 0x050f, 0x0305, 0x0462, 0x02b7, 0x042f, 0x0265,
        0x0264, 0x01b2, 0x0100, 0x0080, V(0x8000), V(0x8000) },
    [AUD_REV_STUDIO_C] = { 0x6fe0,
        0x00e3, 0x00a9, 0x6f60, 0x4fa8, V(0xbce0), 0x4510, V(0xbef0), V(0xa680), 0x5680, 0x52c0,
        0x0dfb, 0x0b58, 0x0d09, 0x0a3c, 0x0bd9, 0x0973, 0x0b59, 0x08da,
        0x08d9, 0x05e9, 0x07ec, 0x04b0, 0x06ef, 0x03d2, 0x05ea, 0x031d,
        0x031c, 0x0238, 0x0154, 0x00aa, V(0x8000), V(0x8000) },
    [AUD_REV_HALL] = { 0xade0,
        0x01a5, 0x0139, 0x6000, 0x5000, 0x4c00, V(0xb800), V(0xbc00), V(0xc000), 0x6000, 0x5c00,
        0x15ba, 0x11bb, 0x14c2, 0x10bd, 0x11bc, 0x0dc1, 0x11c0, 0x0dc3,
        0x0dc0, 0x09c1, 0x0bc4, 0x07c1, 0x0a00, 0x06cd, 0x09c2, 0x05c1,
        0x05c0, 0x041a, 0x0274, 0x013a, V(0x8000), V(0x8000) },
    [AUD_REV_SPACE] = { 0xf6c0,
        0x033d, 0x0231, 0x7e00, 0x5000, V(0xb400), V(0xb000), 0x4c00, V(0xb000), 0x6000, 0x5400,
        0x1ed6, 0x1a31, 0x1d14, 0x183b, 0x1bc2, 0x16b2, 0x1a32, 0x15ef,
        0x15ee, 0x1055, 0x1334, 0x0f2d, 0x11f6, 0x0c5d, 0x1056, 0x0ae1,
        0x0ae0, 0x07a2, 0x0464, 0x0232, V(0x8000), V(0x8000) },
    [AUD_REV_ECHO] = { 0x18040,
        0x0001, 0x0001, 0x7fff, 0x7fff, 0x0000, 0x0000, 0x0000, V(0x8100), 0x0000, 0x0000,
        0x1fff, 0x0fff, 0x1005, 0x0005, 0x0000, 0x0000, 0x1005, 0x0005,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x1004, 0x1002, 0x0004, 0x0002, V(0x8000), V(0x8000) },
    [AUD_REV_DELAY] = { 0x18040,
        0x0001, 0x0001, 0x7fff, 0x7fff, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x1fff, 0x0fff, 0x1005, 0x0005, 0x0000, 0x0000, 0x1005, 0x0005,
        0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000, 0x0000,
        0x1004, 0x1002, 0x0004, 0x0002, V(0x8000), V(0x8000) },
    [AUD_REV_PIPE] = { 0x3c00,
        0x0017, 0x0013, 0x70f0, 0x4fa8, V(0xbce0), 0x4510, V(0xbef0), V(0x8500), 0x5f80, 0x54c0,
        0x0371, 0x02af, 0x02e5, 0x01df, 0x02b0, 0x01d7, 0x0358, 0x026a,
        0x01d6, 0x011e, 0x012d, 0x00b1, 0x011f, 0x0059, 0x01a0, 0x00e3,
        0x0058, 0x0040, 0x0028, 0x0014, V(0x8000), V(0x8000) },
};
#undef V

/* The half-band filter: every other tap is 0 but the middle one, a half. */
enum { TAPS = 39, SIDE = 10 };
static const float g_fir[SIDE] = {      /* taps 1, 3, 5 .. from the middle outwards */
    0x2806 / 32768.0f, -0x0b90 / 32768.0f, 0x0534 / 32768.0f, -0x0268 / 32768.0f, 0x010a / 32768.0f,
    -0x0067 / 32768.0f, 0x0023 / 32768.0f, -0x000a / 32768.0f, 0x0002 / 32768.0f, -0x0001 / 32768.0f
};

enum { LINE = 0x18040 / 2 };            /* the longest room, in samples */

struct Reverb {
    int   type, delay, feedback;
    Room  room;
    int   len;                          /* samples of the room */
    int   at;                           /* where the line's address 0 is now */
    float down[2][TAPS + 1 + 2 * AUD_GRAIN];    /* what came in, the last TAPS + 1 of the grain before first */
    float up[2][SIDE * 2 + AUD_GRAIN];          /* what went out at half rate, likewise */
    float line[LINE];
};

Reverb *reverb_new(void)
{
    Reverb *r = calloc(1, sizeof *r);

    if (!r) return NULL;
    r->type = AUD_REV_OFF;
    r->delay = 127;
    r->feedback = 127;
    return r;
}

void reverb_free(Reverb *r)
{
    free(r);
}

/* The two echo rooms take their length and their return from the two parameters; at 127 they are
   the table's. */
static void set_echo(Reverb *r)
{
    if (r->type == AUD_REV_ECHO || r->type == AUD_REV_DELAY) {
        Room *m = &r->room;
        int d = r->delay * 0x1000 / 127;

        m->mLSAME = (uint16_t)(d ? 2 * d - m->dAPF1 : 0);
        m->mRSAME = (uint16_t)(d ? d - m->dAPF2 : 0);
        m->mLCOMB1 = (uint16_t)(d + m->mRCOMB1);
        m->dLSAME = (uint16_t)(d + m->dRSAME);
        m->mLAPF1 = (uint16_t)(d + m->mLAPF2);
        m->mRAPF1 = (uint16_t)(d + m->mRAPF2);
        if (r->type == AUD_REV_ECHO) m->vWALL = (int16_t)(r->feedback * -0x7f00 / 127);
    }
}

void reverb_type(Reverb *r, int type)
{
    if (type < 0 || type >= AUD_REV_COUNT) type = AUD_REV_OFF;
    if (type == r->type) return;
    r->type = type;
    memset(r->line, 0, sizeof r->line);
    memset(r->down, 0, sizeof r->down);
    memset(r->up, 0, sizeof r->up);
    r->at = 0;
    if (type != AUD_REV_OFF) {
        r->room = g_rooms[type];
        r->len = (int)(r->room.size / 2);
        set_echo(r);
    }
}

void reverb_param(Reverb *r, int delay, int feedback)
{
    r->delay = delay < 0 ? 0 : delay > 127 ? 127 : delay;
    r->feedback = feedback < 0 ? 0 : feedback > 127 ? 127 : feedback;
    set_echo(r);
}

/* full scale at most; and nothing so small that the processor would slow down over it */
static inline float stop(float v)
{
    if (v < 1e-15f && v > -1e-15f) return 0.0f;
    return v > 1.0f ? 1.0f : v < -1.0f ? -1.0f : v;
}

/* address a (in fours), k samples further, in the line as it stands */
static inline float *cell(Reverb *r, int a, int k)
{
    int i = r->at + a * 4 + k;

    if (i < 0) i += r->len;
    while (i >= r->len) i -= r->len;
    return &r->line[i];
}

/* one all-pass stage of one side */
static inline float allpass(Reverb *r, float v, int m, int d, float g)
{
    float old = *cell(r, m - d, 0);
    float in = stop(v - g * old);

    *cell(r, m, 0) = in;
    return stop(in * g + old);
}

/* one reflection: from `from` through the wall and the low pass into `to` */
static inline void reflect(Reverb *r, float in, int from, int to, float wall, float iir)
{
    float last = *cell(r, to, -1);

    *cell(r, to, 0) = stop((in + *cell(r, from, 0) * wall - last) * iir + last);
}

/* one sample of each side at half rate */
static void room_step(Reverb *r, float inl, float inr, float *outl, float *outr)
{
    const Room *m = &r->room;
    const float k = 1.0f / 32768.0f;
    float iir = m->vIIR * k, wall = m->vWALL * k;
    float c1 = m->vCOMB1 * k, c2 = m->vCOMB2 * k, c3 = m->vCOMB3 * k, c4 = m->vCOMB4 * k;
    float l, rr;

    inl *= m->vLIN * k;
    inr *= m->vRIN * k;
    reflect(r, inl, m->dLSAME, m->mLSAME, wall, iir);
    reflect(r, inr, m->dRSAME, m->mRSAME, wall, iir);
    reflect(r, inl, m->dRDIFF, m->mLDIFF, wall, iir);
    reflect(r, inr, m->dLDIFF, m->mRDIFF, wall, iir);
    l = c1 * *cell(r, m->mLCOMB1, 0) + c2 * *cell(r, m->mLCOMB2, 0)
      + c3 * *cell(r, m->mLCOMB3, 0) + c4 * *cell(r, m->mLCOMB4, 0);
    rr = c1 * *cell(r, m->mRCOMB1, 0) + c2 * *cell(r, m->mRCOMB2, 0)
       + c3 * *cell(r, m->mRCOMB3, 0) + c4 * *cell(r, m->mRCOMB4, 0);
    l = allpass(r, stop(l), m->mLAPF1, m->dAPF1, m->vAPF1 * k);
    rr = allpass(r, stop(rr), m->mRAPF1, m->dAPF1, m->vAPF1 * k);
    *outl = allpass(r, l, m->mLAPF2, m->dAPF2, m->vAPF2 * k);
    *outr = allpass(r, rr, m->mRAPF2, m->dAPF2, m->vAPF2 * k);
    if (++r->at >= r->len) r->at = 0;
}

void reverb_run(Reverb *r, const float *in, float *out, int frames, float l, float rv)
{
    float vol[2] = { l, rv };
    int half = frames / 2;

    if (r->type == AUD_REV_OFF) return;
    for (int c = 0; c < 2; c++)
        for (int i = 0; i < frames; i++) r->down[c][TAPS + 1 + i] = in[i * 2 + c];

    for (int i = 0; i < half; i++) {
        float s[2];

        for (int c = 0; c < 2; c++) {
            const float *mid = &r->down[c][TAPS + 1 + i * 2 - 19];
            float v = 0.5f * mid[0];
            for (int t = 0; t < SIDE; t++) v += g_fir[t] * (mid[t * 2 + 1] + mid[-(t * 2 + 1)]);
            s[c] = stop(v);
        }
        room_step(r, s[0], s[1], &r->up[0][SIDE * 2 + i], &r->up[1][SIDE * 2 + i]);
    }
    /* back up: the samples in between are the filter's, the others are the room's as they are */
    for (int c = 0; c < 2; c++) {
        for (int i = 0; i < half; i++) {
            const float *mid = &r->up[c][SIDE + i];
            float v = 0.0f;
            for (int t = 0; t < SIDE; t++) v += g_fir[t] * (mid[t + 1] + mid[-t]);
            out[i * 4 + c] += mid[0] * vol[c];
            out[i * 4 + 2 + c] += 2.0f * v * vol[c];
        }
        memmove(r->down[c], r->down[c] + frames, (TAPS + 1) * sizeof(float));
        memmove(r->up[c], r->up[c] + half, SIDE * 2 * sizeof(float));
    }
}
