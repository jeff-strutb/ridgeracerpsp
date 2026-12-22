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

/* @implements 0x0e7254 us BuildDisc
   WHAT IT DOES: Builds the disc: writes the quad's two corner vertices, the disc's 81 vertices
   (the centre, then 80 points at angles 2 pi i / 79 scaled to 127), then the 72 words of the
   disc's command buffer, and writes the buffer back to memory. The buffer sets the world matrix
   but for its scale (DiscDisplayList.c writes that), the view and projection matrices, the
   viewport and the drawing state, clears the stencil with the quad, then counts the disc up in
   the stencil.
   HOW: the only caller is the pair 0x0e71f0/0x0e7234 with the arguments 1 and 0xffff, the shape
   of the compiler's static initialiser, so this is the constructor of a static object
   (g_disc) that holds no data. The four address words are worked out before
   the buffer is written. The matrices' elements go through a pointer and every other word into
   the array by name, so only the first word has to stay ahead of the elements. The colour write
   mask (0xe8) goes into its slot after the four commands that follow it, both times.
   WAITS: no
   entry: the object, unused; exit: none. */
extern "C" void BuildDisc(void *unused)
{
    ByteVertex *v = g_discQuad;
    unsigned int quadBase, quadAddress, discBase, discAddress;
    unsigned int noColour;
    unsigned int *matrix;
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

    quadBase = Ba(g_discQuad);
    quadAddress = Va(g_discQuad);
    discBase = Ba(g_discVertices);
    discAddress = Va(g_discVertices);
    matrix = g_discCommands;
    g_discCommands[0] = 0x3a000001;
    matrix[1] = 0x3b000000;
    matrix[2] = 0x3b000000;
    matrix[3] = 0x3b000000;
    g_discCommands[4] = 0x3a000005;
    matrix[5] = 0x3b000000;
    matrix[6] = 0x3b000000;
    matrix[7] = 0x3b000000;
    matrix[8] = 0x3b000000;
    matrix[9] = *(const unsigned int *)&kDiscX >> 8 | 0x3b000000;
    matrix[10] = *(const unsigned int *)&kDiscY >> 8 | 0x3b000000;
    matrix[11] = 0x3b000000;
    g_discCommands[12] = 0x3c000000;
    matrix[13] = 0x3d3f0000;
    matrix[14] = 0x3d000000;
    matrix[15] = 0x3d000000;
    matrix[16] = 0x3d000000;
    matrix[17] = 0x3d3f0000;
    matrix[18] = 0x3d000000;
    matrix[19] = 0x3d000000;
    matrix[20] = 0x3d000000;
    matrix[21] = 0x3d3f0000;
    matrix[22] = 0x3d000000;
    matrix[23] = 0x3d000000;
    matrix[24] = 0x3d000000;
    g_discCommands[25] = 0x3e000000;
    matrix[26] = 0x3f3f0000;
    matrix[27] = 0x3f000000;
    matrix[28] = 0x3f000000;
    matrix[29] = 0x3f000000;
    matrix[30] = 0x3f000000;
    matrix[31] = 0x3f3f0000;
    matrix[32] = 0x3f000000;
    matrix[33] = 0x3f000000;
    matrix[34] = 0x3f000000;
    matrix[35] = 0x3f000000;
    matrix[36] = 0x3f3f0000;
    matrix[37] = 0x3f000000;
    matrix[38] = 0x3f000000;
    matrix[39] = 0x3f000000;
    matrix[40] = 0x3f000000;
    matrix[41] = 0x3f3f0000;
    g_discCommands[42] = 0x42437000;
    g_discCommands[43] = 0x43c30800;
    g_discCommands[44] = 0x45450000;
    g_discCommands[45] = 0x46450000;
    g_discCommands[46] = 0x23000000;
    g_discCommands[47] = 0x21000000;
    g_discCommands[48] = 0x17000000;
    g_discCommands[49] = 0x1e000000;
    g_discCommands[50] = 0x55ffffff;
    g_discCommands[51] = 0x580000ff;
    g_discCommands[52] = 0x12000080;
    g_discCommands[53] = 0x1d000000;
    g_discCommands[54] = 0x24000001;
    noColour = 0xe8ffffff;
    g_discCommands[56] = 0xdd020202;
    g_discCommands[57] = 0xdcff0001;
    g_discCommands[58] = quadBase;
    g_discCommands[59] = quadAddress;
    g_discCommands[55] = noColour;
    g_discCommands[60] = 0x04060002;
    g_discCommands[61] = 0xdd020202;
    g_discCommands[62] = 0xdcffff01;
    g_discCommands[63] = discBase;
    g_discCommands[64] = discAddress;
    g_discCommands[65] = 0x04050051;
    g_discCommands[67] = 0xdd000000;
    g_discCommands[68] = 0xdcff0003;
    g_discCommands[69] = 0x1e000001;
    g_discCommands[70] = 0x21000001;
    g_discCommands[66] = 0xe8000000;
    g_discCommands[71] = 0x0b000000;
    sceKernelDcacheWritebackRange(g_discCommands, 288);
}
