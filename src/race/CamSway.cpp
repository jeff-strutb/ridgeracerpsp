/* The replay cameras' sway (retail 0x0f3f30 to 0x0f42f8): a sum of up to sixteen rotating
   arms, each with an angle that turns at its own speed and a length. Stepping it turns every
   arm and adds the arms' ends together; the sway is the sum's first two components. Also
   here: the eased half sine ramp the cameras use for their moves. */

union Angle {
    float f;
    int i;
};

extern "C" {
Angle *WrapAngleSplitTurn(Angle *a);
float SinPolyHalfTurn(float a);
}

/* An angle wrapped into range. */
struct Rad {
    Angle a;
    Rad(float f)
    {
        a.f = f;
        WrapAngleSplitTurn(&a);
    }
};

struct Vec4 {
    float x, y, z, w;
};

/* The 3x4 matrix of the camera math library (src/system/Matrix34.cpp). */
struct Mat34 {
    float m[3][4];
    Mat34 &SetIdentity();
    Mat34 &RotatePlane(Angle a, int i, int j);
};

extern "C" void Vec3TransformBankE100(Vec4 *out, Mat34 *m, Vec4 *v);

/* One arm: its angle, its turning speed and its length. */
struct Arm {
    Angle a;
    float speed;
    float len;
};

struct CamSway {
    int n;
    Arm arm[16];
    float swayX;
    float swayY;

    void SetDefault();
    void SetArms(int count, const Arm *src);
    void Step(float t);
};

/* @implements 0x0f3f30 us _ZN7CamSway10SetDefaultEv
   WHAT IT DOES: Sets up the default sway: eight arms, all at angle zero, with fixed speeds
   and lengths. */
void CamSway::SetDefault()
{
    n = 8;
    arm[0].a = Rad(0.0f).a;
    arm[1].a = Rad(0.0f).a;
    arm[2].a = Rad(0.0f).a;
    arm[3].a = Rad(0.0f).a;
    arm[4].a = Rad(0.0f).a;
    arm[5].a = Rad(0.0f).a;
    arm[6].a = Rad(0.0f).a;
    arm[7].a = Rad(0.0f).a;
    arm[0].speed = 0.028762141f;
    arm[1].speed = 0.010546118f;
    arm[2].speed = -0.00479369f;
    arm[3].speed = 0.039308257f;
    arm[4].speed = -0.067111664f;
    arm[5].speed = 0.0071905353f;
    arm[6].speed = -0.017449033f;
    arm[7].speed = 0.0033555832f;
    arm[0].len = 8.0f;
    arm[1].len = 5.0f;
    arm[2].len = 3.0f;
    arm[3].len = 5.0f;
    arm[4].len = 4.0f;
    arm[5].len = 2.0f;
    arm[6].len = 1.5f;
    arm[7].len = 10.0f;
}

/* @implements 0x0f40bc us _ZN7CamSway7SetArmsEiPK3Arm
   WHAT IT DOES: Takes count arms from src (at most sixteen are copied). */
void CamSway::SetArms(int count, const Arm *src)
{
    n = count;
    for (int i = 0; i < count && i < 16; i++)
        arm[i] = src[i];
}

/* @implements 0x0f411c us _ZN7CamSway4StepEf
   WHAT IT DOES: Turns every arm by its speed times t and adds up the arms' ends (each arm's
   length rotated by its angle); keeps the sum's first two components as the sway. */
void CamSway::Step(float t)
{
    Vec4 v;
    Vec4 sum = {0, 0, 0, 1.0f};
    Mat34 m;
    Vec4 r;
    for (int i = 0; i < n; i++) {
        Arm *e = &arm[i];
        e->a.f = e->a.f + t * e->speed;
        WrapAngleSplitTurn(&e->a);
        m.SetIdentity();
        m.RotatePlane(Rad(e->a.f).a, 0, 1);
        v.x = e->len;
        v.y = 0;
        v.z = 0;
        v.w = 1.0f;
        Vec3TransformBankE100(&r, &m, &v);
        v = r;
        sum.x += v.x;
        sum.y += v.y;
        sum.z += v.z;
    }
    swayX = sum.x;
    swayY = sum.y;
}

/* @implements 0x0f4290 us HalfSineRamp
   WHAT IT DOES: The eased ramp of x over [0, 1]: half a sine wave from 0 to 1, x clamped to
   the ramp. The scaling by pi is made in place on the clamped value, which keeps it in the
   argument register (f12). */
extern "C" float HalfSineRamp(float x)
{
    float d = x - 0.5f;
    if (0.5f < d)
        d = 0.5f;
    if (d < -0.5f)
        d = -0.5f;
    d *= 3.1415927f;
    return SinPolyHalfTurn(d) * 0.5f + 0.5f;
}
