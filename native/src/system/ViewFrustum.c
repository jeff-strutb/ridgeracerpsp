/* ViewFrustum.c: hands matrices and the viewport to the drawing layer, and builds the side planes of what a
 * camera sees. */
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"

/* @from 0x0ce068
   0 the projection, 1 the view, 2 the world: GfxMatrix's numbers. */
void SetViewMatrix(int type, const Matrix *m)
{
    gfx_matrix(gfx_frame(), (GfxMatrix)type, m->f);
}

/* @from 0x0ce084
   The centre is given where 2048, 2048 is the middle of the screen. */
void SetViewport(int x, int y, int width, int height)
{
    gfx_viewport(gfx_frame(), (float)(x - 1808), (float)(y - 1912), (float)width, (float)height);
}

/* @from 0x0ce0a0 */
void NopHook(void)
{
}

/* @from 0x0ce0a8
   Called with each new projection matrix; nothing is left in it. */
void ProjectionChangedHook(Matrix *m)
{
    (void)m;
}

static inline void set_vec(Vec4 *p, float x, float y, float z)
{
    p->x = x;
    p->y = y;
    p->z = z;
}

static inline void set_normal(Vec4 *p, float x, float y, float z)
{
    set_vec(p, x, y, z);
    Vec3Normalize(p, p);
}

/* @from 0x0ce0b0
   Two sets of four planes as unit normals in view space: a for the whole picture, from the lens's
   scale x and aspect y; b for an area w and h pixels from the middle, d being half the
   screen's height. */
void BuildFrustumPlanes(Vec4 *a, Vec4 *b, float x, float y, float d, float w, float h)
{
    float sw, sh;

    set_normal(&a[0], x, 0.0f, -y);
    set_normal(&a[1], -x, 0.0f, -y);
    set_normal(&a[2], 0.0f, x, -1.0f);
    set_normal(&a[3], 0.0f, -x, -1.0f);
    sw = -(w / d);
    sh = -(h / d);
    set_normal(&b[0], x, 0.0f, sw);
    set_normal(&b[1], -x, 0.0f, sw);
    set_normal(&b[2], 0.0f, x, sh);
    set_normal(&b[3], 0.0f, -x, sh);
}

/* @from 0x0ce21c
   The four planes of a window of the picture, built in p and copied to out; the far sides' normals are
   turned round. */
void BuildWindowPlanes(Vec4 *out, Vec4 *p, float a, float b, float c, float w, float x, float h, float y)
{
    float sx, sy;

    (void)c;
    if (w == 0.0f)
        w = 1.0f;
    if (h == 0.0f)
        h = 1.0f;
    sx = 2.0f / w;
    sy = 2.0f / h;
    set_normal(&p[0], a, 0.0f, (-1.0f + sx * x) * b - 0.5f);
    out[0] = p[0];
    set_normal(&p[1], a, 0.0f, (-1.0f + sx * (x + 1.0f)) * b + 0.5f);
    Vec3Scale(&p[1], &p[1], -1.0f);
    out[1] = p[1];
    set_normal(&p[2], 0.0f, -a, -1.0f + sy * y - 0.5f);
    out[2] = p[2];
    set_normal(&p[3], 0.0f, -a, -1.0f + sy * (y + 1.0f) + 0.5f);
    Vec3Scale(&p[3], &p[3], -1.0f);
    out[3] = p[3];
}
