/* The Huffman coder and the channel packer (retail 0x043f7c to 0x045128). The packer keeps up
   to 16 byte channels in one work buffer of 256-byte blocks, chained through a block table and
   handed out from a free list. A channel is written as Huffman codes of its bytes, with runs of
   zero bytes coded as run lengths; it is read back by decoding the same codes. Is::CHuffman
   holds no data of its own: its tables are global (g_huffmanCodes, a code and length per symbol;
   g_huffmanRanges, the canonical code ranges per length; g_huffmanSymbols, the symbol of each code, built by
   the constructor). The channel functions after the static initialisation are inline methods
   emitted out of line. */

extern "C" {
void ios_baseInit_ctor(void *) __asm__("_ZNSt8ios_base4InitC1Ev");
void ios_baseInit_dtor(void *) __asm__("_ZNSt8ios_base4InitD1Ev");
}

/* A symbol's code: the code left-aligned or right-aligned in 16 bits and its length. When
   decoding, len holds the zero-run length instead. */
struct Code {
    unsigned short bits;
    int len;
};

/* The codes of one length: the length, how many, the first index into the symbol table and the
   first code. The list ends with a zero length. */
struct CodeRange {
    unsigned short len;
    unsigned short n;
    unsigned short base;
    unsigned short first;
};

extern Code g_huffmanCodes[];
extern CodeRange g_huffmanRanges[];
extern unsigned short g_huffmanSymbols[];

namespace Is {
class CHuffman {
public:
    CHuffman();
    virtual ~CHuffman();
    void BuildSymbolTable();
    Code Encode(unsigned char run, unsigned char sym);
    void HuffmanEmptyHook();
    int Decode(Code *c);
};
}

using namespace Is;

/* A position in a channel's block chain: block, byte in the block and bit in the byte. */
struct Pos {
    int blk;
    int pos;
    int bit;
    void Set(int b)
    {
        blk = b;
        pos = 0;
        bit = 0;
    }
    void Clear()
    {
        blk = 0;
        pos = 0;
        bit = 0;
    }
};

union Word {
    unsigned int Get() { return w; }
    void Set(unsigned short v)
    {
        h[1] = 0;
        h[0] = v;
    }
    unsigned int w;
    unsigned short h[2];
    unsigned char b[4];
};

/* One channel of the packer. */
struct Chan {
    int mode;
    int firstBlock;     /* first block */
    Pos wr;
    Pos rd;
    int size;    /* bytes written */
    int putCount;    /* bytes put */
    int getCount;    /* bytes read */
    int frameOpen;
    char cleared48;
    int zeroRun;    /* zero run */
    int saveState;    /* state of the serialiser */
    Word ahead;   /* bits read ahead */
    void Init()
    {
        mode = 0;
        firstBlock = 0;
        size = 1;
        putCount = 0;
        getCount = 0;
        frameOpen = 0;
        cleared48 = 0;
        zeroRun = 0;
        wr.Clear();
        rd.Clear();
        ahead.w = 0;
    }
};

class CCodec {
public:
    int TakeBlock();
    void GiveBlock(int b);
    int FreeBlockCount();
    void ClearWriteByte(Chan c);
    void PutBits(int ch, int bits, int n);
    void PutCode(int ch, Code c);
    void SkipBits(Pos *p, int n);
    Code GetBits(Chan *c, int n);
    int SavedSize(int ch);
    void StartSave(int ch);
    int SaveByte(int ch);
    int LoadChannels(unsigned char *p, int len);
    int PutByte(int ch, unsigned char v);
    int EndFrame(int ch);
    int GetByte(int ch);
    int SetUp(unsigned char *buf, int n);
    int OpenChannel(int ch, int mode);
    void CloseChannel(int ch);
    void RewindChannel(int ch);
    int CheckFreeBlocks();
    void CodecEmptyHook();
    __attribute__((noinline)) int EncodeByte(int ch, unsigned char v)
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
    __attribute__((noinline)) int EncodeZeroRun(int ch)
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
    __attribute__((noinline)) int DecodeByte(Chan *c)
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

    unsigned short list[512];
    int count;
    unsigned short next[512];
    unsigned char *data;
    Chan chan[16];
    CHuffman huff;
    int overflow;
};

/* The object made by the library at startup. */
struct CLibObject {
    CLibObject() { ios_baseInit_ctor(this); }
    ~CLibObject() { ios_baseInit_dtor(this); }
    char p0[1024];
};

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

/* @draft 0x044294 us _ZN6CCodec7PutBitsEiii
   WHAT IT DOES: Ors bits into the byte at channel ch's write position; once the byte holds n of
   8 bits it moves to the next byte, taking a new block at a block's end (flagging overflow when
   none is free), clears it and counts it.
   Remaining difference: register choice only (the block number from the free list in a1, the byte offset in a1 and the buffer in v1).
   lreg (nmG): local-alloc ties pos->offset (qty A, 4 refs over 4 insns) and data->p (qty B, 5 refs over 9 insns); A's higher priority takes v1, B gets a1, the byte t0; retail needs B ahead of A. */
void CCodec::PutBits(int ch, int bits, int n)
{
    unsigned char *p = &data[chan[ch].wr.pos + (chan[ch].wr.blk << 8)];
    bits |= *p;
    *p = bits;
    if (n < 8) {
        chan[ch].wr.bit = n;
        return;
    }
    chan[ch].wr.bit = 0;
    if (chan[ch].wr.pos == 255) {
        chan[ch].wr.pos = 0;
        int b = TakeBlock();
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
   Remaining difference: 200 bytes against 188. Retail clamps with min to an 8 loaded inside
   the loop and keeps the byte pointer from sp+16 plus the count; here the clamp is a compare
   and the pointer is counted back. An inline Min(n, 8) gives the min and the pointer, but the 8
   moves out of the loop into a saved register (196 bytes). */
void CCodec::PutCode(int ch, Code c)
{
    Word w;
    w.h[1] = 0;
    w.h[0] = c.bits;
    int n = chan[ch].wr.bit + c.len;
    w.w <<= 8 - chan[ch].wr.bit;
    for (int k = 2; n != 0; k--) {
        int m;
        if (n < 8)
            m = n;
        else
            m = 8;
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
   Remaining difference: the result and the channel base swap s0 and s1. Both are global-alloc pseudos; the base is a cse-made (higher-numbered) pseudo, so a priority tie would go to r: retail's base must outrank r on refs/live length, i.e. r is referenced less or lives shorter there. */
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

/* The channel coding methods, inline and emitted out of line after the static
   initialisation.
   @draft 0x044e5c us _ZN6CCodec10EncodeByteEih
   WHAT IT DOES: Writes byte v to channel ch: zero bytes are counted into a run (written as a run
   code every 256), any other byte first writes the pending run, then its own code.
   @draft 0x044fcc us _ZN6CCodec13EncodeZeroRunEi
   WHAT IT DOES: Writes a pending zero run of channel ch.
   @draft 0x04506c us _ZN6CCodec10DecodeByteEP4Chan
   WHAT IT DOES: Reads the next byte of channel c: from a pending zero run, or by decoding the
   bits read ahead and refilling them.
   Remaining difference: scheduling of each code alignment (16 - len computed into a1 before the argument moves in retail).
   Remaining difference: as EncodeByte, the scheduling of the code alignment (EncodeZeroRun, 2026-11-16:
   retail computes 16 - len into a1 before the argument moves and stores the dead 16(sp) copy
   of the call's result after the shift; in our sched1 region those copies (insns 38/39,
   priority 3 and 11) go first and v0 is free for the subtraction. Not yet a source lever.)
   Remaining difference: the order of the two copies of the code length (argument and saved register) and one register choice.
   (DecodeByte, 2026-11-16: sched2 ties them, priority 20 each, and takes luid order; the saved
   copy len = v0 necessarily precedes a2 = len in the RTL, so retail's a2-first order needs the
   argument to be its own pseudo set from v0 ahead of len's copy; source shape not found.) */
