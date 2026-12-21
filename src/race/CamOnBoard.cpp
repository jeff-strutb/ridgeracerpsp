/* The on board replay camera, CamCtrl::CCamOnBoard (retail 0x0f42f8 to 0x0f4a68): a camera
   fixed to the followed car at one of ten mount points (a start up table of 32-byte points
   at g_onBoardMounts), swaying with the camera sway. Its out of line virtual methods and the
   inline destructors emitted with its vtable. */

/* The camera sway (src/race/CamSway.cpp). */
struct CamSway {
    void SetDefault();
    void Step(float t);
    char p0[196];
    float swayX;
    float swayY;
};

namespace CamCtrl {

struct OView;
struct OCar;
struct CamParam {
    OView *view;
    OView *prev;
    OCar *car;
    OCar **cars;
    int carCount;
    int kind;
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
    Vec4() {}
    Vec4(float a, float b, float c, float d)
    {
        x = a;
        y = b;
        z = c;
        w = d;
    }
};

/* An angle, passed by value in an integer register. */
union Angle {
    float f;
    int i;
};

/* A 3x4 matrix. */
struct M34 {
    float m[12];
};

/* A car as the camera reads it. */
struct OCar {
    char p0[144];
    float pos[4];    /* 144, the position */
    Vec4 velocity;        /* the velocity */
    char p176[32];
    float q[4];       /* 208, the orientation */
    char p224[1920];
    float courseDistance;
    char p2148[64];
    int lapsDone;        /* the car's setting */
};

/* A mount point (32 bytes): its place on the car, its turn, its lens and whether it sways. */
struct OPoint {
    float pos[3];
    float ang[3];
    float fov;
    short lens;
    short sways;
};

/* The view the camera drives. */
struct OView {
    Vec4 eye;
    char p16[464];
    float halfFov;   /* lens angle */
    char p484[4];
    float nearDistance;   /* far distance */
    char p492[4];
    float lensScale;   /* lens scale */
    char p500[72];
    int lapsDone;
    char p576[32];
    float angleX, angleY, angleZ;
    char p620[40];
    int cameraMode;
    int cameraCut;
    int lens;
    int firstPerson;
    char p676[12];
    Vec4 eyeKept;    /* the eye, kept */
    float coursePos;
    float fov;
    char p712[32];
    float followDistance;
};

typedef ::CamSway CamSway;

}

extern CamCtrl::OPoint g_onBoardMounts[10];
extern float g_onBoardMaxSwaySpeed;
extern float g_onBoardMinSwaySpeed;

extern "C" {
void SetLensSetting(int n, CamCtrl::OView *v);
float TanRational(float a);
void WrapAngleSplitTurn(CamCtrl::Angle *);
void QuatRotateVector(CamCtrl::Vec4 *o, void *q, CamCtrl::Vec4 *v);
CamCtrl::M34 *_ZN5Mat3411SetIdentityEv(CamCtrl::M34 *m);
CamCtrl::M34 *_ZN5Mat3411RotatePlaneE5Angleii(CamCtrl::M34 *m, CamCtrl::Angle a, int i, int j);
void QuatToMat34(CamCtrl::M34 *m, void *q);
void MulMat44Mat44Mat44ColRow3(CamCtrl::M34 *o, CamCtrl::M34 *a, CamCtrl::M34 *b);
void Mat34ToEulerDup(CamCtrl::Vec4 *o, CamCtrl::M34 *m, int n);
float Vec3LengthInl(const void *v);
}

/* The time scale, the degree, the sway speed and the sway unit. */
extern float g_camTimeScale;
extern float g_degToRad;
extern float g_onBoardSwaySpeed;
extern float g_onBoardSwayAmplitude;
/* Run time units per frame. */
extern float g_speedUnitFactor;

namespace CamCtrl {

/* An angle wrapped into range. */
struct Rad {
    Angle a;
    Rad(float f)
    {
        a.f = f;
        WrapAngleSplitTurn(&a);
    }
};

/* The orientation as a matrix. */
inline M34 FromQuat(float *q)
{
    M34 m;
    QuatToMat34(&m, q);
    return m;
}

/* The product of two matrices. */
inline M34 Mul(const M34 &a, const M34 &b)
{
    M34 r;
    MulMat44Mat44Mat44ColRow3(&r, (M34 *)&a, (M34 *)&b);
    return r;
}

}

namespace CamCtrl {

class CCamOnBoard : public CCamProto {
public:
    virtual ~CCamOnBoard() {}
    virtual void Set(const CamParam *p);
    virtual void Reset();
    virtual void Start(int *arg);
    virtual void ApplyToView();
    virtual void Stop();

    OView *View() { return param.view; }
    OCar *Car() { return param.car; }

    int m28;
    Vec4 startPos;   /* the car's position when the camera started */
    int m48;
    OPoint *cur;
    CamSway sway;
    float peakSway;   /* the strongest sway reached since the start */
};

/* @implements 0x0f42f8 us _ZN7CamCtrl11CCamOnBoard3SetEPKNS_8CamParamE
   WHAT IT DOES: Takes the parameter block (as the base camera). */
void CCamOnBoard::Set(const CamParam *p)
{
    CCamProto::Set(p);
}

/* @implements 0x0f4314 us _ZN7CamCtrl11CCamOnBoard5ResetEv
   WHAT IT DOES: Resets the base camera. */
void CCamOnBoard::Reset()
{
    CCamProto::Reset();
}

/* @implements 0x0f4330 us _ZN7CamCtrl11CCamOnBoard5StartEPi
   WHAT IT DOES: Starts the camera at mount point *arg: resets the sway, puts the point's lens
   on the view (lens setting 3), notes the car's position, sets the point's lens angle (and
   its scale) and a far distance of 300, numbers the view's setting after the point, clears
   the peak sway and marks the previous camera's view.
   The camera parameter block holds typed pointers (view, previous view, car): the load of the
   previous view then does not alias the int store at +660, so it is not ordered after it. */
void CCamOnBoard::Start(int *arg)
{
    cur = &g_onBoardMounts[*arg];
    sway.SetDefault();
    OView *v = View();
    v->firstPerson = 1;
    v->lens = cur->lens;
    SetLensSetting(3, v);
    Vec4 *pp = (Vec4 *)param.car->pos;
    OPoint *e = cur;
    OView *w = View();
    startPos = *pp;
    w->halfFov = e->fov * 0.5f;
    w->lensScale = 1.0f / TanRational(w->halfFov);
    OView *t = View();
    t->cameraCut = 1;
    t->nearDistance = 300.0f;
    OView *o = param.prev;
    t->cameraMode = ((*arg + 1) << 16) | 3;
    peakSway = 0;
    if (o)
        o->cameraMode = -1;
}

/* @draft 0x0f4444 us _ZN7CamCtrl11CCamOnBoard11ApplyToViewEv
   WHAT IT DOES: Puts the camera on its view each frame: the eye is the mount point turned
   with the car's orientation and added to the car's position; the view is turned by the
   point's angles (plus, for a swaying point, the sway scaled by the car's speed between the
   two tuning speeds, never easing off once reached) and then by the car's orientation. It
   notes the eye, sets the lens setting, the look angles, the car's setting, the eye (and its
   kept copy), the car's distance and twice the lens angle.
   Remaining difference (35 of 222 words): the car position is a float array (pos): with named Vec4
   fields the car loads hoist (nonoverlapping_component_refs_p frees them) where retail adds the
   position to the eye one component at a time through the stack; with the array that part and the
   mount point's x, y, z load order match retail (52 -> 35 words). What is left: the three reloads of
   cur use v0 here and v1 in retail, and the view stores at the end are scheduled differently. */
void CCamOnBoard::ApplyToView()
{
    float b = 0.0f;
    float a = b;
    OPoint *e = cur;
    Vec4 eye(e->pos[0], e->pos[1], e->pos[2], 1.0f);
    Vec4 t;
    QuatRotateVector(&t, Car()->q, &eye);
    eye = t;
    OCar *c = Car();
    eye.x += c->pos[0];
    eye.y += c->pos[1];
    eye.z += c->pos[2];
    if (cur->sways != 0) {
        a = Vec3LengthInl(&c->velocity) - g_onBoardMinSwaySpeed;
        if (a < 0.0f) {
            a = 0.0f;
        } else {
            a = a / (g_onBoardMaxSwaySpeed - g_onBoardMinSwaySpeed);
            if (1.0f < a)
                a = 1.0f;
            if (peakSway < a)
                peakSway = a;
        }
        sway.Step(a * g_onBoardSwaySpeed * g_camTimeScale * 60.0f);
        float k = (a + 0.01f) * 3.14159274f * g_onBoardSwayAmplitude;
        a = k * 1.2f * sway.swayX;
        b = k * 0.6f * sway.swayY;
    }
    M34 m;
    _ZN5Mat3411SetIdentityEv(&m);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(cur->ang[2]).a, 0, 1);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(a + cur->ang[0]).a, 1, 2);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(b + cur->ang[1]).a, 2, 0);
    m = Mul(FromQuat(Car()->q), m);
    OView *v = View();
    v->firstPerson = 1;
    v->lens = cur->lens;
    startPos = eye;
    Vec4 out;
    Mat34ToEulerDup(&out, &m, 4);
    v->angleX = out.x;
    v->angleY = out.y;
    v->angleZ = out.z;
    OView *w = View();
    OCar *d = Car();
    w->lapsDone = d->lapsDone;
    w->eye.x = eye.x;
    w->eye.y = eye.y;
    w->eye.z = eye.z;
    w->eyeKept = w->eye;
    w->coursePos = d->courseDistance;
    w->fov = w->halfFov + w->halfFov;
    w->followDistance = d->courseDistance;
}

/* @implements 0x0f47bc us _ZN7CamCtrl11CCamOnBoard4StopEv
   WHAT IT DOES: Stops the camera: nothing to do. */
void CCamOnBoard::Stop()
{
}

}

/* The speeds over which the swaying mounts reach full sway, in run time units. */
float g_onBoardMaxSwaySpeed = g_speedUnitFactor * 350.0f;
float g_onBoardMinSwaySpeed = g_speedUnitFactor * 150.0f;

/* The ten mount points: in front, behind, the four sides at three heights and two far
   above, all with a 38 degree lens. */
CamCtrl::OPoint g_onBoardMounts[10] = {
    {{0.0f, 600.0f, -500.0f}, {g_degToRad * 0.0f, g_degToRad * 0.0f, g_degToRad * 0.0f}, g_degToRad * 38.0f, 0, 1},
    {{0.0f, 600.0f, 500.0f}, {g_degToRad * 0.0f, g_degToRad * 180.0f, g_degToRad * 0.0f}, g_degToRad * 38.0f, 0, 1},
    {{800.0f, 300.0f, 0.0f}, {g_degToRad * 0.0f, g_degToRad * -90.0f, g_degToRad * 0.0f}, g_degToRad * 38.0f, 0, 1},
    {{-800.0f, 300.0f, 0.0f}, {g_degToRad * 0.0f, g_degToRad * 90.0f, g_degToRad * 0.0f}, g_degToRad * 38.0f, 0, 1},
    {{800.0f, 1000.0f, 0.0f}, {g_degToRad * 0.0f, g_degToRad * -90.0f, g_degToRad * 0.0f}, g_degToRad * 38.0f, 0, 1},
    {{-800.0f, 1000.0f, 0.0f}, {g_degToRad * 0.0f, g_degToRad * 90.0f, g_degToRad * 0.0f}, g_degToRad * 38.0f, 0, 1},
    {{800.0f, 2000.0f, 0.0f}, {g_degToRad * 0.0f, g_degToRad * -90.0f, g_degToRad * 0.0f}, g_degToRad * 38.0f, 0, 1},
    {{-800.0f, 2000.0f, 0.0f}, {g_degToRad * 0.0f, g_degToRad * 90.0f, g_degToRad * 0.0f}, g_degToRad * 38.0f, 0, 1},
    {{800.0f, 5000.0f, 0.0f}, {g_degToRad * 0.0f, g_degToRad * -90.0f, g_degToRad * 0.0f}, g_degToRad * 38.0f, 0, 1},
    {{-800.0f, 5000.0f, 0.0f}, {g_degToRad * 0.0f, g_degToRad * 90.0f, g_degToRad * 0.0f}, g_degToRad * 38.0f, 0, 1},
};

/* @draft 0x0f47c4 us __static_initialization_and_destruction_0
   WHAT IT DOES: Converts the sway speeds and builds the mount point table at start up.
   Remaining difference: same size and stores; the constant loads and stores are scheduled
   in another order.
   2026-11-16 (sched1/lreg): same insns; retail loads g_degToRad (f7) before the reload of the
   table's first 0.0 (f6), here sched1 issues the table store + reload (insns 79, 91) first so
   the two FP regs swap and every later product renames. No source change implied by the
   dump (the reload is CSE's memory equivalent of 0.0 in both); not changed. */
/* @implements 0x0f4a10 us _GLOBAL__I
   WHAT IT DOES: Runs the above. */

namespace CamCtrl {

/* @implements 0x0f4a30 us _ZN7CamCtrl11CCamOnBoardD1Ev
   WHAT IT DOES: Complete object destructor (inline, emitted with the vtable): restores the
   base vtable. */
/* @implements 0x0f4a40 us _ZN7CamCtrl11CCamOnBoardD0Ev
   WHAT IT DOES: Deleting destructor: restores the base vtable and frees the object. */

}
