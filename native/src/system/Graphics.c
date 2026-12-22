/* Graphics.c: the state a frame starts with, drawing into other targets, and the end of a tick. */
#include <math.h>
#include "rr/rr_os.h"
#include "rr/rr_view.h"
#include "system/Graphics.h"
#include "system/GraphicsDraw.h"

const int32_t g_ditherMatrix[16] = {
    -4, 0, -3, 1,
    2, -2, 3, -1,
    -3, 1, -4, 0,
    3, -1, 2, -2,
};
const float g_identityMatrix[16] = {
    1.0f, 0.0f, 0.0f, 0.0f,
    0.0f, 1.0f, 0.0f, 0.0f,
    0.0f, 0.0f, 1.0f, 0.0f,
    0.0f, 0.0f, 0.0f, 1.0f,
};
int32_t g_pixelFormat;

static int s_depthOff;          /* the target in use has no depth buffer */

/* @from 0x0213a0
   The whole default state. The first list is open from the start, so nothing has to be made. */
void InitGraphics(uint32_t size)
{
    (void)size;
    g_pixelFormat = 1;
    gfx_reset_state(gfx_frame());
    os_frame_wait();
}

/* @from 0x021cb8 */
void ShutGraphics(void)
{
    WaitGraphics();
}

/* @from 0x021720 */
GfxList *BeginCallList(void)
{
    return gfx_frame();
}

/* @from 0x021750 */
void EndCallList(void)
{
}

/* The whole screen: a scissor along the edges of the 480 x 272 reaches the window's. */
static void full_scissor(GfxList *l)
{
    gfx_scissor(l, 0, 0, 479, 271);
}

/* @from 0x021798
   Draws into another target from here on, its whole area; without a depth buffer the depth test and
   depth writes go off. */
void WriteSetTarget(const GfxTarget *t, GfxList *l)
{
    gfx_target(l, t);
    s_depthOff = !t->depth;
    if (s_depthOff) {
        gfx_depth_write(l, 0);
        gfx_disable(l, GFX_DEPTH_TEST);
    }
    gfx_scissor(l, 0, 0, t->w - 1, t->h - 1);
}

/* @from 0x021880 */
void WriteResetTarget(GfxList *l)
{
    gfx_target(l, NULL);
    if (s_depthOff) {
        gfx_depth_write(l, 1);
        gfx_enable(l, GFX_DEPTH_TEST);
    }
    full_scissor(l);
}

/* @from 0x02199c */
GfxList *BeginTargetCallList(const GfxTarget *t)
{
    GfxList *l = gfx_frame();

    WriteSetTarget(t, l);
    return l;
}

/* @from 0x021a80 */
void EndTargetCallList(void)
{
    WriteResetTarget(gfx_frame());
}

/* @from 0x021b38 */
void *AllocFrameData(uint32_t size)
{
    return gfx_frame_alloc(size);
}

/* @from 0x021b58 */
int GetListBufferUsed(void)
{
    return 0;
}

/* @from 0x021b80
   The list grows as needed: always as much as the original's buffer could hold at most. */
int GetListBufferFree(void)
{
    return 0x1000000;
}

/* @from 0x021b9c */
void WaitGraphics(void)
{
}

/* @from 0x021bbc
   The end of a tick: its list is complete, and the next begins with the next sixtieth. */
void FlipFrame(void)
{
    os_present();
    os_frame_wait();
}

/* @from 0x021c9c */
void WaitVblank(void)
{
    os_frame_wait();
}

/* @from 0x021e20
   The format only says how stencil values are kept (WriteClearCommands). The original fills all of the
   video memory meanwhile, so that no old picture shows in the wrong format: here that is a tick with
   the screen filled. */
void SwitchPixelFormat(int psm, uint32_t fill)
{
    GfxList *l;

    FlipFrame();
    FlipFrame();
    g_pixelFormat = psm;
    l = gfx_frame();
    gfx_clear(l, GFX_CLEAR_COLOR | GFX_CLEAR_STENCIL | GFX_CLEAR_DEPTH, fill & 0xffffff, fill >> 24, fill & 0xffff);
    gfx_cut();
    FlipFrame();
}
