/* The simple drawing object file (retail 0x021fd8 to 0x022b78): screen clearing and untextured
   or textured lines, strips and sprites in screen coordinates. Each call copies its vertices
   byte by byte into a block taken from the back of this frame's display list buffer (the
   source arrays need not be aligned), sets the render state it needs and draws them. It also
   keeps the clear colour, stencil value and depth, and copies images into the draw buffer. */

extern "C" {
void GuCallList(void *list) __asm__("_Z10GuCallListPv");
void GuSync(int mode, int what);
void GuEnable(int state);
void GuDisable(int state);
void GuDrawArray(int prim, int vtype, int count, const void *indices, const void *vertices);
void GuCopyImage(int psm, int sx, int sy, int width, int height, int srcw, void *src, int dx, int dy,
              int destw, void *dest);
void GuColor(unsigned int color);
}

unsigned char *AllocFrameData(unsigned int size);
void *GetDrawBufferAddress(void);

/* The pixel format (owned by the graphics system). */
extern int g_pixelFormat;

/* The clear colour, stencil value and depth. */
unsigned int g_clearColor;
int g_clearStencil;
unsigned short g_clearDepth;

/* The vertex layouts the drawing calls build, packed because the vertex block is filled
   without regard to alignment: screen space with 16 bit coordinates, the same with 16 bit
   texture coordinates first, and the floating point forms of both. */
struct SVert {
    unsigned short x, y, z;
} __attribute__((packed));

struct STVert {
    unsigned short u, v;
    unsigned short x, y, z;
} __attribute__((packed));

struct FVert {
    float x, y, z;
} __attribute__((packed));

struct FTVert {
    float u, v;
    float x, y, z;
} __attribute__((packed));

/* The source forms: 16 bit positions and texture coordinates, and floating point vectors and
   texture coordinates. */
struct Pos16 { unsigned short x, y, z; };
struct UV16 { unsigned short u, v; };
struct Vec4 { float x, y, z, w; };
struct Vec2 { float u, v; };

/* @implements 0x021fd8 us _Z12WaitDrawDonev
   WHAT IT DOES: waits until the graphics engine has finished drawing. */
void WaitDrawDone(void)
{
    GuSync(0, 0);
}

/* @implements 0x021ff8 us _Z13SetClearColorj
   WHAT IT DOES: sets the colour the screen is cleared to. */
void SetClearColor(unsigned int color)
{
    g_clearColor = color & 0xffffff;
}

/* @implements 0x022010 us _Z15SetClearStencili
   WHAT IT DOES: sets the stencil value the screen is cleared to. */
void SetClearStencil(int stencil)
{
    g_clearStencil = stencil & 0xff;
}

/* @implements 0x022020 us _Z13SetClearDeptht
   WHAT IT DOES: sets the depth the screen is cleared to. */
void SetClearDepth(unsigned short depth)
{
    g_clearDepth = depth;
}

/* @implements 0x02202c us _Z18WriteClearCommandsiPj
   WHAT IT DOES: writes the commands that clear the screen (the buffers chosen by the flags) to
   the clear colour, stencil and depth: eight 64 pixel wide sprites covering the screen, with
   the stencil value moved into the alpha bits of the pixel format. Returns the end of the
   commands. */
unsigned int *WriteClearCommands(int flags, unsigned int *p)
{
    unsigned int stencil;
    unsigned char *buf;
    SVert *d;
    int x;

    switch (g_pixelFormat) {
    case 1:
        stencil = g_clearStencil << 7;
        break;
    case 2:
        stencil = g_clearStencil << 4;
        break;
    case 3:
        stencil = g_clearStencil;
        break;
    default:
        stencil = 0;
        break;
    }
    buf = AllocFrameData(96);
    d = (SVert *)buf;
    for (x = 0; x < 480; x += 64) {
        d[0].x = x;
        d[0].y = 0;
        d[0].z = g_clearDepth;
        d[1].x = x + 64;
        d[1].y = 272;
        d[1].z = g_clearDepth;
        d += 2;
    }
    *p++ = 0x55000000 | g_clearColor;
    *p++ = 0x58000000 | stencil;
    *p++ = 0xd3000001 | (flags << 8);
    *p++ = 0x12800100;
    *p++ = 0x10000000 | ((((unsigned int)buf >> 24) & 0xf) << 16);
    *p++ = 0x01000000 | ((unsigned int)buf & 0xffffff);
    *p++ = 0x04060010;
    *p++ = 0xd3000000;
    return p;
}

/* @implements 0x0221e8 us _Z11ClearScreeni
   WHAT IT DOES: clears the screen (the buffers chosen by the flags) through a small call list
   placed in the frame's vertex space. */
void ClearScreen(int flags)
{
    unsigned int *list = (unsigned int *)AllocFrameData(36);

    *WriteClearCommands(flags, list) = 0x0b000000;
    GuCallList(list);
}

/* @implements 0x022238 us _Z15DrawLineStrip2DPK5Pos16jj
   WHAT IT DOES: draws a line strip in one colour through n points given as 16 bit screen
   coordinates (x, y, z), with depth test, texturing and fog off. */
void DrawLineStrip2D(const Pos16 *v, unsigned int n, unsigned int color)
{
    SVert *buf = (SVert *)AllocFrameData(n * 6);
    SVert *d = buf;
    unsigned int i;

    for (i = 0; i < n; i++) {
        d->x = v->x;
        d->y = v->y;
        d->z = v->z;
        v++;
        d++;
    }
    GuDisable(7);
    GuDisable(9);
    GuDisable(10);
    GuColor(color);
    GuDrawArray(2, 0x800100, n, 0, buf);
}

/* @implements 0x02231c us _Z10DrawRect2DPK5Pos16j
   WHAT IT DOES: draws one filled rectangle in one colour from its two corners, given as 16 bit
   screen coordinates, with depth test, blending, texturing and fog off. */
void DrawRect2D(const Pos16 *v, unsigned int color)
{
    SVert *buf = (SVert *)AllocFrameData(12);

    buf[0].x = v[0].x;
    buf[0].y = v[0].y;
    buf[0].z = v[0].z;
    buf[1].x = v[1].x;
    buf[1].y = v[1].y;
    buf[1].z = v[1].z;
    GuDisable(5);
    GuDisable(7);
    GuDisable(9);
    GuDisable(10);
    GuColor(color);
    GuDrawArray(6, 0x800100, 2, 0, buf);
}

/* @implements 0x022400 us _Z18DrawTexturedRect2DPK5Pos16PK4UV16j
   WHAT IT DOES: draws one textured rectangle tinted by a colour, from its two corners and
   their texture coordinates, with depth test, blending and fog off and texturing on. */
void DrawTexturedRect2D(const Pos16 *v, const UV16 *uv, unsigned int color)
{
    STVert *buf = (STVert *)AllocFrameData(20);

    buf[0].x = v[0].x;
    buf[0].y = v[0].y;
    buf[0].z = v[0].z;
    buf[0].u = uv[0].u;
    buf[0].v = uv[0].v;
    buf[1].x = v[1].x;
    buf[1].y = v[1].y;
    buf[1].z = v[1].z;
    buf[1].u = uv[1].u;
    buf[1].v = uv[1].v;
    GuDisable(5);
    GuDisable(7);
    GuEnable(9);
    GuDisable(10);
    GuColor(color);
    GuDrawArray(6, 0x800102, 2, 0, buf);
}

/* @implements 0x022530 us _Z14DrawTriStrip2DPK5Pos16jj
   WHAT IT DOES: draws a triangle strip in one colour through n points given as 16 bit screen
   coordinates, with depth test, blending, texturing and fog off. */
void DrawTriStrip2D(const Pos16 *v, unsigned int n, unsigned int color)
{
    SVert *buf = (SVert *)AllocFrameData(n * 6);
    SVert *d = buf;
    unsigned int i;

    for (i = 0; i < n; i++) {
        d->x = v->x;
        d->y = v->y;
        d->z = v->z;
        v++;
        d++;
    }
    GuDisable(5);
    GuDisable(7);
    GuDisable(9);
    GuDisable(10);
    GuColor(color);
    GuDrawArray(4, 0x800100, n, 0, buf);
}

/* @implements 0x02261c us _Z22DrawTexturedTriStrip2DPK5Pos16PK4UV16jj
   WHAT IT DOES: draws a textured triangle strip tinted by a colour through n points given as
   16 bit screen coordinates and texture coordinates, with depth test, blending and fog off and
   texturing on. */
void DrawTexturedTriStrip2D(const Pos16 *v, const UV16 *uv, unsigned int n, unsigned int color)
{
    STVert *buf = (STVert *)AllocFrameData(n * 10);
    STVert *d = buf;
    unsigned int i;

    for (i = 0; i < n; i++) {
        d->x = v->x;
        d->y = v->y;
        d->z = v->z;
        d->u = uv->u;
        d->v = uv->v;
        v++;
        uv++;
        d++;
    }
    GuDisable(5);
    GuDisable(7);
    GuEnable(9);
    GuDisable(10);
    GuColor(color);
    GuDrawArray(4, 0x800102, n, 0, buf);
}

/* @implements 0x022738 us _Z15DrawLineStrip3DPK4Vec4jj
   WHAT IT DOES: draws a line strip in one colour through n points given as floating point
   vectors, with depth test, texturing and fog off. */
void DrawLineStrip3D(const Vec4 *v, unsigned int n, unsigned int color)
{
    FVert *buf = (FVert *)AllocFrameData(n * 12);
    FVert *d = buf;
    unsigned int i;

    for (i = 0; i < n; i++) {
        d->x = v->x;
        d->y = v->y;
        d->z = v->z;
        v++;
        d++;
    }
    GuDisable(7);
    GuDisable(9);
    GuDisable(10);
    GuColor(color);
    GuDrawArray(2, 384, n, 0, buf);
}

/* @implements 0x022848 us _Z14DrawTriStrip3DPK4Vec4jj
   WHAT IT DOES: draws a triangle strip in one colour through n points given as floating point
   vectors, with depth test, blending, texturing and fog off. */
void DrawTriStrip3D(const Vec4 *v, unsigned int n, unsigned int color)
{
    FVert *buf = (FVert *)AllocFrameData(n * 12);
    FVert *d = buf;
    unsigned int i;

    for (i = 0; i < n; i++) {
        d->x = v->x;
        d->y = v->y;
        d->z = v->z;
        v++;
        d++;
    }
    GuDisable(5);
    GuDisable(7);
    GuDisable(9);
    GuDisable(10);
    GuColor(color);
    GuDrawArray(4, 384, n, 0, buf);
}

/* @implements 0x022960 us _Z22DrawTexturedTriStrip3DPK4Vec4PK4Vec2jj
   WHAT IT DOES: draws a textured triangle strip tinted by a colour through n points given as
   floating point vectors and texture coordinates, with depth test, blending and fog off and
   texturing on. */
void DrawTexturedTriStrip3D(const Vec4 *v, const Vec2 *uv, unsigned int n, unsigned int color)
{
    FTVert *buf = (FTVert *)AllocFrameData(n * 20);
    FTVert *d = buf;
    unsigned int i;

    for (i = 0; i < n; i++) {
        d->x = v->x;
        d->y = v->y;
        d->z = v->z;
        d->u = uv->u;
        d->v = uv->v;
        v++;
        uv++;
        d++;
    }
    GuDisable(5);
    GuDisable(7);
    GuEnable(9);
    GuDisable(10);
    GuColor(color);
    GuDrawArray(4, 387, n, 0, buf);
}

/* @implements 0x022ac8 us _Z21CopyImageToDrawBufferiiiiiiPvii
   WHAT IT DOES: copies a rectangle of an image into the buffer being drawn this frame. */
void CopyImageToDrawBuffer(int psm, int sx, int sy, int height, int width, int srcw, void *src, int dx, int dy)
{
    GuCopyImage(psm, sx, sy, width, height, srcw, src, dx, dy, 512, GetDrawBufferAddress());
}
