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

/* @draft 0x09b908 us _ZN5Mat446InvertEv
   WHAT IT DOES: Inverts the matrix in place by Gauss-Jordan elimination on the diagonal
   (no pivot search) and returns it.
   The pivot index is r + k from two counters (k, and r = 4k stepped by 4): a sum of two bivs is
   no giv, so it is recomputed each use as retail does (same size now).
   Remaining difference: 19 words: retail also addresses column k through r (addu t4,a0; move
   t5,t4) where this source computes k << 2 separately. */
Mat44 &Mat44::Invert()
{
    float *f = &m[0][0];
    int k, r;
    for (k = 0, r = 0; k < 4; k++, r += 4) {
        float p = f[r + k];
        for (int i = 0; i < 4; i++)
            f[i * 4 + k] /= p;
        f[r + k] = 1.0f / p;
        for (int j = 0; j < 4; j++) {
            if (j == k)
                continue;
            float g = f[r + j];
            for (int i = 0; i < 4; i++) {
                if (i == k)
                    f[r + j] = -g / p;
                else
                    f[i * 4 + j] -= f[i * 4 + k] * g;
            }
        }
    }
    return *this;
}

/* @draft 0x09b9f4 us _ZNK5Mat4411DeterminantEv
   WHAT IT DOES: Returns the determinant: eliminates a copy of the matrix the same way as the
   inverse and multiplies the pivots. Same two-counter pivot index and same remaining difference as the inverse. */
float Mat44::Determinant() const
{
    Mat44 t = *this;
    float d = 1.0f;
    int k, r;
    for (k = 0, r = 0; k < 4; k++, r += 4) {
        float p = t.m[0][r + k];
        d *= p;
        for (int i = 0; i < 4; i++)
            t.m[0][i * 4 + k] /= p;
        t.m[0][r + k] = 1.0f / p;
        for (int j = 0; j < 4; j++) {
            if (j == k)
                continue;
            float g = t.m[0][r + j];
            for (int i = 0; i < 4; i++) {
                if (i == k)
                    t.m[0][r + j] = -g / p;
                else
                    t.m[0][i * 4 + j] -= t.m[0][i * 4 + k] * g;
            }
        }
    }
    return d;
}

/* @draft 0x09bb28 us _ZN5Mat4410SetProductERKS_S1_
   WHAT IT DOES: Sets the matrix to the product b * a (row-major, column vectors) and returns
   it, one column per pass.
   Remaining difference: retail keeps a's row addresses as separate counters 16, 32, 48 (+4
   per pass) added to a's base; this source steps one pointer into a (flat indexing tried).
   Loop dump: here the i << 2 givs are rejected ("giv ... not worth while, 0 vs 70": benefit 4
   minus the add cost 4), so nothing is strength-reduced; retail's givs must carry more benefit
   (an index computed in more insns). a.m[0][i + 4], a float* p[i + 4] and int j1 = i + 4
   locals all fold back to the same code. */
Mat44 &Mat44::SetProduct(const Mat44 &a, const Mat44 &b)
{
    for (int i = 0; i < 4; i++) {
        m[0][i] = a.m[0][i] * b.m[0][0] + a.m[1][i] * b.m[0][1] + a.m[2][i] * b.m[0][2] + a.m[3][i] * b.m[0][3];
        m[1][i] = a.m[0][i] * b.m[1][0] + a.m[1][i] * b.m[1][1] + a.m[2][i] * b.m[1][2] + a.m[3][i] * b.m[1][3];
        m[2][i] = a.m[0][i] * b.m[2][0] + a.m[1][i] * b.m[2][1] + a.m[2][i] * b.m[2][2] + a.m[3][i] * b.m[2][3];
        m[3][i] = a.m[0][i] * b.m[3][0] + a.m[1][i] * b.m[3][1] + a.m[2][i] * b.m[3][2] + a.m[3][i] * b.m[3][3];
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
