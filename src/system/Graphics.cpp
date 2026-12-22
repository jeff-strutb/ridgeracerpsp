/* The graphics system object file (retail 0x0213a0 to 0x021fd8): brings up the PSP graphics
   engine and owns the frame. Two display list buffers alternate, one per frame. Each frame's
   buffer holds a chain of recorded call lists, built front to back by the drawing code, while
   short lived vertex data is taken from the back of the same buffer. At the frame flip the
   chain of the finished buffer is called in order from one direct list, the screen buffers are
   swapped, and the other buffer is reset for the next frame. The object file also keeps where
   the draw, display and depth buffers sit in video memory, and can rebuild them for a 16 or
   32 bit pixel format. */

#include <stdlib.h>

extern "C" {
void sceKernelDcacheWritebackAll(void);
int sceDisplayWaitVblankStart(void);
void *sceGeEdramGetAddr(void);

void *memalign(unsigned int align, unsigned int size);
int puts(const char *fmt, ...);
void GuInit(void);
void GuTerm(void);
void GuStart(int cid, void *list, int size);
void GuFinish(void);
int GuCheckList(void);
void GuSync(int mode, int what);
void GuCallList(void *list) __asm__("_Z10GuCallListPv");
void GuEnable(int state);
void GuDisable(int state);
void GuSetDither(const void *matrix);
void SetGeMatrix(int type, const void *matrix);
void GuDrawBuffer(int psm, unsigned int fbp, int width);
void GuDrawBufferList(int psm, unsigned int fbp, int width);
void GuDepthBuffer(unsigned int zbp, int width);
void GuDispBuffer(int width, int height, unsigned int dispbp, int dispbw);
void GuDisplay(int mode);
void *GuSwapBuffers(void);
void SetGeViewport(int x, int y, int width, int height);
void GuDepthRange(int x, int y);
void GuClearColor(int mode);
void GuClearStencil(int mode);
void GuClearDepth(int mode);
void GuOffset(int x, int y);
void GuFrontFace(int mode);
void GuShadeModel(int mode);
void GuTexFilter(int op, int src);
void GuTexFunc(int op, int src);
void GuTexWrap(int op, int src);
void GuTexLevelMode(int mode, float value);
void GuTexMapMode(int sfail, int zfail, int zpass);
void GuTexSync(void);
void GuTexScale(float u, float v);
void GuTexOffset(float u, float v);
void GuAlphaFunc(int func, int ref, int mask);
void GuDepthFunc(int func);
void GuDepthMask(int mask);
void GuSetScissor(int x, int y, int w, int h);
void GuBlendFunc(int op, int src, int dst, unsigned int srcfix, unsigned int dstfix);
unsigned int *ChunkLinkAddress(void *p);
void SwapDisplayList(void);
}

unsigned int GetDrawBufferOffset(void);

/* The two display list buffers, the size of each, which one is being filled this frame, the
   end of the open call list chunk, and the low end of the data taken from the back. */
void *g_displayLists[2];
unsigned int g_displayListSize;
int g_displayListIndex;
unsigned int *g_openChunk;
char *g_frameDataLow;

/* The pixel format, which screen buffer is drawn this frame, the buffers' offsets in video
   memory (draw, display, depth) and their addresses, and whether depth is off for the
   current target. */
int g_pixelFormat;
int g_displayBufferIndex;
unsigned int g_bufferOffsets[3];
void *g_bufferAddresses[3];
int g_depthOff;

/* The dither matrix and the identity matrix. */
int g_ditherMatrix[16] = {
    -4, 0, -3, 1,
    2, -2, 3, -1,
    -3, 1, -4, 0,
    3, -1, 2, -2,
};
float g_identityMatrix[16] = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f,
};

/* @implements 0x0213a0 us _Z12InitGraphicsj
   WHAT IT DOES: brings up the graphics engine. Allocates the two display list buffers, each
   half of the given size (stopping the game with a message if memory runs out), places the
   draw, display and depth buffers in video memory for the 16 bit format, and sets the whole
   default render state: viewport, scissor, depth range and test, culling, shading, blending,
   texture filtering and wrapping, dithering and identity matrices. It then turns the display
   on, waits for the vertical blank and opens the first frame's list buffer. */
void InitGraphics(unsigned int size)
{
    size = (size >> 1) & ~15;
    g_displayListSize = size;
    g_displayLists[0] = memalign(64, size);
    g_displayLists[1] = memalign(64, size);
    if (g_displayLists[0] == 0 || g_displayLists[1] == 0) {
        puts("Error(PSPInit) : Displaylist buffer memory not allocated.");
        abort();
    }
    GuInit();
    GuStart(0, g_displayLists[0], g_displayListSize);
    g_displayBufferIndex = 0;
    GuDrawBuffer(1, 0, 512);
    g_pixelFormat = 1;
    g_bufferOffsets[0] = 0;
    g_bufferAddresses[0] = sceGeEdramGetAddr();
    GuDispBuffer(480, 272, 0x44000, 512);
    g_bufferOffsets[1] = 0x44000;
    g_bufferAddresses[1] = (char *)sceGeEdramGetAddr() + 0x44000;
    GuDepthBuffer(0x88000, 512);
    g_bufferOffsets[2] = 0x88000;
    g_bufferAddresses[2] = (char *)sceGeEdramGetAddr() + 0x88000;
    GuOffset(1808, 1912);
    SetGeViewport(2048, 2048, 480, 272);
    GuClearColor(0);
    GuClearDepth(0);
    GuClearStencil(0);
    GuAlphaFunc(6, 0, 255);
    GuEnable(0);
    GuDepthFunc(7);
    GuDepthMask(0);
    GuEnable(1);
    GuDepthRange(0xffff, 0);
    GuSetScissor(0, 0, 480, 272);
    GuEnable(2);
    GuDisable(3);
    GuBlendFunc(0, 2, 3, 0, 0);
    GuEnable(4);
    GuFrontFace(0);
    GuEnable(5);
    GuShadeModel(1);
    GuSetDither(g_ditherMatrix);
    GuEnable(6);
    GuDisable(7);
    GuEnable(8);
    GuDisable(9);
    GuTexFilter(7, 1);
    GuTexFunc(0, 1);
    GuTexWrap(1, 1);
    GuTexLevelMode(0, 0.0f);
    GuTexMapMode(0, 0, 0);
    GuTexOffset(0.0f, 0.0f);
    GuTexScale(1.0f, 1.0f);
    GuDisable(10);
    GuDisable(15);
    GuDisable(16);
    GuDisable(17);
    GuDisable(18);
    GuDisable(19);
    GuDisable(20);
    SetGeMatrix(0, g_identityMatrix);
    SetGeMatrix(1, g_identityMatrix);
    SetGeMatrix(2, g_identityMatrix);
    SetGeMatrix(3, g_identityMatrix);
    GuDisplay(1);
    GuFinish();
    GuSync(0, 0);
    sceDisplayWaitVblankStart();
    g_displayListIndex = 0;
    SwapDisplayList();
}

/* @implements 0x0216d8 us _Z17NextCallListStartv
   WHAT IT DOES: returns where the next recorded call list starts: just past the open chunk's
   link word. */
unsigned int *NextCallListStart(void)
{
    return g_openChunk + 1;
}

/* Close the open chunk at p: link it to a new chunk aligned after p, which becomes the open
   chunk. */
static inline void Link(void *p)
{
    unsigned int **prev;

    p = ChunkLinkAddress(p);
    prev = (unsigned int **)g_openChunk;
    g_openChunk = (unsigned int *)p;
    *prev = (unsigned int *)p;
}

/* @implements 0x0216e8 us _Z13CloseCallListPj
   WHAT IT DOES: closes a call list that was written by hand: puts a return command at the given
   end, links the open chunk to a new chunk aligned just after it, and makes that the open
   chunk. */
void CloseCallList(unsigned int *p)
{
    *p = 0x0b000000;
    Link(p + 1);
}

/* @implements 0x021720 us _Z13BeginCallListv
   WHAT IT DOES: starts recording a call list into the open chunk of this frame's buffer. */
void BeginCallList(void)
{
    GuStart(1, g_openChunk + 1, g_displayListSize);
}

/* The end of a recorded call list: link the open chunk to a new chunk after the list, then
   finish the list. */
static inline void EndList(void)
{
    Link((char *)g_openChunk + GuCheckList() + 64);
    GuFinish();
}

/* @implements 0x021750 us _Z11EndCallListv
   WHAT IT DOES: finishes the call list being recorded and chains it into this frame. */
void EndCallList(void)
{
    EndList();
}

/* Rounds a width up to a multiple of 64 pixels. */
static inline unsigned int Align64(unsigned int w)
{
    return (w + 63) >> 6 << 6;
}

/* @implements 0x021798 us _Z14WriteSetTargetijijPv
   WHAT IT DOES: writes the graphics engine commands that point drawing at another target
   (pixel format, colour buffer and width, and the depth buffer, or depth writes and depth test
   off when there is none) and set the scissor to the target's size. Returns the end of the
   commands written. */
unsigned int *WriteSetTarget(int psm, unsigned int width, int height, unsigned int fbp, void *zbp)
{
    unsigned int *p = g_openChunk + 1;
    unsigned int bw = Align64(width);

    *p++ = 0xd2000000 | psm;
    *p++ = 0x9c000000 | (fbp & 0xffffff);
    *p++ = 0x9d000000 | (bw | ((fbp >> 24) << 16));
    if (zbp == 0) {
        *p++ = 0xe7000001;
        *p++ = 0x23000000;
        g_depthOff = 1;
    } else {
        *p++ = 0x9e000000 | ((unsigned int)zbp & 0xffffff);
        *p++ = 0x9f000000 | (bw | (((unsigned int)zbp >> 24) << 16));
        g_depthOff = 0;
    }
    *p++ = 0xd4000000;
    *p++ = 0xd5000000 | (width - 1) | ((height - 1) << 10);
    return p;
}

/* @implements 0x021880 us _Z16WriteResetTargetPj
   WHAT IT DOES: writes the commands that point drawing back at the screen's back buffer
   (restoring the depth buffer, or depth writes and test if they were turned off), resets the
   scissor to the full screen, and closes the hand written call list there. */
void WriteResetTarget(unsigned int *p)
{
    unsigned int fbp = GetDrawBufferOffset();
    unsigned int **prev;

    *p++ = 0xd2000000 | g_pixelFormat;
    *p++ = 0x9c000000 | (fbp & 0xffffff);
    *p++ = 0x9d000000 | ((fbp >> 24) << 16) | 512;
    if (g_depthOff) {
        *p++ = 0xe7000000;
        *p++ = 0x23000001;
    } else {
        unsigned int zbp = g_bufferOffsets[2];

        *p++ = 0x9e000000 | (zbp & 0xffffff);
        *p++ = 0x9f000000 | ((zbp >> 24) << 16) | 512;
    }
    *p++ = 0xd4000000;
    *p++ = 0xd5000000 | 479 | (271 << 10);
    *p++ = 0xcc000000;
    *p++ = 0x0b000000;
    p = ChunkLinkAddress(p);
    prev = (unsigned int **)g_openChunk;
    g_openChunk = p;
    *prev = p;
}

/* @implements 0x02199c us _Z19BeginTargetCallListijijj
   WHAT IT DOES: starts recording a call list that draws into another target: sets the pixel
   format and colour buffer, the depth buffer (or turns depth writes and test off when there is
   none), and a scissor of the target's size. */
void BeginTargetCallList(int psm, unsigned int width, int height, unsigned int fbp, unsigned int zbp)
{
    unsigned int bw;

    GuStart(1, g_openChunk + 1, g_displayListSize);
    bw = (width + 63) >> 6 << 6;
    GuDrawBufferList(psm, fbp, bw);
    if (zbp) {
        GuDepthBuffer(zbp, bw);
        g_depthOff = 0;
    } else {
        GuDepthMask(1);
        GuDisable(1);
        g_depthOff = 1;
    }
    GuSetScissor(0, 0, width, height);
}

/* @implements 0x021a80 us _Z17EndTargetCallListv
   WHAT IT DOES: ends a call list started by BeginTargetCallList: points drawing back at the screen's back
   buffer, restores the depth buffer (or depth writes and test), resets the full screen
   scissor, and chains the list into this frame. */
void EndTargetCallList(void)
{
    GuDrawBufferList(g_pixelFormat, GetDrawBufferOffset(), 512);
    if (g_depthOff) {
        GuDepthMask(0);
        GuEnable(1);
    } else {
        GuDepthBuffer(g_bufferOffsets[2], 512);
    }
    GuSetScissor(0, 0, 480, 272);
    GuTexSync();
    EndList();
}

/* @implements 0x021b38 us _Z14AllocFrameDataj
   WHAT IT DOES: takes a block of the given size (rounded up to 64 bytes) from the back of this
   frame's list buffer, for vertex data that lives until the frame is drawn. */
char *AllocFrameData(unsigned int size)
{
    g_frameDataLow -= (size + 63) >> 6 << 6;
    return g_frameDataLow;
}

/* @implements 0x021b58 us _Z17GetListBufferUsedv
   WHAT IT DOES: returns how much of this frame's list buffer is in use. */
int GetListBufferUsed(void)
{
    return g_displayListSize + ((char *)g_openChunk - g_frameDataLow) + 4;
}

/* @implements 0x021b80 us _Z17GetListBufferFreev
   WHAT IT DOES: returns how much of this frame's list buffer is still free. */
int GetListBufferFree(void)
{
    return g_frameDataLow - (char *)g_openChunk - 4;
}

/* @implements 0x021b9c us _Z12WaitGraphicsv
   WHAT IT DOES: waits until the graphics engine has finished drawing. */
void WaitGraphics(void)
{
    GuSync(0, 0);
}

/* @implements 0x021bbc us _Z9FlipFramev
   WHAT IT DOES: the frame flip. Writes the data cache back, waits for the previous frame's
   drawing and for the vertical blank, swaps the screen buffers, then ends this frame's chain
   of call lists and draws it from one direct list, and opens the other list buffer for the
   next frame. */
void FlipFrame(void)
{
    unsigned int *p;

    sceKernelDcacheWritebackAll();
    GuSync(0, 0);
    sceDisplayWaitVblankStart();
    g_displayBufferIndex = (unsigned int)GuSwapBuffers() != g_bufferOffsets[0];
    *g_openChunk = 0;
    p = (unsigned int *)g_displayLists[g_displayListIndex];
    p = ChunkLinkAddress(p);
    GuStart(0, g_openChunk + 1, g_displayListSize);
    while (*p) {
        GuCallList(p + 1);
        p = (unsigned int *)*p;
    }
    GuFinish();
    SwapDisplayList();
}

/* @implements 0x021c9c us _Z10WaitVblankv
   WHAT IT DOES: waits for the vertical blank. */
void WaitVblank(void)
{
    sceDisplayWaitVblankStart();
}

/* @implements 0x021cb8 us _Z12ShutGraphicsv
   WHAT IT DOES: shuts the graphics engine down: waits for drawing to finish, frees both list
   buffers and stops the engine. */
void ShutGraphics(void)
{
    WaitGraphics();
    free(g_displayLists[0]);
    free(g_displayLists[1]);
    GuTerm();
}

/* @implements 0x021cf8 us _Z22GetDisplayBufferOffsetv
   WHAT IT DOES: returns the video memory offset of the buffer shown this frame. */
unsigned int GetDisplayBufferOffset(void)
{
    return g_bufferOffsets[g_displayBufferIndex];
}

/* @implements 0x021d18 us _Z23GetDisplayBufferAddressv
   WHAT IT DOES: returns the address of the buffer shown this frame. */
void *GetDisplayBufferAddress(void)
{
    return g_bufferAddresses[g_displayBufferIndex];
}

/* @implements 0x021d38 us _Z19GetDrawBufferOffsetv
   WHAT IT DOES: returns the video memory offset of the buffer being drawn this frame. */
unsigned int GetDrawBufferOffset(void)
{
    return g_bufferOffsets[g_displayBufferIndex ^ 1];
}

/* @implements 0x021d5c us _Z20GetDrawBufferAddressv
   WHAT IT DOES: returns the address of the buffer being drawn this frame. */
void *GetDrawBufferAddress(void)
{
    return g_bufferAddresses[g_displayBufferIndex ^ 1];
}

/* @implements 0x021d80 us _Z19GetBackBufferOffsetv
   WHAT IT DOES: the same as GetDrawBufferOffset, under another name. */
unsigned int GetBackBufferOffset(void)
{
    return g_bufferOffsets[g_displayBufferIndex ^ 1];
}

/* @implements 0x021da4 us _Z20GetBackBufferAddressv
   WHAT IT DOES: the same as GetDrawBufferAddress, under another name. */
void *GetBackBufferAddress(void)
{
    return g_bufferAddresses[g_displayBufferIndex ^ 1];
}

/* @implements 0x021dc8 us _Z20GetFrontBufferOffsetv
   WHAT IT DOES: the same as GetDisplayBufferOffset, under another name. */
unsigned int GetFrontBufferOffset(void)
{
    return g_bufferOffsets[g_displayBufferIndex];
}

/* @implements 0x021de8 us _Z21GetFrontBufferAddressv
   WHAT IT DOES: the same as GetDisplayBufferAddress, under another name. */
void *GetFrontBufferAddress(void)
{
    return g_bufferAddresses[g_displayBufferIndex];
}

/* @implements 0x021e08 us _Z20GetDepthBufferOffsetv
   WHAT IT DOES: returns the video memory offset of the depth buffer. */
unsigned int GetDepthBufferOffset(void)
{
    return g_bufferOffsets[2];
}

/* @implements 0x021e14 us _Z21GetDepthBufferAddressv
   WHAT IT DOES: returns the address of the depth buffer. */
void *GetDepthBufferAddress(void)
{
    return g_bufferAddresses[2];
}

/* @implements 0x021e20 us _Z17SwitchPixelFormatij
   WHAT IT DOES: switches the screen to another pixel format. Flips twice so nothing is being
   drawn, fills all of video memory with the given value, then, through a temporary direct
   list, lays the draw, display and depth buffers out again (twice as far apart for the 32 bit
   format) and flips once more. */
void SwitchPixelFormat(int psm, unsigned int fill)
{
    unsigned int *v;
    void *list;
    int i;

    FlipFrame();
    FlipFrame();
    v = (unsigned int *)sceGeEdramGetAddr();
    for (i = 0; i < 0x44000; i++)
        *v++ = fill;
    list = memalign(64, 1024);
    GuStart(0, list, 1024);
    if (psm == 3) {
        GuDrawBuffer(3, 0, 512);
        g_bufferOffsets[0] = 0;
        g_bufferAddresses[0] = sceGeEdramGetAddr();
        GuDispBuffer(480, 272, 0x88000, 512);
        g_bufferOffsets[1] = 0x88000;
        g_bufferAddresses[1] = (char *)sceGeEdramGetAddr() + 0x88000;
        GuDepthBuffer(0x110000, 512);
        g_bufferOffsets[2] = 0x110000;
        g_bufferAddresses[2] = (char *)sceGeEdramGetAddr() + 0x110000;
    } else {
        GuDrawBuffer(psm, 0, 512);
        g_bufferOffsets[0] = 0;
        g_bufferAddresses[0] = sceGeEdramGetAddr();
        GuDispBuffer(480, 272, 0x44000, 512);
        g_bufferOffsets[1] = 0x44000;
        g_bufferAddresses[1] = (char *)sceGeEdramGetAddr() + 0x44000;
        GuDepthBuffer(0x88000, 512);
        g_bufferOffsets[2] = 0x88000;
        g_bufferAddresses[2] = (char *)sceGeEdramGetAddr() + 0x88000;
    }
    g_pixelFormat = psm;
    GuFinish();
    GuSync(0, 0);
    FlipFrame();
    free(list);
}
