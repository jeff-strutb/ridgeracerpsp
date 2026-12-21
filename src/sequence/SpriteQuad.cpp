/* The 2D sprite quad emitter (retail 0x0e7a54 to 0x0e7bc8). A sprite is two 10-byte vertex
   records in a buffer from the frame allocator: the first holds the texture corner (u, v) and
   the screen corner (x + 96, y + 10), the second the opposite corner, the sprite size added
   to both. Four display list words then draw the two vertices, through the sprite writers'
   list cursor. */

unsigned char *AllocFrameData(unsigned int size);

extern unsigned int *g_spriteListCursor;
extern unsigned short g_spriteWidth;
extern unsigned short g_spriteHeight;

/* Stores a 16-bit value little-endian. */
static inline void Put16(unsigned char *p, unsigned short v)
{
    p[0] = (unsigned char)v;
    p[1] = (unsigned char)(v >> 8);
}

/* @implements 0x0e7a54 us DrawSpriteQuad
   WHAT IT DOES: Emits a sprite at (x, y) with texture corner (u, v): the two vertex records
   are written to a new buffer, and the four display list words that draw them (the vertex
   type, the buffer address and the sprite primitive) are appended through the list cursor. */
extern "C" void DrawSpriteQuad(int x, int y, int u, int v)
{
    unsigned char *b = AllocFrameData(20);
    unsigned int addr = (unsigned int)b;

    Put16(b + 0, u);
    Put16(b + 2, v);
    Put16(b + 4, x + 96);
    Put16(b + 6, y + 10);
    b[8] = 0;
    b[9] = 0;
    b += 10;
    Put16(b + 0, g_spriteWidth + u);
    Put16(b + 2, g_spriteHeight + v);
    Put16(b + 4, g_spriteWidth + x + 96);
    Put16(b + 6, g_spriteHeight + y + 10);
    b[8] = 0;
    b[9] = 0;

    unsigned int *q = g_spriteListCursor;
    *q++ = 0x12800102;
    q[0] = 0x10000000 | (((addr >> 24) & 0xf) << 16);
    q[1] = (addr & 0xffffff) | 0x01000000;
    q[2] = 0x04060002;
    g_spriteListCursor = q + 3;
}
