/* @cflags: -fno-math-errno */

/* Car orientation matrices and matrix helpers (retail 0x0a6990 to 0x0a6f6c). Three rotations
   turn a 3x3 orientation about one axis by an angle given as float bits in a register (scaled
   by 2/pi into the vector unit's quarter-turn units). The rest multiply and transform on the
   vector unit, set an identity matrix, and wrap calls to routines in other object files.
   Results are written through the first argument and returned. */

/* The vector unit code is written in assembly with the assembler's reordering off, so it never
   moves a vector store into a following delay slot. */
#define VFPU_BEGIN ".set push\n\t.set noreorder\n\t"
#define VFPU_END "\n\t.set pop"

typedef union {
    unsigned int u;
    float f;
} Bits;

/* A 3x3 orientation: three columns of four floats. */
typedef struct Mat3 {
    float col[3][4];
} __attribute__((aligned(16))) Mat3;

/* A 4x4 matrix in sixteen floats. */
typedef struct Mat4 {
    float m[16];
} Mat4;

/* A vector of four floats. */
typedef struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16))) Vec4;

void WrapAngleSplitTurn(float *t, unsigned int ab);
void MulMat44Mat44Mat44ColRowAffine();
void Vec3SetTransformedPointMat43p() __asm__("_ZN4Vec319SetTransformedPointERK6Mat43pRKS_");
void Mat43pInvertRigid(void);
void Mat43pInverseRigid();
void Mat44SetIdentity(void) __asm__("_ZN5Mat4411SetIdentityEv");
void Mat44SetProduct() __asm__("_ZN5Mat4410SetProductERKS_S1_");
void Vec4SetTransposedProduct() __asm__("_ZN4Vec420SetTransposedProductERK5Mat44RKS_");
void QuatNormalize(void) __asm__("_ZN4Quat9NormalizeEv");
void QuatInvert(void) __asm__("_ZN4Quat6InvertEv");
void QuatSetProduct() __asm__("_ZN4Quat10SetProductERKS_S1_");
void QuatInverse() __asm__("_ZNK4Quat7InverseEv");
void QuatNorm(void) __asm__("_ZNK4Quat4NormEv");
void QuatRotateVector();

/* @implements 0x0a6990 us Mat3RotateX
   WHAT IT DOES: Turns a 3x3 orientation about its x axis by the angle (float bits in the second
   argument, scaled by 2/pi), and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Mat3 *m, unsigned int ab; exit: returns Mat3 */
Mat3 *Mat3RotateX(Mat3 *m, unsigned int ab)
{
    Bits a;
    float t[2];
    float x;

    a.u = ab;
    x = a.f;
    t[0] = x * 0.6366197466850281f;
    WrapAngleSplitTurn(t, ab);
    t[1] = t[0];
    __asm__ volatile(VFPU_BEGIN "lv.q C000.q, 0(%0)\n\tlv.q C010.q, 16(%0)\n\tlv.q C020.q, 32(%0)\n\t"
                     "lv.s S100.s, %1\n\tvmidt.t M200.t\n\t"
                     "vrot.t C210.t, S100.s, [0,c,s]\n\tvrot.t C220.t, S100.s, [0,-s,c]\n\t"
                     "vmmul.t M100.t, M000.t, M200.t\n\t"
                     "sv.q C100.q, 0(%0)\n\tsv.q C110.q, 16(%0)\n\tsv.q C120.q, 32(%0)" VFPU_END
                     : : "r"(m), "m"(t[1]) : "memory");
    return m;
}

/* @implements 0x0a6a04 us Mat3RotateY
   WHAT IT DOES: Turns a 3x3 orientation about its y axis by the angle (float bits in the second
   argument, scaled by 2/pi), and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Mat3 *m, unsigned int ab; exit: returns Mat3 */
Mat3 *Mat3RotateY(Mat3 *m, unsigned int ab)
{
    Bits a;
    float t[2];
    float x;

    a.u = ab;
    x = a.f;
    t[0] = x * 0.6366197466850281f;
    WrapAngleSplitTurn(t, ab);
    t[1] = t[0];
    __asm__ volatile(VFPU_BEGIN "lv.q C000.q, 0(%0)\n\tlv.q C010.q, 16(%0)\n\tlv.q C020.q, 32(%0)\n\t"
                     "lv.s S100.s, %1\n\tvmidt.t M200.t\n\t"
                     "vrot.t C200.t, S100.s, [c,0,-s]\n\tvrot.t C220.t, S100.s, [s,0,c]\n\t"
                     "vmmul.t M100.t, M000.t, M200.t\n\t"
                     "sv.q C100.q, 0(%0)\n\tsv.q C110.q, 16(%0)\n\tsv.q C120.q, 32(%0)" VFPU_END
                     : : "r"(m), "m"(t[1]) : "memory");
    return m;
}

/* @implements 0x0a6a78 us Mat3RotateZ
   WHAT IT DOES: Turns a 3x3 orientation about its z axis by the angle (float bits in the second
   argument, scaled by 2/pi), and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Mat3 *m, unsigned int ab; exit: returns Mat3 */
Mat3 *Mat3RotateZ(Mat3 *m, unsigned int ab)
{
    Bits a;
    float t[2];
    float x;

    a.u = ab;
    x = a.f;
    t[0] = x * 0.6366197466850281f;
    WrapAngleSplitTurn(t, ab);
    t[1] = t[0];
    __asm__ volatile(VFPU_BEGIN "lv.q C000.q, 0(%0)\n\tlv.q C010.q, 16(%0)\n\tlv.q C020.q, 32(%0)\n\t"
                     "lv.s S100.s, %1\n\tvmidt.t M200.t\n\t"
                     "vrot.t C200.t, S100.s, [c,s,0]\n\tvrot.t C210.t, S100.s, [-s,c,0]\n\t"
                     "vmmul.t M100.t, M000.t, M200.t\n\t"
                     "sv.q C100.q, 0(%0)\n\tsv.q C110.q, 16(%0)\n\tsv.q C120.q, 32(%0)" VFPU_END
                     : : "r"(m), "m"(t[1]) : "memory");
    return m;
}

/* @implements 0x0a6aec us Mat3Mul
   WHAT IT DOES: Multiplies two 3x3 orientations on the vector unit (first times second) into
   the first argument, and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Mat3 *d, const Mat3 *a, const Mat3 *b; exit: returns Mat3 */
Mat3 *Mat3Mul(Mat3 *d, const Mat3 *a, const Mat3 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000.q, 0(%1)\n\tlv.q C010.q, 16(%1)\n\tlv.q C020.q, 32(%1)\n\t"
                     "lv.q C100.q, 0(%2)\n\tlv.q C110.q, 16(%2)\n\tlv.q C120.q, 32(%2)\n\t"
                     "vmmul.t M200.t, M000.t, M100.t\n\t"
                     "sv.q C200.q, 0(%0)\n\tsv.q C210.q, 16(%0)\n\tsv.q C220.q, 32(%0)" VFPU_END
                     : : "r"(d), "r"(a), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a6b20 us Mat3MulReloadLast
   WHAT IT DOES: Multiplies two 3x3 orientations on the vector unit (first times second) into
   the first argument, and returns it. The second matrix's last column is loaded a second time
   from the fourth column's place.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Mat3 *d, const Mat3 *a, const Mat3 *b; exit: returns Mat3 */
Mat3 *Mat3MulReloadLast(Mat3 *d, const Mat3 *a, const Mat3 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000.q, 0(%1)\n\tlv.q C010.q, 16(%1)\n\tlv.q C020.q, 32(%1)\n\t"
                     "lv.q C100.q, 0(%2)\n\tlv.q C110.q, 16(%2)\n\tlv.q C120.q, 32(%2)\n\t"
                     "lv.q C120.q, 48(%2)\n\t"
                     "vmmul.t M200.t, M000.t, M100.t\n\t"
                     "sv.q C200.q, 0(%0)\n\tsv.q C210.q, 16(%0)\n\tsv.q C220.q, 32(%0)" VFPU_END
                     : : "r"(d), "r"(a), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a6b58 us Mat3MulBankE100
   WHAT IT DOES: Multiplies two 3x3 orientations on the vector unit, the second one taken from
   its vector-unit register bank E100, into the first argument, and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Mat3 *d, const Mat3 *a, const Mat3 *b; exit: returns Mat3 */
Mat3 *Mat3MulBankE100(Mat3 *d, const Mat3 *a, const Mat3 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000.q, 0(%1)\n\tlv.q C010.q, 16(%1)\n\tlv.q C020.q, 32(%1)\n\t"
                     "lv.q C100.q, 0(%2)\n\tlv.q C110.q, 16(%2)\n\tlv.q C120.q, 32(%2)\n\t"
                     "vmmul.t M200.t, M000.t, E100.t\n\t"
                     "sv.q C200.q, 0(%0)\n\tsv.q C210.q, 16(%0)\n\tsv.q C220.q, 32(%0)" VFPU_END
                     : : "r"(d), "r"(a), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a6b8c us Mat3MulBankE000
   WHAT IT DOES: Multiplies two 3x3 orientations on the vector unit, the first one taken from
   its vector-unit register bank E000, into the first argument, and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Mat3 *d, const Mat3 *a, const Mat3 *b; exit: returns Mat3 */
Mat3 *Mat3MulBankE000(Mat3 *d, const Mat3 *a, const Mat3 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000.q, 0(%1)\n\tlv.q C010.q, 16(%1)\n\tlv.q C020.q, 32(%1)\n\t"
                     "lv.q C100.q, 0(%2)\n\tlv.q C110.q, 16(%2)\n\tlv.q C120.q, 32(%2)\n\t"
                     "vmmul.t M200.t, E000.t, M100.t\n\t"
                     "sv.q C200.q, 0(%0)\n\tsv.q C210.q, 16(%0)\n\tsv.q C220.q, 32(%0)" VFPU_END
                     : : "r"(d), "r"(a), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a6bc0 us Mat3MulBanks
   WHAT IT DOES: Multiplies two 3x3 orientations on the vector unit, both taken from their
   vector-unit register banks E000 and E100, into the first argument, and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Mat3 *d, const Mat3 *a, const Mat3 *b; exit: returns Mat3 */
Mat3 *Mat3MulBanks(Mat3 *d, const Mat3 *a, const Mat3 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000.q, 0(%1)\n\tlv.q C010.q, 16(%1)\n\tlv.q C020.q, 32(%1)\n\t"
                     "lv.q C100.q, 0(%2)\n\tlv.q C110.q, 16(%2)\n\tlv.q C120.q, 32(%2)\n\t"
                     "vmmul.t M200.t, E000.t, E100.t\n\t"
                     "sv.q C200.q, 0(%0)\n\tsv.q C210.q, 16(%0)\n\tsv.q C220.q, 32(%0)" VFPU_END
                     : : "r"(d), "r"(a), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a6bf4 us Vec3TransformBankE100
   WHAT IT DOES: Transforms a 3D vector by the vector-unit matrix E100 (rotation part of a
   4x3 orientation) into the first argument, and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Vec4 *d, const Mat3 *m, const Vec4 *v; exit: returns Vec4 */
Vec4 *Vec3TransformBankE100(Vec4 *d, const Mat3 *m, const Vec4 *v)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000.q, 0(%2)\n\t"
                     "lv.q C100.q, 0(%1)\n\tlv.q C110.q, 16(%1)\n\tlv.q C120.q, 32(%1)\n\t"
                     "vtfm3.t C010.t, E100.t, C000.t\n\t"
                     "sv.q C010.q, 0(%0)" VFPU_END
                     : : "r"(d), "r"(m), "r"(v) : "memory");
    return d;
}

/* @implements 0x0a6c18 us Vec3TransformM100
   WHAT IT DOES: Transforms a 3D vector by the matrix M100 (rotation part of a 4x3 orientation)
   into the first argument, and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Vec4 *d, const Mat3 *m, const Vec4 *v; exit: returns Vec4 */
Vec4 *Vec3TransformM100(Vec4 *d, const Mat3 *m, const Vec4 *v)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000.q, 0(%2)\n\t"
                     "lv.q C100.q, 0(%1)\n\tlv.q C110.q, 16(%1)\n\tlv.q C120.q, 32(%1)\n\t"
                     "vtfm3.t C010.t, M100.t, C000.t\n\t"
                     "sv.q C010.q, 0(%0)" VFPU_END
                     : : "r"(d), "r"(m), "r"(v) : "memory");
    return d;
}

/* @implements 0x0a6c3c us Mat4Identity
   WHAT IT DOES: Sets a 4x4 matrix to the identity on the vector unit, and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Mat4 *m; exit: returns Mat4 */
Mat4 *Mat4Identity(Mat4 *m)
{
    int pad[4];

    pad[0] = (int)m;
    __asm__ volatile(VFPU_BEGIN "lv.q C100.q, 0($sp)\n\tlv.q C110.q, 16($sp)\n\t"
                     "lv.q C120.q, 32($sp)\n\tlv.q C130.q, 48($sp)\n\t"
                     "vmidt.q M100.q\n\t"
                     "sv.q C100.q, 0(%0)\n\tsv.q C110.q, 16(%0)\n\tsv.q C120.q, 32(%0)\n\t"
                     "sv.q C130.q, 48(%0)" VFPU_END
                     : : "r"(m) : "memory");
    return m;
}

/* @implements 0x0a6c74 us Mat43pInvertRigidWrap
   WHAT IT DOES: Calls the routine at 0x0a2fb8 with no arguments.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void; exit: none */
void Mat43pInvertRigidWrap(void)
{
    Mat43pInvertRigid();
}

/* @implements 0x0a6c90 us Mat44MulAffineInPlaceWrap
   WHAT IT DOES: Computes a 64-byte matrix product through a temporary with the routine at
   0x0a365c (given the second argument and the third one), then copies the result into the
   first argument, and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Mat4 *d, const Mat4 *src; exit: returns Mat4 */
Mat4 *Mat44MulAffineInPlaceWrap(Mat4 *d, const Mat4 *src)
{
    Mat4 t;

    MulMat44Mat44Mat44ColRowAffine(&t, d, src);
    *d = t;
    return d;
}

/* @implements 0x0a6cfc us Mat43pInverseRigidWrap
   WHAT IT DOES: Calls the routine at 0x0a318c on the argument and returns the argument.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void *d; exit: none */
void *Mat43pInverseRigidWrap(void *d)
{
    Mat43pInverseRigid(d);
    return d;
}

/* @implements 0x0a6d24 us Mat44MulAffineWrap
   WHAT IT DOES: Calls the routine at 0x0a365c on the argument and returns the argument.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void *d; exit: none */
void *Mat44MulAffineWrap(void *d)
{
    MulMat44Mat44Mat44ColRowAffine(d);
    return d;
}

/* @implements 0x0a6d4c us Vec3SetTransformedPointMat43pWrap
   WHAT IT DOES: Calls the routine at 0x0a2cd8 on the argument and returns the argument.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void *d; exit: none */
void *Vec3SetTransformedPointMat43pWrap(void *d)
{
    Vec3SetTransformedPointMat43p(d);
    return d;
}

/* @implements 0x0a6d74 us Mat44SetIdentityWrap
   WHAT IT DOES: Calls the routine at 0x09b8b8 with no arguments.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void; exit: none */
void Mat44SetIdentityWrap(void)
{
    Mat44SetIdentity();
}

/* @implements 0x0a6d90 us Mat44SetProductInPlaceWrap
   WHAT IT DOES: Computes a 64-byte matrix product through a temporary with the routine at
   0x09bb28 (given the second argument and the third one), then copies the result into the
   first argument, and returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Mat4 *d, const Mat4 *src; exit: returns Mat4 */
Mat4 *Mat44SetProductInPlaceWrap(Mat4 *d, const Mat4 *src)
{
    Mat4 t;

    Mat44SetProduct(&t, d, src);
    *d = t;
    return d;
}

/* @implements 0x0a6dfc us Mat44SetProductWrap
   WHAT IT DOES: Calls the routine at 0x09bb28 on the argument and returns the argument.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void *d; exit: none */
void *Mat44SetProductWrap(void *d)
{
    Mat44SetProduct(d);
    return d;
}

/* @implements 0x0a6e24 us Vec4SetTransposedProductWrap
   WHAT IT DOES: Calls the routine at 0x09bc7c on the argument and returns the argument.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void *d; exit: none */
void *Vec4SetTransposedProductWrap(void *d)
{
    Vec4SetTransposedProduct(d);
    return d;
}

/* @implements 0x0a6e4c us QuatNormalizeWrap
   WHAT IT DOES: Calls the routine at 0x09c43c with no arguments.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void; exit: none */
void QuatNormalizeWrap(void)
{
    QuatNormalize();
}

/* @implements 0x0a6e68 us QuatInvertWrap
   WHAT IT DOES: Calls the routine at 0x09c4e8 with no arguments.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void; exit: none */
void QuatInvertWrap(void)
{
    QuatInvert();
}

/* @implements 0x0a6e84 us QuatSetProductInPlaceWrap
   WHAT IT DOES: Computes a 16-byte vector through a temporary with the routine at 0x09c618
   (given the second argument and the third one), then copies it into the first argument, and
   returns it.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *src; exit: returns Vec4 */
Vec4 *QuatSetProductInPlaceWrap(Vec4 *d, const Vec4 *src)
{
    Vec4 t;

    QuatSetProduct(&t, d, src);
    *d = t;
    return d;
}

/* @implements 0x0a6ed8 us QuatInverseWrap
   WHAT IT DOES: Calls the routine at 0x09c54c on the argument and returns the argument.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void *d; exit: none */
void *QuatInverseWrap(void *d)
{
    QuatInverse(d);
    return d;
}

/* @implements 0x0a6f00 us QuatNormWrap
   WHAT IT DOES: Calls the routine at 0x09c5b8 with no arguments.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void; exit: none */
void QuatNormWrap(void)
{
    QuatNorm();
}

/* @implements 0x0a6f1c us QuatSetProductWrap
   WHAT IT DOES: Calls the routine at 0x09c618 on the argument and returns the argument.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void *d; exit: none */
void *QuatSetProductWrap(void *d)
{
    QuatSetProduct(d);
    return d;
}

/* @implements 0x0a6f44 us QuatRotateVectorWrap
   WHAT IT DOES: Calls the routine at 0x09c720 on the argument and returns the argument.
   HOW: vector unit sequence on the matrix or vector registers named in the function, result through the first argument
   WAITS: no
   entry: void *d; exit: none */
void *QuatRotateVectorWrap(void *d)
{
    QuatRotateVector(d);
    return d;
}
