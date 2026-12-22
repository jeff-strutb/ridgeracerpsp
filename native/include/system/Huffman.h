/* Huffman.h: the replay's input coder: channels of bytes, written as Huffman codes with runs of
 * zeros coded as lengths. (Huffman.cpp, ChannelPacker.cpp, ChannelCoding.cpp, RawCoder.cpp.)
 *
 * The packer keeps up to 16 channels in one work buffer of 256-byte blocks, chained through a block
 * table and handed out from a free list. */
#ifndef SYSTEM_HUFFMAN_H
#define SYSTEM_HUFFMAN_H

#include "rr/rr_types.h"

/* A symbol's code and its length in bits. When decoding, len holds how many zeros follow. */
typedef struct Code {
    uint16_t bits;
    int32_t len;
} Code;
RR_SIZE32(Code, 0x8);

/* The codes of one length; the list ends with a zero length. */
typedef struct CodeRange {
    uint16_t len;
    uint16_t n;
    uint16_t base;                      /* the first index into the symbol table */
    uint16_t first;                     /* the first code */
} CodeRange;
RR_SIZE32(CodeRange, 0x8);

/* Symbols 0..255 are runs of 1..256 zeros, 256 and on the bytes. */
extern const Code g_huffmanCodes[512] RR_DATA(0x1d1d04);
extern const CodeRange g_huffmanRanges[14] RR_DATA(0x1d2d04);
extern uint16_t g_huffmanSymbols[512];  /* the symbol of each code, built by CHuffman_Init */

/* Is::CHuffman. It has no data of its own but the original's vtable pointer. */
typedef struct CHuffman {
    const void *vt;
} CHuffman;
RR_SIZE32(CHuffman, 0x4);

void CHuffman_Init(CHuffman *self);
void CHuffman_Fini(CHuffman *self);
void CHuffman_BuildSymbolTable(CHuffman *self);
Code CHuffman_Encode(CHuffman *self, uint8_t byte, uint8_t sym);     /* sym counts when byte is 0 */
void CHuffman_HuffmanEmptyHook(CHuffman *self);
int  CHuffman_Decode(CHuffman *self, Code *c);

/* A position in a channel's block chain. */
typedef struct Pos {
    int32_t blk, pos, bit;
} Pos;
RR_SIZE32(Pos, 0xc);

typedef union CodecWord {
    uint32_t w;
    uint16_t h[2];
    uint8_t b[4];
} CodecWord;

/* One channel. */
typedef struct Chan {
    int32_t mode;                       /* 0 closed */
    int32_t firstBlock;
    Pos wr, rd;
    int32_t size;                       /* bytes written */
    int32_t putCount, getCount;         /* bytes put and got, before coding */
    int32_t frameOpen;
    char cleared48;
    int32_t zeroRun;                    /* pending */
    int32_t saveState;                  /* of SaveByte */
    CodecWord ahead;                    /* bits read ahead */
} Chan;
RR_SIZE32(Chan, 0x40);
RR_OFF32(Chan, zeroRun, 0x34);

typedef struct CCodec {
    uint16_t list[512];                 /* the free blocks */
    int32_t count;
    uint16_t next[512];                 /* the block after each block */
    uint8_t *data;
    Chan chan[16];
    CHuffman huff;
    int32_t overflow;
} CCodec;
RR_SIZE32(CCodec, 0xc10);

void CCodec_Init(CCodec *self);
void CCodec_Fini(CCodec *self);
int  CCodec_TakeBlock(CCodec *self);
void CCodec_GiveBlock(CCodec *self, int b);
int  CCodec_FreeBlockCount(CCodec *self);
void CCodec_ClearWriteByte(CCodec *self, Chan c);
void CCodec_PutBits(CCodec *self, int ch, int bits, int n);
void CCodec_PutCode(CCodec *self, int ch, Code c);
void CCodec_SkipBits(CCodec *self, Pos *p, int n);
Code CCodec_GetBits(CCodec *self, Chan *c, int n);
int  CCodec_SavedSize(CCodec *self, int ch);
void CCodec_StartSave(CCodec *self, int ch);
int  CCodec_SaveByte(CCodec *self, int ch);
int  CCodec_LoadChannels(CCodec *self, const uint8_t *p, int len);      /* how many were loaded */
int  CCodec_PutByte(CCodec *self, int ch, uint8_t v);
int  CCodec_EndFrame(CCodec *self, int ch);
int  CCodec_GetByte(CCodec *self, int ch);
int  CCodec_SetUp(CCodec *self, uint8_t *buf, int n);                   /* n blocks, at most 512 */
int  CCodec_OpenChannel(CCodec *self, int ch, int mode);
void CCodec_CloseChannel(CCodec *self, int ch);
void CCodec_RewindChannel(CCodec *self, int ch);
int  CCodec_CheckFreeBlocks(CCodec *self);
void CCodec_CodecEmptyHook(CCodec *self);
int  CCodec_EncodeByte(CCodec *self, int ch, uint8_t v);
int  CCodec_EncodeZeroRun(CCodec *self, int ch);
int  CCodec_DecodeByte(CCodec *self, Chan *c);

/* The plain 9-bit coder. Nothing in the game calls it. */
Code CRawCoder_Encode(uint8_t run, uint8_t sym);
int  CRawCoder_Decode(Code *c);

#endif
