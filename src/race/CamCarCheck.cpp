/* The car check replay camera, CamCtrl::CCamCarCheck (retail 0x0f2f5c to 0x0f35c0): a camera
   for looking the car over (lens setting 7, a 48 degree lens). Its out of line virtual
   methods and the inline destructors emitted with its vtable. */

/* Degrees to radians, and pi. */
extern float g_degToRad;
extern float g_pi;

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
    Vec4() {}
    Vec4(float a, float b, float c, float d)
    {
        x = a;
        y = b;
        z = c;
        w = d;
    }
};

/* A position as the car and the view keep it. */
struct CPos {
    float x, y, z, w;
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

/* The followed car as the camera reads it. */
struct CCar {
    char p0[144];
    CPos pos;
    char p160[48];
    float q[4];       /* 208, the orientation */
    char p224[1920];
    float courseDistance;
    char p2148[64];
    int lapsDone;
};

/* The view the camera drives. */
struct CView {
    CPos eye;
    char p16[464];
    float halfFov;   /* lens angle */
    char p484[12];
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
    CPos eyeKept;
    float coursePos;
    float fov;
    char p712[32];
    float followDistance;
};

/* The pad: held buttons and the pressure of the analog keys. */
struct CPad {
    char p0[16];
    int repeat;       /* the inputs newly pressed or repeating (cross 0x1000) */
    unsigned short level[24];   /* the pressure of each input; 16 and 17 are the stick's up and down */
};

}

extern CamCtrl::CPad g_pad;

extern "C" {
void SetLensSetting(int n, CamCtrl::CView *v);
float TanRational(float a);
CamCtrl::Angle *WrapAngleSplitTurn(CamCtrl::Angle *);
void Rotate2D(CamCtrl::Angle a, float *x, float *y);
CamCtrl::Vec4 QuatRotateVector(void *m, CamCtrl::Vec4 *v);
CamCtrl::M34 *_ZN5Mat3411SetIdentityEv(CamCtrl::M34 *m);
float Atan2Poly(float y, float x);
CamCtrl::M34 *_ZN5Mat3411RotatePlaneE5Angleii(CamCtrl::M34 *m, CamCtrl::Angle a, int i, int j);
void Mat34ToEulerDup(CamCtrl::Vec4 *o, CamCtrl::M34 *m, int n);
}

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

class CCamCarCheck : public CCamProto {
public:
    virtual ~CCamCarCheck() {}
    virtual void Set(const CamParam *p);
    virtual void Reset();
    virtual void Start(int *arg);
    virtual void ApplyToView();
    virtual void Stop();

    CView *View() { return (CView *)param.v[0]; }
    CCar *Car() { return (CCar *)param.v[2]; }

    float dist;    /* 28 */
    float yaw;     /* 32 */
    float pitch;   /* 36 */
    float lens;    /* 40, in radians */
    int spin;      /* 44, turning on its own */
    float spinRate; /* 48 */
};

/* @implements 0x0f2f5c us _ZN7CamCtrl12CCamCarCheck3SetEPKNS_8CamParamE
   WHAT IT DOES: Takes the parameter block (as the base camera). */
void CCamCarCheck::Set(const CamParam *p)
{
    CCamProto::Set(p);
}

/* @implements 0x0f2f78 us _ZN7CamCtrl12CCamCarCheck5ResetEv
   WHAT IT DOES: Resets the base camera. */
void CCamCarCheck::Reset()
{
    CCamProto::Reset();
}

/* @implements 0x0f2f94 us _ZN7CamCtrl12CCamCarCheck5StartEPi
   WHAT IT DOES: Starts the camera: marks the view, puts lens setting 7 on it with a 48 degree
   lens angle (and its scale), and marks the previous camera's view. */
void CCamCarCheck::Start(int *arg)
{
    CView *v = View();
    v->lens = 1;
    SetLensSetting(7, v);
    CView *w = View();
    w->halfFov = g_degToRad * 48.0f * 0.5f;
    w->lensScale = 1.0f / TanRational(w->halfFov);
    CView *o = (CView *)param.v[1];
    CView *t = View();
    t->cameraCut = 1;
    t->cameraMode = 7;
    if (o)
        o->cameraMode = -1;
}

/* @implements 0x0f3034 us _ZN7CamCtrl12CCamCarCheck11ApplyToViewEv
   WHAT IT DOES: Steps the camera from the pad: one button toggles turning on its own, and
   pairs of analog keys (beyond a dead zone of 80) change the lens, the distance, the turn
   rate, the yaw and the pitch. The yaw wraps within two turns, the pitch stays between 0
   and just under a quarter turn and the lens between 1 and 75 degrees. The eye is put at
   the distance behind the car, turned by pitch and yaw and by the car's orientation, and
   looks at the car; the lens, its scale and the car's setting, speed and the eye are
   copied to the view. */
void CCamCarCheck::ApplyToView()
{
    CPad *held = &g_pad;
    if (held->repeat & 0x1000) {
        if (spin)
            spin = 0;
        else
            spin = 1;
    }
    CPad *pad = &g_pad;
    int dy = pad->level[17] - pad->level[16];
    int dp = pad->level[18] - pad->level[19];
    int dr = pad->level[4] - pad->level[6];
    int dd = pad->level[22] - pad->level[23];
    int dl = pad->level[21] - pad->level[20];
    if (dl > 80)
        lens += (float)(dl - 80) * 1e-5f;
    else if (dl < -80)
        lens += (float)(dl + 80) * 1e-5f;
    if (dd > 80) {
        dd -= 80;
        dist += (float)dd;
    } else if (dd < -80) {
        dd += 80;
        dist += (float)dd;
    }
    if (dr > 80)
        spinRate += (float)(dr - 80) * 1e-6f;
    else if (dr < -80)
        spinRate += (float)(dr + 80) * 1e-6f;
    if (dy > 80) {
        dy -= 80;
        yaw += g_pi * 0.005f * 0.01f * (float)dy;
    } else if (dy < -80) {
        dy += 80;
        yaw += g_pi * 0.005f * 0.01f * (float)dy;
    } else
        dy = 0;
    if (dp > 80)
        pitch += g_pi * 0.005f * 0.005f * (float)(dp - 80);
    else if (dp < -80)
        pitch += g_pi * 0.005f * 0.005f * (float)(dp + 80);
    if ((spin != 0) & (dy == 0))
        yaw += g_pi * spinRate;
    if (yaw > g_pi * 2.0f)
        yaw -= g_pi * 2.0f;
    if (yaw < -g_pi * 2.0f)
        yaw += g_pi * 2.0f;
    if (pitch >= g_pi * 0.5f - 0.001f)
        pitch = g_pi * 0.5f - 0.001f;
    if (pitch < 0.0f)
        pitch = 0.0f;
    if (lens < g_degToRad)
        lens = g_degToRad;
    if (lens > g_degToRad * 75.0f)
        lens = g_degToRad * 75.0f;
    Vec4 v(0.0f, 0.0f, -dist, 1.0f);
    Rotate2D(Rad(pitch).a, &v.y, &v.z);
    Rotate2D(Rad(yaw).a, &v.z, &v.x);
    Vec4 t = QuatRotateVector(&Car()->q, &v);
    v = t;
    v.x += Car()->pos.x;
    v.y += Car()->pos.y;
    v.z += Car()->pos.z;
    M34 m;
    _ZN5Mat3411SetIdentityEv(&m);
    float h = Atan2Poly(v.x - Car()->pos.x, v.z - Car()->pos.z);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(0.0f).a, 0, 1);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(-pitch).a, 1, 2);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(h).a, 2, 0);
    Vec4 out;
    CView *w = View();
    Mat34ToEulerDup(&out, &m, 4);
    w->angleX = out.x;
    w->angleY = out.y;
    w->angleZ = out.z;
    CView *u = View();
    u->eye.x = v.x;
    u->eye.y = v.y;
    u->eye.z = v.z;
    u->halfFov = lens * 0.5f;
    u->lensScale = 1.0f / TanRational(u->halfFov);
    CCar *c = Car();
    CView *x = View();
    x->lapsDone = c->lapsDone;
    x->coursePos = c->courseDistance;
    x->eyeKept = x->eye;
    x->fov = x->halfFov + x->halfFov;
    x->followDistance = c->courseDistance;
}

/* @implements 0x0f3580 us _ZN7CamCtrl12CCamCarCheck4StopEv
   WHAT IT DOES: Stops the camera: nothing to do. */
void CCamCarCheck::Stop()
{
}

/* @implements 0x0f3588 us _ZN7CamCtrl12CCamCarCheckD1Ev
   WHAT IT DOES: Complete object destructor (inline, emitted with the vtable): restores the
   base vtable. */
/* @implements 0x0f3598 us _ZN7CamCtrl12CCamCarCheckD0Ev
   WHAT IT DOES: Deleting destructor: restores the base vtable and frees the object. */

}
