/* The Huffman coder (retail 0x043f7c to 0x0441e4). */

#include "Huffman.h"

/* @implements 0x043f7c us _ZN2Is8CHuffmanC2Ev
   WHAT IT DOES: Makes the coder and builds its symbol table.
   @implements 0x043fa4 us _ZN2Is8CHuffmanC1Ev
   WHAT IT DOES: The same, as the complete-object constructor. */
CHuffman::CHuffman()
{
    BuildSymbolTable();
}

/* @implements 0x043fcc us _ZN2Is8CHuffmanD2Ev
   WHAT IT DOES: Destroys the coder.
   @implements 0x043fdc us _ZN2Is8CHuffmanD1Ev
   WHAT IT DOES: Destroys the coder.
   @implements 0x043fec us _ZN2Is8CHuffmanD0Ev
   WHAT IT DOES: Destroys the coder and frees it. */
CHuffman::~CHuffman() {}

/* @implements 0x044014 us _ZN2Is8CHuffman16BuildSymbolTableEv
   WHAT IT DOES: Builds the symbol table: for every code of every length, finds the symbol with
   that code and length and records it at the code's index. */
void CHuffman::BuildSymbolTable()
{
    for (int k = 0; g_huffmanRanges[k].len != 0; k++) {
        int first = g_huffmanRanges[k].first;
        for (int j = 0; j < g_huffmanRanges[k].n; j++) {
            int s;
            for (s = 0; s < 512; s++) {
                if (g_huffmanCodes[s].len == g_huffmanRanges[k].len && g_huffmanCodes[s].bits == first + j)
                    break;
            }
            g_huffmanSymbols[g_huffmanRanges[k].base + j] = s;
        }
    }
}

/* @implements 0x0440e0 us _ZN2Is8CHuffman6EncodeEhh
   WHAT IT DOES: The code of a zero run (run - 1 + 256, when run is given) or of a byte. */
Code CHuffman::Encode(unsigned char run, unsigned char sym)
{
    int s = run | 0x100;
    if (run == 0)
        s = sym;
    return g_huffmanCodes[s];
}

/* @implements 0x044120 us HuffmanEmptyHook
   WHAT IT DOES: Nothing. */
void CHuffman::HuffmanEmptyHook() {}

/* @implements 0x044128 us _ZN2Is8CHuffman6DecodeEP4Code
   WHAT IT DOES: Decodes the code at the top of c->bits: stores the byte in bits (and 0 in len)
   or the zero-run length in len (and 0 in bits) and returns the code's length; for an invalid
   code, a run of 1 and length 16. */
int CHuffman::Decode(Code *c)
{
    int v = c->bits;
    for (int k = 0; g_huffmanRanges[k].len != 0; k++) {
        int x = v >> (16 - g_huffmanRanges[k].len);
        if (x < g_huffmanRanges[k].first + g_huffmanRanges[k].n) {
            int s = g_huffmanSymbols[g_huffmanRanges[k].base + (x - g_huffmanRanges[k].first)];
            if (s & 0x100) {
                c->bits = s & 0xff;
                c->len = 0;
            } else {
                c->len = s & 0xff;
                c->bits = 0;
            }
            return g_huffmanRanges[k].len;
        }
    }
    c->len = 1;
    c->bits = 0;
    return 16;
}
