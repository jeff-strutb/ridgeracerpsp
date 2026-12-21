/* The screen glow's GE display list (retail 0x0e9ebc to 0x0ea894). WriteGlowAtLevel scales the glow
   level by a factor and stores it as a packed colour, then runs WriteGlowList, which writes the glow's
   GE commands at a list cursor and returns the cursor after them. The state words are in
   FadeColourState.c and FadeStateReaders.c. */

char *AllocFrameData(unsigned int size);
unsigned int GetDrawBufferOffset(void);
void *GetDrawBufferAddress(void);
unsigned int GetDepthBufferOffset(void);

extern "C" {
unsigned int *WriteDither(unsigned int *list);
unsigned int sceGeEdramGetAddr(void);
int WriteGlowList(int b);
}

extern int g_glowSteps;            /* glow on: the number of spreading steps */
extern int g_glowPixelFormat;            /* the display's pixel format */
extern int g_glowPackedLevel;            /* the glow level, packed in every channel */
extern int g_glowThreshold;            /* the grey taken off the picture */
extern int g_glowLevel;            /* the glow level */

/* @implements 0x0e9ebc us WriteGlowAtLevel
   WHAT IT DOES: Scales the glow level by a factor and packs it. The level word
   g_glowLevel is multiplied by the float k and truncated to a byte-sized level c; the packed
   colour (c in each of the four bytes) is stored to g_glowPackedLevel, and the list builder runs on b,
   returning its result. */
extern "C" int WriteGlowAtLevel(int b, float k)
{
    int c = (int)((float)g_glowLevel * k);
    unsigned int v = ((unsigned int)c << 24) | ((unsigned int)c << 16) | ((unsigned int)c << 8) | c;
    g_glowPackedLevel = v;
    return WriteGlowList(b);
}

/* A corner of a sprite: texel, then position. The depth is never written. */
struct SpriteVertex {
    unsigned short u, v;
    short x, y, z;
} __attribute__((packed));

/* A corner of an untextured sprite. */
struct FlatVertex {
    short x, y, z;
} __attribute__((packed));

/* The GE commands of an address: its upper bits for a BASE command (or shared with another
   command's argument), and its low 24 bits. */
#define GE_HIGH(a) ((((unsigned int)(a) >> 24) & 0xf) << 16)
#define GE_LOW(a) ((unsigned int)(a) & 0xffffff)

static inline void SetVertex(SpriteVertex *q, int x, int y, int u, int v)
{
    q->x = x;
    q->y = y;
    q->u = u;
    q->v = v;
}

/* @draft 0x0e9f0c us WriteGlowList
   WHAT IT DOES: Writes the screen glow's GE command list at the cursor list and returns the cursor
   after it. Nothing is written unless the glow is on (g_glowSteps, also the number of spreading
   steps) and its level is set (g_glowPackedLevel). The depth buffer's memory serves as the scratch
   picture.
   HOW: the draw buffer (480x272) is drawn at half size into the scratch picture in four strips,
   that picture at half size again beside it in two strips, and that one to 60x34 with a fixed
   grey (g_glowThreshold) taken off by a flat sprite and the picture blended over it by the level. Each
   step then adds the 60x34 picture to itself moved one pixel right, down, left and up. Last the
   dither matrix is written, the draw buffer is selected again and the small picture is added over
   the whole screen. Every sprite is two vertices from the frame's vertex memory: the BASE and
   VADDR commands, then the PRIM command.
   WAITS: no
   entry: list = the display list cursor; exit: the new cursor.
   Remaining difference: 2452 vs 2440 bytes, 340 of 613 words. In the spreading
   loop retail keeps the step counter on the stack (0(sp), cleared at 0x0ea37c) and the clear
   colour's 0xcb000000 word in s8; here the counter has s4 and the word is made again each time. */
int WriteGlowList(int list)
{
    unsigned int *p = (unsigned int *)list;
    unsigned int depth, half, draw;
    int i;

    if (g_glowSteps == 0 || g_glowPackedLevel == 0)
        return list;

    /* draw to the scratch picture, read the draw buffer */
    depth = GetDepthBufferOffset();
    half = sceGeEdramGetAddr() + depth;
    p[0] = 0x22000000;
    p[1] = 0x24000000;
    p[2] = 0x23000000;
    p[3] = 0x1d000000;
    p[4] = 0x21000000;
    p[5] = 0x1f000000;
    p[6] = 0x17000000;
    p[7] = 0x20000000;
    p[8] = 0x27000000;
    p[9] = 0x1e000001;
    p[10] = 0xd2000003;
    p[11] = GE_LOW(depth) | 0x9c000000;
    p[12] = (depth >> 24) << 16 | 0x9d000100;
    p[13] = 0xc2000000;
    p[14] = g_glowPixelFormat | 0xc3000000;
    draw = (unsigned int)GetDrawBufferAddress();
    p[15] = GE_LOW(draw) | 0xa0000000;
    p[16] = GE_HIGH(draw) | 0xa8000200;
    p[17] = 0xb8000909;
    p[18] = 0xc6000101;
    p[19] = 0xcb000000;
    p[20] = 0x55ffffff;
    p[21] = 0x580000ff;
    p[22] = 0x12800102;
    p += 23;

    for (i = 0; i < 4; i++) {
        SpriteVertex *q = (SpriteVertex *)AllocFrameData(2 * sizeof(SpriteVertex));
        unsigned int a = (unsigned int)q;
        int x = i * 64;
        int u = i * 128;
        int x2 = x + 64 < 241 ? x + 64 : 241;
        int u2 = u + 128 < 481 ? u + 128 : 481;

        SetVertex(q, x, 0, u, 0);
        q++;
        SetVertex(q, x2, 137, u2, 272);
        *p = GE_HIGH(a) | 0x10000000;
        p++;
        *p = GE_LOW(a) | 0x01000000;
        p++;
        *p = 0x04060002;
        p++;
    }

    /* read the half size picture */
    p[0] = 0xc9000100;
    p[1] = 0xc3000003;
    p[2] = 0xc2000000;
    p[3] = GE_LOW(half) | 0xa0000000;
    p[4] = GE_HIGH(half) | 0xa8000100;
    p[5] = 0xb8000808;
    p += 6;

    for (i = 0; i < 2; i++) {
        SpriteVertex *q = (SpriteVertex *)AllocFrameData(2 * sizeof(SpriteVertex));
        unsigned int a = (unsigned int)q;
        int x = i * 64;
        int u = i * 128;
        int x2 = x + 64 < 121 ? x + 64 : 121;
        int u2 = u + 128 < 241 ? u + 128 : 241;

        SetVertex(q, x, 0, u, 0);
        q++;
        SetVertex(q, x2, 68, u2, 136);
        *p = GE_HIGH(a) | 0x10000000;
        p++;
        *p = GE_LOW(a) | 0x01000000;
        p++;
        *p = 0x04060002;
        p++;
    }

    /* the 60x34 picture, less the fixed grey, blended by the level */
    {
        SpriteVertex *q = (SpriteVertex *)AllocFrameData(2 * sizeof(SpriteVertex));
        unsigned int a = (unsigned int)q;

        SetVertex(q, 0, 0, 0, 0);
        q++;
        SetVertex(q, 60, 34, 120, 68);
        p[0] = GE_HIGH(a) | 0x10000000;
        p[1] = GE_LOW(a) | 0x01000000;
        p[2] = 0x04060002;
    }
    p[3] = 0xc6000000;
    p[4] = 0x21000001;
    p[5] = 0x1e000000;
    p[6] = 0xdf0002aa;
    p[7] = 0xe0ffffff;
    p[8] = 0xe1ffffff;
    p[9] = g_glowThreshold | g_glowThreshold << 8 | g_glowThreshold << 16 | 0x55000000;
    p[10] = 0x580000ff;
    p[11] = 0x12800100;
    {
        FlatVertex *q = (FlatVertex *)AllocFrameData(2 * sizeof(FlatVertex));
        unsigned int a = (unsigned int)q;

        q->x = 0;
        q->y = 0;
        q++;
        q->x = 60;
        q->y = 34;
        p[12] = GE_HIGH(a) | 0x10000000;
        p[13] = GE_LOW(a) | 0x01000000;
        p[14] = 0x04060002;
    }
    p[15] = 0x1e000001;
    p[16] = 0xdf0000aa;
    p[17] = GE_LOW(g_glowPackedLevel) | 0xe0000000;
    p[18] = GE_LOW(g_glowPackedLevel) | 0xe1000000;
    p[19] = 0x55ffffff;
    p[20] = 0x580000ff;
    p[21] = 0x12800102;
    p += 22;

    /* spread it: the picture added to itself, one pixel right, down, left and up */
    for (i = 0; i < g_glowSteps; i++) {
        SpriteVertex *q;
        unsigned int a;

        p[0] = 0xcb000000;
        q = (SpriteVertex *)AllocFrameData(2 * sizeof(SpriteVertex));
        a = (unsigned int)q;
        SetVertex(q, 1, 0, 0, 0);
        q++;
        SetVertex(q, 61, 34, 60, 34);
        p[1] = GE_HIGH(a) | 0x10000000;
        p[2] = GE_LOW(a) | 0x01000000;
        p[3] = 0x04060002;

        p[4] = 0xcb000000;
        q = (SpriteVertex *)AllocFrameData(2 * sizeof(SpriteVertex));
        a = (unsigned int)q;
        SetVertex(q, 0, 1, 0, 0);
        q++;
        SetVertex(q, 61, 34, 60, 34);
        p[5] = GE_HIGH(a) | 0x10000000;
        p[6] = GE_LOW(a) | 0x01000000;
        p[7] = 0x04060002;

        p[8] = 0xcb000000;
        q = (SpriteVertex *)AllocFrameData(2 * sizeof(SpriteVertex));
        a = (unsigned int)q;
        SetVertex(q, -1, 0, 0, 0);
        q++;
        SetVertex(q, 59, 34, 60, 34);
        p[9] = GE_HIGH(a) | 0x10000000;
        p[10] = GE_LOW(a) | 0x01000000;
        p[11] = 0x04060002;

        p[12] = 0xcb000000;
        q = (SpriteVertex *)AllocFrameData(2 * sizeof(SpriteVertex));
        a = (unsigned int)q;
        SetVertex(q, 0, -1, 0, 0);
        q++;
        SetVertex(q, 60, 33, 60, 34);
        p[13] = GE_HIGH(a) | 0x10000000;
        p[14] = GE_LOW(a) | 0x01000000;
        p[15] = 0x04060002;
        p += 16;
    }

    /* the small picture added over the whole draw buffer */
    p = WriteDither(p);
    *p = 0x20000001;
    p++;
    draw = GetDrawBufferOffset();
    p[0] = g_glowPixelFormat | 0xd2000000;
    p[1] = GE_LOW(draw) | 0x9c000000;
    p[2] = (draw >> 24) << 16 | 0x9d000200;
    p[3] = 0xc6000101;
    p[4] = 0xdf0000aa;
    p[5] = 0xe0ffffff;
    p[6] = 0xe1ffffff;
    p[7] = 0x27000001;
    p[8] = 0xd8000003;
    p[9] = 0xd9000000;
    p[10] = 0xdaffffff;
    p[11] = 0xcb000000;
    {
        SpriteVertex *q = (SpriteVertex *)AllocFrameData(2 * sizeof(SpriteVertex));
        unsigned int a = (unsigned int)q;

        SetVertex(q, 0, 0, 1, 1);
        q++;
        SetVertex(q, 480, 272, 59, 33);
        p[12] = GE_HIGH(a) | 0x10000000;
        p[13] = GE_LOW(a) | 0x01000000;
        p[14] = 0x04060002;
    }
    p[15] = 0x27000000;
    p[16] = 0x21000001;
    p[17] = 0x23000001;
    p[18] = 0x22000001;
    p[19] = 0x1d000001;
    p[20] = 0xdf000032;
    return (int)(p + 21);
}
