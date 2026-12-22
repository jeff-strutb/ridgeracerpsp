/* The four by four float matrix of the camera math library (retail 0x09b598 to 0x09bd84). */

struct Vec4 {
    float x, y, z, w;
    Vec4() {}
    Vec4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
};

struct Vec3 {
    float v[3];
};

struct Mat33 {
    float m[3][3];
};

struct Mat34 {
    float m[3][4];
};

struct Mat44 {
    float m[4][4];
    Mat44(const Mat33 &s);
    Mat44(const Mat34 &s);
    Vec3 &Row(int i);
    Vec3 &XAxis();
    Vec3 &YAxis();
    Vec3 &ZAxis();
    const Vec3 &Row(int i) const;
    const Vec3 &XAxis() const;
    const Vec3 &YAxis() const;
    const Vec3 &ZAxis() const;
    Mat44(float s);
    Mat44(const float (*src)[4]);
    Mat44 &SetIdentity();
    Mat44 &Invert();
    float Determinant() const;
    float &At(int r, int c) { return m[0][r * 4 + c]; }
    float Get(int r, int c) const { return m[0][r * 4 + c]; }
    void Set(int r, int c, float v) { m[0][r * 4 + c] = v; }
    float At(int r, int c) const { return m[0][r * 4 + c]; }
    Mat44 &SetProduct(const Mat44 &a, const Mat44 &b);
};

/* @implements 0x09b7a0 us _ZN5Mat44C2Ef
   WHAT IT DOES: Builds a scaled identity: the diagonal set to s, every other element zero. */
/* @implements 0x09b7e4 us _ZN5Mat44C1Ef
   WHAT IT DOES: The same, as the complete object constructor. */
Mat44::Mat44(float s)
{
    m[0][1] = 0;
    m[0][2] = 0;
    m[0][3] = 0;
    m[1][0] = 0;
    m[1][2] = 0;
    m[1][3] = 0;
    m[2][0] = 0;
    m[2][1] = 0;
    m[2][3] = 0;
    m[3][0] = 0;
    m[3][1] = 0;
    m[3][2] = 0;
    m[0][0] = m[1][1] = m[2][2] = m[3][3] = s;
}

/* @implements 0x09b828 us _ZN5Mat44C2EPA4_Kf
   WHAT IT DOES: Builds the transpose of a 4x4 array. */
/* @implements 0x09b870 us _ZN5Mat44C1EPA4_Kf
   WHAT IT DOES: The same, as the complete object constructor. */
Mat44::Mat44(const float (*src)[4])
{
    for (int i = 0; i < 4; i++)
        for (int j = 0; j < 4; j++)
            m[j][i] = src[i][j];
}

/* @implements 0x09b8b8 us _ZN5Mat4411SetIdentityEv
   WHAT IT DOES: Sets the matrix to the identity and returns it. */
Mat44 &Mat44::SetIdentity()
{
    m[0][1] = 0;
    m[0][2] = 0;
    m[0][3] = 0;
    m[1][0] = 0;
    m[1][2] = 0;
    m[1][3] = 0;
    m[2][0] = 0;
    m[2][1] = 0;
    m[2][3] = 0;
    m[3][0] = 0;
    m[3][1] = 0;
    m[3][2] = 0;
    m[0][0] = m[1][1] = m[2][2] = m[3][3] = 1.0f;
    return *this;
}

/* @implements 0x09b908 us _ZN5Mat446InvertEv
   WHAT IT DOES: Inverts the matrix in place by Gauss-Jordan elimination on the diagonal
   (no pivot search) and returns it.
   HOW: the pivot is read and written by value (Get, Set), the other entries through At. */
Mat44 &Mat44::Invert()
{
    int i, j, k;
    for (k = 0; k < 4; k++) {
        float p = Get(k, k);
        for (i = 0; i < 4; i++)
            At(i, k) /= p;
        Set(k, k, 1.0f / p);
        for (j = 0; j < 4; j++) {
            if (j == k)
                continue;
            float g = At(k, j);
            for (i = 0; i < 4; i++) {
                if (i == k)
                    At(k, j) = -g / p;
                else
                    At(i, j) -= At(i, k) * g;
            }
        }
    }
    return *this;
}

/* @implements 0x09b9f4 us _ZNK5Mat4411DeterminantEv
   WHAT IT DOES: Returns the determinant: eliminates a copy of the matrix the same way as the
   inverse and multiplies the pivots. */
float Mat44::Determinant() const
{
    Mat44 t = *this;
    float d = 1.0f;
    int i, j, k;
    for (k = 0; k < 4; k++) {
        float p = t.Get(k, k);
        d *= p;
        for (i = 0; i < 4; i++)
            t.At(i, k) /= p;
        t.Set(k, k, 1.0f / p);
        for (j = 0; j < 4; j++) {
            if (j == k)
                continue;
            float g = t.At(k, j);
            for (i = 0; i < 4; i++) {
                if (i == k)
                    t.At(k, j) = -g / p;
                else
                    t.At(i, j) -= t.At(i, k) * g;
            }
        }
    }
    return d;
}

/* @implements 0x09bb28 us _ZN5Mat4410SetProductERKS_S1_
   WHAT IT DOES: Sets the matrix to the product b * a (row-major, column vectors) and returns
   it, one column per pass.
   HOW: every element goes through the flat accessor At(row, column), so the column index is
   shared by the two matrices and the rows of a keep their own counters. */
Mat44 &Mat44::SetProduct(const Mat44 &a, const Mat44 &b)
{
    for (int i = 0; i < 4; i++) {
        At(0, i) = a.At(0, i) * b.At(0, 0) + a.At(1, i) * b.At(0, 1) + a.At(2, i) * b.At(0, 2) + a.At(3, i) * b.At(0, 3);
        At(1, i) = a.At(0, i) * b.At(1, 0) + a.At(1, i) * b.At(1, 1) + a.At(2, i) * b.At(1, 2) + a.At(3, i) * b.At(1, 3);
        At(2, i) = a.At(0, i) * b.At(2, 0) + a.At(1, i) * b.At(2, 1) + a.At(2, i) * b.At(2, 2) + a.At(3, i) * b.At(2, 3);
        At(3, i) = a.At(0, i) * b.At(3, 0) + a.At(1, i) * b.At(3, 1) + a.At(2, i) * b.At(3, 2) + a.At(3, i) * b.At(3, 3);
    }
    return *this;
}

/* @implements 0x0a3748 us _ZN5Mat443RowEi
   WHAT IT DOES: Returns row i as a vector. */
Vec3 &Mat44::Row(int i)
{
    return *(Vec3 *)m[i];
}

/* @implements 0x0a3754 us _ZN5Mat445XAxisEv
   WHAT IT DOES: Returns row 0 (the x axis) as a vector. */
Vec3 &Mat44::XAxis()
{
    return *(Vec3 *)m[0];
}

/* @implements 0x0a375c us _ZN5Mat445YAxisEv
   WHAT IT DOES: Returns row 1 (the y axis) as a vector. */
Vec3 &Mat44::YAxis()
{
    return *(Vec3 *)m[1];
}

/* @implements 0x0a3764 us _ZN5Mat445ZAxisEv
   WHAT IT DOES: Returns row 2 (the z axis) as a vector. */
Vec3 &Mat44::ZAxis()
{
    return *(Vec3 *)m[2];
}

/* @implements 0x0a376c us _ZNK5Mat443RowEi
   WHAT IT DOES: Returns row i as a vector (read only). */
const Vec3 &Mat44::Row(int i) const
{
    return *(const Vec3 *)m[i];
}

/* @implements 0x0a3778 us _ZNK5Mat445XAxisEv
   WHAT IT DOES: Returns row 0 (the x axis) as a vector (read only). */
const Vec3 &Mat44::XAxis() const
{
    return *(const Vec3 *)m[0];
}

/* @implements 0x0a3780 us _ZNK5Mat445YAxisEv
   WHAT IT DOES: Returns row 1 (the y axis) as a vector (read only). */
const Vec3 &Mat44::YAxis() const
{
    return *(const Vec3 *)m[1];
}

/* @implements 0x0a3788 us _ZNK5Mat445ZAxisEv
   WHAT IT DOES: Returns row 2 (the z axis) as a vector (read only). */
const Vec3 &Mat44::ZAxis() const
{
    return *(const Vec3 *)m[2];
}

/* @implements 0x0a3790 us _ZN5Mat44C2ERK5Mat33
   WHAT IT DOES: Builds a 4x4 matrix from a 3x3 one, with a zero last row and column and a 1 in
   the corner. */
/* @implements 0x0a37fc us _ZN5Mat44C1ERK5Mat33
   WHAT IT DOES: The same, as the complete object constructor. */
Mat44::Mat44(const Mat33 &s)
{
    for (int j = 0; j < 3; j++) {
        int i;
        for (i = 0; i < 3; i++)
            m[i][j] = s.m[i][j];
        m[i][j] = 0;
    }
    m[2][3] = 0;
    m[1][3] = 0;
    m[0][3] = 0;
    m[3][3] = 1.0f;
}

/* @implements 0x0a3868 us _ZN5Mat44C2ERK5Mat34
   WHAT IT DOES: Builds a 4x4 matrix from a padded-row 3x3 one, with a zero last row and column
   and a 1 in the corner. */
/* @implements 0x0a38d0 us _ZN5Mat44C1ERK5Mat34
   WHAT IT DOES: The same, as the complete object constructor. */
Mat44::Mat44(const Mat34 &s)
{
    for (int j = 0; j < 3; j++) {
        int i;
        for (i = 0; i < 3; i++)
            m[i][j] = s.m[i][j];
        m[i][j] = 0;
    }
    m[2][3] = 0;
    m[1][3] = 0;
    m[0][3] = 0;
    m[3][3] = 1.0f;
}
