/* The channel coding: bytes and zero runs to Huffman codes and back (retail 0x044e5c to
   0x045128). */

#include "Huffman.h"

/* @implements 0x044e5c us _ZN6CCodec10EncodeByteEih
   WHAT IT DOES: Writes byte v to channel ch: zero bytes are counted into a run (written as a run
   code every 256), any other byte first writes the pending run, then its own code. */
int CCodec::EncodeByte(int ch, unsigned char v)
{
    Chan *c = &chan[ch];
    Code k;
    if (v != 0) {
        if (c->zeroRun != 0) {
            k = huff.Encode(0, c->zeroRun - 1);
            k.bits <<= 16 - k.len;
            PutCode(ch, k);
            c->zeroRun = 0;
        }
        k = huff.Encode(v, 0);
        k.bits <<= 16 - k.len;
        PutCode(ch, k);
        return 1;
    }
    c->zeroRun++;
    if (c->zeroRun < 256)
        return 1;
    k = huff.Encode(0, c->zeroRun - 1);
    k.bits <<= 16 - k.len;
    PutCode(ch, k);
    c->zeroRun -= 256;
    return 1;
}

/* @implements 0x044fcc us _ZN6CCodec13EncodeZeroRunEi
   WHAT IT DOES: Writes a pending zero run of channel ch. */
int CCodec::EncodeZeroRun(int ch)
{
    Chan *c = &chan[ch];
    Code k;
    if (c->zeroRun != 0) {
        k = huff.Encode(0, c->zeroRun - 1);
        k.bits <<= 16 - k.len;
        PutCode(ch, k);
        c->zeroRun = 0;
    }
    return 1;
}

/* @draft 0x04506c us _ZN6CCodec10DecodeByteEP4Chan
   WHAT IT DOES: Reads the next byte of channel c: from a pending zero run, or by decoding the
   bits read ahead and refilling them.
   Remaining difference: 4 words, the last refill: which of the two copies of the code length is
   made first, and a1 and a2 in its halfword. It is one cause: with the halfword in a2, the copy
   to a2 gains a dependent in the second scheduling pass and goes first. Here the halfword is
   loaded after the shifted word is stored, so a1 is free for it. */
int CCodec::DecodeByte(Chan *c)
{
    int r = 0;
    if (c->zeroRun != 0) {
        c->zeroRun--;
    } else {
        Code q;
        q.bits = c->ahead.h[0];
        int len = huff.Decode(&q);
        c->zeroRun = q.len;
        r = (unsigned char)q.bits;
        q = GetBits(c, len);
        c->ahead.w <<= len;
        c->ahead.h[1] = 0;
        c->ahead.h[0] |= q.bits;
    }
    return r;
}
