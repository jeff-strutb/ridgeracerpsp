/* The channel packer: the chains of blocks, the stream of bits and the form a channel is saved in.

   Damaged saved data and a buffer with no block left are stopped here, where the original wrote
   outside its buffer. */
#include <string.h>
#include "system/Huffman.h"

static void SetPos(Pos *p, int blk)
{
    p->blk = blk;
    p->pos = 0;
    p->bit = 0;
}

/* A closed, empty channel. */
static void ClearChannel(Chan *c)
{
    c->mode = 0;
    c->firstBlock = 0;
    c->size = 1;
    c->putCount = 0;
    c->getCount = 0;
    c->frameOpen = 0;
    c->cleared48 = 0;
    c->zeroRun = 0;
    SetPos(&c->wr, 0);
    SetPos(&c->rd, 0);
}

/* The coder of a packer, which SetUp gives its buffer. */
void CCodec_Init(CCodec *self)
{
    CHuffman_Init(&self->huff);
}

void CCodec_Fini(CCodec *self)
{
    CHuffman_Fini(&self->huff);
}

/* @from 0x0441e4
   Takes a block from the free list; -1 when none is left. */
int CCodec_TakeBlock(CCodec *self)
{
    if (self->count == 0)
        return -1;
    self->count--;
    return self->list[self->count];
}

/* @from 0x04420c
   Returns block b to the free list. */
void CCodec_GiveBlock(CCodec *self, int b)
{
    if (b < 0 || self->count >= RR_COUNT(self->list))
        return;
    self->list[self->count] = (uint16_t)b;
    self->count++;
}

/* @from 0x044228
   The number of free blocks. */
int CCodec_FreeBlockCount(CCodec *self)
{
    return self->count;
}

/* @from 0x044230
   Clears the byte at a channel's write position. */
void CCodec_ClearWriteByte(CCodec *self, Chan c)
{
    if (c.wr.blk >= 0)
        self->data[c.wr.pos + (c.wr.blk << 8)] = 0;
}

/* @from 0x044294
   Ors bits into the byte at channel ch's write position. Once the byte holds all of its 8 bits it
   moves to the next one, taking a new block at a block's end (and noting when none is free), clears
   it and counts it. */
void CCodec_PutBits(CCodec *self, int ch, int bits, int n)
{
    Chan *c = &self->chan[ch];
    int b;

    if (c->wr.blk < 0) {
        self->overflow = 1;
        return;
    }
    self->data[c->wr.pos + (c->wr.blk << 8)] |= (uint8_t)bits;
    if (n < 8) {
        c->wr.bit = n;
        return;
    }
    c->wr.bit = 0;
    if (c->wr.pos == 255) {
        c->wr.pos = 0;
        b = CCodec_TakeBlock(self);
        if (b < 0) {
            self->overflow = 1;
        } else {
            self->next[c->wr.blk] = (uint16_t)b;
            c->wr.blk = b;
        }
    } else {
        c->wr.pos++;
    }
    CCodec_ClearWriteByte(self, *c);
    c->size++;
}

/* @from 0x0443e0
   Writes a code, held at the top of its 16 bits, to channel ch, a byte at a time. */
void CCodec_PutCode(CCodec *self, int ch, Code c)
{
    int m = self->chan[ch].wr.bit;
    int n = m + c.len;
    uint32_t w = (uint32_t)c.bits << (8 - m);
    int shift;

    for (shift = 16; n != 0; shift -= 8) {
        m = n >= 8 ? 8 : n;
        n -= m;
        CCodec_PutBits(self, ch, (uint8_t)(w >> shift), m);
    }
}

/* @from 0x04449c
   Moves a read position on by n bits, along the chain of blocks. */
void CCodec_SkipBits(CCodec *self, Pos *p, int n)
{
    p->bit += n;
    while (p->bit >= 8) {
        p->bit -= 8;
        if (p->pos == 255) {
            p->pos = 0;
            p->blk = self->next[p->blk];
        } else {
            p->pos++;
        }
    }
}

/* @from 0x044500
   The next n bits of channel c, at the bottom of the code's bits, and moves past them. */
Code CCodec_GetBits(CCodec *self, Chan *c, int n)
{
    Pos p = c->rd;
    uint32_t w = 0;
    Code r;
    int k;

    if (p.blk < 0) {
        r.bits = 0;
        r.len = n;
        return r;
    }
    for (k = 0; k < 3; k++) {
        w = w << 8 | self->data[p.pos + (p.blk << 8)];
        if (p.pos == 255) {
            p.pos = 0;
            p.blk = self->next[p.blk];
        } else {
            p.pos++;
        }
    }
    w = (w >> (8 - p.bit)) & 0xffff;
    r.bits = (uint16_t)(w << n >> 16);
    r.len = n;
    CCodec_SkipBits(self, &c->rd, n);
    return r;
}

/* @from 0x044608
   The size channel ch takes when saved: its bytes and an 11-byte header. */
int CCodec_SavedSize(CCodec *self, int ch)
{
    return self->chan[ch].size + 11;
}

/* @from 0x04461c
   Starts saving channel ch. */
void CCodec_StartSave(CCodec *self, int ch)
{
    SetPos(&self->chan[ch].rd, self->chan[ch].firstBlock);
    self->chan[ch].saveState = 12;
}

/* @from 0x044644
   The next byte of channel ch's saved form: the channel's number, its mode, the bits in its last
   byte, the number of bytes written and the number put (both low byte first), then the data; 0 once
   done. After the last byte the channel is rewound. */
int CCodec_SaveByte(CCodec *self, int ch)
{
    Chan *c = &self->chan[ch];
    uint8_t r;

    switch (c->saveState) {
    case 1:
        r = self->data[c->rd.pos + (c->rd.blk << 8)];
        if (c->rd.blk == c->wr.blk && c->rd.pos == c->wr.pos) {
            CCodec_RewindChannel(self, ch);
            c->saveState--;
        } else if (c->rd.pos == 255) {
            c->rd.pos = 0;
            c->rd.blk = self->next[c->rd.blk];
        } else {
            c->rd.pos++;
        }
        break;
    case 2: case 3: case 4: case 5:
        r = (uint8_t)((uint32_t)c->putCount >> 8 * (5 - c->saveState));
        c->saveState--;
        break;
    case 6: case 7: case 8: case 9:
        r = (uint8_t)((uint32_t)c->size >> 8 * (9 - c->saveState));
        c->saveState--;
        break;
    case 10:
        r = (uint8_t)c->wr.bit;
        c->saveState--;
        break;
    case 11:
        r = (uint8_t)c->mode;
        c->saveState--;
        break;
    case 12:
        r = (uint8_t)ch;
        c->saveState--;
        break;
    default:
        r = 0;
        break;
    }
    return r;
}

static int32_t ReadCount(const uint8_t *p)
{
    return (int32_t)((uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24);
}

/* @from 0x0447ac
   Loads saved channels from len bytes at p, the form SaveByte gives: each channel's header, then its
   data, copied into fresh blocks. Returns how many channels were loaded. */
int CCodec_LoadChannels(CCodec *self, const uint8_t *p, int len)
{
    const uint8_t *end = p + len;
    int loaded = 0;
    int ch, b, left, n;
    Chan *c;

    while (end - p >= 11 && p[0] < RR_COUNT(self->chan)) {
        ch = p[0];
        c = &self->chan[ch];
        if (c->mode != 0)
            CCodec_CloseChannel(self, ch);
        c->mode = p[1];
        c->wr.bit = p[2];
        c->size = ReadCount(p + 3);
        c->putCount = ReadCount(p + 7);
        p += 11;
        if (c->size < 0 || c->size > end - p || c->wr.bit > 7) {
            c->mode = 0;
            break;
        }
        if (c->mode == 0) {
            p += c->size;
            continue;
        }
        b = CCodec_TakeBlock(self);
        c->firstBlock = b;
        c->wr.blk = b;
        c->wr.pos = 0;
        SetPos(&c->rd, b);
        for (left = c->size; left > 0 && b >= 0; left -= n) {
            n = left > 256 ? 256 : left;
            memcpy(&self->data[b << 8], p, (size_t)n);
            p += n;
            c->wr.blk = b;
            c->wr.pos = n - 1;
            if (left > 256) {
                int nb = CCodec_TakeBlock(self);

                if (nb >= 0)
                    self->next[b] = (uint16_t)nb;
                b = nb;
            }
        }
        if (b < 0) {
            CCodec_CloseChannel(self, ch);
            break;
        }
        CCodec_RewindChannel(self, ch);
        loaded++;
    }
    return loaded;
}

/* @from 0x0449c0
   Puts byte v into channel ch; -1 once the buffer is full. */
int CCodec_PutByte(CCodec *self, int ch, uint8_t v)
{
    if (self->overflow != 0)
        return -1;
    CCodec_EncodeByte(self, ch, v);
    self->chan[ch].frameOpen = 1;
    self->chan[ch].putCount++;
    return 0;
}

/* @from 0x044a28
   Ends a frame of channel ch: writes the pending run of zeros. */
int CCodec_EndFrame(CCodec *self, int ch)
{
    CCodec_EncodeZeroRun(self, ch);
    self->chan[ch].frameOpen = 0;
    return 0;
}

/* @from 0x044a68
   The next byte of channel ch. */
int CCodec_GetByte(CCodec *self, int ch)
{
    Chan *c = &self->chan[ch];
    int r = CCodec_DecodeByte(self, c);

    c->getCount++;
    return r;
}

/* @from 0x044aa4
   Sets the packer up on n blocks of buf, at most 512: all of them free, every channel closed. */
int CCodec_SetUp(CCodec *self, uint8_t *buf, int n)
{
    int k;

    if (n > RR_COUNT(self->list))
        return -1;
    for (k = 0; k < n; k++) {
        self->list[k] = (uint16_t)(n - 1 - k);
        self->next[k] = 0;
    }
    self->count = n;
    self->data = buf;
    for (k = 0; k < RR_COUNT(self->chan); k++)
        ClearChannel(&self->chan[k]);
    self->overflow = 0;
    return 0;
}

/* @from 0x044b44
   Opens channel ch for writing in the given mode (not 0) with a fresh block; -1 when it is already
   open. */
int CCodec_OpenChannel(CCodec *self, int ch, int mode)
{
    Chan *c = &self->chan[ch];
    int b;

    if (c->mode != 0 || mode == 0)
        return -1;
    ClearChannel(c);
    c->mode = mode;
    c->ahead.w = 0;
    b = CCodec_TakeBlock(self);
    c->firstBlock = b;
    c->wr.blk = b;
    c->rd.blk = b;
    CCodec_ClearWriteByte(self, *c);
    return 0;
}

/* @from 0x044c3c
   Closes channel ch and frees its blocks. */
void CCodec_CloseChannel(CCodec *self, int ch)
{
    Chan *c = &self->chan[ch];
    int b;

    if (c->mode == 0)
        return;
    c->mode = 0;
    for (b = c->firstBlock; b != c->wr.blk; b = self->next[b])
        CCodec_GiveBlock(self, b);
    CCodec_GiveBlock(self, b);
    c->frameOpen = 0;
    self->overflow = 0;
}

/* @from 0x044cd4
   Rewinds channel ch for reading and reads its first 16 bits ahead. */
void CCodec_RewindChannel(CCodec *self, int ch)
{
    Chan *c = &self->chan[ch];

    SetPos(&c->rd, c->firstBlock);
    c->getCount = 0;
    c->zeroRun = 0;
    c->ahead.w = CCodec_GetBits(self, c, 16).bits;
}

/* @from 0x044d30
   -1 when the free blocks may not last the frame: there are fewer of them than channels being
   written whose block is nearly full. */
int CCodec_CheckFreeBlocks(CCodec *self)
{
    int n = 0;
    int k;

    for (k = 0; k < RR_COUNT(self->chan); k++) {
        const Chan *c = &self->chan[k];

        if (c->mode != 0 && c->frameOpen != 0 && c->wr.pos >= 254)
            n++;
    }
    return CCodec_FreeBlockCount(self) < n ? -1 : 0;
}

/* @from 0x044d98
   Does nothing. */
void CCodec_CodecEmptyHook(CCodec *self)
{
    (void)self;
}
