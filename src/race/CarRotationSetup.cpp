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
    Vec3 &SetTransposedProduct(const Mat34 &m, const Vec3 &a);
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

extern "C" {
Vec4 *Vec3TransformBankE100(Vec4 *d, const Mat34 *m, const Vec4 *v);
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

/* @draft 0x0bf23c us CarRotationToAxes
   WHAT IT DOES: gives the car's forward and up directions for three rotation angles: the
   rotation applied to (0, 0, 1) and to (0, -1, 0).
   HOW: the angles are passed by value (a copy in the callee's frame); each rotation takes the
   negated angle, wrapped; one result vector serves both products.
   WAITS: no
   entry: the two results, the angles; exit: none
   Remaining difference: 7 of 94 words: in the first copy of the result to *forward retail loads
   and stores x ahead of w's store (96, 100, 104 after 108), here x comes last. */
extern "C" void CarRotationToAxes(Vec4 *forward, Vec4 *up, Vec4 rot)
{
    Mat34 m;
    Vec4 f, u, r;

    SetRotation(m, rot);
    f.Set(0.0f, 0.0f, 1.0f, 1.0f);
    u.Set(0.0f, -1.0f, 0.0f, 1.0f);
    r.SetTransposedProduct(m, f);
    *forward = r;
    r.SetTransposedProduct(m, u);
    *up = r;
}

/* @draft 0x0bf3b4 us CarRotationFromAxes
   WHAT IT DOES: works the three rotation angles out of a forward and an up direction: pitch
   from the unit forward vector's height against its level part, heading from its x and z,
   and roll from the unit up vector turned back by the other two.
   HOW: both vectors are passed by value; the level part is sqrt(1 - y * y) of the forward
   vector as given, which its callers pass at unit length.
   WAITS: no
   entry: forward, up, the angles to set; exit: rot set, its fourth word zero
   Remaining difference: 584 bytes against 592: retail saves f21 as well as f20 (the unit
   forward vector's y, kept across the last square root call); here only f20 is saved. */
extern "C" void CarRotationFromAxes(Vec4 forward, Vec4 up, Vec4 *rot)
{
    float one = 1.0f;
    Mat34 m;
    Vec4 v, f, u, r;

    rot->x = 0.0f;
    rot->y = 0.0f;
    rot->z = 0.0f;
    rot->w = 0.0f;
    float k = one / sqrtf(forward.x * forward.x + forward.y * forward.y + forward.z * forward.z);
    f.Set(k * forward.x, k * forward.y, k * forward.z, one);
    k = one / sqrtf(up.x * up.x + up.y * up.y + up.z * up.z);
    u.Set(k * up.x, k * up.y, k * up.z, one);
    rot->x = Atan2Poly(f.y, sqrtf(one - forward.y * forward.y));
    rot->y = Atan2Poly(-f.x, f.z);
    m.SetIdentity();
    m.RotatePlane(Angle(rot->y), 2, 0);
    m.RotatePlane(Angle(rot->x), 1, 2);
    r.SetTransposedProduct(m, u);
    v = r;
    rot->z = -Atan2Poly(v.x, -v.y);
}

/* @draft 0x0bf604 us CarRotationTurn
   WHAT IT DOES: turns the car's rotation angles by a step about its own axes: a pitch step
   and then a heading step (each only from 0.001 up) turn the forward and up directions
   before the car's rotation is applied and give new angles; the roll step is added.
   HOW: the angles and the step are passed by value; the arm with the products is the
   unlikely one to the compiler, so it stands after the function's end.
   WAITS: no
   entry: rot, the result, the step; exit: out set
   Remaining difference: 10 of 312 words, all in the five copies of a product into a vector:
   retail loads the third word before it stores the second, here the two are swapped. */
extern "C" void CarRotationTurn(Vec4 rot, Vec4 *out, Vec4 turn)
{
    Mat34 step, body;
    Vec4 f, u, angles, size, r;

    size.Set(Abs(turn.x), Abs(turn.y), Abs(turn.z), 1.0f);
    SetRotation(body, rot);
    f.Set(0.0f, 0.0f, 1.0f, 1.0f);
    u.Set(0.0f, -1.0f, 0.0f, 1.0f);
    if (size.x >= 0.001f) {
        step.SetIdentity();
        step.RotatePlane(Angle(-turn.x), 1, 2);
        Vec3TransformBankE100(&r, &step, &f);
        f = r;
        Vec3TransformBankE100(&r, &step, &u);
        u = r;
        Vec3TransformBankE100(&r, &body, &f);
        f = r;
        Vec3TransformBankE100(&r, &body, &u);
        u = r;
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
        Vec3TransformBankE100(&r, &step, &f);
        f = r;
        Vec3TransformBankE100(&r, &body, &f);
        f = r;
        Vec3TransformBankE100(&r, &body, &u);
        u = r;
        CarRotationFromAxes(f, u, &angles);
    }
    if (size.z >= 0.001f)
        angles.z += turn.z;
    *out = angles;
}
