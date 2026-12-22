/* The plain coder with the Huffman coder's interface: every symbol takes 9 bits, a byte as itself
   and a run of zeros as 0x100 and its length. Nothing in the game calls it. */
#include "system/Huffman.h"

/* @from 0x045128
   The code of a run of zeros (when run is given) or of a byte. */
Code CRawCoder_Encode(uint8_t run, uint8_t sym)
{
    Code r;

    r.bits = run ? (uint16_t)(run | 0x100) : sym;
    r.len = 9;
    return r;
}

/* @from 0x045168
   Decodes the 9 bits at the top of c->bits into a byte (bits) or a run of zeros (len). Returns 9. */
int CRawCoder_Decode(Code *c)
{
    uint32_t w = (uint32_t)c->bits << 9;
    uint8_t low = (uint8_t)(w >> 16);

    if (w >> 24) {
        c->len = 0;
        c->bits = low;
    } else {
        c->bits = 0;
        c->len = low;
    }
    return 9;
}
