/* Car rotation setup object file (retail 0x0bf23c to 0x0bfae4, the gap TU 230): the car's
   direction axes from its three rotation angles, the angles back from two axes, and the
   angles after a turn about the car's own axes. */

extern "C" {
float sqrtf(float);
float *WrapAngleSplitTurn(float *p); /* returns p (src/system/FastMath.c) */
float Atan2Poly(float y, float x);
}

/* An angle wrapped into half a turn when it is made from a value. */
union FloatBits {
    float f;
    int i;
};
struct Angle {
    FloatBits v;
    Angle(float x)
    {
        v.f = x;
        WrapAngleSplitTurn(&v.f);
    }
};

/* The 3x4 matrix class of src/system/Matrix34.cpp (only the members used here). */
struct Mat34 {
    float m[3][4];
    Mat34 &SetIdentity();
    Mat34 &RotatePlane(Angle a, int i, int j);
};

struct Vec3 {
    float x, y, z;
};

struct Vec4 : Vec3 {
    float w;
    void Set(float px, float py, float pz, float pw)
    {
        x = px;
        y = py;
        z = pz;
        w = pw;
    }
};

/* The product with the matrix transposed (Vec3::SetTransposedProduct), its result by value. */
Vec4 TransposedProduct(const Mat34 &m, const Vec4 &v)
    __asm__("_ZN4Vec320SetTransposedProductERK5Mat34RKS_");

extern "C" {
Vec4 Vec3TransformBankE100(const Mat34 &m, const Vec4 &v);
void CarRotationToAxes(Vec4 *forward, Vec4 *up, Vec4 rot);
void CarRotationFromAxes(Vec4 forward, Vec4 up, Vec4 *rot);
void CarRotationTurn(Vec4 rot, Vec4 *out, Vec4 turn);
}

/* A float's size (the branch form retail uses, not fabsf). */
static inline float Abs(float x)
{
    return x < 0.0f ? -x : x;
}

/* The car's rotation: the three negated angles, roll, pitch and heading in turn. */
static inline void SetRotation(Mat34 &m, const Vec4 &rot)
{
    m.SetIdentity();
    m.RotatePlane(Angle(-rot.z), 0, 1);
    m.RotatePlane(Angle(-rot.x), 1, 2);
    m.RotatePlane(Angle(-rot.y), 2, 0);
}

/* @implements 0x0bf23c us CarRotationToAxes
   WHAT IT DOES: gives the car's forward and up directions for three rotation angles: the
   rotation applied to (0, 0, 1) and to (0, -1, 0).
   HOW: the angles are passed by value (a copy in the callee's frame); each rotation takes the
   negated angle, wrapped; one result vector serves both products.
   WAITS: no
   entry: the two results, the angles; exit: none */
extern "C" void CarRotationToAxes(Vec4 *forward, Vec4 *up, Vec4 rot)
{
    Mat34 m;
    Vec4 f, u;

    SetRotation(m, rot);
    f.Set(0.0f, 0.0f, 1.0f, 1.0f);
    u.Set(0.0f, -1.0f, 0.0f, 1.0f);
    *forward = TransposedProduct(m, f);
    *up = TransposedProduct(m, u);
}

/* @draft 0x0bf3b4 us CarRotationFromAxes
   WHAT IT DOES: works the three rotation angles out of a forward and an up direction: pitch
   from the unit forward vector's height against its level part, heading from its x and z,
   and roll from the unit up vector turned back by the other two.
   HOW: both vectors are passed by value; the level part is sqrt(1 - y * y) of the forward
   vector as given, which its callers pass at unit length.
   WAITS: no
   entry: forward, up, the angles to set; exit: rot set, its fourth word zero
   Remaining difference: 17 of 148 words, size and saved registers as retail: float registers
   only, the two reciprocal lengths are in f3 here and in f2 and f0 in retail. */
extern "C" void CarRotationFromAxes(Vec4 forward, Vec4 up, Vec4 *rot)
{
    float one = 1.0f;
    Mat34 m;
    Vec4 v, f, u;

    rot->x = 0.0f;
    rot->y = 0.0f;
    rot->z = 0.0f;
    rot->w = 0.0f;
    float k = one / sqrtf(forward.x * forward.x + forward.y * forward.y + forward.z * forward.z);
    f.Set(k * forward.x, k * forward.y, k * forward.z, one);
    k = one / sqrtf(up.x * up.x + up.y * up.y + up.z * up.z);
    u.Set(k * up.x, k * up.y, k * up.z, one);
    float rise = f.y;
    rot->x = Atan2Poly(rise, sqrtf(one - forward.y * forward.y));
    rot->y = Atan2Poly(-f.x, f.z);
    m.SetIdentity();
    m.RotatePlane(Angle(rot->y), 2, 0);
    m.RotatePlane(Angle(rot->x), 1, 2);
    v = TransposedProduct(m, u);
    rot->z = -Atan2Poly(v.x, -v.y);
}

/* @implements 0x0bf604 us CarRotationTurn
   WHAT IT DOES: turns the car's rotation angles by a step about its own axes: a pitch step
   and then a heading step (each only from 0.001 up) turn the forward and up directions
   before the car's rotation is applied and give new angles; the roll step is added.
   HOW: the angles and the step are passed by value; the arm with the products is the
   unlikely one to the compiler, so it stands after the function's end.
   WAITS: no
   entry: rot, the result, the step; exit: out set */
extern "C" void CarRotationTurn(Vec4 rot, Vec4 *out, Vec4 turn)
{
    Mat34 step, body;
    Vec4 f, u, angles, size;

    size.Set(Abs(turn.x), Abs(turn.y), Abs(turn.z), 1.0f);
    SetRotation(body, rot);
    f.Set(0.0f, 0.0f, 1.0f, 1.0f);
    u.Set(0.0f, -1.0f, 0.0f, 1.0f);
    if (size.x >= 0.001f) {
        step.SetIdentity();
        step.RotatePlane(Angle(-turn.x), 1, 2);
        f = Vec3TransformBankE100(step, f);
        u = Vec3TransformBankE100(step, u);
        f = Vec3TransformBankE100(body, f);
        u = Vec3TransformBankE100(body, u);
        CarRotationFromAxes(f, u, &angles);
    } else {
        angles = rot;
    }
    SetRotation(body, angles);
    f.Set(0.0f, 0.0f, 1.0f, 1.0f);
    u.Set(0.0f, -1.0f, 0.0f, 1.0f);
    if (size.y >= 0.001f) {
        step.SetIdentity();
        step.RotatePlane(Angle(-turn.y), 2, 0);
        f = Vec3TransformBankE100(step, f);
        f = Vec3TransformBankE100(body, f);
        u = Vec3TransformBankE100(body, u);
        CarRotationFromAxes(f, u, &angles);
    }
    if (size.z >= 0.001f)
        angles.z += turn.z;
    *out = angles;
}
