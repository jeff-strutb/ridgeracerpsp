/* @cflags: -fno-math-errno */

/* The second vector library (retail 0x0a5d48 to 0x0a6990, an object file with no unwind
   information): element access on 4x4 matrices, three- and four-component vectors on the
   vector unit and in plain floating point, normalisation, matrix-vector transforms and
   orthonormal basis builders. Unlike the library at 0x027c84 it uses vector matrices 0 to 2.
   Operations write their result through the first argument and return it. */

/* The vector unit code is written in assembly with the assembler's reordering off, so it never
   moves a vector store into a following delay slot. */
#define VFPU_BEGIN ".set push\n\t.set noreorder\n\t"
#define VFPU_END "\n\t.set pop"

typedef struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16))) Vec4;

/* The row orders for OrthonormalizeRows: which row is kept, which is made perpendicular to it, and which
   becomes their cross product. */
static const signed char s_rowOrders[6][3] = {
    { 0, 1, 2 }, { 0, 2, 1 }, { 1, 2, 0 }, { 1, 0, 2 }, { 2, 0, 1 }, { 2, 1, 0 },
};

/* @implements 0x0a5d48 us MatElementPtr
   WHAT IT DOES: Returns the address of element (column i, row j) of a 4x4 matrix.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: float m[4][4], int i, int j; exit: returns float */
float *MatElementPtr(float m[4][4], int i, int j)
{
    return &m[j][i];
}

/* @implements 0x0a5d5c us MatElementPtr2
   WHAT IT DOES: Returns the address of element (column i, row j) of a 4x4 matrix (a second
   copy).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: float m[4][4], int i, int j; exit: returns float */
float *MatElementPtr2(float m[4][4], int i, int j)
{
    return &m[j][i];
}

/* @implements 0x0a5d70 us MatElement
   WHAT IT DOES: Returns element (column i, row j) of a 4x4 matrix.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: const float m[4][4], int i, int j; exit: returns float */
float MatElement(const float m[4][4], int i, int j)
{
    return m[j][i];
}

/* @implements 0x0a5d88 us MatElementPtr3
   WHAT IT DOES: Returns the address of element (column i, row j) of a 4x4 matrix (a third
   copy).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: float m[4][4], int i, int j; exit: returns float */
float *MatElementPtr3(float m[4][4], int i, int j)
{
    return &m[j][i];
}

/* @implements 0x0a5d9c us Vec3NegateSelf
   WHAT IT DOES: Negates a 3D vector in place.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d; exit: returns the result vector */
Vec4 *Vec3NegateSelf(Vec4 *d)
{
    d->x = -d->x;
    d->y = -d->y;
    d->z = -d->z;
    return d;
}

/* @implements 0x0a5dc8 us Vec3AddSelf
   WHAT IT DOES: Adds a 3D vector to another in place.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *b; exit: returns the result vector */
Vec4 *Vec3AddSelf(Vec4 *d, const Vec4 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.q C010, 0(%1)\n\tvadd.t C020, C000, C010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a5de4 us Vec3SubSelf
   WHAT IT DOES: Subtracts a 3D vector from another in place.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *b; exit: returns the result vector */
Vec4 *Vec3SubSelf(Vec4 *d, const Vec4 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.q C010, 0(%1)\n\tvsub.t C020, C000, C010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a5e00 us Vec3MulSelf
   WHAT IT DOES: Multiplies a 3D vector by another component by component, in place.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *b; exit: returns the result vector */
Vec4 *Vec3MulSelf(Vec4 *d, const Vec4 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.q C010, 0(%1)\n\tvmul.t C020, C000, C010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a5e1c us Vec3ScaleSelf
   WHAT IT DOES: Scales a 3D vector by a number in place.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, float s; exit: returns the result vector */
Vec4 *Vec3ScaleSelf(Vec4 *d, float s)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.s S010, %1\n\tvscl.t C020, C000, S010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "m"(s) : "memory");
    return d;
}

/* @implements 0x0a5e40 us Vec3DivSelf
   WHAT IT DOES: Divides a 3D vector by a number in place (scales it by the reciprocal).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, float s; exit: returns the result vector */
Vec4 *Vec3DivSelf(Vec4 *d, float s)
{
    __asm__ volatile(VFPU_BEGIN "vone.s S011\n\tlv.q C000, 0(%0)\n\tlv.s S010, %1\n\tvdiv.s S012, S011, S010\n\t"
                     "vscl.t C020, C000, S012\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "m"(s) : "memory");
    return d;
}

/* @implements 0x0a5e6c us Vec3AddInl
   WHAT IT DOES: Adds two 3D vectors.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *b; exit: returns the result vector */
Vec4 *Vec3AddInl(Vec4 *d, const Vec4 *a, const Vec4 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C010, 0(%2)\n\tvadd.t C020, C000, C010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(a), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a5e88 us Vec3SubInl
   WHAT IT DOES: Subtracts one 3D vector from another.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *b; exit: returns the result vector */
Vec4 *Vec3SubInl(Vec4 *d, const Vec4 *a, const Vec4 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C010, 0(%2)\n\tvsub.t C020, C000, C010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(a), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a5ea4 us Vec3ScaleInl
   WHAT IT DOES: Scales a 3D vector by a number.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, float s; exit: returns the result vector */
Vec4 *Vec3ScaleInl(Vec4 *d, const Vec4 *a, float s)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.s S010, %2\n\tvscl.t C020, C000, S010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(a), "m"(s) : "memory");
    return d;
}

/* @implements 0x0a5ec8 us Vec3DivInl
   WHAT IT DOES: Divides a 3D vector by a number (scales it by the reciprocal).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, float s; exit: returns the result vector */
Vec4 *Vec3DivInl(Vec4 *d, const Vec4 *a, float s)
{
    __asm__ volatile(VFPU_BEGIN "vone.s S011\n\tlv.q C000, 0(%1)\n\tlv.s S010, %2\n\tvdiv.s S012, S011, S010\n\t"
                     "vscl.t C020, C000, S012\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(a), "m"(s) : "memory");
    return d;
}

/* @implements 0x0a5ef4 us Vec3ScaleInlRev
   WHAT IT DOES: Scales a 3D vector by a number (the number-first form of Vec3ScaleInl).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, float s; exit: returns the result vector */
Vec4 *Vec3ScaleInlRev(Vec4 *d, const Vec4 *a, float s)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.s S010, %2\n\tvscl.t C020, C000, S010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(a), "m"(s) : "memory");
    return d;
}

/* @implements 0x0a5f18 us Vec3MulInl
   WHAT IT DOES: Multiplies two 3D vectors component by component.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *b; exit: returns the result vector */
Vec4 *Vec3MulInl(Vec4 *d, const Vec4 *a, const Vec4 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C010, 0(%2)\n\tvmul.t C020, C000, C010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(a), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a5f34 us Vec3LengthSq
   WHAT IT DOES: Returns the squared length of a 3D vector (its dot product with itself).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: const Vec4 *a; exit: returns float */
float Vec3LengthSq(const Vec4 *a)
{
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C010, 0(%2)\n\tvdot.t S020, C000, C010\n\tsv.s S020, %0" VFPU_END
                     : "=m"(r) : "r"(a), "r"(a) : "memory");
    return r;
}

/* @implements 0x0a5f54 us Vec3DotInl
   WHAT IT DOES: Returns the dot product of two 3D vectors.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: const Vec4 *a, const Vec4 *b; exit: returns float */
float Vec3DotInl(const Vec4 *a, const Vec4 *b)
{
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C010, 0(%2)\n\tvdot.t S020, C000, C010\n\tsv.s S020, %0" VFPU_END
                     : "=m"(r) : "r"(a), "r"(b) : "memory");
    return r;
}

/* @implements 0x0a5f74 us Vec3CrossInl
   WHAT IT DOES: Returns the cross product of two 3D vectors.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *b; exit: returns the result vector */
Vec4 *Vec3CrossInl(Vec4 *d, const Vec4 *a, const Vec4 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C010, 0(%2)\n\tvcrsp.t C020, C000, C010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(a), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a5f90 us Vec4NegateSelf
   WHAT IT DOES: Negates a 4D vector in place.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d; exit: returns the result vector */
Vec4 *Vec4NegateSelf(Vec4 *d)
{
    d->x = -d->x;
    d->y = -d->y;
    d->z = -d->z;
    d->w = -d->w;
    return d;
}

/* @implements 0x0a5fc8 us Vec4AddSelf
   WHAT IT DOES: Adds a 4D vector to another in place.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *b; exit: returns the result vector */
Vec4 *Vec4AddSelf(Vec4 *d, const Vec4 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.q C010, 0(%1)\n\tvadd.q C020, C000, C010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a5fe4 us Vec4SubSelf
   WHAT IT DOES: Subtracts a 4D vector from another in place.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *b; exit: returns the result vector */
Vec4 *Vec4SubSelf(Vec4 *d, const Vec4 *b)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.q C010, 0(%1)\n\tvsub.q C020, C000, C010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "r"(b) : "memory");
    return d;
}

/* @implements 0x0a6000 us Vec4ScaleSelf
   WHAT IT DOES: Scales a 4D vector by a number in place.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, float s; exit: returns the result vector */
Vec4 *Vec4ScaleSelf(Vec4 *d, float s)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.s S010, %1\n\tvscl.q C020, C000, S010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "m"(s) : "memory");
    return d;
}

/* @implements 0x0a6024 us Vec4DivSelf
   WHAT IT DOES: Divides a 4D vector by a number in place (scales it by the reciprocal).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, float s; exit: returns the result vector */
Vec4 *Vec4DivSelf(Vec4 *d, float s)
{
    __asm__ volatile(VFPU_BEGIN "vone.s S011\n\tlv.q C000, 0(%0)\n\tlv.s S010, %1\n\tvdiv.s S012, S011, S010\n\t"
                     "vscl.q C020, C000, S012\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "m"(s) : "memory");
    return d;
}

/* @implements 0x0a6050 us Vec4Negate
   WHAT IT DOES: Stores the negation of a 4D vector.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a; exit: returns the result vector */
Vec4 *Vec4Negate(Vec4 *d, const Vec4 *a)
{
    d->x = -a->x;
    d->y = -a->y;
    d->z = -a->z;
    d->w = -a->w;
    return d;
}

/* @implements 0x0a6088 us PointAdd
   WHAT IT DOES: Adds two points: the sum's x, y, z, with the fourth component set to 1.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *b; exit: returns the result vector */
Vec4 *PointAdd(Vec4 *d, const Vec4 *a, const Vec4 *b)
{
    float t[4] __attribute__((aligned(16)));
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C010, 0(%2)\n\tvadd.q C020, C000, C010\n\tsv.q C020, %0" VFPU_END
                     : "=m"(t) : "r"(a), "r"(b) : "memory");
    d->x = t[0];
    d->y = t[1];
    d->z = t[2];
    d->w = 1.0f;
    return d;
}

/* @implements 0x0a60cc us PointSub
   WHAT IT DOES: Subtracts two points: the difference's x, y, z, with the fourth component set
   to 1.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *b; exit: returns the result vector */
Vec4 *PointSub(Vec4 *d, const Vec4 *a, const Vec4 *b)
{
    float t[4] __attribute__((aligned(16)));
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C010, 0(%2)\n\tvsub.q C020, C000, C010\n\tsv.q C020, %0" VFPU_END
                     : "=m"(t) : "r"(a), "r"(b) : "memory");
    d->x = t[0];
    d->y = t[1];
    d->z = t[2];
    d->w = 1.0f;
    return d;
}

/* @implements 0x0a6110 us PointScale
   WHAT IT DOES: Scales a point by a number, with the fourth component set to 1.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, float s; exit: returns the result vector */
Vec4 *PointScale(Vec4 *d, const Vec4 *a, float s)
{
    float t[4] __attribute__((aligned(16)));
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.s S010, %2\n\tvscl.q C020, C000, S010\n\tsv.q C020, %0" VFPU_END
                     : "=m"(t) : "r"(a), "m"(s) : "memory");
    d->x = t[0];
    d->y = t[1];
    d->z = t[2];
    d->w = 1.0f;
    return d;
}

/* @implements 0x0a6158 us PointDiv
   WHAT IT DOES: Divides a point by a number, with the fourth component set to 1.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, float s; exit: returns the result vector */
Vec4 *PointDiv(Vec4 *d, const Vec4 *a, float s)
{
    float t[4] __attribute__((aligned(16)));
    __asm__ volatile(VFPU_BEGIN "vone.s S011\n\tlv.q C000, 0(%1)\n\tlv.s S010, %2\n\tvdiv.s S012, S011, S010\n\t"
                     "vscl.q C020, C000, S012\n\tsv.q C020, %0" VFPU_END
                     : "=m"(t) : "r"(a), "m"(s) : "memory");
    d->x = t[0];
    d->y = t[1];
    d->z = t[2];
    d->w = 1.0f;
    return d;
}

/* @implements 0x0a61a8 us PointScaleRev
   WHAT IT DOES: Scales a point by a number, with the fourth component set to 1 (the
   number-first form of PointScale).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, float s; exit: returns the result vector */
Vec4 *PointScaleRev(Vec4 *d, const Vec4 *a, float s)
{
    float t[4] __attribute__((aligned(16)));
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.s S010, %2\n\tvscl.q C020, C000, S010\n\tsv.q C020, %0" VFPU_END
                     : "=m"(t) : "r"(a), "m"(s) : "memory");
    d->x = t[0];
    d->y = t[1];
    d->z = t[2];
    d->w = 1.0f;
    return d;
}

/* @implements 0x0a61f0 us PointSetOrigin
   WHAT IT DOES: Sets a point to the origin (0, 0, 0, 1).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d; exit: returns the result vector */
Vec4 *PointSetOrigin(Vec4 *d)
{
    d->x = 0.0f;
    d->y = 0.0f;
    d->z = 0.0f;
    d->w = 1.0f;
    return d;
}

/* @implements 0x0a6210 us Vec4NegateSelf2
   WHAT IT DOES: Negates a 4D vector in place (a second copy).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d; exit: returns the result vector */
Vec4 *Vec4NegateSelf2(Vec4 *d)
{
    d->x = -d->x;
    d->y = -d->y;
    d->z = -d->z;
    d->w = -d->w;
    return d;
}

/* @implements 0x0a6248 us Vec3NegateSelf2
   WHAT IT DOES: Negates a 3D vector in place (a second copy).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d; exit: returns the result vector */
Vec4 *Vec3NegateSelf2(Vec4 *d)
{
    d->x = -d->x;
    d->y = -d->y;
    d->z = -d->z;
    return d;
}

/* @implements 0x0a6274 us Vec4AddSelfFp
   WHAT IT DOES: Adds a 4D vector to another in place, in plain floating point.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const float *a; exit: returns the result vector */
Vec4 *Vec4AddSelfFp(Vec4 *d, const float *a)
{
    d->x += a[0];
    d->y += a[1];
    d->z += a[2];
    d->w += a[3];
    return d;
}

/* @implements 0x0a62bc us Vec4SubSelfFp
   WHAT IT DOES: Subtracts a 4D vector from another in place, in plain floating point.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const float *a; exit: returns the result vector */
Vec4 *Vec4SubSelfFp(Vec4 *d, const float *a)
{
    d->x -= a[0];
    d->y -= a[1];
    d->z -= a[2];
    d->w -= a[3];
    return d;
}

/* @implements 0x0a6304 us Vec4ScaleSelfFp
   WHAT IT DOES: Scales a 4D vector by a number in place, in plain floating point.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, float s; exit: returns the result vector */
Vec4 *Vec4ScaleSelfFp(Vec4 *d, float s)
{
    d->x *= s;
    d->y *= s;
    d->z *= s;
    d->w *= s;
    return d;
}

/* @implements 0x0a633c us Vec4DivSelfFp
   WHAT IT DOES: Divides a 4D vector by a number in place, in plain floating point.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, float s; exit: returns the result vector */
Vec4 *Vec4DivSelfFp(Vec4 *d, float s)
{
    d->x /= s;
    d->y /= s;
    d->z /= s;
    d->w /= s;
    return d;
}

/* @implements 0x0a6374 us Vec4LengthSqFp
   WHAT IT DOES: Returns the squared length of a 4D vector, in plain floating point.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: const Vec4 *a; exit: returns float */
float Vec4LengthSqFp(const Vec4 *a)
{
    return a->x * a->x + a->y * a->y + a->z * a->z + a->w * a->w;
}

/* @implements 0x0a63a4 us PointNegateXyz
   WHAT IT DOES: Stores a point with x, y, z negated and the fourth component kept.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a; exit: returns the result vector */
Vec4 *PointNegateXyz(Vec4 *d, const Vec4 *a)
{
    d->x = -a->x;
    d->y = -a->y;
    d->z = -a->z;
    d->w = a->w;
    return d;
}

/* @implements 0x0a63d8 us Vec4Negate2
   WHAT IT DOES: Stores the negation of a 4D vector (a second copy).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a; exit: returns the result vector */
Vec4 *Vec4Negate2(Vec4 *d, const Vec4 *a)
{
    d->x = -a->x;
    d->y = -a->y;
    d->z = -a->z;
    d->w = -a->w;
    return d;
}

/* @implements 0x0a6410 us Vec4AddFp
   WHAT IT DOES: Adds two 4D vectors, in plain floating point.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *b; exit: returns the result vector */
Vec4 *Vec4AddFp(Vec4 *d, const Vec4 *a, const Vec4 *b)
{
    d->x = a->x + b->x;
    d->y = a->y + b->y;
    d->z = a->z + b->z;
    d->w = a->w + b->w;
    return d;
}

/* @implements 0x0a6458 us Vec4SubFp
   WHAT IT DOES: Subtracts one 4D vector from another, in plain floating point.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *b; exit: returns the result vector */
Vec4 *Vec4SubFp(Vec4 *d, const Vec4 *a, const Vec4 *b)
{
    d->x = a->x - b->x;
    d->y = a->y - b->y;
    d->z = a->z - b->z;
    d->w = a->w - b->w;
    return d;
}

/* @implements 0x0a64a0 us Vec4ScaleFp
   WHAT IT DOES: Scales a 4D vector by a number, in plain floating point.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, float s; exit: returns the result vector */
Vec4 *Vec4ScaleFp(Vec4 *d, const Vec4 *a, float s)
{
    d->x = s * a->x;
    d->y = s * a->y;
    d->z = s * a->z;
    d->w = s * a->w;
    return d;
}

/* @implements 0x0a64d8 us Vec4DivFp
   WHAT IT DOES: Divides a 4D vector by a number, in plain floating point.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, float s; exit: returns the result vector */
Vec4 *Vec4DivFp(Vec4 *d, const Vec4 *a, float s)
{
    d->x = a->x / s;
    d->y = a->y / s;
    d->z = a->z / s;
    d->w = a->w / s;
    return d;
}

/* @implements 0x0a6510 us Vec4ScaleFp2
   WHAT IT DOES: Scales a 4D vector by a number, in plain floating point (a second copy).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, float s; exit: returns the result vector */
Vec4 *Vec4ScaleFp2(Vec4 *d, const Vec4 *a, float s)
{
    d->x = s * a->x;
    d->y = s * a->y;
    d->z = s * a->z;
    d->w = s * a->w;
    return d;
}

/* @implements 0x0a6548 us TrapUnreachable
   WHAT IT DOES: Never returns: loops on itself (a stop for an unreachable case).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: void; exit: none */
void TrapUnreachable(void)
{
    for (;;)
        ;
}

/* @implements 0x0a6550 us Vec3SetLength
   WHAT IT DOES: Sets a 3D vector's length to a number in place (normalises it, then scales).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, float s; exit: returns the result vector */
Vec4 *Vec3SetLength(Vec4 *d, float s)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.s S010, %1\n\tvdot.t S020, C000, C000\n\tvrsq.s S021, S020\n\t"
                     "vscl.t C020, C000, S021\n\tvscl.t C020, C020, S010\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d), "m"(s) : "memory");
    return d;
}

/* @implements 0x0a6580 us Vec3NormalizeSelf
   WHAT IT DOES: Scales a 3D vector to length 1 in place.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d; exit: returns the result vector */
Vec4 *Vec3NormalizeSelf(Vec4 *d)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tvdot.t S010, C000, C000\n\tvrsq.s S011, S010\n\t"
                     "vscl.t C020, C000, S011\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d) : "memory");
    return d;
}

/* @implements 0x0a65a0 us Vec3RotateSelf
   WHAT IT DOES: Transforms a 3D vector in place by the 3x3 part of a matrix (rows of four).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *m; exit: returns the result vector */
Vec4 *Vec3RotateSelf(Vec4 *d, const Vec4 *m)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.q C100, 0(%1)\n\tlv.q C110, 16(%1)\n\tlv.q C120, 32(%1)\n\t"
                     "vtfm3.t C010, M100, C000\n\tsv.q C010, 0(%0)" VFPU_END
                     : : "r"(d), "r"(m) : "memory");
    return d;
}

/* @implements 0x0a65c4 us Vec3LengthInl
   WHAT IT DOES: Returns the length of a 3D vector.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: const Vec4 *a; exit: returns float */
float Vec3LengthInl(const Vec4 *a)
{
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tvdot.t S020, C000, C000\n\tvsqrt.s S000, S020\n\tsv.s S000, %0" VFPU_END
                     : "=m"(r) : "r"(a) : "memory");
    return r;
}

/* @implements 0x0a65e4 us Vec3NormalizeInl
   WHAT IT DOES: Stores a 3D vector scaled to length 1.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a; exit: returns the result vector */
Vec4 *Vec3NormalizeInl(Vec4 *d, const Vec4 *a)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tvdot.t S010, C000, C000\n\tvrsq.s S011, S010\n\t"
                     "vscl.t C000, C000, S011\n\tsv.q C000, 0(%0)" VFPU_END
                     : : "r"(d), "r"(a) : "memory");
    return d;
}

/* @implements 0x0a6604 us Vec3Rotate
   WHAT IT DOES: Transforms a 3D vector by the 3x3 part of a matrix (rows of four).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *m; exit: returns the result vector */
Vec4 *Vec3Rotate(Vec4 *d, const Vec4 *a, const Vec4 *m)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C100, 0(%2)\n\tlv.q C110, 16(%2)\n\tlv.q C120, 32(%2)\n\t"
                     "vtfm3.t C010, M100, C000\n\tsv.q C010, 0(%0)" VFPU_END
                     : : "r"(d), "r"(a), "r"(m) : "memory");
    return d;
}

/* @implements 0x0a6628 us Vec3RotateTranspose
   WHAT IT DOES: Transforms a 3D vector by the transpose of a 4x4 matrix's 3x3 part (the
   inverse rotation, for an orthonormal matrix).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *m; exit: returns the result vector */
Vec4 *Vec3RotateTranspose(Vec4 *d, const Vec4 *a, const Vec4 *m)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C100, 0(%2)\n\tlv.q C110, 16(%2)\n\tlv.q C120, 32(%2)\n\t"
                     "lv.q C130, 48(%2)\n\tvtfm3.t C010, E100, C000\n\tsv.q C010, 0(%0)" VFPU_END
                     : : "r"(d), "r"(a), "r"(m) : "memory");
    return d;
}

/* @implements 0x0a6650 us Vec3Distance
   WHAT IT DOES: Returns the distance between two 3D points.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: const Vec4 *a, const Vec4 *b; exit: returns float */
float Vec3Distance(const Vec4 *a, const Vec4 *b)
{
    float r;
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C010, 0(%2)\n\tvsub.t C020, C000, C010\n\tvmul.t C010, C020, C020\n\t"
                     "vadd.s S010, S010, S011\n\tvadd.s S010, S010, S012\n\tvsqrt.s S000, S010\n\tsv.s S000, %0" VFPU_END
                     : "=m"(r) : "r"(a), "r"(b) : "memory");
    return r;
}

/* @implements 0x0a6680 us LookAtRows
   WHAT IT DOES: Builds a look-at rotation (three rows) from an eye point to a target, with the
   world y axis as up: the third row is the unit direction from the target to the eye, the
   second is up made perpendicular to it, the first their cross product.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: const Vec4 *eye, const Vec4 *at, Vec4 *m; exit: none */
void LookAtRows(const Vec4 *eye, const Vec4 *at, Vec4 *m)
{
    Vec4 up;

    up.z = up.x = 0.0f;
    up.w = up.y = 1.0f;
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.q C010, 0(%1)\n\tvsub.t C000, C000, C010\n\tvdot.t S010, C000, C000\n\t"
                     "vrsq.s S011, S010\n\tvscl.t C120, C000, S011\n\tlv.q C110, %3\n\tvscl.t C020, C120, S121\n\t"
                     "vsub.t C110, C110, C020\n\tvdot.t S010, C110, C110\n\tvrsq.s S011, S010\n\tvscl.t C110, C110, S011\n\t"
                     "vcrsp.t C100, C110, C120\n\tsv.q C100, 0(%2)\n\tsv.q C110, 16(%2)\n\tsv.q C120, 32(%2)" VFPU_END
                     : : "r"(eye), "r"(at), "r"(m), "m"(up) : "memory");
}

/* @implements 0x0a66e8 us LookAtRowsUp
   WHAT IT DOES: Builds a look-at rotation (three rows) from an eye point to a target with a
   given up vector: as LookAtRows, but up is the third argument (its y projection is taken along
   the direction's y, so it assumes up is the y axis).
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: const Vec4 *eye, const Vec4 *at, const Vec4 *up, Vec4 *m; exit: none */
void LookAtRowsUp(const Vec4 *eye, const Vec4 *at, const Vec4 *up, Vec4 *m)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.q C010, 0(%1)\n\tvsub.t C000, C000, C010\n\tvdot.t S010, C000, C000\n\t"
                     "vrsq.s S011, S010\n\tvscl.t C120, C000, S011\n\tlv.q C110, 0(%2)\n\tvscl.t C020, C120, S121\n\t"
                     "vsub.t C110, C110, C020\n\tvdot.t S010, C110, C110\n\tvrsq.s S011, S010\n\tvscl.t C110, C110, S011\n\t"
                     "vcrsp.t C100, C110, C120\n\tsv.q C100, 0(%3)\n\tsv.q C110, 16(%3)\n\tsv.q C120, 32(%3)" VFPU_END
                     : : "r"(eye), "r"(at), "r"(up), "r"(m) : "memory");
}

/* @implements 0x0a6730 us Vec3Lerp
   WHAT IT DOES: Meant to interpolate between two 3D points by t, but the result is stored to a
   local and never reaches the destination, which is returned unchanged. The return copy
   (move v0,a0) follows the assembly in retail, which it does only when the assembly clobbers
   v0.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *b, float t; exit: returns the result vector */
Vec4 *Vec3Lerp(Vec4 *d, const Vec4 *a, const Vec4 *b, float t)
{
    Vec4 r;
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C010, 0(%2)\n\tlv.q C020, %3\n\tvsub.t C030, C010, C000\n\t"
                     "vscl.t C010, C030, S020\n\tvadd.t C000, C000, C010\n\tsv.q C000, %0" VFPU_END
                     : "=m"(r) : "r"(a), "r"(b), "m"(t) : "memory", "v0");
    return d;
}

/* @implements 0x0a6760 us PointDivideByW
   WHAT IT DOES: Divides a point in place by its fourth component, which becomes 1.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d; exit: none */
void PointDivideByW(Vec4 *d)
{
    __asm__ volatile(VFPU_BEGIN "vone.s S011\n\tlv.q C000, 0(%0)\n\tvmov.s S010, S003\n\tvdiv.s S012, S011, S010\n\t"
                     "vscl.t C020, C000, S012\n\tvone.s S023\n\tsv.q C020, 0(%0)" VFPU_END
                     : : "r"(d) : "memory");
}

/* @implements 0x0a6784 us Vec4TransformSelf
   WHAT IT DOES: Transforms a 4D vector in place by a 4x4 matrix.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *m; exit: returns the result vector */
Vec4 *Vec4TransformSelf(Vec4 *d, const Vec4 *m)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.q C100, 0(%1)\n\tlv.q C110, 16(%1)\n\tlv.q C120, 32(%1)\n\t"
                     "lv.q C130, 48(%1)\n\tvtfm4.q C010, M100, C000\n\tsv.q C010, 0(%0)" VFPU_END
                     : : "r"(d), "r"(m) : "memory");
    return d;
}

/* @implements 0x0a67ac us PointTransform
   WHAT IT DOES: Transforms a point by a 4x4 matrix, keeping x, y, z and setting the fourth
   component to 1.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *a, const Vec4 *m; exit: returns the result vector */
Vec4 *PointTransform(Vec4 *d, const Vec4 *a, const Vec4 *m)
{
    float t[4] __attribute__((aligned(16)));
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%1)\n\tlv.q C100, 0(%2)\n\tlv.q C110, 16(%2)\n\tlv.q C120, 32(%2)\n\t"
                     "lv.q C130, 48(%2)\n\tvtfm4.q C010, M100, C000\n\tsv.q C010, %0" VFPU_END
                     : "=m"(t) : "r"(a), "r"(m) : "memory");
    d->x = t[0];
    d->y = t[1];
    d->z = t[2];
    d->w = 1.0f;
    return d;
}

/* @implements 0x0a67fc us OrthonormalizeRows
   WHAT IT DOES: Re-orthonormalises the three rows of a rotation in place (Gram-Schmidt) in
   the row order chosen by k: the first row is normalised, the second made perpendicular to it
   and normalised, the third replaced by their cross product.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *m, int k; exit: returns the result vector */
Vec4 *OrthonormalizeRows(Vec4 *m, int k)
{
    Vec4 *a = &m[s_rowOrders[k][0]];
    Vec4 *b = &m[s_rowOrders[k][1]];
    Vec4 *c = &m[s_rowOrders[k][2]];
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tvdot.t S010, C000, C000\n\tvrsq.s S011, S010\n\tvscl.t C100, C000, S011\n\t"
                     "lv.q C000, 0(%1)\n\tvdot.t S020, C100, C000\n\tvscl.t C010, C100, S020\n\tvsub.t C000, C000, C010\n\t"
                     "vdot.t S010, C000, C000\n\tvrsq.s S011, S010\n\tvscl.t C110, C000, S011\n\tvcrsp.t C120, C100, C110\n\t"
                     "sv.q C100, 0(%0)\n\tsv.q C110, 0(%1)\n\tsv.q C120, 0(%2)" VFPU_END
                     : : "r"(a), "r"(b), "r"(c) : "memory");
    return m;
}

/* @implements 0x0a687c us RotationMulSelf
   WHAT IT DOES: Multiplies a 3x3 rotation (rows of four) in place by another.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *d, const Vec4 *m; exit: returns the result vector */
Vec4 *RotationMulSelf(Vec4 *d, const Vec4 *m)
{
    __asm__ volatile(VFPU_BEGIN "lv.q C000, 0(%0)\n\tlv.q C010, 16(%0)\n\tlv.q C020, 32(%0)\n\tlv.q C100, 0(%1)\n\t"
                     "lv.q C110, 16(%1)\n\tlv.q C120, 32(%1)\n\tvmmul.t M200, M000, M100\n\tsv.q C200, 0(%0)\n\t"
                     "sv.q C210, 16(%0)\n\tsv.q C220, 32(%0)" VFPU_END
                     : : "r"(d), "r"(m) : "memory");
    return d;
}

/* @implements 0x0a68b0 us LookAlongRows
   WHAT IT DOES: Builds a rotation (three rows) looking along a direction, with the world y
   axis as up: the third row is the unit negated direction, the second up made perpendicular to
   it, the first their cross product.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *m, const Vec4 *dir; exit: returns the result vector */
Vec4 *LookAlongRows(Vec4 *m, const Vec4 *dir)
{
    Vec4 up;

    up.z = up.x = 0.0f;
    up.w = up.y = 1.0f;
    __asm__ volatile(VFPU_BEGIN "vzero.t C010\n\tlv.q C000, 0(%1)\n\tvsub.t C000, C010, C000\n\tvdot.t S010, C000, C000\n\t"
                     "vrsq.s S011, S010\n\tvscl.t C120, C000, S011\n\tlv.q C110, %2\n\tvdot.t S010, C110, C120\n\t"
                     "vscl.t C020, C120, S010\n\tvsub.t C110, C110, C020\n\tvdot.t S010, C110, C110\n\tvrsq.s S011, S010\n\t"
                     "vscl.t C110, C110, S011\n\tvcrsp.t C100, C110, C120\n\tsv.q C100, 0(%0)\n\tsv.q C110, 16(%0)\n\t"
                     "sv.q C120, 32(%0)" VFPU_END
                     : : "r"(m), "r"(dir), "m"(up) : "memory");
    return m;
}

/* @implements 0x0a6920 us LookAlongRowsUp
   WHAT IT DOES: Builds a rotation (three rows) looking along a direction with a given up
   vector, as LookAlongRows. The default up vector is still built on the stack but not used.
   HOW: straight line arithmetic on the components, as vector unit code or plain floating point as the name says; results go through the first argument
   WAITS: no
   entry: Vec4 *m, const Vec4 *dir, const Vec4 *u; exit: returns the result vector */
Vec4 *LookAlongRowsUp(Vec4 *m, const Vec4 *dir, const Vec4 *u)
{
    Vec4 up;

    up.z = up.x = 0.0f;
    up.w = up.y = 1.0f;
    __asm__ volatile(VFPU_BEGIN "vzero.t C010\n\tlv.q C000, 0(%1)\n\tvsub.t C000, C010, C000\n\tvdot.t S010, C000, C000\n\t"
                     "vrsq.s S011, S010\n\tvscl.t C120, C000, S011\n\tlv.q C110, 0(%2)\n\tvdot.t S010, C110, C120\n\t"
                     "vscl.t C020, C120, S010\n\tvsub.t C110, C110, C020\n\tvdot.t S010, C110, C110\n\tvrsq.s S011, S010\n\t"
                     "vscl.t C110, C110, S011\n\tvcrsp.t C100, C110, C120\n\tsv.q C100, 0(%0)\n\tsv.q C110, 16(%0)\n\t"
                     "sv.q C120, 32(%0)" VFPU_END
                     : : "r"(m), "r"(dir), "r"(u), "m"(up) : "memory");
    return m;
}
