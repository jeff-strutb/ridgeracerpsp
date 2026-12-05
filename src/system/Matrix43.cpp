/* The 4x3 float matrix of the camera math library: a 3x3 rotation in its first three rows and
   a translation in the fourth (retail 0x0a1980 to 0x0a22cc). */

extern "C" {
float SinPolyHalfTurn(float a);
float CosPolyHalfTurn(float a);
}

/* An angle in radians, passed by value in an integer register. */
union Angle {
    float a;
    float Rad() const { return a; }
};

struct Mat43;

struct Vec3 {
    float v[3];
    Vec3 &SetTransformedPoint(const Mat43 &m, const Vec3 &a);
    Vec3 &SetTransformedPointViaCall(const Mat43 &m, const Vec3 &a);
};

/* Euler angles with their axis order. */
struct Euler {
    float a[3];
    int order;
};

struct Quat {
    float v[4];
};

struct Mat33 {
    float m[3][3];
};

/* The 3x3 matrix with rows padded to four floats. */
struct Mat34 {
    float m[3][4];
};

/* The 4x3 matrix with rows padded to four floats. */
struct Mat43p {
    float m[4][4];
};

/* The 3x3 matrix's constructors from Euler angles, a rotation vector and a quaternion (complete
   object forms), called on an uninitialised matrix. */
extern "C" {
void EulerToMat33Dup(Mat33 *m, const Euler &e);
void RotationVectorToMat33(Mat33 *m, const Vec3 &r);
void QuatToMat33(Mat33 *m, const Quat &q);
}

struct Mat44 {
    float m[4][4];
    Mat44(const Mat43 &s);
    Mat44 &Invert();
    float Determinant() const;
};

/* The inverse of a 4x4 matrix, inverted in a copy. */
inline Mat44 Inverse(Mat44 m)
{
    return m.Invert();
}

struct Mat43 {
    float m[4][3];
    Mat43(float s);
    Mat43(float m00, float m10, float m20, float m30, float m01, float m11, float m21, float m31,
          float m02, float m12, float m22, float m32);
    Mat43(const Mat44 &s);
    Mat43(const Euler &e);
    Mat43(const Vec3 &r);
    Mat43(const Quat &q);
    Mat43(const Mat33 &r);
    Mat43(const Mat34 &r);
    Mat43(const Mat33 &r, const Vec3 &t);
    Mat43(const Mat34 &r, const Vec3 &t);
    Mat43(const Mat43p &s);
    Vec3 &Translation();
    Mat33 &Rotation();
    const Mat33 &Rotation() const;
    const Vec3 &Translation() const;
    Vec3 &Row(int i);
    const Vec3 &Row(int i) const;
    Mat43 &SetIdentity();
    Mat43 &RotatePlane(Angle a, int i, int j);
    Mat43 &RotateX(Angle a);
    Mat43 &RotateY(Angle a);
    Mat43 &RotateZ(Angle a);
    float Determinant() const;
    Mat43 Inverted() const;
    Mat43 &Invert();
};

/* @implements 0x0a1980 us _ZN5Mat43C2Ef
   WHAT IT DOES: Builds a scaled identity rotation (the diagonal set to s) with no
   translation. */
/* @implements 0x0a19b4 us _ZN5Mat43C1Ef
   WHAT IT DOES: The same, as the complete object constructor. */
Mat43::Mat43(float s)
{
    m[0][1] = 0;
    m[0][2] = 0;
    m[1][0] = 0;
    m[1][2] = 0;
    m[2][0] = 0;
    m[2][1] = 0;
    m[3][0] = 0;
    m[3][1] = 0;
    m[3][2] = 0;
    m[0][0] = m[1][1] = m[2][2] = s;
}

/* @implements 0x0a19e8 us _ZN5Mat43C2Effffffffffff
   WHAT IT DOES: Builds the matrix from twelve elements given column by column. */
/* @implements 0x0a1a2c us _ZN5Mat43C1Effffffffffff
   WHAT IT DOES: The same, as the complete object constructor. */
Mat43::Mat43(float m00, float m10, float m20, float m30, float m01, float m11, float m21,
             float m31, float m02, float m12, float m22, float m32)
{
    m[0][0] = m00;
    m[1][0] = m10;
    m[2][0] = m20;
    m[3][0] = m30;
    m[0][1] = m01;
    m[1][1] = m11;
    m[2][1] = m21;
    m[3][1] = m31;
    m[0][2] = m02;
    m[1][2] = m12;
    m[2][2] = m22;
    m[3][2] = m32;
}

/* @implements 0x0a1a70 us _ZN5Mat4311TranslationEv
   WHAT IT DOES: Returns the translation row. */
Vec3 &Mat43::Translation()
{
    return *(Vec3 *)m[3];
}

/* @implements 0x0a1a78 us _ZN5Mat438RotationEv
   WHAT IT DOES: Returns the rotation part. */
Mat33 &Mat43::Rotation()
{
    return *(Mat33 *)m;
}

/* @implements 0x0a1a80 us _ZN5Mat43C2ERK5Euler
   WHAT IT DOES: Builds the rotation from Euler angles, with no translation. */
/* @implements 0x0a1af8 us _ZN5Mat43C1ERK5Euler
   WHAT IT DOES: The same, as the complete object constructor. */
Mat43::Mat43(const Euler &e)
{
    Mat33 t;
    EulerToMat33Dup(&t, e);
    Vec3 *v = (Vec3 *)m[3];
    *(Mat33 *)m = t;
    v->v[0] = v->v[1] = v->v[2] = 0;
}

/* @implements 0x0a1b70 us _ZN5Mat43C2ERK4Vec3
   WHAT IT DOES: Builds the rotation from a rotation vector, with no translation. */
/* @implements 0x0a1be8 us _ZN5Mat43C1ERK4Vec3
   WHAT IT DOES: The same, as the complete object constructor. */
Mat43::Mat43(const Vec3 &r)
{
    Mat33 t;
    RotationVectorToMat33(&t, r);
    Vec3 *v = (Vec3 *)m[3];
    *(Mat33 *)m = t;
    v->v[0] = v->v[1] = v->v[2] = 0;
}

/* @implements 0x0a1c60 us _ZN5Mat43C2ERK4Quat
   WHAT IT DOES: Builds the rotation from a quaternion, with no translation. */
/* @implements 0x0a1cd8 us _ZN5Mat43C1ERK4Quat
   WHAT IT DOES: The same, as the complete object constructor. */
Mat43::Mat43(const Quat &q)
{
    Mat33 t;
    QuatToMat33(&t, q);
    Vec3 *v = (Vec3 *)m[3];
    *(Mat33 *)m = t;
    v->v[0] = v->v[1] = v->v[2] = 0;
}

/* @implements 0x0a1d50 us _ZN5Mat43C2ERK5Mat44
   WHAT IT DOES: Builds the matrix from a 4x4 matrix's first three columns, column by column. */
/* @implements 0x0a1d94 us _ZN5Mat43C1ERK5Mat44
   WHAT IT DOES: The same, as the complete object constructor. */
Mat43::Mat43(const Mat44 &s)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 4; i++)
            m[i][j] = s.m[i][j];
}

/* @implements 0x0a1dd8 us _ZNK5Mat438RotationEv
   WHAT IT DOES: Returns the rotation part (read only). */
const Mat33 &Mat43::Rotation() const
{
    return *(const Mat33 *)m;
}

/* @implements 0x0a1de0 us _ZNK5Mat4311TranslationEv
   WHAT IT DOES: Returns the translation row (read only). */
const Vec3 &Mat43::Translation() const
{
    return *(const Vec3 *)m[3];
}

/* @implements 0x0a1de8 us _ZN5Mat433RowEi
   WHAT IT DOES: Returns row i. */
Vec3 &Mat43::Row(int i)
{
    return *(Vec3 *)m[i];
}

/* @implements 0x0a1dfc us _ZNK5Mat433RowEi
   WHAT IT DOES: Returns row i (read only). */
const Vec3 &Mat43::Row(int i) const
{
    return *(const Vec3 *)m[i];
}

/* @implements 0x0a1e10 us _ZN4Vec319SetTransformedPointERK5Mat43RKS_
   WHAT IT DOES: Sets the vector to a transformed by the matrix (rotation applied as a row
   vector, then the translation added) and returns it. */
Vec3 &Vec3::SetTransformedPoint(const Mat43 &m, const Vec3 &a)
{
    v[0] = m.m[0][0] * a.v[0] + m.m[1][0] * a.v[1] + m.m[2][0] * a.v[2] + m.m[3][0];
    v[1] = m.m[0][1] * a.v[0] + m.m[1][1] * a.v[1] + m.m[2][1] * a.v[2] + m.m[3][1];
    v[2] = m.m[0][2] * a.v[0] + m.m[1][2] * a.v[1] + m.m[2][2] * a.v[2] + m.m[3][2];
    return *this;
}

/* @implements 0x0a1ec0 us _ZN4Vec326SetTransformedPointViaCallERK5Mat43RKS_
   WHAT IT DOES: The same as SetTransformedPoint, through a call. */
Vec3 &Vec3::SetTransformedPointViaCall(const Mat43 &m, const Vec3 &a)
{
    SetTransformedPoint(m, a);
    return *this;
}

/* @implements 0x0a1ee8 us _ZN5Mat4311SetIdentityEv
   WHAT IT DOES: Sets the matrix to the identity and returns it. */
Mat43 &Mat43::SetIdentity()
{
    m[0][1] = 0;
    m[0][2] = 0;
    m[1][0] = 0;
    m[1][2] = 0;
    m[2][0] = 0;
    m[2][1] = 0;
    m[3][0] = 0;
    m[3][1] = 0;
    m[3][2] = 0;
    m[0][0] = m[1][1] = m[2][2] = 1.0f;
    return *this;
}

/* @implements 0x0a1f28 us _ZN5Mat44C2ERK5Mat43
   WHAT IT DOES: Builds a 4x4 matrix from a 4x3 one: its three columns, and a last column of
   (0, 0, 0, 1). */
/* @implements 0x0a1f80 us _ZN5Mat44C1ERK5Mat43
   WHAT IT DOES: The same, as the complete object constructor. */
Mat44::Mat44(const Mat43 &s)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 4; i++)
            m[i][j] = s.m[i][j];
    m[2][3] = 0;
    m[1][3] = 0;
    m[0][3] = 0;
    m[3][3] = 1.0f;
}

/* @implements 0x0a218c us _ZN5Mat4311RotatePlaneE5Angleii
   WHAT IT DOES: Rotates every row's (i, j) pair of elements (translation included) by the
   angle and returns the matrix. */
Mat43 &Mat43::RotatePlane(Angle a, int i, int j)
{
    float c = SinPolyHalfTurn(a.Rad());
    float s = CosPolyHalfTurn(a.Rad());
    for (int r = 0; r < 4; r++) {
        float x = m[r][i], y = m[r][j];
        m[r][i] = x * s - y * c;
        m[r][j] = x * c + y * s;
    }
    return *this;
}

/* @implements 0x0a2244 us _ZN5Mat437RotateXE5Angle
   WHAT IT DOES: Rotates about the x axis (the (1, 2) pairs). */
Mat43 &Mat43::RotateX(Angle a)
{
    return RotatePlane(a, 1, 2);
}

/* @implements 0x0a2264 us _ZN5Mat437RotateYE5Angle
   WHAT IT DOES: Rotates about the y axis (the (2, 0) pairs). */
Mat43 &Mat43::RotateY(Angle a)
{
    return RotatePlane(a, 2, 0);
}

/* @implements 0x0a2284 us _ZN5Mat437RotateZE5Angle
   WHAT IT DOES: Rotates about the z axis (the (0, 1) pairs). */
Mat43 &Mat43::RotateZ(Angle a)
{
    return RotatePlane(a, 0, 1);
}

/* @implements 0x0a22a4 us _ZNK5Mat4311DeterminantEv
   WHAT IT DOES: Returns the determinant of the matrix extended to 4x4. */
float Mat43::Determinant() const
{
    Mat44 t(*this);
    return t.Determinant();
}

/* @implements 0x0a23ac us _ZN5Mat43C2ERK5Mat33
   WHAT IT DOES: Builds the matrix from a rotation, with no translation. */
/* @implements 0x0a23f4 us _ZN5Mat43C1ERK5Mat33
   WHAT IT DOES: The same, as the complete object constructor. */
Mat43::Mat43(const Mat33 &r)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            m[i][j] = r.m[i][j];
    m[3][0] = 0;
    m[3][1] = 0;
    m[3][2] = 0;
}

/* @implements 0x0a243c us _ZN5Mat43C2ERK5Mat34
   WHAT IT DOES: Builds the matrix from a padded-row rotation, with no translation. */
/* @implements 0x0a2488 us _ZN5Mat43C1ERK5Mat34
   WHAT IT DOES: The same, as the complete object constructor. */
Mat43::Mat43(const Mat34 &r)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            m[i][j] = r.m[i][j];
    m[3][0] = 0;
    m[3][1] = 0;
    m[3][2] = 0;
}

/* @implements 0x0a24d4 us _ZN5Mat43C2ERK5Mat33RK4Vec3
   WHAT IT DOES: Builds the matrix from a rotation and a translation. */
/* @implements 0x0a2528 us _ZN5Mat43C1ERK5Mat33RK4Vec3
   WHAT IT DOES: The same, as the complete object constructor. */
Mat43::Mat43(const Mat33 &r, const Vec3 &t)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            m[i][j] = r.m[i][j];
    m[3][0] = t.v[0];
    m[3][1] = t.v[1];
    m[3][2] = t.v[2];
}

/* @implements 0x0a257c us _ZN5Mat43C2ERK5Mat34RK4Vec3
   WHAT IT DOES: Builds the matrix from a padded-row rotation and a translation. */
/* @implements 0x0a25d4 us _ZN5Mat43C1ERK5Mat34RK4Vec3
   WHAT IT DOES: The same, as the complete object constructor. */
Mat43::Mat43(const Mat34 &r, const Vec3 &t)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 3; i++)
            m[i][j] = r.m[i][j];
    m[3][0] = t.v[0];
    m[3][1] = t.v[1];
    m[3][2] = t.v[2];
}

/* @implements 0x0a262c us _ZN5Mat43C2ERK6Mat43p
   WHAT IT DOES: Builds the matrix from its padded-row form, column by column. */
/* @implements 0x0a2670 us _ZN5Mat43C1ERK6Mat43p
   WHAT IT DOES: The same, as the complete object constructor. */
Mat43::Mat43(const Mat43p &s)
{
    for (int j = 0; j < 3; j++)
        for (int i = 0; i < 4; i++)
            m[i][j] = s.m[i][j];
}

/* @implements 0x0a1fd8 us _ZNK5Mat438InvertedEv
   WHAT IT DOES: Returns the inverse, through the 4x4 matrix. */
Mat43 Mat43::Inverted() const
{
    Mat44 t(*this);
    return Mat43(Inverse(t));
}

/* @implements 0x0a2090 us _ZN5Mat436InvertEv
   WHAT IT DOES: Inverts the matrix in place and returns it. */
Mat43 &Mat43::Invert()
{
    *this = Inverted();
    return *this;
}
