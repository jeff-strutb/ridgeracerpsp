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
    void Set(float ax, float ay, float az)
    {
        x = ax;
        y = ay;
        z = az;
        w = 1.0f;
    }
    float Length() { return sqrtf(x * x + y * y + z * z); }
    /* Moves the point by bx, by, bz: each sum is stored before the next is read. */
    void Add(const float &bx, const float &by, const float &bz)
    {
        float *to = &x;
        to[0] += bx;
        to[1] += by;
        to[2] += bz;
    }
    void Add(const Vec4 &b)
    {
        float *to = &x;
        to[0] += b.x;
        to[1] += b.y;
        to[2] += b.z;
    }
};

/* A position as the car keeps it (a type of its own). */
struct E3Pos {
    float x, y, z, w;
};

/* The point x, y, z. */
inline Vec4 Point(float x, float y, float z)
{
    Vec4 r;
    r.x = x;
    r.y = y;
    r.z = z;
    r.w = 1.0f;
    return r;
}

/* An angle, passed by value in an integer register. */
union Angle {
    float f;
    long i;
};

}

extern "C" {
CamCtrl::Angle *WrapAngleSplitTurn(CamCtrl::Angle *);
float Atan2Poly(float, float);
float TanRational(float a);
void CarPhysDestruct(void *m);
void QuatToEulerDup(void *d, const void *q, int order);
float Vec3LengthInl(const CamCtrl::Vec4 *a);
void Rotate2D(CamCtrl::Angle a, float *x, float *y);
void Vec3TransformBankE100(CamCtrl::Vec4 *d, const void *m, const CamCtrl::Vec4 *v);
float SinPolyHalfTurn(float a);
void Vec3ScaleInl(CamCtrl::Vec4 *d, const CamCtrl::Vec4 *a, float s);
float FastAsinTable(float x);
void StepBodyOnly(void *p);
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

/* The order of the axes angles are taken about. */
enum AxisOrder { AxisOrderNone };

/* Rotation angles with their axis order. */
struct Rot4 {
    Rad r[3];
    AxisOrder order;
    Angle X() const { return r[0].a; }
    Angle Y() const { return r[1].a; }
    Angle Z() const { return r[2].a; }
    Rot4(float x, float y, float z)
    {
        r[0] = Rad(x);
        r[1] = Rad(y);
        r[2] = Rad(z);
        order = AxisOrderNone;
    }
};
struct Ang4 {
    float v[4];
};

/* An angle that is zero until it is set. The zero goes through Put's parameter, so it is one
   value for the loop over an array of them and for a later comparison with 0. */
struct ce301_Angle {
    Angle a;
    ce301_Angle() { Put(0.0f); }
    void Put(float x) { a.f = x; }
};

/* The same rotation, its three angles made of these. */
struct ce301_Turn {
    ce301_Angle r[3];
    AxisOrder order;
    ce301_Turn()
    {
        r[0].a = Rad(0).a;
        r[1].a = Rad(0).a;
        r[2].a = Rad(0).a;
        order = AxisOrderNone;
    }
};

/* The chase camera's tuning block (CCamEye3::tune). */
struct E3Tune {
    char p0[20];
    float hitPos;
    char p24[12];
    float landPos;
};

/* The followed car's body state (at 5792). */
struct E3Body {
    char p0[768];
    char bodyMat[96];   /* orientation matrix */
    Vec4 groundVel;       /* velocity */
    char p880[156];
    short jumpState;
    char p1038[98];
    float slipAngle;     /* slip angle */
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
    int unread24;
    int unread28;
    int tune;
};

/* The followed car as the camera reads it. */
struct E3Car {
    char p0[144];
    E3Pos pos;
    char p160[48];
    float rot[4];
    char p224[1904];
    struct Orient {
        float posX, posZ, heading, courseHeight, courseDistance;
    } course;
    char p2148[64];
    int lapsDone;
    char p2216[264];
    float wheelHeight[4];
    char p2496[3296];
    E3Body body;
    float bodyHeight;
    float centreHeight;
    char p7716[28];
    float chaseEyeRaise;
    float chaseEyeBack;
    char p7752[288];
    float steerUsed;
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
    float angleX;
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
    void CarPhysSetPoint(float a, float b, float c, float d);
    void Set(const E3Car::Orient &o) { CarPhysSetPoint(o.posX, o.courseHeight, o.posZ, o.courseDistance); }
    float posX;
    float posZ;
    int heading;
    float posY;
    char p16[96];
    int section;
    char p116[508];
    ~CMotion() { CarPhysDestruct(this); }
};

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

    int unread28;
    CMotion motion;
    Vec4 ofs;        /* 656 */
    float dist;      /* 672 */
    float ang;       /* 676 */
    int pitchState;
    int pitchRising;
    float eyePitch;
    int p692[3];
    Vec4 carPos;     /* 704 */
    float swayCut;
    float sideSway;
    float turnSway;
    float turnSwayFast;
    int clearedAtStart736;
    float setAtStart740;
    float slipSway;
    float maxPitchRise;
    float maxPitchFall;
    float offsetAngle;
    Rot4 look;       /* the angles looked along */
    int p776[2];
    Vec4 eyePos;
    Vec4 push;
    int tune;
    int p820[3];
    Vec4 lastEye;
    char planes[64];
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

/* The road under the car (car +2128): the turned frame's up direction is at +64. */
struct ce301_Road {
    char p0[64];
    Vec4 up;
};

/* Puts the eye and the look angles on a view. */
static inline void ce301_Look(E3View *v, const Rot4 &at, const Vec4 &eye)
{
    v->angleX = at.X().f;
    v->angleY = at.Y().f;
    v->angleZ = at.Z().f;
    v->x = eye.x;
    v->y = eye.y;
    v->z = eye.z;
}

/* @implements 0x0c4c20 us _ZN7CamCtrl8CCamEye39PlaceEyesEv
   WHAT IT DOES: Sets the camera up behind the car: its offset from the car (raised by the
   car's two heights and pushed back), the eye at the car plus that offset, the offset's
   length and angle, the car's position, and the remaining state cleared, with a lens angle
   of a quarter turn.
   HOW: the push is cleared through a float pointer, x, y, z then w, so the offset is read again
   from memory for its length; the eye's three sums are made before any is stored. The car is
   taken again in a variable of its own after the calls.
   WAITS: no
   entry: this; exit: the camera's state set from the car */
void CCamEye3::PlaceEyes()
{
    E3Car *c = Car();
    float height = c->bodyHeight;
    ofs = c->cameraOffset;
    ofs.y += height + c->chaseEyeRaise;
    ofs.z += c->chaseEyeBack;
    const E3Pos &from = c->pos;
    lastEye = eyePos = Point(from.x + ofs.x, from.y + ofs.y, from.z + ofs.z);
    ce301_Clear(&push.x);
    dist = ofs.Length();
    ang = Atan2Poly(ofs.y, ofs.z);
    offsetAngle = Atan2Poly(ofs.y, ofs.z);
    E3Car *now = Car();
    pitchState = 0;
    Vec4 *pp = (Vec4 *)&now->pos;
    carPos = *pp;
    eyePitch = 0;
    motion.Set(now->course);
    setAtStart740 = 1.0f;
    swayCut = 0;
    sideSway = 0;
    turnSway = 0;
    turnSwayFast = 0;
    slipSway = 0;
    clearedAtStart736 = 0;
    maxPitchRise = 0.78539819f;
    maxPitchFall = 0.78539819f;
}

/* The vector a times s, put in out. */
static inline const Vec4 &ce301_Scaled(Vec4 *out, const Vec4 *a, float s)
{
    Vec3ScaleInl(out, a, s);
    return *out;
}

/* @implements 0x0c4df4 us _ZN7CamCtrl8CCamEye34StepEv
   WHAT IT DOES: The per frame update. Takes the car's heading, eases the camera's sway terms
   toward the car's speed scaled values and its slip angle, raises the followed point to half way to
   the car's wheel height (eased by a sine), swings the pitch toward the car's slope (holding a
   direction once it starts to move), places the eye at the rotated offset behind the car kept
   300 above the ground, pushes it out of walls (else lets the push decay), and sets the angles
   the view looks along.
   HOW: the slip angle's step is held within one limit either side (retail negates it at run time and
   has no negative constant for it); the turn added to the heading starts as the cleared
   offset's x, read before the first clamp. The wheel loop keeps the last wheel only, as retail
   does. The car's scaled speed is read into the variable the wanted angles use later: that
   keeps the slip angle out of the eased terms' registers (f4). The up vector is set by a member, so
   its address is formed first.
   WAITS: no
   entry: this; exit: look, eyePos, lastEye, push and the eased terms updated */
void CCamEye3::Step()
{
    float low;
    float step, want;
    ce301_Turn r;
    Vec4 d;
    Vec4 q;
    E3Car *c = Car();
    E3Body *b = &c->body;
    Ang4 e;
    QuatToEulerDup(&e, c->rot, 4);
    r = *(ce301_Turn *)&e;
    d.x = 0;
    d.y = 0;
    d.z = 0;
    d.w = 1.0f;
    swayCut -= 0.008f;
    float turn = d.x;
    if (swayCut < 0.0f)
        swayCut = 0;
    float k = Vec3LengthInl(&c->body.groundVel) - 1.944446f;
    if (k < 0)
        k = 0;
    else {
        k /= 11.11112f;
        if (k > 1.0f)
            k = 1.0f;
    }
    k -= swayCut;
    if (k < 0)
        k = 0;

    /* The sway terms ease toward shares of the speed scaled value. */
    want = Car()->steerUsed;
    float sway = want * k;
    step = sway * -37.5f;
    step -= sideSway;
    step *= 0.12f;
    sideSway += step;
    step = sway * -0.01308997f;
    step -= turnSway;
    step *= 0.12f;
    turnSway += step;
    turn += turnSway;
    step = sway * -0.017453292f;
    step -= turnSwayFast;
    step *= 0.2f;
    turnSwayFast += step;
    turn += turnSwayFast;

    want = b->slipAngle;
    if (want > 1.5707964f)
        want = 3.1415927f - want;
    else if (want < -1.5707964f)
        want = -3.1415927f - want;
    want *= k;
    step = want - slipSway;
    float most = 0.15707964f;
    if (!(step > most)) {
        if (step < -most)
            step = -most;
    } else
        step = most;
    want = step + slipSway;
    slipSway = want;
    turn += want * 0.25f;
    r.r[1].a.f += turn;
    WrapAngleSplitTurn(&r.r[1].a);
    Rotate2D(r.r[1].a, &d.z, &d.x);

    E3Car *c2 = Car();
    for (int i = 0; i < 4; i++)
        low = c2->wheelHeight[i];
    float lift = c2->bodyHeight * c2->centreHeight;
    low *= 0.25f;
    Vec4 up;
    up.Set(0, 1.0f, 0);
    Vec4 t;
    Vec3TransformBankE100(&t, b->bodyMat, &up);
    up = t;
    Vec4 *pp = (Vec4 *)&Car()->pos;
    carPos = *pp;
    step = (carPos.y + low) * 0.5f - carPos.y;
    if (step > 50.0f)
        step = 50.0f;
    else if (step < -50.0f)
        step = -50.0f;
    carPos.y += SinPolyHalfTurn(step / 50.0f * 3.1415927f * 0.5f) * 50.0f;
    carPos.Add(ce301_Scaled(&t, &up, lift));
    carPos.Add(d.x, d.y, d.z);

    if (b->jumpState >= 2)
        pitchState = -1;
    else {
        const ce301_Road *road = (const ce301_Road *)&Car()->course;
        q = road->up;
        Rotate2D(Rad(-r.r[1].a.f).a, &q.z, &q.x);
        want = Atan2Poly(q.z, q.y);
        float f;
        if (want > 0)
            f = 0.25f;
        else
            f = 1.25f;
        want *= f;
        step = want - eyePitch;
        if (pitchState == -1) {
            pitchState = 1;
            pitchRising = step > 0;
        }
        float rise = maxPitchRise;
        float fall = maxPitchFall;
        if (step < rise && step > -fall)
            pitchState = 0;
        else {
            int way = pitchRising;
            if (step > 0) {
                if (way != 1)
                    pitchState = 0;
            } else if (way != 0)
                pitchState = 0;
        }
        if (step > 0) {
            if (step > rise)
                step = rise;
        } else if (step < -fall)
            step = -fall;
        eyePitch += step;
        maxPitchRise = 0.017453292f;
        maxPitchFall = 0.017453292f;
    }

    eyePos = ofs;
    Rotate2D(Rad(eyePitch).a, &eyePos.y, &eyePos.z);
    float y = eyePos.y;
    Rotate2D(r.r[1].a, &eyePos.z, &eyePos.x);
    eyePos.Add(carPos.x, carPos.y, carPos.z);
    float lim = motion.posY + 300.0f;
    want = eyePos.y;
    if (want < lim) {
        step = lim - want;
        step += y;
        step /= dist;
        if (!(step < 1.0f))
            step = 1.0f;
        step = FastAsinTable(step) - ang;
        eyePitch = -step;
        eyePos = ofs;
        Rotate2D(Rad(eyePitch).a, &eyePos.y, &eyePos.z);
        Rotate2D(r.r[1].a, &eyePos.z, &eyePos.x);
        eyePos.Add(carPos.x, carPos.y, carPos.z);
    }
    motion.posX = eyePos.x;
    motion.posZ = eyePos.z;
    StepBodyOnly(&motion);
    eyePos.Add(push.x, push.y, push.z);
    _Z13CollectPlanesP9PlaneListiff(planes, motion.section, eyePos.x, eyePos.z);
    if (PushOffPlanes(planes, &eyePos, &lastEye, &t, 5.0f)) {
        Vec3AddSelf(&eyePos, &t);
        Vec3AddSelf(&push, &t);
    } else
        Vec3ScaleSelf(&push, 0.95f);
    lastEye = eyePos;
    r.r[1].a.f += ((E3Tune *)tune)->hitPos * 1.5f * 9.5873e-05f;
    WrapAngleSplitTurn(&r.r[1].a);
    look = *(Rot4 *)&r;
    step = eyePitch + -0.017453292f;
    want = -0.7853982f;
    if (!(step > want))
        step = want;
    step += ((E3Tune *)tune)->landPos * 0.0002684444f;
    look.r[0] = Rad(step);
    look.r[2] = Rad(0);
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
   rotation and the copy share one stack slot, and the third angle's store is dead). All three angles
   are handed over as values of the angle type: that alone gives retail's integer store of the first
   one and float copies of the other two, with plain floats in the view.
   REMAINING DIFFERENCE: 5 words: t0 and t1 are swapped between the first and the last word of the
   angles' copy. local-alloc ranks the last word (2 references over 11 instructions) just above the
   first (3 over 17). One more instruction between the last word's load and its store, leaving no code,
   would level them, and the first, born first, would win; a store one place later would do too.
   TRIED, same 5 words: the pose as a struct, or filled by a member through pointers or references,
   turn and eye put by separate helpers, lens as locals or inline, the lens product written out twice,
   the zero rotation's fields set in other ways, the view read before the copies.
   TRIED, further off: the first angle copied as an angle (32), 1.0f in a local (15), lens set first
   (16), the lens or its half declared at the top (16 to 27), eye copied first (17); longer: brace initialised eye or angles, getters by value or reference, setters.
   The angles copied one by one in the function (20 to 33); their order copied once more gives t0 and
   t1 as in retail but moves a1, a2, a3 and three stores (8).
   A record filled with braces has such an instruction (a CLOBBER, dropped by reload), but eye has the
   first stack slot, so it is declared ahead of the zero rotation and filled after it, and the angles
   have a constructor. The angles or the whole pose in a braced record: a slot more (384, 404 bytes).
   A memberwise operator= of the angles gives the registers but is one instruction too long and
   breaks 0x0c4df4.
   A one-float angle class: retail copies the zero angles as integers, the class as floats (356 bytes).
   A braced position or angle triple in the view helper: its stores stay, as a call follows (368 to 396
   bytes); a pose in braces after the zero rotation's scope (404, 412).
   An angle made from the float of another one (b.f = a.f), for the first or for all three, in a helper or
   in locals, or a second copy of the rotation: 344, 356 or 360 bytes.
   The zero rotation need not be the variable copied to: in a scope of its own its stack slot is taken
   again by a later local of the same type, so `const Rot4 at = look; const Vec4 eye = eyePos;` after
   that scope gives the same 5 words, and eye need not be declared first. A local of another type gets a
   slot of its own. Braced angles or a braced eye after such a scope: 364 to 384 bytes, since the braces
   are filled in a temporary and copied, also from values already in locals.
   From the index of vanishing instructions: a record's CLOBBER always comes from braces, which the slots
   rule out here. An inline helper declared int that falls off its end leaves none (looked for in the dumps):
   on the view helper the same 5 words, one that copies the angles or the pose 356 or 360 bytes.
   The first angle put back into look, ahead of the copy or after it (as 0x02e704 does with a mark): the
   store stays, since combine drops it only when the value has no other use: 356 bytes. The three angles
   put back into the copy: the same 5 words. The lens halved in its own variable: 13.
   The angles and their order copied by two statements in an operator= or a member: 356 bytes.
   sched1 stores the angles' order word ahead of the eye's w only because it comes first in the source:
   the two are level in everything else. */
void CCamEye3::ApplyToView()
{
    Vec4 eye;
    Rot4 at(0, 0, 0);
    at = look;
    eye = eyePos;
    E3View *v = View();
    ce301_Look(v, at, eye);
    float lens = 0.95993108f;
    v->halfFov = lens * 0.5f;
    v->lensScale = 1.0f / TanRational(v->halfFov);
    E3Car *c = Car();
    E3View *w = View();
    w->lapsDone = c->lapsDone;
    w->coursePos = c->course.courseDistance;
    w->keptX = c->pos.x;
    w->keptY = c->pos.y;
    w->keptZ = c->pos.z;
    w->fov = w->halfFov + w->halfFov;
    w->followDistance = c->course.courseDistance;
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
