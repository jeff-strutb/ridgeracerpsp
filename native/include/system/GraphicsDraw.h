/* GraphicsDraw.h: clearing the screen, and lines, strips and rectangles in screen coordinates. All
 * draw into gfx_frame(), without culling (lines leave it as it is), fog and lighting, and textured only when the
 * name says so. The depth test and blending stay as they are.
 *
 * Coordinates are game pixels, placed by the gfx_anchor in effect. A clear takes the whole window. So does
 * a DrawRect2D from 0, 0 to 480, 272 or beyond (a fade, a flash): it is drawn with GFX_ANCHOR_FILL and
 * leaves the anchor at GFX_ANCHOR_CENTRE. A full-screen picture (DrawTexturedRect2D and the strips) needs
 * its caller to say GFX_ANCHOR_COVER or GFX_ANCHOR_FILL. */
#ifndef SYSTEM_GRAPHICSDRAW_H
#define SYSTEM_GRAPHICSDRAW_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"

typedef struct Pos16 { uint16_t x, y, z; } Pos16;       /* game pixels; depth. Positions that may
                                                           lie left of 0 or above it: ViewPos */
RR_SIZE32(Pos16, 0x6);
typedef struct ViewPos { int16_t x, y; uint16_t z; } ViewPos;       /* a point of the 3D view */
RR_SIZE32(ViewPos, 0x6);
typedef struct UV16 { uint16_t u, v; } UV16;            /* texels */
RR_SIZE32(UV16, 0x4);

extern GfxColor g_clearColor;
extern int32_t g_clearStencil;
extern uint16_t g_clearDepth;

void WaitDrawDone(void);
void SetClearColor(GfxColor color);
void SetClearStencil(int stencil);
void SetClearDepth(uint16_t depth);
void WriteClearCommands(int flags, GfxList *l);         /* flags: GFX_CLEAR_*; the whole window,
                                                           or the whole target in use */
void ClearScreen(int flags);
void DrawLineStrip2D(const Pos16 *v, uint32_t n, GfxColor color);
void DrawRect2D(const Pos16 *v, GfxColor color);        /* two corners */
void DrawTexturedRect2D(const Pos16 *v, const UV16 *uv, GfxColor color);
void DrawTriStrip2D(const Pos16 *v, uint32_t n, GfxColor color);
void DrawTexturedTriStrip2D(const Pos16 *v, const UV16 *uv, uint32_t n, GfxColor color);
/* The same through the matrices in use. */
void DrawLineStrip3D(const Vec4 *v, uint32_t n, GfxColor color);
void DrawTriStrip3D(const Vec4 *v, uint32_t n, GfxColor color);
void DrawTexturedTriStrip3D(const Vec4 *v, const Vec2 *uv, uint32_t n, GfxColor color);
/* Copies a rectangle of a texture's texels onto the screen as they are. */
void CopyImageToDrawBuffer(const GfxTexture *src, int sx, int sy, int w, int h, int dx, int dy);

#endif
