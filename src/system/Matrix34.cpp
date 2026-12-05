/* The three by three float matrix of the camera math library (retail 0x09f344 to 0x09d228). */

#include <math.h>

extern "C" {
float SinPolyHalfTurn(float a);
float CosPolyHalfTurn(float a);
}

/* An angle in radians, passed by value in an integer register. */
union Angle {
    float a;
    float Rad() const { return a; }
};

struct Mat34;

struct Mat33 {
    float m[3][3];
};

/* A 3x3 matrix with a translation row. */
struct Mat43 {
    float m[4][3];
};

struct Mat44 {
    float m[4][4];
};

struct Vec3 {
    float v[3];
    Vec3 &SetTransposedProduct(const Mat34 &m, const Vec3 &a);
    Vec3 &SetTransposedProductViaCall(const Mat34 &m, const Vec3 &a);
    Vec3 &SetProduct(const Mat34 &m, const Vec3 &a);
    Vec3 &SetCross(const Vec3 &a, const Vec3 &b);
};

/* A row of four floats. */
struct Vec4 {
    float v[4];
    Vec4() {}
    Vec4(float x, float y, float z, float w)
    {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = w;
    }
};

/* Row orders for the orthonormalisation: kept, made perpendicular, replaced by the cross
   product. */
extern "C" const signed char OrthonormalizeRowOrder[6][3];

struct Mat34 {
    float m[3][4];
    Mat34();
    Mat34(float s);
    Mat34(const float (*src)[3]);
    Mat34(float m00, float m10, float m20, float m01, float m11, float m21, float m02, float m12,
          float m22);
    Mat34(const Vec3 &r0, const Vec3 &r1, const Vec3 &r2);
    Mat34(const Mat34 &s);
    Mat34(const Mat33 &s);
    Mat34(const Mat43 &s);
    Mat34(const Mat44 &s);
    Mat34 &SetIdentity();
    Mat34 &Orthonormalize(int order);
    float Determinant() const __attribute__((weak));
    Mat34 &SetInverse(const Mat34 &s);
    Mat34 &Transpose();
    Mat34 Transposed() const;
    Mat34 &RotatePlane(Angle a, int i, int j);
    Mat34 &RotateX(Angle a);
    Mat34 &RotateY(Angle a);
    Mat34 &RotateZ(Angle a);
    float At(int i, int j) const { return m[i][j]; }
};

/* @implements 0x09f344 us _ZN5Mat34C2Ev
   WHAT IT DOES: Leaves the matrix uninitialised (base object constructor). */
/* @implements 0x09f34c us _ZN5Mat34C1Ev
   WHAT IT DOES: The same, as the complete object constructor. */
Mat34::Mat34()
{
}

/* @implements 0x09f524 us _ZN5Mat34C2Ef
   WHAT IT DOES: Builds a scaled identity: the diagonal set to s, every other element zero. */
/* @implements 0x09f54c us _ZN5Mat34C1Ef
   WHAT IT DOES: The same, as the complete object constructor. */
Mat34::Mat34(float s)
{
    m[0][1] = 0;
    m[0][2] = 0;
    m[1][0] = 0;
    m[1][2] = 0;
    m[2][0] = 0;
    m[2][1] = 0;
    m[0][0] = m[1][1] = m[2][2] = s;
}

/* @implements 0x09f574 us _ZN5Mat34C2EPA3_Kf
   WHAT IT DOES: Builds the transpose of a 3x3 array (into the padded rows). */
/* @implements 0x09f5c4 us _ZN5Mat34C1EPA3_Kf
   WHAT IT DOES: The same, as the complete object constructor. */
Mat34::Mat34(const float (*src)[3])
{
    for (int i = 0; i < 3; i++)
        for (int j = 0; j < 3; j++)
            m[j][i] = src[i][j];
}

/* @implements 0x09f614 us _ZN5Mat34C2Efffffffff
   WHAT IT DOES: Builds the matrix from nine elements given column by column. */
/* @implements 0x09f640 us _ZN5Mat34C1Efffffffff
   WHAT IT DOES: The same, as the complete object constructor. */
Mat34::Mat34(float m00, float m10, float m20, float m01, float m11, float m21, float m02,
             float m12, float m22)
{
    m[0][0] = m00;
    m[1][0] = m10;
    m[2][0] = m20;
    m[0][1] = m01;
    m[1][1] = m11;
    m[2][1] = m21;
    m[0][2] = m02;
    m[1][2] = m12;
    m[2][2] = m22;
}

/* @implements 0x09f66c us _ZN5Mat34C2ERK4Vec3S2_S2_
   WHAT IT DOES: Builds the matrix from three row vectors. */
/* @implements 0x09f6b8 us _ZN5Mat34C1ERK4Vec3S2_S2_
   WHAT IT DOES: The same, as the complete object constructor. */
Mat34::Mat34(const Vec3 &r0, const Vec3 &r1, const Vec3 &r2)
{
    m[0][0] = r0.v[0];
    m[0][1] = r0.v[1];
    m[0][2] = r0.v[2];
    m[1][0] = r1.v[0];
    m[1][1] = r1.v[1];
    m[1][2] = r1.v[2];
    m[2][0] = r2.v[0];
    m[2][1] = r2.v[1];
    m[2][2] = r2.v[2];
}

/* @implements 0x09fe04 us _ZN5Mat34C2ERKS_
   WHAT IT DOES: Copies a matrix, column by column. */
/* @implements 0x09fe44 us _ZN5Mat34C1ERKS_
   WHAT IT DOES: The same, as the complete object constructor. */
Mat34::Mat34(const Mat34 &s)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            m[i][j] = s.m[i][j];
}

/* @implements 0x09fe84 us _ZN4Vec320SetTransposedProductERK5Mat34RKS_
   WHAT IT DOES: Sets the vector to the transposed matrix times a and returns it. */
Vec3 &Vec3::SetTransposedProduct(const Mat34 &m, const Vec3 &a)
{
    v[0] = m.m[0][0] * a.v[0] + m.m[1][0] * a.v[1] + m.m[2][0] * a.v[2];
    v[1] = m.m[0][1] * a.v[0] + m.m[1][1] * a.v[1] + m.m[2][1] * a.v[2];
    v[2] = m.m[0][2] * a.v[0] + m.m[1][2] * a.v[1] + m.m[2][2] * a.v[2];
    return *this;
}

/* @implements 0x09ff1c us _ZN4Vec327SetTransposedProductViaCallERK5Mat34RKS_
   WHAT IT DOES: The same as SetTransposedProduct, through a call. */
Vec3 &Vec3::SetTransposedProductViaCall(const Mat34 &m, const Vec3 &a)
{
    SetTransposedProduct(m, a);
    return *this;
}

/* @implements 0x09ff44 us _ZN5Mat3411SetIdentityEv
   WHAT IT DOES: Sets the matrix to the identity and returns it. */
Mat34 &Mat34::SetIdentity()
{
    m[0][1] = 0;
    m[0][2] = 0;
    m[1][0] = 0;
    m[1][2] = 0;
    m[2][0] = 0;
    m[2][1] = 0;
    m[0][0] = m[1][1] = m[2][2] = 1.0f;
    return *this;
}

/* Scales the first three floats to unit length. */
static inline void Normalize(float *v, float one)
{
    float inv = one / sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    v[0] = v[0] * inv;
    v[1] = v[1] * inv;
    v[2] = v[2] * inv;
}

/* @implements 0x09ff78 us _ZN5Mat3414OrthonormalizeEi
   WHAT IT DOES: Re-orthonormalises the three rows in place (Gram-Schmidt) in the row order
   chosen by the code: the first row normalised, the second made perpendicular to it and
   normalised, the third replaced by their cross product (with 1 as its fourth word); returns
   the matrix.
   WAITS: no
   entry: this, row order code 0..5; exit: this.
   The constant 1.0f is a local passed to the normalising helper and stored as the fourth word:
   the constant's load is then emitted before the first sqrt's branch (retail), not after it. */
Mat34 &Mat34::Orthonormalize(int order)
{
    float *a = m[OrthonormalizeRowOrder[order][0]];
    float *b = m[OrthonormalizeRowOrder[order][1]];
    float *c = m[OrthonormalizeRowOrder[order][2]];
    float one = 1.0f;
    Normalize(a, one);
    float d = b[0] * a[0] + b[1] * a[1] + b[2] * a[2];
    Vec4 p(d * a[0], d * a[1], d * a[2], one);
    b[0] = b[0] - p.v[0];
    b[1] = b[1] - p.v[1];
    b[2] = b[2] - p.v[2];
    Normalize(b, one);
    ((Vec3 *)&p)->SetCross(*(Vec3 *)a, *(Vec3 *)b);
    *(Vec4 *)c = p;
    return *this;
}

/* @implements 0x0a03d4 us _Z18Mat34LookDirectionP5Mat34PK4Vec4
   WHAT IT DOES: Builds the rotation matrix whose third row is the unit vector opposite to dir,
   whose second row is the world up (0, 1, 0) made perpendicular to it, and whose first row is
   their cross product; returns the destination.
   WAITS: no
   entry: out, dir (x, y, z, w); exit: out filled. The 1.0f is a local (see Mat34::Orthonormalize); up is
   built before the negation of the copy of dir, which puts its stores first. */
Mat34 *Mat34LookDirection(Mat34 *out, const Vec4 *dir)
{
    Vec4 f = *dir;
    Vec4 t;
    float one = 1.0f;
    Vec4 up(0.0f, one, 0.0f, one);
    f.v[0] = -f.v[0];
    f.v[1] = -f.v[1];
    f.v[2] = -f.v[2];
    Normalize(f.v, one);
    float d = up.v[0] * f.v[0] + up.v[1] * f.v[1] + up.v[2] * f.v[2];
    Vec4 p(d * f.v[0], d * f.v[1], d * f.v[2], one);
    up.v[0] = up.v[0] - p.v[0];
    up.v[1] = up.v[1] - p.v[1];
    up.v[2] = up.v[2] - p.v[2];
    Normalize(up.v, one);
    ((Vec3 *)&p)->SetCross(*(Vec3 *)&up, *(Vec3 *)&f);
    t = p;
    Mat34 m(*(Vec3 *)&t, *(Vec3 *)&up, *(Vec3 *)&f);
    *out = m;
    return out;
}

/* @implements 0x0a05f8 us _Z18Mat34LookDirWithUpP5Mat344Vec4S1_
   WHAT IT DOES: The same as Mat34LookDirection with the up vector given: the third row is the unit
   vector opposite to dir, the second row is up made perpendicular to it and normalised, and
   the first row is their cross product; returns the destination.
   WAITS: no
   entry: out, dir, up (by value); exit: out filled. `float one` comes after the negations: declared first
   its load issues early, retail's is last, in the delay slot of the sqrt's branch.
   dir and up are by-value Vec4 parameters: on this EABI the caller passes their addresses and
   the callee copies them into its own frame. */
Mat34 *Mat34LookDirWithUp(Mat34 *out, Vec4 f, Vec4 up)
{
    Vec4 t;
    f.v[0] = -f.v[0];
    f.v[1] = -f.v[1];
    f.v[2] = -f.v[2];
    float one = 1.0f;
    Normalize(f.v, one);
    float d = up.v[0] * f.v[0] + up.v[1] * f.v[1] + up.v[2] * f.v[2];
    Vec4 p(d * f.v[0], d * f.v[1], d * f.v[2], one);
    up.v[0] = up.v[0] - p.v[0];
    up.v[1] = up.v[1] - p.v[1];
    up.v[2] = up.v[2] - p.v[2];
    Normalize(up.v, one);
    ((Vec3 *)&p)->SetCross(*(Vec3 *)&up, *(Vec3 *)&f);
    t = p;
    Mat34 m(*(Vec3 *)&t, *(Vec3 *)&up, *(Vec3 *)&f);
    *out = m;
    return out;
}

/* @implements 0x0a5678 us _Z15Mat34LookTowardPK4Vec3S1_P5Mat34
   WHAT IT DOES: Builds the rotation matrix that looks from eye toward target with the world up
   (0, 1, 0): the third row is the unit vector from target to eye, the second row is up made
   perpendicular to it and normalised, the first row is their cross product; the matrix is
   written through the destination. */
void Mat34LookToward(const Vec3 *eye, const Vec3 *target, Mat34 *out)
{
    Vec4 t;
    Vec4 up(0.0f, 1.0f, 0.0f, 1.0f);
    Vec4 f;
    Vec4 p(eye->v[0] - target->v[0], eye->v[1] - target->v[1], eye->v[2] - target->v[2], 1.0f);
    f = p;
    float one = 1.0f;
    Normalize(f.v, one);
    float d = f.v[1];
    p.v[3] = one;
    p.v[0] = d * f.v[0];
    p.v[1] = d * f.v[1];
    p.v[2] = d * f.v[2];
    up.v[0] = up.v[0] - p.v[0];
    up.v[1] = up.v[1] - p.v[1];
    up.v[2] = up.v[2] - p.v[2];
    Normalize(up.v, one);
    ((Vec3 *)&p)->SetCross(*(Vec3 *)&up, *(Vec3 *)&f);
    t = p;
    Mat34 m(*(Vec3 *)&t, *(Vec3 *)&up, *(Vec3 *)&f);
    *out = m;
}

/* @implements 0x0a5afc us _Z17Mat34LookTowardUpPK4Vec3S1_4Vec4P5Mat34
   WHAT IT DOES: The same as Mat34LookToward with the up vector given: the third row is the unit
   vector from target to eye, the second row is up made perpendicular to it and normalised, the
   first row is their cross product; written through the destination. */
void Mat34LookTowardUp(const Vec3 *eye, const Vec3 *target, Vec4 up, Mat34 *out)
{
    Vec4 t;
    Vec4 f;
    Vec4 p(eye->v[0] - target->v[0], eye->v[1] - target->v[1], eye->v[2] - target->v[2], 1.0f);
    f = p;
    float one = 1.0f;
    Normalize(f.v, one);
    float d = up.v[0] * f.v[0] + up.v[1] * f.v[1] + up.v[2] * f.v[2];
    p.v[3] = one;
    p.v[0] = d * f.v[0];
    p.v[1] = d * f.v[1];
    p.v[2] = d * f.v[2];
    up.v[0] = up.v[0] - p.v[0];
    up.v[1] = up.v[1] - p.v[1];
    up.v[2] = up.v[2] - p.v[2];
    Normalize(up.v, one);
    ((Vec3 *)&p)->SetCross(*(Vec3 *)&up, *(Vec3 *)&f);
    t = p;
    Mat34 m(*(Vec3 *)&t, *(Vec3 *)&up, *(Vec3 *)&f);
    *out = m;
}

/* @implements 0x0a0140 us _ZNK5Mat3411DeterminantEv
   WHAT IT DOES: Returns the determinant. */
float Mat34::Determinant() const
{
    return m[0][0] * m[1][1] * m[2][2] - m[0][0] * m[1][2] * m[2][1] + m[1][0] * m[2][1] * m[0][2]
           - m[1][0] * m[0][1] * m[2][2] + m[2][0] * m[1][2] * m[0][1] - m[2][0] * m[1][1] * m[0][2];
}

/* @implements 0x0a01ac us _ZN5Mat3410SetInverseERKS_
   WHAT IT DOES: Sets the matrix to the inverse of s (the adjugate over the determinant) and
   returns it.
   HOW: divides each cofactor by the determinant from Determinant (called once).
   WAITS: no. entry: this, s; exit: returns this.
   Determinant is declared weak so GCC does not take it for a pure call: with a pure callee sched2
   puts sw ra first, retail stores it after the argument moves. */
Mat34 &Mat34::SetInverse(const Mat34 &s)
{
    float inv = 1.0f / s.Determinant();
    m[0][0] = (s.m[1][1] * s.m[2][2] - s.m[1][2] * s.m[2][1]) * inv;
    m[1][0] = (s.m[1][2] * s.m[2][0] - s.m[1][0] * s.m[2][2]) * inv;
    m[2][0] = (s.m[1][0] * s.m[2][1] - s.m[1][1] * s.m[2][0]) * inv;
    m[0][1] = (s.m[2][1] * s.m[0][2] - s.m[2][2] * s.m[0][1]) * inv;
    m[1][1] = (s.m[2][2] * s.m[0][0] - s.m[2][0] * s.m[0][2]) * inv;
    m[2][1] = (s.m[2][0] * s.m[0][1] - s.m[2][1] * s.m[0][0]) * inv;
    m[0][2] = (s.m[0][1] * s.m[1][2] - s.m[0][2] * s.m[1][1]) * inv;
    m[1][2] = (s.m[0][2] * s.m[1][0] - s.m[0][0] * s.m[1][2]) * inv;
    m[2][2] = (s.m[0][0] * s.m[1][1] - s.m[0][1] * s.m[1][0]) * inv;
    return *this;
}

/* @implements 0x0a039c us _ZN5Mat349TransposeEv
   WHAT IT DOES: Transposes the matrix in place and returns it. */
Mat34 &Mat34::Transpose()
{
    float t;
    t = m[1][0];
    m[1][0] = m[0][1];
    m[0][1] = t;
    t = m[2][0];
    m[2][0] = m[0][2];
    m[0][2] = t;
    t = m[2][1];
    m[2][1] = m[1][2];
    m[1][2] = t;
    return *this;
}

/* @implements 0x0a0944 us _ZNK5Mat3410TransposedEv
   WHAT IT DOES: Returns the transposed matrix. The elements are read through the inline At(),
   whose inlined bodies evaluate the register arguments before the stack one. */
Mat34 Mat34::Transposed() const
{
    return Mat34(At(0, 0), At(0, 1), At(0, 2), At(1, 0), At(1, 1), At(1, 2), At(2, 0), At(2, 1),
                 At(2, 2));
}

/* @implements 0x0a0994 us _ZN4Vec310SetProductERK5Mat34RKS_
   WHAT IT DOES: Sets the vector to the matrix times a and returns it. */
Vec3 &Vec3::SetProduct(const Mat34 &m, const Vec3 &a)
{
    v[0] = m.m[0][0] * a.v[0] + m.m[0][1] * a.v[1] + m.m[0][2] * a.v[2];
    v[1] = m.m[1][0] * a.v[0] + m.m[1][1] * a.v[1] + m.m[1][2] * a.v[2];
    v[2] = m.m[2][0] * a.v[0] + m.m[2][1] * a.v[1] + m.m[2][2] * a.v[2];
    return *this;
}

/* @implements 0x0a0e3c us _ZN5Mat34C2ERK5Mat33
   WHAT IT DOES: Builds the matrix from a 3x3 matrix, column by column. */
/* @implements 0x0a0e80 us _ZN5Mat34C1ERK5Mat33
   WHAT IT DOES: The same, as the complete object constructor. */
Mat34::Mat34(const Mat33 &s)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            m[i][j] = s.m[i][j];
}

/* @implements 0x0a0ec4 us _ZN5Mat34C2ERK5Mat43
   WHAT IT DOES: Builds the matrix from a 4x3 matrix's rotation part, column by column. */
/* @implements 0x0a0f08 us _ZN5Mat34C1ERK5Mat43
   WHAT IT DOES: The same, as the complete object constructor. */
Mat34::Mat34(const Mat43 &s)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            m[i][j] = s.m[i][j];
}

/* @implements 0x0a0f4c us _ZN5Mat34C2ERK5Mat44
   WHAT IT DOES: Builds the matrix from a 4x4 matrix's upper left 3x3, column by column. */
/* @implements 0x0a0f8c us _ZN5Mat34C1ERK5Mat44
   WHAT IT DOES: The same, as the complete object constructor. */
Mat34::Mat34(const Mat44 &s)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            m[i][j] = s.m[i][j];
}

/* @implements 0x0a082c us _ZN5Mat3411RotatePlaneE5Angleii
   WHAT IT DOES: Rotates every row's (i, j) pair of elements by the angle and returns the
   matrix. */
Mat34 &Mat34::RotatePlane(Angle a, int i, int j)
{
    float c = SinPolyHalfTurn(a.Rad());
    float s = CosPolyHalfTurn(a.Rad());
    for (int r = 0; r < 3; r++) {
        float x = m[r][i], y = m[r][j];
        m[r][i] = x * s - y * c;
        m[r][j] = x * c + y * s;
    }
    return *this;
}

/* @implements 0x0a08e4 us _ZN5Mat347RotateXE5Angle
   WHAT IT DOES: Rotates about the x axis (the (1, 2) pairs). */
Mat34 &Mat34::RotateX(Angle a)
{
    return RotatePlane(a, 1, 2);
}

/* @implements 0x0a0904 us _ZN5Mat347RotateYE5Angle
   WHAT IT DOES: Rotates about the y axis (the (2, 0) pairs). */
Mat34 &Mat34::RotateY(Angle a)
{
    return RotatePlane(a, 2, 0);
}

/* @implements 0x0a0924 us _ZN5Mat347RotateZE5Angle
   WHAT IT DOES: Rotates about the z axis (the (0, 1) pairs). */
Mat34 &Mat34::RotateZ(Angle a)
{
    return RotatePlane(a, 0, 1);
}
