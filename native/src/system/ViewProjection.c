/* ViewProjection.c: the view matrix, kept on the matrix stacks' second stack, and the projection, on the
 * first: reading and writing them, building them, and handing them to the drawing layer. */
#include "rr/rr_gfx.h"
#include "rr/rr_math.h"

static inline void set_matrix(Matrix *m, float a0, float a1, float a2, float a3, float a4, float a5,
                              float a6, float a7, float a8, float a9, float a10, float a11,
                              float a12, float a13, float a14, float a15)
{
    *m = (Matrix){ .f = { a0, a1, a2, a3, a4, a5, a6, a7, a8, a9, a10, a11, a12, a13, a14, a15 } };
}

static inline void set_translation_neg(Matrix *m, const Vec4 *t)
{
    m->f[12] = -t->x;
    m->f[13] = -t->y;
    m->f[14] = -t->z;
}

/* @from 0x0cd4b4 */
void GetViewMatrix(Matrix *out)
{
    CopyStack2Top(out);
}

/* @from 0x0cd4d0 */
void SetViewAndSend(const Matrix *m)
{
    SetStack2Top(m);
    SetViewMatrix(1, m);
}

/* @from 0x0cd500 */
void SendViewMatrix(void)
{
    SetViewMatrix(1, Stack2Top());
}

/* @from 0x0cd528 */
void WriteViewMatrix(GfxList *l)
{
    gfx_matrix(l, GFX_VIEW, Stack2Top()->f);
}

/* @from 0x0cd650 */
void PushViewMatrix(void)
{
    PushStack2();
}

/* @from 0x0cd66c */
void PopViewMatrix(void)
{
    PopStack2();
}

/* The view matrix from a unit vector against the viewing direction, with the eye moved into it. */
static void look_at(const Vec4 *eye, const Vec4 *dir, const Vec4 *up)
{
    Vec4 side, top, t;
    Matrix save;
    Matrix *m;

    Vec3Cross(&side, up, dir);
    Vec3Normalize(&side, &side);
    Vec3Cross(&top, dir, &side);
    m = Stack2Top();
    set_matrix(m, side.x, top.x, dir->x, 0.0f,
               side.y, top.y, dir->y, 0.0f,
               side.z, top.z, dir->z, 0.0f,
               0.0f, 0.0f, 0.0f, 1.0f);
    StoreTransform(&save);
    LoadTransform(m);
    Vec3TransformPoint(&t, eye);
    LoadTransform(&save);
    set_translation_neg(m, &t);
}

/* @from 0x0cd688 */
void ViewLookAlong(const Vec4 *eye, const Vec4 *dir, const Vec4 *up)
{
    Vec4 d;

    Vec3Normalize(&d, dir);
    look_at(eye, &d, up);
}

/* @from 0x0cd7c0 */
void ViewLookAtPoint(const Vec4 *eye, const Vec4 *at, const Vec4 *up)
{
    Vec4 d;

    Vec3Sub(&d, eye, at);
    Vec3Normalize(&d, &d);
    look_at(eye, &d, up);
}

static void move_eye_in(Matrix *m, const Vec4 *eye)
{
    Matrix save;
    Vec4 t;

    StoreTransform(&save);
    LoadTransform(m);
    Vec3TransformDirection(&t, eye);
    LoadTransform(&save);
    set_translation_neg(m, &t);
}

/* @from 0x0cd90c
   Angles about x, then y, then z. */
void ViewFromEulerXYZ(const Vec4 *eye, float x, float y, float z)
{
    Matrix *m = Stack2Top();

    EulerMatrixXYZ(m, x, y, z);
    move_eye_in(m, eye);
}

/* @from 0x0cd9c0
   Angles about y, then x, then z. */
void ViewFromEulerYXZ(const Vec4 *eye, float x, float y, float z)
{
    Matrix *m = Stack2Top();

    EulerMatrixYXZ(m, x, y, z);
    move_eye_in(m, eye);
}

/* @from 0x0cda74
   A rotation about the axis from b to a. The original also turns the up direction by it and throws
   the result away. */
void ViewFromAxisAngle(const Vec4 *a, const Vec4 *b, float angle)
{
    Vec4 axis;

    Vec3Sub(&axis, a, b);
    Vec3Normalize(&axis, &axis);
    RotationMatrixAxisInverse(Stack2Top(), &axis.x, angle);
}

/* @from 0x0cdb2c
   The inverse of the view's rotation, without a translation. */
Matrix *GetViewRotationTranspose(Matrix *out)
{
    return WriteRotationTranspose(Stack2Top(), out);
}

/* @from 0x0cdbc4 */
Matrix *WriteRotationTranspose(const Matrix *m, Matrix *out)
{
    set_matrix(out, m->f[0], m->f[4], m->f[8], 0.0f,
               m->f[1], m->f[5], m->f[9], 0.0f,
               m->f[2], m->f[6], m->f[10], 0.0f,
               0.0f, 0.0f, 0.0f, 1.0f);
    return out;
}

/* @from 0x0cdc3c */
void GetProjectionMatrix(Matrix *out)
{
    CopyStack1Top(out);
}

/* @from 0x0cdc58 */
void SetProjectionAndSend(const Matrix *m)
{
    SetStack1Top(m);
    SetViewMatrix(0, m);
}

/* @from 0x0cdc88 */
void SendProjectionMatrix(void)
{
    SetViewMatrix(0, Stack1Top());
}

/* @from 0x0cdcb0
   Left, right, bottom, top, near, far. */
void SetOrthographic(float l, float r, float b, float t, float n, float f)
{
    float sx = 2.0f / (r - l);
    float sy = 2.0f / (t - b);
    float sz = -2.0f / (f - n);
    float tx = -(r + l) / (r - l);
    float ty = -(t + b) / (t - b);
    float tz = -(f + n) / (f - n);

    set_matrix(Stack1Top(), sx, 0.0f, 0.0f, 0.0f,
               0.0f, sy, 0.0f, 0.0f,
               0.0f, 0.0f, sz, 0.0f,
               tx, ty, tz, 1.0f);
}

/* The perspective matrix with the scales sx and sy. */
static Matrix *set_perspective(float sx, float sy, float n, float f)
{
    float a = -(f + n) / (f - n);
    float b = f * -2.0f * n / (f - n);
    Matrix *m = Stack1Top();

    set_matrix(m, sx, 0.0f, 0.0f, 0.0f,
               0.0f, sy, 0.0f, 0.0f,
               0.0f, 0.0f, a, -1.0f,
               0.0f, 0.0f, b, 0.0f);
    return m;
}

/* @from 0x0cdd90
   From half the vertical angle and the aspect ratio. */
void SetPerspectiveFov(float fov, float aspect, float n, float f)
{
    float t = TanRational(fov);

    ProjectionChangedHook(set_perspective(1.0f / (t * aspect), 1.0f / t, n, f));
}

/* @from 0x0cde70
   From the vertical scale, 1 / tan of half the angle. */
void SetPerspectiveScale(float s, float aspect, float n, float f)
{
    ProjectionChangedHook(set_perspective(1.0f / (1.0f / s * aspect), s, n, f));
}

/* @from 0x0cdf38
   A part of the picture: sx, sy enlarge it, ox, oy (0 to 1 across the whole) move it. */
void SetPerspectiveOffCentre(float fov, float aspect, float sx, float ox, float sy, float oy, float n, float f)
{
    float t = TanRational(fov);
    float ta = t * aspect;
    Matrix *m = set_perspective(1.0f / ta * sx, 1.0f / t * sy, n, f);

    m->f[8] = (ox + ox - sx) + 1.0f;
    m->f[9] = (sy - (oy + oy)) - 1.0f;
    ProjectionChangedHook(m);
}
