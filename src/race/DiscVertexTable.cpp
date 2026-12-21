/* The disc vertex table and command buffer (retail 0x0e71f0 to 0x0e764c): the guarded start
   (0x0e71f0) and its wrapper (0x0e7234), and the builder (0x0e7254) that fills the quad's two
   corner vertices at g_discQuad and the disc's 81 vertices at g_discVertices (the centre, then 80 points
   on a circle of radius 127, three signed bytes each), then writes the 72-word command buffer
   g_discCommands that draws them and flushes it to memory. The scale the disc is drawn with is set by
   DiscDisplayList.c. */

extern "C" {
float cosf(float x);
float sinf(float x);
int sceKernelDcacheWritebackRange(void *p, unsigned int size);
void BuildDisc(void *p);
}

/* A vertex of three signed bytes. */
struct ByteVertex {
    signed char x, y, z;
};

extern ByteVertex g_discQuad[];     /* the quad's two corners */
extern ByteVertex g_discVertices[][81]; /* the disc's vertices: the centre, then the rim */
extern unsigned int g_discCommands[]; /* the command buffer, 72 words */
extern char g_disc[];         /* the argument of the builder */

/* Where the disc stands. */
static const float kDiscX = -1.4958333f;
static const float kDiscY = -1.125f;

/* The vertex address command (0x01) for a pointer into the 24-bit address space. */
static inline unsigned int Va(const void *p)
{
    return 0x01000000 | ((unsigned int)p & 0x00ffffff);
}

/* The base command (0x10) for the high address bits of a pointer. */
static inline unsigned int Ba(const void *p)
{
    return 0x10000000 | ((((int)p) >> 24) & 0xf) << 16;
}

/* @implements 0x0e71f0 us InitDisc
   WHAT IT DOES: Builds the disc when called with 1 and 0xffff; does nothing for other
   arguments. */
extern "C" void InitDisc(int id, int mask)
{
    if (mask == 0xffff && id == 1)
        BuildDisc(g_disc);
}

/* @implements 0x0e7234 us RunDiscInit
   WHAT IT DOES: Calls InitDisc with 1 and 0xffff. */
extern "C" void RunDiscInit(void)
{
    InitDisc(1, 0xffff);
}

/* @draft 0x0e7254 us BuildDisc
   WHAT IT DOES: Builds the disc: writes the quad's two corner vertices, the disc's 81 vertices
   (the centre, then 80 points at angles 2 pi i / 79 scaled to 127), then the 72 words of the
   disc's command buffer, and writes the buffer back to memory. The buffer sets the world matrix
   but for its scale (DiscDisplayList.c writes that), the view and projection matrices, the
   viewport and the drawing state, clears the stencil with the quad, then counts the disc up in
   the stencil.
   HOW: the only caller is the pair 0x0e71f0/0x0e7234 with the arguments 1 and 0xffff, the shape
   of the compiler's static initialiser, so this is the constructor of a static object
   (g_disc) that holds no data.
   WAITS: no
   entry: the object, unused; exit: none.
   Remaining difference: 1004 vs 1016 bytes, 220 of 254 words. The vertex loops
   match but for the register save order. In the command buffer retail holds the constant words in
   other stack slots and loads kDiscX and kDiscY after the address words are split. */
extern "C" void BuildDisc(void *unused)
{
    ByteVertex *v = g_discQuad;
    unsigned int *d;
    int i, k;

    v->x = -127;
    v->y = -127;
    v->z = 0;
    v++;
    v->x = 127;
    v->y = 127;
    v->z = 0;

    for (k = 0; k < 1; k++) {
        v = g_discVertices[k];
        v->x = 0;
        v->y = 0;
        v->z = 0;
        v++;
        for (i = 0; i < 80; i++) {
            float a = (float)i / 79.0f * 2.0f * 3.1415920f;
            v->x = (int)(cosf(a) * 127.0f);
            v->y = (int)(sinf(a) * 127.0f);
            v->z = 0;
            v++;
        }
    }

    d = g_discCommands;
    d[0] = 0x3a000001;
    d[1] = 0x3b000000;
    d[2] = 0x3b000000;
    d[3] = 0x3b000000;
    d[4] = 0x3a000005;
    d[5] = 0x3b000000;
    d[6] = 0x3b000000;
    d[7] = 0x3b000000;
    d[8] = 0x3b000000;
    d[9] = *(const unsigned int *)&kDiscX >> 8 | 0x3b000000;
    d[10] = *(const unsigned int *)&kDiscY >> 8 | 0x3b000000;
    d[11] = 0x3b000000;
    d[12] = 0x3c000000;
    d[13] = 0x3d3f0000;
    d[14] = 0x3d000000;
    d[15] = 0x3d000000;
    d[16] = 0x3d000000;
    d[17] = 0x3d3f0000;
    d[18] = 0x3d000000;
    d[19] = 0x3d000000;
    d[20] = 0x3d000000;
    d[21] = 0x3d3f0000;
    d[22] = 0x3d000000;
    d[23] = 0x3d000000;
    d[24] = 0x3d000000;
    d[25] = 0x3e000000;
    d[26] = 0x3f3f0000;
    d[27] = 0x3f000000;
    d[28] = 0x3f000000;
    d[29] = 0x3f000000;
    d[30] = 0x3f000000;
    d[31] = 0x3f3f0000;
    d[32] = 0x3f000000;
    d[33] = 0x3f000000;
    d[34] = 0x3f000000;
    d[35] = 0x3f000000;
    d[36] = 0x3f3f0000;
    d[37] = 0x3f000000;
    d[38] = 0x3f000000;
    d[39] = 0x3f000000;
    d[40] = 0x3f000000;
    d[41] = 0x3f3f0000;
    d[42] = 0x42437000;
    d[43] = 0x43c30800;
    d[44] = 0x45450000;
    d[45] = 0x46450000;
    d[46] = 0x23000000;
    d[47] = 0x21000000;
    d[48] = 0x17000000;
    d[49] = 0x1e000000;
    d[50] = 0x55ffffff;
    d[51] = 0x580000ff;
    d[52] = 0x12000080;
    d[53] = 0x1d000000;
    d[54] = 0x24000001;
    d[55] = 0xe8ffffff;
    d[56] = 0xdd020202;
    d[57] = 0xdcff0001;
    d[58] = Ba(g_discQuad);
    d[59] = Va(g_discQuad);
    d[60] = 0x04060002;
    d[61] = 0xdd020202;
    d[62] = 0xdcffff01;
    d[63] = Ba(g_discVertices);
    d[64] = Va(g_discVertices);
    d[65] = 0x04050051;
    d[66] = 0xe8000000;
    d[67] = 0xdd000000;
    d[68] = 0xdcff0003;
    d[69] = 0x1e000001;
    d[70] = 0x21000001;
    d[71] = 0x0b000000;
    sceKernelDcacheWritebackRange(g_discCommands, 288);
}
