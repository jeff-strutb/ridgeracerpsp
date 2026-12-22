/* The Huffman coder. The first 256 symbols are runs of 1 to 256 zeros, the others the bytes. */
#include <stdlib.h>
#include "system/Huffman.h"

uint16_t g_huffmanSymbols[512];

/* @from 0x043f7c 0x043fa4
   Makes the coder and builds its symbol table. */
void CHuffman_Init(CHuffman *self)
{
    self->vt = NULL;
    CHuffman_BuildSymbolTable(self);
}

/* @from 0x043fcc 0x043fdc 0x043fec
   Nothing to release. */
void CHuffman_Fini(CHuffman *self)
{
    (void)self;
}

/* @from 0x044014
   For every code of every length, finds the symbol with that code and length and records it at the
   code's index. */
void CHuffman_BuildSymbolTable(CHuffman *self)
{
    const CodeRange *r;
    int j, s;

    (void)self;
    for (r = g_huffmanRanges; r->len != 0; r++) {
        for (j = 0; j < r->n; j++) {
            for (s = 0; s < 512; s++)
                if (g_huffmanCodes[s].len == r->len && g_huffmanCodes[s].bits == r->first + j)
                    break;
            g_huffmanSymbols[r->base + j] = (uint16_t)s;
        }
    }
}

/* @from 0x0440e0
   The code of a byte, or, when the byte is 0, of a run of sym + 1 zeros. */
Code CHuffman_Encode(CHuffman *self, uint8_t byte, uint8_t sym)
{
    (void)self;
    return g_huffmanCodes[byte ? byte | 0x100 : sym];
}

/* @from 0x044120
   Does nothing. */
void CHuffman_HuffmanEmptyHook(CHuffman *self)
{
    (void)self;
}

/* @from 0x044128
   Decodes the code at the top of c->bits: a byte into bits, with 0 in len, or a run's zeros after
   the first into len, with 0 in bits. Returns the code's length. An invalid code gives a run of
   two and the length 16. */
int CHuffman_Decode(CHuffman *self, Code *c)
{
    const CodeRange *r;
    int v = c->bits;
    int x, s;

    (void)self;
    for (r = g_huffmanRanges; r->len != 0; r++) {
        x = v >> (16 - r->len);
        if (x < r->first + r->n) {
            s = g_huffmanSymbols[r->base + (x - r->first)];
            if (s & 0x100) {
                c->bits = s & 0xff;
                c->len = 0;
            } else {
                c->len = s & 0xff;
                c->bits = 0;
            }
            return r->len;
        }
    }
    c->len = 1;
    c->bits = 0;
    return 16;
}
