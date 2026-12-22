/* The channel coding: bytes and runs of zeros to Huffman codes and back. */
#include "system/Huffman.h"

/* Writes one symbol's code, moved to the top of its 16 bits. */
static void PutSymbol(CCodec *self, int ch, uint8_t byte, uint8_t sym)
{
    Code k = CHuffman_Encode(&self->huff, byte, sym);

    k.bits = (uint16_t)(k.bits << (16 - k.len));
    CCodec_PutCode(self, ch, k);
}

/* @from 0x044e5c
   Writes byte v to channel ch. Zeros are counted into a run, written when it reaches 256; any other
   byte first writes the pending run, then its own code. */
int CCodec_EncodeByte(CCodec *self, int ch, uint8_t v)
{
    Chan *c = &self->chan[ch];

    if (v != 0) {
        if (c->zeroRun != 0) {
            PutSymbol(self, ch, 0, (uint8_t)(c->zeroRun - 1));
            c->zeroRun = 0;
        }
        PutSymbol(self, ch, v, 0);
        return 1;
    }
    c->zeroRun++;
    if (c->zeroRun < 256)
        return 1;
    PutSymbol(self, ch, 0, (uint8_t)(c->zeroRun - 1));
    c->zeroRun -= 256;
    return 1;
}

/* @from 0x044fcc
   Writes channel ch's pending run of zeros. */
int CCodec_EncodeZeroRun(CCodec *self, int ch)
{
    Chan *c = &self->chan[ch];

    if (c->zeroRun != 0) {
        PutSymbol(self, ch, 0, (uint8_t)(c->zeroRun - 1));
        c->zeroRun = 0;
    }
    return 1;
}

/* @from 0x04506c
   The next byte of channel c: from the run in hand, or by decoding the bits read ahead and reading
   on. */
int CCodec_DecodeByte(CCodec *self, Chan *c)
{
    Code q;
    int len, r;

    if (c->zeroRun != 0) {
        c->zeroRun--;
        return 0;
    }
    q.bits = c->ahead.h[0];
    len = CHuffman_Decode(&self->huff, &q);
    c->zeroRun = q.len;
    r = (uint8_t)q.bits;
    q = CCodec_GetBits(self, c, len);
    c->ahead.w <<= len;
    c->ahead.w = (uint16_t)(c->ahead.h[0] | q.bits);
    return r;
}
