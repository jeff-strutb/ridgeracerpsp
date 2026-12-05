/* Transform building (retail 0x0281d8 to 0x028b30): rotations, translations and scales applied
   to the current transform M700 on the vector unit, rotation matrices about an axis, Euler
   angle matrices, and the planar shadow matrices that flatten a model onto a plane along a
   light direction. Angles are in radians; the vector unit's sine and cosine take quarter
   turns, so every angle is first multiplied by 2/pi. */

/* The vector unit code is written in assembly with the assembler's reordering off, so it never
   moves an instruction into a following delay slot. */
#define VFPU_BEGIN ".set push\n\t.set noreorder\n\t"
#define VFPU_END "\n\t.set pop"

struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

struct Matrix {
    float m[4][4];
} __attribute__((aligned(16)));

/* A matrix seen as four rows of vectors. */
struct VMatrix {
    Vec4 r[4];
};

void StoreTransform(Matrix *m);
void LoadTransform(const Matrix *m);

extern "C" {
Vec4 *Vec4Transform(Vec4 *d, const Vec4 *a);
}

/* The vector unit's cosine and sine of an angle given in quarter turns. */
static inline float VCos(float a)
{
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %1\n\tvcos.s S401, S400\n\tsv.s S401, %0" VFPU_END
                     : "=m"(r) : "m"(a) : "memory");
    return r;
}

static inline float VSin(float a)
{
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %1\n\tvsin.s S401, S400\n\tsv.s S401, %0" VFPU_END
                     : "=m"(r) : "m"(a) : "memory");
    return r;
}

extern "C" {

void SetIdentityTransform(void);
void RotateX(float a);
void RotateY(float a);
void RotateZ(float a);
void MultiplyTransform(const Matrix *m);
void TransposeRotation(void);
void SetTranslationVec(const Vec4 *v);
void ShadowMatrix(Matrix *m, const Vec4 *plane, const float *light);

/* @implements 0x0281d8 us InverseRotateVec
   WHAT IT DOES: Rotates a vector by the inverse of the current transform's rotation (its
   transpose), leaving the current transform unchanged. */
Vec4 *InverseRotateVec(Vec4 *d, const Vec4 *a)
{
    Matrix save;

    StoreTransform(&save);
    TransposeRotation();
    Vec4Transform(d, a);
    LoadTransform(&save);
    return d;
}

/* @draft 0x02822c us RotationMatrixAxis
   WHAT IT DOES: Builds the matrix of a rotation by an angle about an axis (a unit vector).
   Remaining difference: two instruction pairs in the multiply block are swapped (retail
   computes s*z before s*x and stores the m[1][0] difference before the m[2][1] one); the
   register use is otherwise identical. sched1 issues s*x first because, last in source, it
   kills s (REG_DEAD weight). Declaring sx, sy, sz (s*z last) fixes both pairs, but then
   local-alloc gives xy - sz $f12 and xz + sy $f4 (retail the reverse); that drops sched2's
   anti dependence 131 -> s*y, so s*y loses its tie with y*y*t: 6 words, reverted. */
Matrix *RotationMatrixAxis(Matrix *m, const float *axis, float angle)
{
    VMatrix *r = (VMatrix *)m;
    float a = angle * 0.636619772f;
    float c = VCos(a);
    float s = VSin(a);
    float x = axis[0], y = axis[1], z = axis[2];
    float t = 1.0f - c;
    float xy = x * y * t;
    float xz = x * z * t;
    float yz = y * z * t;
    float sz = s * z;
    float sy = s * y;
    float sx = s * x;

    r->r[0].x = c + x * x * t;
    r->r[0].y = xy + sz;
    r->r[0].z = xz - sy;
    r->r[1].x = xy - sz;
    r->r[1].y = c + y * y * t;
    r->r[1].z = yz + sx;
    r->r[2].x = xz + sy;
    r->r[2].y = yz - sx;
    r->r[2].z = c + z * z * t;
    r->r[3].z = r->r[3].y = r->r[3].x = r->r[2].w = r->r[1].w = r->r[0].w = 0.0f;
    r->r[3].w = 1.0f;
    return m;
}

/* @draft 0x02832c us RotationMatrixAxisInverse
   WHAT IT DOES: Builds the matrix of a rotation by an angle about an axis, in the opposite
   direction to RotationMatrixAxis (its transpose). Same remaining difference as RotationMatrixAxis. */
Matrix *RotationMatrixAxisInverse(Matrix *m, const float *axis, float angle)
{
    VMatrix *r = (VMatrix *)m;
    float a = angle * 0.636619772f;
    float c = VCos(a);
    float s = VSin(a);
    float x = axis[0], y = axis[1], z = axis[2];
    float t = 1.0f - c;
    float xy = x * y * t;
    float xz = x * z * t;
    float yz = y * z * t;
    float sz = s * z;
    float sy = s * y;
    float sx = s * x;

    r->r[0].x = c + x * x * t;
    r->r[0].y = xy - sz;
    r->r[0].z = xz + sy;
    r->r[1].x = xy + sz;
    r->r[1].y = c + y * y * t;
    r->r[1].z = yz - sx;
    r->r[2].x = xz - sy;
    r->r[2].y = yz + sx;
    r->r[2].z = c + z * z * t;
    r->r[3].z = r->r[3].y = r->r[3].x = r->r[2].w = r->r[1].w = r->r[0].w = 0.0f;
    r->r[3].w = 1.0f;
    return m;
}

/* @implements 0x02842c us SetIdentityTransform
   WHAT IT DOES: Sets the current transform to the identity. */
void SetIdentityTransform(void)
{
    __asm__ volatile(VFPU_BEGIN "vmidt.q M700" VFPU_END : : : "memory");
}

/* @implements 0x028438 us SetRotationX
   WHAT IT DOES: Sets the current transform to a rotation about the x axis. */
void SetRotationX(float angle)
{
    float a = angle * 0.636619772f;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %0\n\tvmidt.q M700\n\tvrot.t C710, S400, [0, c, s]\n\t"
                     "vrot.t C720, S400, [0, -s, c]" VFPU_END
                     : : "m"(a) : "memory");
}

/* @implements 0x028464 us SetRotationY
   WHAT IT DOES: Sets the current transform to a rotation about the y axis. */
void SetRotationY(float angle)
{
    float a = angle * 0.636619772f;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %0\n\tvmidt.q M700\n\tvrot.t C700, S400, [c, 0, -s]\n\t"
                     "vrot.t C720, S400, [s, 0, c]" VFPU_END
                     : : "m"(a) : "memory");
}

/* @implements 0x028490 us SetRotationZ
   WHAT IT DOES: Sets the current transform to a rotation about the z axis. */
void SetRotationZ(float angle)
{
    float a = angle * 0.636619772f;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %0\n\tvmidt.q M700\n\tvrot.t C700, S400, [c, s, 0]\n\t"
                     "vrot.t C710, S400, [-s, c, 0]" VFPU_END
                     : : "m"(a) : "memory");
}

/* @implements 0x0284bc us RotateX
   WHAT IT DOES: Applies a rotation about the x axis to the current transform. */
void RotateX(float angle)
{
    float a = angle * 0.636619772f;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %0\n\tvmidt.q M300\n\tvrot.t C310, S400, [0, c, s]\n\t"
                     "vrot.t C320, S400, [0, -s, c]\n\tvmmul.q M400, M700, M300\n\t"
                     "vmov.q C700, C400\n\tvmov.q C710, C410\n\tvmov.q C720, C420\n\tvmov.q C730, C430" VFPU_END
                     : : "m"(a) : "memory");
}

/* @implements 0x0284fc us RotateY
   WHAT IT DOES: Applies a rotation about the y axis to the current transform. */
void RotateY(float angle)
{
    float a = angle * 0.636619772f;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %0\n\tvmidt.q M300\n\tvrot.t C300, S400, [c, 0, -s]\n\t"
                     "vrot.t C320, S400, [s, 0, c]\n\tvmmul.q M400, M700, M300\n\t"
                     "vmov.q C700, C400\n\tvmov.q C710, C410\n\tvmov.q C720, C420\n\tvmov.q C730, C430" VFPU_END
                     : : "m"(a) : "memory");
}

/* @implements 0x02853c us RotateZ
   WHAT IT DOES: Applies a rotation about the z axis to the current transform. */
void RotateZ(float angle)
{
    float a = angle * 0.636619772f;
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %0\n\tvmidt.q M300\n\tvrot.t C300, S400, [c, s, 0]\n\t"
                     "vrot.t C310, S400, [-s, c, 0]\n\tvmmul.q M400, M700, M300\n\t"
                     "vmov.q C700, C400\n\tvmov.q C710, C410\n\tvmov.q C720, C420\n\tvmov.q C730, C430" VFPU_END
                     : : "m"(a) : "memory");
}

/* @implements 0x02857c us EulerMatrixZYX
   WHAT IT DOES: Builds the matrix of Euler angle rotations about z, then y, then x, leaving the
   current transform unchanged. */
Matrix *EulerMatrixZYX(Matrix *m, float x, float y, float z)
{
    Matrix save;

    StoreTransform(&save);
    SetIdentityTransform();
    RotateZ(z);
    RotateY(y);
    RotateX(x);
    StoreTransform(m);
    LoadTransform(&save);
    return m;
}

/* @implements 0x0285fc us EulerMatrixXYZ
   WHAT IT DOES: Builds the matrix of Euler angle rotations about x, then y, then z, leaving the
   current transform unchanged. */
Matrix *EulerMatrixXYZ(Matrix *m, float x, float y, float z)
{
    Matrix save;

    StoreTransform(&save);
    SetIdentityTransform();
    RotateX(x);
    RotateY(y);
    RotateZ(z);
    StoreTransform(m);
    LoadTransform(&save);
    return m;
}

/* @implements 0x02867c us EulerMatrixYXZ
   WHAT IT DOES: Builds the matrix of Euler angle rotations about y, then x, then z, leaving the
   current transform unchanged. */
Matrix *EulerMatrixYXZ(Matrix *m, float x, float y, float z)
{
    Matrix save;

    StoreTransform(&save);
    SetIdentityTransform();
    RotateY(y);
    RotateX(x);
    RotateZ(z);
    StoreTransform(m);
    LoadTransform(&save);
    return m;
}

/* @implements 0x0286fc us RotateEulerZYX
   WHAT IT DOES: Applies Euler angle rotations (z, then y, then x) to the current transform. */
void RotateEulerZYX(float x, float y, float z)
{
    Matrix m;

    MultiplyTransform(EulerMatrixZYX(&m, x, y, z));
}

/* @implements 0x028720 us RotateAxis
   WHAT IT DOES: Applies a rotation by an angle about an axis to the current transform. */
void RotateAxis(const float *axis, float angle)
{
    Matrix m;

    MultiplyTransform(RotationMatrixAxis(&m, axis, angle));
}

/* @implements 0x028748 us MultiplyTransform
   WHAT IT DOES: Multiplies the current transform by a matrix. */
void MultiplyTransform(const Matrix *m)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C300, 0(%0)\n\tlv.q C310, 16(%0)\n\tlv.q C320, 32(%0)\n\tlv.q C330, 48(%0)\n\t"
                     "vmmul.q M400, M700, M300\n\t"
                     "vmov.q C700, C400\n\tvmov.q C710, C410\n\tvmov.q C720, C420\n\tvmov.q C730, C430" VFPU_END
                     : : "r"(m) : "memory");
}

/* @implements 0x028774 us MultiplyTransformTransposed
   WHAT IT DOES: Multiplies the current transform by the transpose of a matrix. */
void MultiplyTransformTransposed(const Matrix *m)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C300, 0(%0)\n\tlv.q C310, 16(%0)\n\tlv.q C320, 32(%0)\n\tlv.q C330, 48(%0)\n\t"
                     "vmmul.q M400, M700, E300\n\t"
                     "vmov.q C700, C400\n\tvmov.q C710, C410\n\tvmov.q C720, C420\n\tvmov.q C730, C430" VFPU_END
                     : : "r"(m) : "memory");
}

/* @implements 0x0287a0 us TransposeRotation
   WHAT IT DOES: Replaces the current transform's rotation with its transpose (its inverse for
   a pure rotation); the translation is kept. */
void TransposeRotation(void)
{
    __asm__ volatile(VFPU_BEGIN "vmmov.t M400, M700\n\tvmmov.t M700, E400" VFPU_END : : : "memory");
}

/* @implements 0x0287b0 us InvertTransform
   WHAT IT DOES: Inverts the current transform, taken as a rotation plus a translation. */
void InvertTransform(void)
{
    __asm__ volatile(VFPU_BEGIN "vmmov.t M400, M700\n\tvtfm3.t C430, M700, C730\n\tvmmov.t M700, E400\n\t"
                     "vmov.t C730, C430\n\tvneg.t C730, C730" VFPU_END : : : "memory");
}

/* @implements 0x0287cc us Translate
   WHAT IT DOES: Applies a translation to the current transform. */
void Translate(float x, float y, float z)
{
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %0\n\tlv.s S401, %1\n\tlv.s S402, %2\n\t"
                     "vtfm3.t C410, E700, C400\n\tvadd.t C730, C730, C410" VFPU_END
                     : : "m"(x), "m"(y), "m"(z) : "memory");
}

/* @implements 0x0287f8 us TranslateVec
   WHAT IT DOES: Applies a translation, given as a vector, to the current transform. */
void TranslateVec(const Vec4 *v)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C400, 0(%0)\n\tvtfm3.t C410, E700, C400\n\tvadd.t C730, C730, C410" VFPU_END
                     : : "r"(v) : "memory");
}

/* @implements 0x02880c us SetTranslation
   WHAT IT DOES: Sets the current transform's translation. */
void SetTranslation(float x, float y, float z)
{
    Vec4 v;

    v.w = 1.0f;
    v.x = x;
    v.y = y;
    v.z = z;
    SetTranslationVec(&v);
}

/* @implements 0x028840 us SetTranslationVec
   WHAT IT DOES: Sets the current transform's translation from a vector (all four
   components). */
void SetTranslationVec(const Vec4 *v)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C730, 0(%0)" VFPU_END : : "r"(v) : "memory");
}

/* @implements 0x02884c us Scale
   WHAT IT DOES: Applies a scale along each axis to the current transform. */
void Scale(float x, float y, float z)
{
    __asm__ volatile(VFPU_BEGIN "lv.s S400, %0\n\tlv.s S401, %1\n\tlv.s S402, %2\n\t"
                     "vscl.t C300, C700, S400\n\tvscl.t C310, C710, S401\n\tvscl.t C320, C720, S402\n\t"
                     "vmmov.t M700, M300" VFPU_END
                     : : "m"(x), "m"(y), "m"(z) : "memory");
}

/* @implements 0x028880 us ScaleVec
   WHAT IT DOES: Applies a scale along each axis, given as a vector, to the current
   transform. */
void ScaleVec(const Vec4 *v)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C400, 0(%0)\n\t"
                     "vscl.t C300, C700, S400\n\tvscl.t C310, C710, S401\n\tvscl.t C320, C720, S402\n\t"
                     "vmmov.t M700, M300" VFPU_END
                     : : "r"(v) : "memory");
}

/* @implements 0x02889c us ShadowMatrix
   WHAT IT DOES: Builds the matrix that projects points onto a plane along the line from a
   point light, for drawing a shadow flattened on the ground. */
void ShadowMatrix(Matrix *m, const Vec4 *p, const float *l)
{
    VMatrix *r = (VMatrix *)m;
    float d = p->x * l[0] + p->y * l[1] + p->z * l[2] + p->w;
    float k = 1.0f / (d - ((-p->x - p->y - p->z) + (d - p->w)));

    r->r[0].x = (d - l[0] * p->x) * k;
    r->r[1].x = -l[0] * p->y * k;
    r->r[2].x = -l[0] * p->z * k;
    r->r[3].x = -l[0] * p->w * k;
    r->r[0].y = -l[1] * p->x * k;
    r->r[1].y = (d - l[1] * p->y) * k;
    r->r[2].y = -l[1] * p->z * k;
    r->r[3].y = -l[1] * p->w * k;
    r->r[0].z = -l[2] * p->x * k;
    r->r[1].z = -l[2] * p->y * k;
    r->r[2].z = (d - l[2] * p->z) * k;
    r->r[3].z = -l[2] * p->w * k;
    r->r[3].w = 1.0f;
    r->r[1].w = 0.0f;
    r->r[2].w = 0.0f;
    r->r[0].w = 0.0f;
}

/* @implements 0x028a00 us ApplyShadowProjection
   WHAT IT DOES: Applies to the current transform the matrix that projects points onto a plane
   along a light direction, for drawing a shadow flattened on the ground. */
void ApplyShadowProjection(const Vec4 *p, const float *l)
{
    Matrix m;
    float d = p->x * l[0] + p->y * l[1] + p->z * l[2];
    float k = 1.0f / d;

    m.m[0][0] = (d - l[0] * p->x) * k;
    m.m[1][0] = -l[0] * p->y * k;
    m.m[2][0] = -l[0] * p->z * k;
    m.m[3][0] = -l[0] * p->w * k;
    m.m[0][1] = -l[1] * p->x * k;
    m.m[1][1] = (d - l[1] * p->y) * k;
    m.m[2][1] = -l[1] * p->z * k;
    m.m[3][1] = -l[1] * p->w * k;
    m.m[0][2] = -l[2] * p->x * k;
    m.m[1][2] = -l[2] * p->y * k;
    m.m[2][2] = (d - l[2] * p->z) * k;
    m.m[3][2] = -l[2] * p->w * k;
    m.m[3][3] = 1.0f;
    m.m[0][3] = 0.0f;
    m.m[1][3] = 0.0f;
    m.m[2][3] = 0.0f;
    MultiplyTransform(&m);
}

/* @implements 0x028b04 us SetShadowTransform
   WHAT IT DOES: Sets the current transform to the point light shadow matrix of ShadowMatrix. */
void SetShadowTransform(const Vec4 *p, const float *l)
{
    Matrix m;

    ShadowMatrix(&m, p, l);
    LoadTransform(&m);
}

}
