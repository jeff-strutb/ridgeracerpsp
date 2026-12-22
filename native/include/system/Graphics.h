/* Graphics.h: the tick's drawing and its end. (Graphics.cpp, ListBuffer.c, DirectList.cpp.)
 *
 * The game records one list per tick, gfx_frame(); what the original records between BeginCallList and
 * EndCallList goes straight into it. FlipFrame ends the tick. How many pictures are made of a tick is
 * the display's business: none, one or several, each at its own moment between two ticks. So nothing
 * may count pictures, or expect a list to be drawn once or by a certain time.
 *
 * There is no framebuffer of 480 x 272 either: the screen has the window's size and shape
 * (rr/rr_view.h). For its content use gfx_texture_target(l, NULL), the picture being drawn, or
 * gfx_last_frame(), the one before; for a copy of the screen, gfx_target_new_screen. The
 * list buffer's chunks (NextCallListStart, CloseCallList, ChunkLinkAddress, SwapDisplayList,
 * BeginDirectList, EndDirectList) and the buffer addresses (Get...BufferOffset, ...Address) have no
 * native form. */
#ifndef SYSTEM_GRAPHICS_H
#define SYSTEM_GRAPHICS_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"

extern const int32_t g_ditherMatrix[16];        /* -4..3 */
extern const float g_identityMatrix[16];

void InitGraphics(uint32_t size);               /* the default state; size is not needed */
void ShutGraphics(void);
GfxList *BeginCallList(void);                   /* gfx_frame() */
void EndCallList(void);
/* Drawing into another target and back to the screen, with the scissor that goes with each. */
void WriteSetTarget(const GfxTarget *t, GfxList *l);
void WriteResetTarget(GfxList *l);
GfxList *BeginTargetCallList(const GfxTarget *t);
void EndTargetCallList(void);
void *AllocFrameData(uint32_t size);            /* memory that lives as long as this tick's
                                                   list may still be drawn */
int  GetListBufferUsed(void);                   /* 0 */
int  GetListBufferFree(void);                   /* plenty */
void WaitGraphics(void);                        /* nothing to wait for */
/* The end of a tick: os_present (the dialogs, then gfx_submit), then os_frame_wait, which shows
   pictures until the next sixtieth begins. */
void FlipFrame(void);
void WaitVblank(void);                          /* os_frame_wait: a sixtieth passes, nothing is submitted */
/* The screen's pixel format (0 5650, 1 5551, 2 4444, 3 8888): kept, and the screen filled. */
void SwitchPixelFormat(int psm, uint32_t fill);
extern int32_t g_pixelFormat;

#endif
