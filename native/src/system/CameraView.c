/* CameraView.c: an eye with its view, projection and combined matrices, its viewport and two sets of four
 * clip planes, and tests of spheres against them. */
#include "system/CameraView.h"

/* Where the drawing space has the screen's top left corner. */
enum { SCREEN_LEFT = 2048 - 240, SCREEN_TOP = 2048 - 136 };

ViewClipPlanes g_viewClipPlanes;

/* @from 0x0cbfe4 */
int CView_Project(CView *self, int16_t *sx, int16_t *sy, float *sz, const Vec4 *p)
{
    Vec4 v;
    int r;
    float w = self->halfW, h = self->halfH;

    PushTransform();
    LoadTransform(&self->viewProj);
    r = Vec3Project(&v, p);
    PopTransform();
    if (!r)
        return 0;
    if (1.0f <= v.z)
        return 0;
    if (1.3f < v.x || v.x < -1.3f || 1.3f < v.y || v.y < -1.3f)
        return 0;
    if (!self->ownFrame) {
        w = rr_view()->w * 0.5f;
        h = rr_view()->h * 0.5f;
    }
    *sx = (int16_t)rr_f2i(v.x * (w * (float)self->widthSign) + self->halfW);
    *sy = (int16_t)rr_f2i(self->halfH - h * v.y);
    *sz = v.z;
    return 1;
}

/* @from 0x0cc118 */
void CView_LookAt(CView *self, const Vec4 *at, const Vec4 *up)
{
    ViewLookAtPoint(&self->pos, at, up);
    CView_Update(self);
}

/* @from 0x0cc144
   Turns the view about the axis from the eye to a point. */
void CView_Rotate(CView *self, const Vec4 *b, float angle)
{
    ViewFromAxisAngle(&self->pos, b, angle);
    CView_Update(self);
}

/* @from 0x0cc170 */
void CView_SetEuler(CView *self, float x, float y, float z)
{
    ViewFromEulerXYZ(&self->pos, x, y, z);
    CView_Update(self);
}

/* @from 0x0cc19c */
void CView_SetEulerYXZ(CView *self, float x, float y, float z)
{
    ViewFromEulerYXZ(&self->pos, x, y, z);
    CView_Update(self);
}

/* @from 0x0cc1c8 */
void CView_LookDir(CView *self, const Vec4 *dir, const Vec4 *up)
{
    ViewLookAlong(&self->pos, dir, up);
    CView_Update(self);
}

/* @from 0x0cc1f4 */
void CView_SetView(CView *self, const Matrix *m)
{
    SetViewAndSend(m);
    CView_Update(self);
}

/* @from 0x0cc224
   Everything that follows from the view matrix and the lens. The planes are built in view space and turned into
   the world's, each with its distance from the origin. */
void CView_Update(CView *self)
{
    Matrix save;
    float open;

    CopyStack2Top(&self->view);
    self->fwd[0] = self->view.f[2];
    self->fwd[1] = self->view.f[6];
    self->fwd[2] = self->view.f[10];
    CView_UpdateProj(self);
    CView_Combine(self, &self->viewProj);
    open = self->openX / self->openY;
    BuildFrustumPlanes(self->clipA.r, self->clipB.r, self->scale / self->openY, self->aspect * open,
                       self->halfH, self->clipHalfWidth * open, self->clipHalfHeight);
    StoreTransform(&save);
    LoadTransform(&self->view);
    TransposeRotation();
    for (int i = 0; i < 4; i++) {
        Vec3TransformDirection(&self->planeA[i], &self->clipA.r[i]);
        self->planeA[i].w = -Vec3Dot(&self->planeA[i], &self->pos);
        Vec3TransformDirection(&self->planeB[i], &self->clipB.r[i]);
        self->planeB[i].w = -Vec3Dot(&self->planeB[i], &self->pos);
    }
    CView_LoadClip(self);
    LoadTransform(&save);
}

/* @from 0x0cc344
   The one place where a full-screen camera's lens is opened for the window. */
void CView_UpdateProj(CView *self)
{
    if (self->ownFrame)
        self->openX = self->openY = 1.0f;
    else
        rr_view_open(&self->openX, &self->openY);
    SetPerspectiveScale(self->scale / self->openY, self->aspect * (self->openX / self->openY),
                        self->zNear, self->zFar);
    CopyStack1Top(&self->proj);
}

/* @from 0x0cc384
   The view, then the projection. */
void CView_Combine(CView *self, Matrix *out)
{
    Matrix save;

    StoreTransform(&save);
    SetIdentityTransform();
    MultiplyTransform(&self->proj);
    MultiplyTransform(&self->view);
    StoreTransform(out);
    LoadTransform(&save);
}

/* @from 0x0cc3e4 */
void CView_Apply(CView *self)
{
    CView_Put(self, gfx_frame());
}

/* @from 0x0cc438 */
void CView_PutViewport(CView *self, GfxList *l)
{
    PutViewportRect(self->x, self->y, self->w, self->h, self->ownFrame, l);
}

/* @from 0x0cc4e4
   A frame of its own has an even size, as there; the screen's is always given as 480 x 272, which the
   drawing layer takes for the whole window. */
void PutViewportRect(int x, int y, int w, int h, int ownFrame, GfxList *l)
{
    if (ownFrame) {
        w = w / 2 * 2;
        h = h / 2 * 2;
    } else {
        w = w < 0 ? -480 : 480;
        h = h < 0 ? -272 : 272;
    }
    gfx_viewport(l, (float)(x - SCREEN_LEFT), (float)(y - SCREEN_TOP), (float)w, (float)h);
}

/* @from 0x0cc584 */
void CView_Put(CView *self, GfxList *l)
{
    CView_PutViewport(self, l);
    gfx_matrix(l, GFX_VIEW, self->view.f);
    gfx_matrix(l, GFX_PROJ, self->proj.f);
    CView_LoadClip(self);
}

/* @from 0x0cc8a0 */
void CView_LoadClip(CView *self)
{
    memcpy(g_viewClipPlanes.clipNear, self->planeA, sizeof g_viewClipPlanes.clipNear);
    memcpy(g_viewClipPlanes.clipFar, self->planeB, sizeof g_viewClipPlanes.clipFar);
}

/* The tests take the planes loaded last, whichever view they are asked of. */
static void plane_distances(float d[4], const Vec4 plane[4], const Vec4 *c, float r)
{
    for (int i = 0; i < 4; i++)
        d[i] = plane[i].x * c->x + plane[i].y * c->y + plane[i].z * c->z + plane[i].w + r;
}

static int all_inside(const float d[4])
{
    return d[0] > 0.0f && d[1] > 0.0f && d[2] > 0.0f && d[3] > 0.0f;
}

/* @from 0x0cc8c8
   Whether any of a sphere is within the picture's four sides. */
int CView_InSphere(CView *self, const Vec4 *c, float r)
{
    float d[4];

    (void)self;
    plane_distances(d, g_viewClipPlanes.clipNear, c, r);
    return all_inside(d);
}

/* @from 0x0cc940
   Whether all of it is. */
int CView_InSphereNear(CView *self, const Vec4 *c, float r)
{
    float d[4];

    (void)self;
    plane_distances(d, g_viewClipPlanes.clipNear, c, -r);
    return all_inside(d);
}

/* @from 0x0cc9b8
   Whether all of it is within the wider planes, so that nothing of it needs clipping. */
int CView_InsideFar(CView *self, const Vec4 *c, float r)
{
    float d[4];

    (void)self;
    plane_distances(d, g_viewClipPlanes.clipFar, c, -r);
    return all_inside(d);
}

/* @from 0x0cca30
   Which of the wider planes it crosses or lies outside of, a bit each. */
int CView_OutsideFar(CView *self, const Vec4 *c, float r)
{
    float d[4];
    int m = 0;

    (void)self;
    plane_distances(d, g_viewClipPlanes.clipFar, c, -r);
    for (int i = 0; i < 4; i++)
        if (d[i] < 0.0f)
            m |= 1 << i;
    return m;
}

/* @from 0x0ccab4 */
float ZeroOne(void)
{
    return 0.0f;
}

/* @from 0x0ccac0 */
float ZeroTwo(void)
{
    return 0.0f;
}

/* @from 0x0ccacc */
float OneOne(void)
{
    return 1.0f;
}

/* @from 0x0ccad8 */
float ZeroThree(void)
{
    return 0.0f;
}

/* @from 0x0ccae4 */
int NoValue(void)
{
    return 0;
}
