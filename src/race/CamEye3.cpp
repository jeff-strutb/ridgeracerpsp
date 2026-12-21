/* The third person (chase) camera, CamCtrl::CCamEye3 (retail 0x0c4bc4 to 0x0c5938): its
   parameter set up, the start values taken from the followed car, the start, step and stop
   methods, the per frame update and the inline destructors emitted with its vtable. */

extern "C" float sqrtf(float);

namespace CamCtrl {

struct CamParam {
    int v[6];
};

class CCamProto {
public:
    virtual ~CCamProto() {}
    virtual void Set(const CamParam *p);
    virtual void Reset();
    virtual void Start(int *arg) {}
    virtual void ApplyToView() {}
    virtual void Step() {}
    virtual void Stop() {}

    CamParam param;
};

struct Vec4 {
    float x, y, z, w;
    void Zero()
    {
        x = 0;
        w = 0;
        y = 0;
        z = 0;
    }
    float Length() { return sqrtf(x * x + y * y + z * z); }
    void Add(const Vec4 &b)
    {
        x += b.x;
        y += b.y;
        z += b.z;
    }
};

/* The point at a plus b. */
inline Vec4 Point(const Vec4 &a, const Vec4 &b)
{
    Vec4 r;
    r.x = a.x + b.x;
    r.y = a.y + b.y;
    r.z = a.z + b.z;
    r.w = 1.0f;
    return r;
}

/* An angle, passed by value in an integer register. */
union Angle {
    float f;
    int i;
};

}

extern "C" {
void WrapAngleSplitTurn(CamCtrl::Angle *);
float Atan2Poly(float, float);
float TanRational(float a);
void f_0a6fac(void *m);
void QuatToEulerDup(void *d, const void *q, int order);
float Vec3LengthInl(const CamCtrl::Vec4 *a);
void Rotate2D(CamCtrl::Angle a, float *x, float *y);
void Vec3TransformBankE100(CamCtrl::Vec4 *d, const void *m, const CamCtrl::Vec4 *v);
float SinPolyHalfTurn(float a);
void Vec3ScaleInl(CamCtrl::Vec4 *d, const CamCtrl::Vec4 *a, float s);
float FastAsinTable(float x);
void f_0a88ac(void *p);
int _Z13CollectPlanesP9PlaneListiff(void *hit, int area, float x, float z);
int PushOffPlanes(void *hit, CamCtrl::Vec4 *pos, CamCtrl::Vec4 *last, CamCtrl::Vec4 *out, float r);
void Vec3AddSelf(CamCtrl::Vec4 *d, const CamCtrl::Vec4 *b);
void Vec3ScaleSelf(CamCtrl::Vec4 *d, float s);
}

namespace CamCtrl {

/* An angle wrapped into range. */
struct Rad {
    Angle a;
    Rad() { a.f = 0; }
    Rad(float f)
    {
        a.f = f;
        WrapAngleSplitTurn(&a);
    }
    void Add(float f)
    {
        a.f += f;
        WrapAngleSplitTurn(&a);
    }
};

/* Rotation angles with a fourth (unused) word. */
struct Rot4 {
    Rad r[3];
    int w;
    Rot4(float x, float y, float z)
    {
        r[0] = Rad(x);
        r[1] = Rad(y);
        r[2] = Rad(z);
        w = 0;
    }
};
struct Ang4 {
    int v[4];
};

/* The chase camera's tuning block (CCamEye3::tune). */
struct E3Tune {
    char p0[20];
    float m20;
    char p24[12];
    float m36;
};

/* The followed car's body state (at 5792). */
struct E3Body {
    char p0[768];
    char m768[96];   /* orientation matrix */
    Vec4 m864;       /* velocity */
    char p880[156];
    short m1036;
    char p1038[98];
    float m1136;     /* roll */
    char p1140[776];
};

/* Rotation angles. */
struct Rot {
    Rad r[3];
    Rot(float x, float y, float z)
    {
        r[0] = Rad(x);
        r[1] = Rad(y);
        r[2] = Rad(z);
    }
};

/* The parameter block of a chase camera. */
struct Eye3Param {
    CamParam base;
    int m24;
    int m28;
    int tune;
};

/* The followed car as the camera reads it. */
struct E3Car {
    char p0[144];
    Vec4 pos;
    char p160[48];
    float m208[4];
    char p224[1904];
    struct Orient {
        float m0, m4, m8, m12, m16;
    } m2128;
    char p2148[64];
    int lapsDone;
    char p2216[264];
    float wheelHeight[4];
    char p2496[3296];
    E3Body body;
    float m7708;
    float m7712;
    char p7716[28];
    float m7744;
    float m7748;
    char p7752[288];
    float m8040;
    char p8044[1684];
    Vec4 cameraOffset;   /* the camera's offset from the car */
};

/* The view the camera drives. */
struct E3View {
    float x, y, z;
    char p12[468];
    float halfFov;   /* lens angle */
    char p484[4];
    float nearDistance;   /* far distance */
    char p492[4];
    float lensScale;   /* lens scale */
    char p500[72];
    int lapsDone;
    char p576[32];
    int angleX;
    float angleY;
    float angleZ;
    char p620[40];
    int cameraMode;
    int cameraCut;
    int lens;
    int firstPerson;
    char p676[12];
    float keptX, keptY, keptZ;
    char p700[4];
    float coursePos;
    float fov;
    char p712[32];
    float followDistance;
};

/* The car's motion state (made and destroyed elsewhere). */
struct CMotion {
    void f_0a737c(float a, float b, float c, float d);
    void Set(const E3Car::Orient &o) { f_0a737c(o.m0, o.m12, o.m4, o.m16); }
    float m0;
    float m4;
    int m8;
    float m12;
    char p16[96];
    int m112;
    char p116[508];
    ~CMotion() { f_0a6fac(this); }
};

/* Puts the eye and the point looked at on a view. */
inline void Look(E3View *v, const Vec4 &at, const Vec4 &eye)
{
    v->angleX = *(int *)&at.x;
    v->angleY = at.y;
    v->angleZ = at.z;
    v->x = eye.x;
    v->y = eye.y;
    v->z = eye.z;
}

class CCamEye3 : public CCamProto {
public:
    virtual ~CCamEye3() {}
    virtual void Set(const CamParam *p);
    virtual void Reset();
    virtual void Start(int *arg);
    virtual void ApplyToView();
    virtual void Step();
    virtual void Stop();
    void PlaceEyes();

    E3View *View() { return (E3View *)param.v[0]; }
    E3Car *Car() { return (E3Car *)param.v[2]; }
    Vec4 At() { return look; }

    int m28;
    CMotion motion;
    Vec4 ofs;        /* 656 */
    float dist;      /* 672 */
    float ang;       /* 676 */
    int m680;
    int m684;
    float eyePitch;
    int m692[3];
    Vec4 carPos;     /* 704 */
    float m720;
    float m724;
    float m728;
    float m732;
    int m736;
    float m740;
    float m744;
    float m748;
    float m752;
    float m756;
    Vec4 look;
    int m776[2];
    Vec4 eyePos;
    Vec4 push;
    int tune;
    int m820[3];
    Vec4 lastEye;
    char m848[64];
};

/* @implements 0x0c4bc4 us _ZN7CamCtrl8CCamEye33SetEPKNS_8CamParamE
   WHAT IT DOES: Takes the parameter block, keeps its extra word and sets up the camera. */
void CCamEye3::Set(const CamParam *p)
{
    CCamProto::Set(p);
    tune = ((const Eye3Param *)p)->tune;
    PlaceEyes();
}

/* @implements 0x0c4c04 us _ZN7CamCtrl8CCamEye35ResetEv
   WHAT IT DOES: Resets the base camera. */
void CCamEye3::Reset()
{
    CCamProto::Reset();
}

/* Clears the four words at v. */
static inline void ce301_Clear(float *v)
{
    v[0] = 0;
    v[1] = 0;
    v[2] = 0;
    v[3] = 0;
}

/* x held within lim either side of zero. */
static inline float ce301_Within(float x, float lim)
{
    if (x > lim)
        x = lim;
    else if (x < -lim)
        x = -lim;
    return x;
}

/* The road under the car (car +2128): the turned frame's up direction is at +64. */
struct ce301_Road {
    char p0[64];
    Vec4 up;
};

/* Puts the eye and the look angles on a view. */
static inline void ce301_Look(E3View *v, const Rot4 &at, const Vec4 &eye)
{
    v->angleX = at.r[0].a.i;
    v->angleY = at.r[1].a.f;
    v->angleZ = at.r[2].a.f;
    v->x = eye.x;
    v->y = eye.y;
    v->z = eye.z;
}

/* @draft 0x0c4c20 us _ZN7CamCtrl8CCamEye39PlaceEyesEv
   WHAT IT DOES: Sets the camera up behind the car: its offset from the car (raised by the
   car's two heights and pushed back), the eye at the car plus that offset, the offset's
   length and angle, the car's position, and the remaining state cleared, with a lens angle
   of a quarter turn.
   HOW: the push is cleared through a float pointer, x, y, z then w, so the offset is read again
   from memory for its length.
   WAITS: no
   entry: this; exit: the camera's state set from the car */
void CCamEye3::PlaceEyes()
{
    E3Car *c = Car();
    ofs = c->cameraOffset;
    ofs.y += c->m7708 + c->m7744;
    ofs.z += c->m7748;
    lastEye = eyePos = Point(c->pos, ofs);
    ce301_Clear(&push.x);
    dist = ofs.Length();
    ang = Atan2Poly(ofs.y, ofs.z);
    m756 = Atan2Poly(ofs.y, ofs.z);
    c = Car();
    m680 = 0;
    Vec4 *pp = &c->pos;
    carPos = *pp;
    eyePitch = 0;
    motion.Set(c->m2128);
    m740 = 1.0f;
    m752 = 0.78539819f;
    m720 = 0;
    m724 = 0;
    m728 = 0;
    m732 = 0;
    m744 = 0;
    m736 = 0;
    m748 = 0.78539819f;
}

/* @draft 0x0c4df4 us _ZN7CamCtrl8CCamEye34StepEv
   WHAT IT DOES: The per frame update. Takes the car's heading, eases the camera's sway terms
   toward the car's speed scaled values and its roll, raises the followed point to half way to
   the car's wheel height (eased by a sine), swings the pitch toward the car's slope (holding a
   direction once it starts to move), places the eye at the rotated offset behind the car kept
   300 above the ground, pushes it out of walls (else lets the push decay), and sets the angles
   the view looks along.
   HOW: the roll's step is held within one limit either side (retail negates it at run time and
   has no negative constant for it); the turn added to the heading starts as the cleared
   offset's x, read before the first clamp. The wheel loop keeps the last wheel only, as retail
   does.
   REMAINING DIFFERENCE: retail holds a float zero from entry through the angles' clearing loop
   to the first clamp; no source for it was found.
   WAITS: no
   entry: this; exit: look, eyePos, lastEye, push and the eased terms updated */
void CCamEye3::Step()
{
    Rot4 r(0, 0, 0);
    Vec4 d;
    Vec4 q;
    E3Car *c = Car();
    E3Body *b = &c->body;
    Ang4 e;
    QuatToEulerDup(&e, c->m208, 4);
    *(Ang4 *)&r = e;
    d.x = 0;
    d.y = 0;
    d.z = 0;
    d.w = 1.0f;
    m720 -= 0.008f;
    float turn = d.x;
    if (m720 < 0)
        m720 = 0;
    float k = Vec3LengthInl(&c->body.m864) - 1.944446f;
    if (k < 0)
        k = 0;
    else {
        k /= 11.11112f;
        if (k > 1.0f)
            k = 1.0f;
    }
    k -= m720;
    if (k < 0)
        k = 0;
    float sp = Car()->m8040 * k;
    m724 += (sp * -37.5f - m724) * 0.12f;
    m728 += (sp * -0.01308997f - m728) * 0.12f;
    m732 += (sp * -0.017453292f - m732) * 0.2f;
    turn += m728;
    turn += m732;
    float roll = b->m1136;
    if (roll > 1.5707964f)
        roll = 3.1415927f - roll;
    else if (roll < -1.5707964f)
        roll = -3.1415927f - roll;
    roll *= k;
    m744 = ce301_Within(roll - m744, 0.15707964f) + m744;
    turn += m744 * 0.25f;
    r.r[1].Add(turn);
    Rotate2D(r.r[1].a, &d.z, &d.x);

    float w;
    E3Car *c2 = Car();
    for (int i = 0; i < 4; i++)
        w = c2->wheelHeight[i];
    float lift = c2->m7708 * c2->m7712;
    w *= 0.25f;
    Vec4 up;
    up.x = 0;
    up.y = 1.0f;
    up.z = 0;
    up.w = 1.0f;
    Vec4 t;
    Vec3TransformBankE100(&t, b->m768, &up);
    up = t;
    Vec4 *pp = &Car()->pos;
    carPos = *pp;
    float h = (carPos.y + w) * 0.5f - carPos.y;
    if (h > 50.0f)
        h = 50.0f;
    else if (h < -50.0f)
        h = -50.0f;
    carPos.y += SinPolyHalfTurn(h / 50.0f * 3.1415927f * 0.5f) * 50.0f;
    Vec3ScaleInl(&t, &up, lift);
    carPos.Add(t);
    carPos.Add(d);

    if (b->m1036 >= 2)
        m680 = -1;
    else {
        q = ((const ce301_Road *)&Car()->m2128)->up;
        Rotate2D(Rad(-r.r[1].a.f).a, &q.z, &q.x);
        float a = Atan2Poly(q.z, q.y);
        float f;
        if (a > 0)
            f = 0.25f;
        else
            f = 1.25f;
        a *= f;
        float da = a - eyePitch;
        if (m680 == -1) {
            m680 = 1;
            m684 = da > 0;
        }
        if (da < m748 && da > -m752)
            m680 = 0;
        else if (da > 0) {
            if (m684 != 1)
                m680 = 0;
        } else if (m684 != 0)
            m680 = 0;
        if (da > 0) {
            if (da > m748)
                da = m748;
        } else if (da < -m752)
            da = -m752;
        eyePitch += da;
        m752 = 0.017453292f;
        m748 = 0.017453292f;
    }

    eyePos = ofs;
    Rotate2D(Rad(eyePitch).a, &eyePos.y, &eyePos.z);
    float y = eyePos.y;
    Rotate2D(r.r[1].a, &eyePos.z, &eyePos.x);
    eyePos.Add(carPos);
    float lim = motion.m12 + 300.0f;
    if (eyePos.y < lim) {
        float s = (lim - eyePos.y + y) / dist;
        if (!(s < 1.0f))
            s = 1.0f;
        eyePitch = -(FastAsinTable(s) - ang);
        eyePos = ofs;
        Rotate2D(Rad(eyePitch).a, &eyePos.y, &eyePos.z);
        Rotate2D(r.r[1].a, &eyePos.z, &eyePos.x);
        eyePos.Add(carPos);
    }
    motion.m0 = eyePos.x;
    motion.m4 = eyePos.z;
    f_0a88ac(&motion);
    eyePos.Add(push);
    _Z13CollectPlanesP9PlaneListiff(m848, motion.m112, eyePos.x, eyePos.z);
    if (PushOffPlanes(m848, &eyePos, &lastEye, &t, 5.0f)) {
        Vec3AddSelf(&eyePos, &t);
        Vec3AddSelf(&push, &t);
    } else
        Vec3ScaleSelf(&push, 0.95f);
    lastEye = eyePos;
    E3Tune *tn = (E3Tune *)tune;
    r.r[1].Add(tn->m20 * 1.5f * 9.5873e-05f);
    Rot4 &v = *(Rot4 *)&look;
    v = r;
    float pitch = eyePitch + -0.017453292f;
    if (!(pitch > -0.7853982f))
        pitch = -0.7853982f;
    pitch += tn->m36 * 0.0002684444f;
    v.r[0] = Rad(pitch);
    v.r[2] = Rad(0);
}

/* @implements 0x0c56f0 us _ZN7CamCtrl8CCamEye35StartEPi
   WHAT IT DOES: Starts the camera: marks its view, marks the previous camera's view and sets
   a far distance of 300. */
void CCamEye3::Start(int *arg)
{
    E3View *v = View();
    E3View **pp = (E3View **)&param.v[1];
    E3View *o = *pp;
    v->lens = 1;
    v->firstPerson = 1;
    v->cameraCut = 1;
    v->cameraMode = 1;
    if (o)
        o->cameraMode = -1;
    v->nearDistance = 300.0f;
}

/* @draft 0x0c5728 us _ZN7CamCtrl8CCamEye311ApplyToViewEv
   WHAT IT DOES: Puts the camera on its view: the eye and the point looked at, a 55 degree
   lens and its scale, the car's setting, speed and position, and the lens span.
   HOW: the angles looked along are a local set to zero and then copied over (retail's zero
   rotation and the copy share one stack slot, and the third angle's store is dead).
   REMAINING DIFFERENCE: 340 against 352 bytes when graded with the lens folded to one constant
   (retail loads two and multiplies); the lens is now halved at run time, changed after the one
   grade from what the listing shows, not graded again. The third and later angle loads are also
   ordered differently. */
void CCamEye3::ApplyToView()
{
    Vec4 eye;
    Rot4 at(0, 0, 0);
    at = *(Rot4 *)&look;
    eye = eyePos;
    E3View *v = View();
    Look(v, *(Vec4 *)&at, eye);
    float lens = 0.95993108f;
    v->halfFov = lens * 0.5f;
    v->lensScale = 1.0f / TanRational(v->halfFov);
    E3Car *c = Car();
    E3View *w = View();
    w->lapsDone = c->lapsDone;
    w->coursePos = c->m2128.m16;
    w->keptX = c->pos.x;
    w->keptY = c->pos.y;
    w->keptZ = c->pos.z;
    w->fov = w->halfFov + w->halfFov;
    w->followDistance = c->m2128.m16;
}

/* @implements 0x0c5888 us _ZN7CamCtrl8CCamEye34StopEv
   WHAT IT DOES: Stops the camera: nothing to do. */
void CCamEye3::Stop()
{
}

/* @implements 0x0c5890 us _ZN7CamCtrl8CCamEye3D1Ev
   WHAT IT DOES: Complete object destructor (inline, emitted with the vtable): frees the
   motion state and restores the base vtable. */
/* @implements 0x0c58e0 us _ZN7CamCtrl8CCamEye3D0Ev
   WHAT IT DOES: Deleting destructor: as above, then frees the object. */

}
