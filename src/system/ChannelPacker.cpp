/* The channel packer: the block chains, the bit stream and the saved form (retail 0x0441e4 to
   0x044e5c). */

#include "Huffman.h"

extern "C" {
void ios_baseInit_ctor(void *) __asm__("_ZNSt8ios_base4InitC1Ev");
void ios_baseInit_dtor(void *) __asm__("_ZNSt8ios_base4InitD1Ev");
}

/* The object made by the library at startup. */
struct CLibObject {
    CLibObject() { ios_baseInit_ctor(this); }
    ~CLibObject() { ios_baseInit_dtor(this); }
    char p0[1024];
};

/* @implements 0x0441e4 us _ZN6CCodec9TakeBlockEv
   WHAT IT DOES: Takes a block from the free list; -1 when none is left. */
int CCodec::TakeBlock()
{
    int r = -1;
    if (count != 0) {
        count--;
        r = list[count];
    }
    return r;
}

/* @implements 0x04420c us _ZN6CCodec9GiveBlockEi
   WHAT IT DOES: Returns block b to the free list. */
void CCodec::GiveBlock(int b)
{
    list[count] = b;
    count++;
}

/* @implements 0x044228 us _ZN6CCodec14FreeBlockCountEv
   WHAT IT DOES: The number of free blocks. */
int CCodec::FreeBlockCount()
{
    return count;
}

/* @implements 0x044230 us _ZN6CCodec14ClearWriteByteE4Chan
   WHAT IT DOES: Clears the byte at a channel's write position. */
void CCodec::ClearWriteByte(Chan c)
{
    data[c.wr.pos + (c.wr.blk << 8)] = 0;
}

/* @implements 0x044294 us _ZN6CCodec7PutBitsEiii
   WHAT IT DOES: Ors bits into the byte at channel ch's write position; once the byte holds n of
   8 bits it moves to the next byte, taking a new block at a block's end (flagging overflow when
   none is free), clears it and counts it. */
void CCodec::PutBits(int ch, int bits, int n)
{
    int b = chan[ch].wr.pos + (chan[ch].wr.blk << 8);
    unsigned char *p = &data[b];
    bits |= *p;
    *p = bits;
    if (n < 8) {
        chan[ch].wr.bit = n;
        return;
    }
    chan[ch].wr.bit = 0;
    if (chan[ch].wr.pos == 255) {
        chan[ch].wr.pos = 0;
        b = TakeBlock();
        if (b < 0) {
            overflow = 1;
        } else {
            int old = chan[ch].wr.blk;
            chan[ch].wr.blk = b;
            next[old] = b;
        }
        ClearWriteByte(chan[ch]);
        chan[ch].size++;
    } else {
        chan[ch].wr.pos++;
        ClearWriteByte(chan[ch]);
        chan[ch].size++;
    }
}

/* @draft 0x0443e0 us _ZN6CCodec7PutCodeEi4Code
   WHAT IT DOES: Writes a left-aligned code of c.len bits to channel ch, a byte at a time.
   Remaining difference: 3 words: the 8 of the loop shares the minimum's register (a0), retail
   has it in v1; with a name of its own the loop pass moves it out of the loop. m = 8 and then
   if (n < m) m = n stays a compare and branch: the compiler does not make a minimum of it. */
void CCodec::PutCode(int ch, Code c)
{
    Word w;
    w.Set(c.bits);
    int m = chan[ch].wr.bit;
    int n = m + c.len;
    m = 8 - m;
    w.w <<= m;
    for (int k = 2; n != 0; k--) {
        m = 8;
        m = n < m ? n : m;
        n -= m;
        PutBits(ch, w.b[k], m);
    }
}

/* @implements 0x04449c us _ZN6CCodec8SkipBitsEP3Posi
   WHAT IT DOES: Moves a read position on by n bits, following the block chain. */
void CCodec::SkipBits(Pos *p, int n)
{
    p->bit += n;
    while (p->bit >= 8) {
        p->bit -= 8;
        if (p->pos == 255) {
            p->pos = 0;
            p->blk = next[p->blk];
        } else {
            p->pos++;
        }
    }
}

/* @implements 0x044500 us _ZN6CCodec7GetBitsEP4Chani
   WHAT IT DOES: Reads the next n bits of channel c (right-aligned) and moves past them. */
Code CCodec::GetBits(Chan *c, int n)
{
    Pos p = c->rd;
    Word w;
    int k;
    w.b[3] = 0;
    for (k = 2; k >= 0; k--) {
        w.b[k] = data[p.pos + (p.blk << 8)];
        if (p.pos == 255) {
            p.pos = 0;
            p.blk = next[p.blk];
        } else {
            p.pos++;
        }
    }
    k = 8 - p.bit;
    w.w >>= k;
    w.h[1] = 0;
    w.w <<= n;
    Code r;
    r.bits = w.h[1];
    r.len = n;
    SkipBits(&c->rd, n);
    return r;
}

/* @implements 0x044608 us _ZN6CCodec9SavedSizeEi
   WHAT IT DOES: The size channel ch takes when saved: its bytes plus an 11-byte header. */
int CCodec::SavedSize(int ch)
{
    return chan[ch].size + 11;
}

/* @implements 0x04461c us _ZN6CCodec9StartSaveEi
   WHAT IT DOES: Starts saving channel ch: rewinds it and sets the serialiser to its first
   state. */
void CCodec::StartSave(int ch)
{
    chan[ch].rd.Set(chan[ch].firstBlock);
    chan[ch].saveState = 12;
}

/* @draft 0x044644 us _ZN6CCodec8SaveByteEi
   WHAT IT DOES: The next byte of channel ch's saved form: a serialiser that gives the channel
   number, its flag, its bit count, the written and put byte counts, then the data bytes; 0 once
   done (and after the last data byte it rewinds the channel).
   Remaining difference: 17 words: the result and the channel base swap s0 and s1 (priorities 374
   and 344; retail's are the other way round). The result's life is 50 insns, counted twice for
   each of the two r = 0 that come before its other values: 5 more insns of life, or 2 fewer in
   the base's 18, would turn them round. */
int CCodec::SaveByte(int ch)
{
    unsigned char r = 0;
    Word t;
    switch (chan[ch].saveState) {
    case 0:
        r = 0;
        break;
    case 1:
        r = data[chan[ch].rd.pos + (chan[ch].rd.blk << 8)];
        if (chan[ch].rd.blk == chan[ch].wr.blk && chan[ch].rd.pos == chan[ch].wr.pos) {
            RewindChannel(ch);
            chan[ch].saveState--;
        } else if (chan[ch].rd.pos == 255) {
            chan[ch].rd.pos = 0;
            chan[ch].rd.blk = next[chan[ch].rd.blk];
        } else {
            chan[ch].rd.pos++;
        }
        break;
    case 2:
    case 3:
    case 4:
    case 5:
        t.w = chan[ch].putCount;
        r = t.b[5 - chan[ch].saveState];
        chan[ch].saveState--;
        break;
    case 6:
    case 7:
    case 8:
    case 9:
        t.w = chan[ch].size;
        r = t.b[9 - chan[ch].saveState];
        chan[ch].saveState--;
        break;
    case 10:
        r = chan[ch].wr.bit;
        chan[ch].saveState--;
        break;
    case 11:
        r = chan[ch].mode;
        chan[ch].saveState--;
        break;
    case 12:
        r = ch;
        chan[ch].saveState--;
        break;
    }
    return r;
}

/* @implements 0x0447ac us _ZN6CCodec12LoadChannelsEPhi
   WHAT IT DOES: Loads saved channels from len bytes at p (the form SaveByte gives): each
   channel's header, then its data copied into fresh blocks. Returns how many channels were
   loaded. */
int CCodec::LoadChannels(unsigned char *p, int len)
{
    unsigned char *end = p + len;
    int n = 0;
    while (p != end) {
        int ch = *p++;
        Chan *c = &chan[ch];
        if (c->mode != 0)
            CloseChannel(ch);
        c->mode = *p++;
        c->wr.bit = *p++;
        unsigned char w[4];
        w[0] = *p++;
        w[1] = *p++;
        w[2] = *p++;
        w[3] = *p++;
        c->size = *(int *)w;
        w[0] = *p++;
        w[1] = *p++;
        w[2] = *p++;
        w[3] = *p++;
        c->putCount = *(int *)w;
        if (c->mode == 0) {
            p += c->size;
            continue;
        }
        int b = TakeBlock();
        c->firstBlock = b;
        c->rd.Set(b);
        int left = c->size;
        int k;
        while (left != 0) {
            if (left > 256) {
                unsigned char *d = &data[c->rd.blk << 8];
                for (k = 0; k < 256; k++)
                    *d++ = *p++;
                int nb = TakeBlock();
                next[c->rd.blk] = nb;
                c->rd.blk = nb;
                left -= 256;
            } else {
                c->wr.pos = left - 1;
                unsigned char *d = &data[c->rd.blk << 8];
                for (k = 0; k < left; k++)
                    *d++ = *p++;
                c->wr.blk = c->rd.blk;
                left = 0;
            }
        }
        RewindChannel(ch);
        n++;
    }
    return n;
}

/* @implements 0x0449c0 us _ZN6CCodec7PutByteEih
   WHAT IT DOES: Puts byte v into channel ch (-1 once the buffer has overflowed). */
int CCodec::PutByte(int ch, unsigned char v)
{
    if (overflow != 0)
        return -1;
    EncodeByte(ch, v);
    chan[ch].frameOpen = 1;
    chan[ch].putCount++;
    return 0;
}

/* @implements 0x044a28 us _ZN6CCodec8EndFrameEi
   WHAT IT DOES: Ends a frame of channel ch: writes out a pending zero run. */
int CCodec::EndFrame(int ch)
{
    EncodeZeroRun(ch);
    chan[ch].frameOpen = 0;
    return 0;
}

/* @implements 0x044a68 us _ZN6CCodec7GetByteEi
   WHAT IT DOES: Gets the next byte of channel ch. */
int CCodec::GetByte(int ch)
{
    Chan *c = &chan[ch];
    int r = DecodeByte(c);
    c->getCount++;
    return r;
}

/* @implements 0x044aa4 us _ZN6CCodec5SetUpEPhi
   WHAT IT DOES: Sets the packer up on n blocks of buf (at most 512): all blocks free, every
   channel closed. */
int CCodec::SetUp(unsigned char *buf, int n)
{
    if (n > 512)
        return -1;
    for (int k = 0; k < n; k++) {
        list[k] = n - 1 - k;
        next[k] = 0;
    }
    count = n;
    data = buf;
    for (int c = 0; c < 16; c++)
        chan[c].Init();
    overflow = 0;
    return 0;
}

/* @implements 0x044b44 us _ZN6CCodec11OpenChannelEii
   WHAT IT DOES: Opens channel ch for writing in the given mode (non-zero) with a fresh block;
   -1 when it is already open. */
int CCodec::OpenChannel(int ch, int mode)
{
    if (chan[ch].mode != 0 || mode == 0)
        return -1;
    Chan *c = &chan[ch];
    c->mode = 0;
    c->firstBlock = 0;
    c->size = 1;
    c->putCount = 0;
    c->getCount = 0;
    c->frameOpen = 0;
    c->cleared48 = 0;
    c->zeroRun = 0;
    c->wr.Clear();
    c->rd.Clear();
    chan[ch].mode = mode;
    chan[ch].ahead.w = 0;
    int b = TakeBlock();
    c->rd.blk = c->wr.blk = c->firstBlock = b;
    ClearWriteByte(*c);
    return 0;
}

/* @implements 0x044c3c us _ZN6CCodec12CloseChannelEi
   WHAT IT DOES: Closes channel ch and frees its blocks. */
void CCodec::CloseChannel(int ch)
{
    if (chan[ch].mode == 0)
        return;
    int b = chan[ch].firstBlock;
    chan[ch].mode = 0;
    while (chan[ch].wr.blk != b) {
        GiveBlock(b);
        b = next[b];
    }
    GiveBlock(b);
    chan[ch].frameOpen = 0;
    overflow = 0;
}

/* @implements 0x044cd4 us _ZN6CCodec13RewindChannelEi
   WHAT IT DOES: Rewinds channel ch for reading and reads its first 16 bits ahead. */
void CCodec::RewindChannel(int ch)
{
    chan[ch].rd.Set(chan[ch].firstBlock);
    chan[ch].getCount = 0;
    chan[ch].zeroRun = 0;
    Code r;
    r = GetBits(&chan[ch], 16);
    Word *m = &chan[ch].ahead;
    m->h[1] = 0;
    m->h[0] = r.bits;
}

/* @implements 0x044d30 us _ZN6CCodec15CheckFreeBlocksEv
   WHAT IT DOES: -1 when the free blocks may not last the frame (fewer than the open, written
   channels whose block is nearly full), else 0. */
int CCodec::CheckFreeBlocks()
{
    int n = 0;
    for (int k = 0; k < 16; k++) {
        if (chan[k].mode != 0 && chan[k].frameOpen != 0 && chan[k].wr.pos >= 254)
            n++;
    }
    if (FreeBlockCount() < n)
        return -1;
    return 0;
}

/* @implements 0x044d98 us CodecEmptyHook
   WHAT IT DOES: Nothing. */
void CCodec::CodecEmptyHook() {}

/* @implements 0x044da0 us __static_initialization_and_destruction_0
   WHAT IT DOES: Makes (and at exit destroys) the library object below.
   @implements 0x044e1c us _GLOBAL__I
   WHAT IT DOES: Static construction of this object file.
   @implements 0x044e3c us _GLOBAL__D
   WHAT IT DOES: Static destruction of this object file. */
CLibObject g_huffmanIosInit;
