/* The camera and projection object file (retail 0x0cd4b4 to 0x0ce068). The view matrix is
   kept on the matrix stack's second stack and the projection matrix on its first; this file
   reads and writes them, builds them (look-at, Euler angle and axis rotations, orthographic and
   perspective projections) and hands them to the graphics engine. */

struct Matrix;
void StoreTransform(Matrix *);
void LoadTransform(const Matrix *);
void PushStack2();
void PopStack2();
void CopyStack2Top(Matrix *);
void CopyStack1Top(Matrix *);
Matrix * Stack2Top();
Matrix * Stack1Top();
void SetStack2Top(const Matrix *);
void SetStack1Top(const Matrix *);
void SetViewMatrix(int, const Matrix *);
void ProjectionChangedHook(Matrix *);

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

/* Sixteen named entries: the rows of the x, y and z axes, then the translation. The names matter:
   a store to one entry never holds back a load of another one. */
struct Matrix {
    float xx, xy, xz, xw;
    float yx, yy, yz, yw;
    float zx, zy, zz, zw;
    float tx, ty, tz, tw;
} __attribute__((aligned(16)));

/* Writes the negation of a vector's first three components. */
static inline void SetNeg(Vec4 *d, const Vec4 *s)
{
    d->x = -s->x;
    d->y = -s->y;
    d->z = -s->z;
}

/* The same from a plain float array. */
static inline void SetNegF(Vec4 *d, const float *s)
{
    d->x = -s[0];
    d->y = -s[1];
    d->z = -s[2];
}

extern "C" {
Vec4 *Vec3Sub(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3Cross(Vec4 *d, const Vec4 *a, const Vec4 *b);
Vec4 *Vec3Normalize(Vec4 *d, const Vec4 *a);
Vec4 *Vec3TransformPoint(Vec4 *d, const Vec4 *a);
Vec4 *Vec3TransformDirection(Vec4 *d, const Vec4 *a);
Matrix *RotationMatrixAxisInverse(Matrix *m, const Vec4 *axis, float angle);
Matrix *EulerMatrixXYZ(Matrix *m, float x, float y, float z);
Matrix *EulerMatrixYXZ(Matrix *m, float x, float y, float z);
float TanRational(float a);
}

/* @implements 0x0cd4b4 us _Z13GetViewMatrixP6Matrix
   WHAT IT DOES: Copies the view matrix out. */
void GetViewMatrix(Matrix *out)
{
    CopyStack2Top(out);
}

/* @implements 0x0cd4d0 us _Z14SetViewAndSendPK6Matrix
   WHAT IT DOES: Sets the view matrix and hands it to the graphics engine. */
void SetViewAndSend(const Matrix *m)
{
    SetStack2Top(m);
    SetViewMatrix(1, m);
}

/* @implements 0x0cd500 us _Z14SendViewMatrixv
   WHAT IT DOES: Hands the current view matrix to the graphics engine. */
void SendViewMatrix(void)
{
    SetViewMatrix(1, Stack2Top());
}

#define VIEW_WORD(k) *p = (m[k] >> 8) | 0x3d000000; p++;

/* @implements 0x0cd528 us WriteViewMatrix
   WHAT IT DOES: Writes the view matrix into a display list as graphics engine commands: the
   matrix upload start, then the twelve entries of its upper 4x3 part. Returns the next free
   word. */
unsigned int *WriteViewMatrix(unsigned int *p)
{
    const unsigned int *m = (const unsigned int *)Stack2Top();
    *p = 0x3c000000;
    p++;
    VIEW_WORD(0) VIEW_WORD(1) VIEW_WORD(2)
    VIEW_WORD(4) VIEW_WORD(5) VIEW_WORD(6)
    VIEW_WORD(8) VIEW_WORD(9) VIEW_WORD(10)
    VIEW_WORD(12) VIEW_WORD(13) VIEW_WORD(14)
    return p;
}

/* @implements 0x0cd650 us _Z14PushViewMatrixv
   WHAT IT DOES: Pushes the view matrix stack. */
void PushViewMatrix(void)
{
    PushStack2();
}

/* @implements 0x0cd66c us _Z13PopViewMatrixv
   WHAT IT DOES: Pops the view matrix stack. */
void PopViewMatrix(void)
{
    PopStack2();
}

/* Sets all sixteen entries of a matrix. */
static inline void SetMatrix(Matrix *m, float a0, float a1, float a2, float a3, float a4, float a5,
                             float a6, float a7, float a8, float a9, float a10, float a11,
                             float a12, float a13, float a14, float a15)
{
    m->xx = a0;
    m->xy = a1;
    m->xz = a2;
    m->xw = a3;
    m->yx = a4;
    m->yy = a5;
    m->yz = a6;
    m->yw = a7;
    m->zx = a8;
    m->zy = a9;
    m->zz = a10;
    m->zw = a11;
    m->tx = a12;
    m->ty = a13;
    m->tz = a14;
    m->tw = a15;
}

/* Fills the view matrix from a normalised viewing direction, then moves the eye position into
   its translation. */
static inline __attribute__((always_inline)) void LookAt(const Vec4 *eye, Vec4 *dir, const Vec4 *up)
{
    Vec4 side, top;
    Matrix save;
    Vec4 t;
    Matrix *m;

    Vec3Cross(&side, up, dir);
    Vec3Normalize(&side, &side);
    Vec3Cross(&top, dir, &side);
    m = Stack2Top();
    SetMatrix(m, side.x, top.x, dir->x, 0.0f,
              side.y, top.y, dir->y, 0.0f,
              side.z, top.z, dir->z, 0.0f,
              0.0f, 0.0f, 0.0f, 1.0f);
    StoreTransform(&save);
    LoadTransform(m);
    Vec3TransformPoint(&t, eye);
    LoadTransform(&save);
    SetNeg((Vec4 *)&m->tx, &t);
}

/* @implements 0x0cd688 us _Z13ViewLookAlongPK4Vec4S1_S1_
   WHAT IT DOES: Builds the view matrix for an eye position looking along a direction, with the
   given up vector. */
void ViewLookAlong(const Vec4 *eye, const Vec4 *dir, const Vec4 *up)
{
    Vec4 d;

    Vec3Normalize(&d, dir);
    LookAt(eye, &d, up);
}

/* @implements 0x0cd7c0 us _Z15ViewLookAtPointPK4Vec4S1_S1_
   WHAT IT DOES: Builds the view matrix for an eye position looking at a target point, with the
   given up vector. */
void ViewLookAtPoint(const Vec4 *eye, const Vec4 *at, const Vec4 *up)
{
    Vec4 d;

    Vec3Sub(&d, eye, at);
    Vec3Normalize(&d, &d);
    LookAt(eye, &d, up);
}

/* @implements 0x0cd90c us _Z16ViewFromEulerXYZPK4Vec4fff
   WHAT IT DOES: Builds the view matrix from Euler angles (x, then y, then z) and an eye
   position. */
void ViewFromEulerXYZ(const Vec4 *eye, float x, float y, float z)
{
    Matrix save;
    Vec4 t;
    Matrix *m = Stack2Top();

    EulerMatrixXYZ(m, x, y, z);
    StoreTransform(&save);
    LoadTransform(m);
    Vec3TransformDirection(&t, eye);
    LoadTransform(&save);
    SetNegF((Vec4 *)&m->tx, &t.x);
}

/* @implements 0x0cd9c0 us _Z16ViewFromEulerYXZPK4Vec4fff
   WHAT IT DOES: Builds the view matrix from Euler angles (y, then x, then z) and an eye
   position. */
void ViewFromEulerYXZ(const Vec4 *eye, float x, float y, float z)
{
    Matrix save;
    Vec4 t;
    Matrix *m = Stack2Top();

    EulerMatrixYXZ(m, x, y, z);
    StoreTransform(&save);
    LoadTransform(m);
    Vec3TransformDirection(&t, eye);
    LoadTransform(&save);
    SetNegF((Vec4 *)&m->tx, &t.x);
}

static const Vec4 kUpAxis = {0.0f, 1.0f, 0.0f, 0.0f};

/* @implements 0x0cda74 us _Z17ViewFromAxisAnglePK4Vec4S1_f
   WHAT IT DOES: Builds the view matrix as a rotation by an angle about the axis from one point
   to another, then transforms the up direction by it (the result is not kept). */
void ViewFromAxisAngle(const Vec4 *a, const Vec4 *b, float angle)
{
    Vec4 axis;
    Matrix save;
    Matrix *m;

    Vec3Sub(&axis, a, b);
    Vec3Normalize(&axis, &axis);
    m = Stack2Top();
    RotationMatrixAxisInverse(m, &axis, angle);
    Vec4 up = kUpAxis;
    StoreTransform(&save);
    LoadTransform(m);
    Vec3TransformDirection(&up, &up);
    LoadTransform(&save);
}

/* @implements 0x0cdb2c us _Z24GetViewRotationTransposeP6Matrix
   WHAT IT DOES: Writes the transpose of the view matrix's rotation part (its inverse rotation)
   as a full matrix with no translation. Returns the output. */
Matrix *GetViewRotationTranspose(Matrix *out)
{
    Matrix *m = Stack2Top();
    SetMatrix(out, m->xx, m->yx, m->zx, 0.0f,
              m->xy, m->yy, m->zy, 0.0f,
              m->xz, m->yz, m->zz, 0.0f,
              0.0f, 0.0f, 0.0f, 1.0f);
    return out;
}

/* @implements 0x0cdbc4 us WriteRotationTranspose
   WHAT IT DOES: Writes the transpose of a matrix's rotation part as a full matrix with no
   translation. Returns the output. */
Matrix *WriteRotationTranspose(const Matrix *m, Matrix *out)
{
    SetMatrix(out, m->xx, m->yx, m->zx, 0.0f,
              m->xy, m->yy, m->zy, 0.0f,
              m->xz, m->yz, m->zz, 0.0f,
              0.0f, 0.0f, 0.0f, 1.0f);
    return out;
}

/* @implements 0x0cdc3c us _Z19GetProjectionMatrixP6Matrix
   WHAT IT DOES: Copies the projection matrix out. */
void GetProjectionMatrix(Matrix *out)
{
    CopyStack1Top(out);
}

/* @implements 0x0cdc58 us _Z20SetProjectionAndSendPK6Matrix
   WHAT IT DOES: Sets the projection matrix and hands it to the graphics engine. */
void SetProjectionAndSend(const Matrix *m)
{
    SetStack1Top(m);
    SetViewMatrix(0, m);
}

/* @implements 0x0cdc88 us _Z20SendProjectionMatrixv
   WHAT IT DOES: Hands the current projection matrix to the graphics engine. */
void SendProjectionMatrix(void)
{
    SetViewMatrix(0, Stack1Top());
}

/* @implements 0x0cdcb0 us _Z15SetOrthographicffffff
   WHAT IT DOES: Builds an orthographic projection matrix from the left, right, bottom, top,
   near and far planes. */
void SetOrthographic(float l, float r, float b, float t, float n, float f)
{
    float sx = 2.0f / (r - l);
    float sy = 2.0f / (t - b);
    float sz = -2.0f / (f - n);
    float tx = -(r + l) / (r - l);
    float ty = -(t + b) / (t - b);
    float tz = -(f + n) / (f - n);

    SetMatrix(Stack1Top(), sx, 0.0f, 0.0f, 0.0f,
              0.0f, sy, 0.0f, 0.0f,
              0.0f, 0.0f, sz, 0.0f,
              tx, ty, tz, 1.0f);
}

/* @implements 0x0cdd90 us _Z17SetPerspectiveFovffff
   WHAT IT DOES: Builds a perspective projection matrix from a field of view angle, an aspect
   ratio and the near and far planes, and passes it on. */
void SetPerspectiveFov(float fov, float aspect, float n, float f)
{
    float t, ta, A, B;
    Matrix *m;

    t = TanRational(fov);
    ta = t * aspect;
    A = -(f + n) / (f - n);
    B = f * -2.0f * n / (f - n);
    m = Stack1Top();
    SetMatrix(m, 1.0f / ta, 0.0f, 0.0f, 0.0f,
              0.0f, 1.0f / t, 0.0f, 0.0f,
              0.0f, 0.0f, A, -1.0f,
              0.0f, 0.0f, B, 0.0f);
    ProjectionChangedHook(m);
}

/* @implements 0x0cde70 us _Z19SetPerspectiveScaleffff
   WHAT IT DOES: Builds a perspective projection matrix from a vertical scale, an aspect ratio
   and the near and far planes, and passes it on. */
void SetPerspectiveScale(float s, float aspect, float n, float f)
{
    float sx, A, B;
    Matrix *m;

    sx = 1.0f / (1.0f / s * aspect);
    A = -(f + n) / (f - n);
    B = f * -2.0f * n / (f - n);
    m = Stack1Top();
    SetMatrix(m, sx, 0.0f, 0.0f, 0.0f,
              0.0f, s, 0.0f, 0.0f,
              0.0f, 0.0f, A, -1.0f,
              0.0f, 0.0f, B, 0.0f);
    ProjectionChangedHook(m);
}

/* @implements 0x0cdf38 us _Z23SetPerspectiveOffCentreffffffff
   WHAT IT DOES: Builds an off-centre perspective projection matrix (a field of view angle, an
   aspect ratio, a window offset and the near and far planes) and passes it on. */
void SetPerspectiveOffCentre(float a, float b, float c, float d, float e, float g, float n, float f)
{
    float t, tb, A, B;
    Matrix *mm;
    float *m;
    d = d + d;
    g = g + g;
    t = TanRational(a);
    tb = t * b;
    A = -(f + n) / (f - n);
    B = f * -2.0f * n / (f - n);
    d = d - c;
    mm = Stack1Top();
    m = &mm->xx;
    m[10] = A;
    m[11] = -1.0f;
    m[15] = m[13] = m[12] = m[7] = m[6] = m[4] = m[3] = m[2] = m[1] = 0.0f;
    m[14] = B;
    m[5] = 1.0f / t * e;
    e = e - g;
    m[0] = 1.0f / tb * c;
    m[8] = d + 1.0f;
    m[9] = e - 1.0f;
    ProjectionChangedHook(mm);
}
