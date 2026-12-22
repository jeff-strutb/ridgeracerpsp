/* The Huffman coder and the channel packer (retail 0x043f7c to 0x045128, three object files:
   Huffman.cpp, ChannelPacker.cpp and ChannelCoding.cpp). The packer keeps up to 16 byte
   channels in one work buffer of 256-byte blocks, chained through a block table and handed out
   from a free list. A channel is written as Huffman codes of its bytes, with runs of zero bytes
   coded as run lengths; it is read back by decoding the same codes. Is::CHuffman holds no data
   of its own: its tables are global (g_huffmanCodes, a code and length per symbol;
   g_huffmanRanges, the canonical code ranges per length; g_huffmanSymbols, the symbol of each
   code, built by the constructor). */
#ifndef HUFFMAN_H
#define HUFFMAN_H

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
    int EncodeByte(int ch, unsigned char v);
    int EncodeZeroRun(int ch);
    int DecodeByte(Chan *c);

    unsigned short list[512];
    int count;
    unsigned short next[512];
    unsigned char *data;
    Chan chan[16];
    CHuffman huff;
    int overflow;
};

#endif
