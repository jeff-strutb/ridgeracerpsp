/* CameraView.h: CView: an eye with its matrices, viewport and clip planes.
 *
 * The lens and the window. A camera that fills the screen shows whatever the window's shape and the
 * player's field-of-view setting make visible (rr/rr_view.h). That is applied in ONE place:
 * CView_UpdateProj, which every change of a view goes through (LookAt, LookDir, SetEuler, SetView ...
 * call CView_Update, and that calls it first). Nobody else calls rr_view_lens, rr_view_wedge or
 * rr_view_open for a CView, and nobody opens its scale or aspect by hand.
 *
 *   as the camera sets them, never opened:  halfFov, scale, aspect, w, h, halfW, halfH, clipHalf*
 *   made by CView_Update, opened:           openX, openY, proj, viewProj, clipA, clipB, planeA, planeB
 *                                           (and g_viewClipPlanes)
 *
 * Since the camera's own values are left alone, updating a view twice cannot open it twice. All
 * culling, clipping, tests for "on the screen" and level-of-detail distances read the opened ones: the
 * planes, viewProj, or CView_ExtentX and CView_ExtentY; never scale and aspect, 480 or 272.
 *
 * A camera for a target or a picture in a frame of its own (the mirror, the reflections, a car in a
 * menu's frame) sets ownFrame and keeps its shape: openX and openY are 1. */
#ifndef SYSTEM_CAMERAVIEW_H
#define SYSTEM_CAMERAVIEW_H

#include "rr/rr_gfx.h"
#include "rr/rr_math.h"
#include "rr/rr_view.h"

typedef struct CView {
    Vec4 pos;
    Mat44 clipA;                /* four clip planes (rows), as built: the edges of the screen */
    Mat44 clipB;                /* wider ones, for clipping polygons */
    Vec4 planeA[4];             /* the same normalised, with their distances from the eye */
    Vec4 planeB[4];
    float fwd[3];               /* the viewing direction */
    RR_ALIGN(16) Mat44 view;
    Mat44 proj;
    Mat44 viewProj;
    float halfFov;              /* half the lens's vertical angle, radians */
    float aspect;
    float zNear, zFar;
    float scale;                /* 1 / tan(halfFov) */
    int16_t widthSign;          /* -1: mirrored */
    uint8_t ownFrame;           /* 1: a target or a frame of its own; 0: it fills the window */
    uint8_t pad_1f7;
    int32_t w, h;               /* the picture in game pixels, w times widthSign: 480 x 272 */
    int32_t x, y;               /* its centre, where 2048, 2048 is the screen's */
    float halfW, halfH;
    float clipHalfWidth, clipHalfHeight;        /* clipB's half size in game pixels */
    float openX, openY;         /* how much wider and higher than the camera asked for it sees: the
                                   half extents at distance 1 are multiplied by these */
} CView;
RR_SIZE32(CView, 0x220);
RR_OFF32(CView, fwd, 0x110);
RR_OFF32(CView, view, 0x120);
RR_OFF32(CView, halfFov, 0x1e0);
RR_OFF32(CView, zNear, 0x1e8);
RR_OFF32(CView, w, 0x1f8);
RR_OFF32(CView, clipHalfHeight, 0x214);
RR_OFF32(CView, openY, 0x21c);          /* these two take the place of the original's padding */

/* What the view shows, opened: the half extents at distance 1. */
static inline float CView_ExtentX(const CView *v) { return v->aspect / v->scale * v->openX; }
static inline float CView_ExtentY(const CView *v) { return 1.0f / v->scale * v->openY; }

/* The clip planes in use, which the original keeps in the vector unit from CView_LoadClip on:
   clipNear is planeA (its matrix 6), clipFar planeB (its matrix 5). A plane's test is
   dot(plane.xyz, point) + plane.w. */
typedef struct ViewClipPlanes {
    Vec4 clipNear[4];
    Vec4 clipFar[4];
} ViewClipPlanes;
extern ViewClipPlanes g_viewClipPlanes;

/* The point in game pixels (rr_view.h): with a wide window x may be below 0 or past 480, with a tall one y
   below 0 or past 272. 0: behind the far plane or outside 1.3 times what the view shows.
   viewProj's -1..1 is the window's edge to edge, so the point is rr_view()->w / 2 and h / 2 times that
   from the middle (halfW, halfH), or halfW and halfH times it with ownFrame. Not openX and openY: those
   hold the field-of-view setting too, which is no matter of pixels. */
int  CView_Project(CView *self, int16_t *sx, int16_t *sy, float *sz, const Vec4 *p);
void CView_LookAt(CView *self, const Vec4 *at, const Vec4 *up);
void CView_Rotate(CView *self, const Vec4 *b, float angle);
void CView_SetEuler(CView *self, float x, float y, float z);
void CView_SetEulerYXZ(CView *self, float x, float y, float z);
void CView_LookDir(CView *self, const Vec4 *dir, const Vec4 *up);
void CView_SetView(CView *self, const Matrix *m);
/* Everything that follows from the view matrix and the lens: calls CView_UpdateProj, then makes viewProj and
   the clip planes: BuildFrustumPlanes with scale / openY, aspect * openX / openY, halfH,
   clipHalfWidth * openX / openY and clipHalfHeight, so that both sets open by openX and openY. */
void CView_Update(CView *self);
/* The projection. The one place where a full-screen camera's lens is opened: sets openX, openY from
   rr_view_open (rr_view_lens's opening as half extents, so that 480:272 at the default setting is
   exactly the original's), or to 1 with ownFrame, and builds proj with SetPerspectiveScale from
   scale / openY and aspect * openX / openY. */
void CView_UpdateProj(CView *self);
void CView_Combine(CView *self, Matrix *out);
void CView_Apply(CView *self);                  /* CView_Put into gfx_frame() */
void CView_PutViewport(CView *self, GfxList *l);        /* the whole window, unless ownFrame */
void CView_Put(CView *self, GfxList *l);        /* viewport, view, projection; loads the clip planes */
void CView_LoadClip(CView *self);
int  CView_InSphere(CView *self, const Vec4 *c, float r);
int  CView_InSphereNear(CView *self, const Vec4 *c, float r);
int  CView_InsideFar(CView *self, const Vec4 *c, float r);
int  CView_OutsideFar(CView *self, const Vec4 *c, float r);     /* a bit per plane */

/* The free PutViewport: centre (2048, 2048 the screen's) and size in game pixels, w negative for a
   mirrored picture. Without ownFrame the picture is the screen's and takes the whole window. */
void PutViewportRect(int x, int y, int w, int h, int ownFrame, GfxList *l);

float ZeroOne(void);
float ZeroTwo(void);
float OneOne(void);
float ZeroThree(void);
int   NoValue(void);

#endif
