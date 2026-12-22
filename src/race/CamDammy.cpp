/* The stand-in replay cameras (retail 0x0f35c0 to 0x0f3f30): CamCtrl::CCamDammy, which does
   nothing but keep its parameters, and the two fixed eye cameras CCamDammyEye1 and
   CCamDammyEye3, which set the view's flags when they start. Their out of line virtual
   methods and the inline destructors emitted with their vtables. */

namespace CamCtrl {

struct DView;
struct DCar;

/* The parameter block of a camera: its view, the previous camera's view and the followed car. */
struct CamParam {
    DView *view;
    DView *prev;
    DCar *car;
    int v[3];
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
    long i;
};

/* A 3x4 matrix. */
struct M34 {
    float m[12];
};

}

extern "C" {
CamCtrl::Angle *WrapAngleSplitTurn(CamCtrl::Angle *);
float TanRational(float a);
void QuatRotateVector(CamCtrl::Vec4 *o, void *m, CamCtrl::Vec4 *v);
extern "C" CamCtrl::M34 *_ZN5Mat3411SetIdentityEv(CamCtrl::M34 *m);
extern "C" CamCtrl::M34 *_ZN5Mat3411RotatePlaneE5Angleii(CamCtrl::M34 *m, CamCtrl::Angle a, int i, int j);
void QuatToMat34(CamCtrl::M34 *m, void *q);
CamCtrl::M34 *MulMat44Mat44Mat44ColRow3(CamCtrl::M34 *o, CamCtrl::M34 *a, CamCtrl::M34 *b);
void Mat34ToEulerDup(CamCtrl::Vec4 *o, CamCtrl::M34 *m, int n);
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
};

/* Rotation angles and a zero. */
struct Rot {
    Rad r[3];
    float w;
    Rot(float x, float y, float z)
    {
        r[0] = Rad(x);
        r[1] = Rad(y);
        r[2] = Rad(z);
        w = 0;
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

/* The car's body sizes. */
struct DBody {
    char p0[448];
    float height;
};

/* A position as the car keeps it. */
struct DPos {
    float x, y, z, w;
};

/* The followed car as the cameras read it. */
struct DCar {
    char p0[144];
    DPos pos;
    char p160[48];
    float q[4];       /* 208, the orientation */
    char p224[1920];
    float courseDistance;
    char p2148[64];
    int lapsDone;
    char p2216[5464];
    DBody *body;
};

/* The screen set up. */
struct DScreen {
    char p0[12];
    int w, h, y;
    float pitch, nearDistance, farDistance, fov, lift, aspect;
};

/* The view the cameras drive. */
struct DView {
    DPos eye;
    char p16[464];
    float halfFov;    /* lens angle */
    float aspect;
    float nearDistance;    /* far distance */
    float farDistance;
    float lensScale;    /* lens scale */
    int widthSign, width, height, screenX, screenY;
    float halfWidth, halfHeight, clipHalfWidth, clipHalfHeight;
    char p536[36];
    int lapsDone;
    char p576[32];
    Angle angleX;
    float angleY, angleZ;
    char p620[40];
    int cameraMode;
    int cameraCut;
    int lens;
    int firstPerson;
    char p676[12];
    DPos eyeKept;     /* the eye, kept */
    float coursePos;
    float fov;
    char p712[32];
    float followDistance;
};

}

extern CamCtrl::DScreen g_mapReflect;

namespace CamCtrl {

class CCamDammy : public CCamProto {
public:
    virtual ~CCamDammy() {}
    virtual void Set(const CamParam *p);
    virtual void Reset();
    virtual void Start(int *arg);
    virtual void ApplyToView();
    virtual void Stop();
};

class CCamDammyEye1 : public CCamProto {
public:
    virtual ~CCamDammyEye1() {}
    virtual void Start(int *arg);
    virtual void ApplyToView();

    DView *View() { return param.view; }
    DView *Prev() { return param.prev; }
    DCar *Car() { return param.car; }
};

class CCamDammyEye3 : public CCamProto {
public:
    virtual ~CCamDammyEye3() {}
    virtual void Start(int *arg);
    virtual void ApplyToView();

    DView *View() { return param.view; }
    DCar *Car() { return param.car; }
};

/* @implements 0x0f35c0 us _ZN7CamCtrl9CCamDammy3SetEPKNS_8CamParamE
   WHAT IT DOES: Takes the parameter block (as the base camera). */
void CCamDammy::Set(const CamParam *p)
{
    CCamProto::Set(p);
}

/* @implements 0x0f35dc us _ZN7CamCtrl9CCamDammy5ResetEv
   WHAT IT DOES: Resets the base camera. */
void CCamDammy::Reset()
{
    CCamProto::Reset();
}

/* @implements 0x0f35f8 us _ZN7CamCtrl9CCamDammy5StartEPi
   WHAT IT DOES: Starts the camera: nothing to do. */
void CCamDammy::Start(int *arg)
{
}

/* @implements 0x0f3600 us _ZN7CamCtrl9CCamDammy11ApplyToViewEv
   WHAT IT DOES: Steps the camera: nothing to do. */
void CCamDammy::ApplyToView()
{
}

/* @implements 0x0f3608 us _ZN7CamCtrl9CCamDammy4StopEv
   WHAT IT DOES: Stops the camera: nothing to do. */
void CCamDammy::Stop()
{
}

/* @implements 0x0f3610 us _ZN7CamCtrl13CCamDammyEye15StartEPi
   WHAT IT DOES: Starts the camera: clears the view's lens setting and marks it, clears the
   previous camera's view's setting, and sets the view's last two flags to 0 and 1. */
void CCamDammyEye1::Start(int *arg)
{
    DView *o = param.prev;
    DView *v = param.view;
    v->cameraMode = 0;
    v->lens = 0;
    o->cameraMode = 0;
    v->firstPerson = 1;
    v->cameraCut = 1;
}

/* The order of the axes angles are taken about. */
enum cdm01_Order { cdm01_OrderNone };

/* Rotation angles with their axis order, as the matrix gives them back. */
struct cdm01_Euler {
    Rad r[3];
    cdm01_Order order;
    cdm01_Euler(float x, float y, float z)
    {
        r[0] = Rad(x);
        r[1] = Rad(y);
        r[2] = Rad(z);
        order = cdm01_OrderNone;
    }
};

/* The point at a moved by x, y, z. */
static inline Vec4 cdm01_Moved(const Vec4 &a, float x, float y, float z)
{
    Vec4 r;
    r.x = a.x + x;
    r.y = a.y + y;
    r.z = a.z + z;
    r.w = 1.0f;
    return r;
}

/* @implements 0x0f3634 us _ZN7CamCtrl13CCamDammyEye111ApplyToViewEv
   WHAT IT DOES: Puts the camera on its view: the eye is a point 0.9 of the car's height up
   and 100 back (turned with the car's orientation) and the look angles come from the car's
   orientation turned a fixed angle about one axis; a 55 degree lens halved and its scale,
   and the car's setting, speed and the eye position are copied. If a previous view exists,
   it is set up as the mirror of this one (turned half a turn, eye raised by the screen's
   offset) with the screen's lens, aspect, far distance and clip rectangle.
   HOW: as in CCamDammyEye3::ApplyToView below; the camera's parameter block holds typed pointers,
   so the previous view is read without waiting for the store of the car's laps. It is kept as a
   number for the test: a pointer's test is taken as likely, and the mirror's arm comes in line. */
void CCamDammyEye1::ApplyToView()
{
    Vec4 eye;
    Vec4 ofs(0.0f, Car()->body->height * 0.9f, -100.0f, 1.0f);
    Vec4 p = cdm01_Moved(ofs, 0.0f, 0.0f, 0.0f);
    Vec4 t;
    QuatRotateVector(&t, &Car()->q, &p);
    eye = t;
    eye.x += Car()->pos.x;
    eye.y += Car()->pos.y;
    eye.z += Car()->pos.z;
    cdm01_Euler rot(0, 0, 0);
    M34 m;
    _ZN5Mat3411SetIdentityEv(&m);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(0.017444444f).a, 1, 2);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(0.0f).a, 2, 0);
    m = Mul(FromQuat(Car()->q), m);
    Vec4 out;
    Mat34ToEulerDup(&out, &m, 4);
    rot = *(cdm01_Euler *)&out;
    DView *v = View();
    v->angleX = rot.r[0].a;
    v->angleY = rot.r[1].a.f;
    v->angleZ = rot.r[2].a.f;
    v->eye.x = eye.x;
    v->eye.y = eye.y;
    v->eye.z = eye.z;
    float half = 0.5f;
    float lens = 0.9599311f;
    float l = lens * half;
    v->halfFov = l;
    v->lensScale = 1.0f / TanRational(l);
    DCar *c = Car();
    DView *w = View();
    unsigned int prev = (unsigned int)param.prev;
    w->lapsDone = c->lapsDone;
    w->coursePos = c->courseDistance;
    w->eyeKept.x = eye.x;
    w->eyeKept.y = eye.y;
    w->eyeKept.z = eye.z;
    w->fov = lens;
    w->followDistance = c->courseDistance;
    if (prev) {
        DView *q = (DView *)prev;
        DScreen *g = &g_mapReflect;
        q->angleX.f = w->angleX.f + g->pitch / 180.0f * 3.14159f;
        q->angleY = w->angleY + 3.14159f;
        q->angleZ = -w->angleZ;
        float lift = g->lift * 1000.0f;
        DPos a = w->eye;
        DPos b = w->eye;
        float y = b.y + lift;
        DPos d = w->eye;
        q->eye.x = a.x;
        q->eye.y = y;
        q->eye.z = d.z;
        q->halfFov = l;
        q->lensScale = 1.0f / TanRational(l);
        c = Car();
        q = Prev();
        q->lapsDone = c->lapsDone;
        q->coursePos = c->courseDistance;
        q->followDistance = c->courseDistance;
        d = q->eye;
        q->eyeKept = d;
        q->aspect = (float)g->w / (float)g->h * g->aspect;
        q->nearDistance = g->nearDistance * 1000.0f;
        q->farDistance = g->farDistance * 1000.0f;
        float l2 = g->fov / 180.0f * 3.14159f * half;
        q->halfFov = l2;
        float s = 1.0f / TanRational(l2);
        DView *r = Prev();
        int nw = -g->w;
        int h = g->h;
        int top = g->y + h / 2 + 1912;
        r->width = nw * r->widthSign;
        r->screenX = 2048;
        r->screenY = top;
        r->height = h;
        q->lensScale = s;
        r->halfWidth = (float)nw * half;
        r->halfHeight = (float)h * half;
        r->clipHalfWidth = (float)(g->w / 2 + 5);
        r->clipHalfHeight = (float)(g->h / 2 + 5);
    }
}

/* @implements 0x0f3b88 us _ZN7CamCtrl13CCamDammyEye35StartEPi
   WHAT IT DOES: Starts the camera: puts lens setting 1 on the view, sets its flags and
   marks the previous camera's view. */
void CCamDammyEye3::Start(int *arg)
{
    DView *o = param.prev;
    DView *v = param.view;
    v->cameraMode = 1;
    v->firstPerson = 1;
    o->cameraMode = -1;
    v->cameraCut = 1;
    v->lens = 1;
}

/* @implements 0x0f3bb0 us _ZN7CamCtrl13CCamDammyEye311ApplyToViewEv
   WHAT IT DOES: Puts the camera on its view: the eye is a point 800 above the car's height
   and 5000 along the car, turned with the car's orientation; the look angles are the car's
   orientation turned a fixed angle about one axis. The lens is 55 degrees, halved, with its
   scale; the car's laps, course distance and the eye position are copied.
   HOW: the offset is moved by nothing (its height still gets a run time add of zero) before it
   is turned; the angles are read from the matrix into a typed set of Euler angles, so the first
   angle's store into the view waits for the whole copy.
   WAITS: no
   entry: this; exit: the view of param is filled in */
void CCamDammyEye3::ApplyToView()
{
    Vec4 eye;
    Vec4 ofs(0.0f, Car()->body->height + 800.0f, 5000.0f, 1.0f);
    Vec4 p = cdm01_Moved(ofs, 0.0f, 0.0f, 0.0f);
    Vec4 t;
    QuatRotateVector(&t, &Car()->q, &p);
    eye = t;
    eye.x += Car()->pos.x;
    eye.y += Car()->pos.y;
    eye.z += Car()->pos.z;
    cdm01_Euler rot(0, 0, 0);
    M34 m;
    _ZN5Mat3411SetIdentityEv(&m);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(0.017444444f).a, 1, 2);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(0.0f).a, 2, 0);
    m = Mul(FromQuat(Car()->q), m);
    Vec4 out;
    Mat34ToEulerDup(&out, &m, 4);
    rot = *(cdm01_Euler *)&out;
    DView *v = View();
    v->angleX = rot.r[0].a;
    v->angleY = rot.r[1].a.f;
    v->angleZ = rot.r[2].a.f;
    v->eye.x = eye.x;
    v->eye.y = eye.y;
    v->eye.z = eye.z;
    float lens = 0.9599311f;
    v->halfFov = lens * 0.5f;
    v->lensScale = 1.0f / TanRational(v->halfFov);
    DCar *c = Car();
    DView *w = View();
    w->lapsDone = c->lapsDone;
    w->coursePos = c->courseDistance;
    w->eyeKept.x = eye.x;
    w->eyeKept.y = eye.y;
    w->eyeKept.z = eye.z;
    w->fov = lens;
    w->followDistance = c->courseDistance;
}

/* @implements 0x0f3e88 us _ZN7CamCtrl9CCamDammyD1Ev
   WHAT IT DOES: Complete object destructor (inline, emitted with the vtable): restores the
   base vtable. */
/* @implements 0x0f3e98 us _ZN7CamCtrl9CCamDammyD0Ev
   WHAT IT DOES: Deleting destructor: restores the base vtable and frees the object. */
/* @implements 0x0f3ec0 us _ZN7CamCtrl13CCamDammyEye1D1Ev
   WHAT IT DOES: Complete object destructor of the first eye camera (inline). */
/* @implements 0x0f3ed0 us _ZN7CamCtrl13CCamDammyEye1D0Ev
   WHAT IT DOES: Deleting destructor of the first eye camera. */
/* @implements 0x0f3ef8 us _ZN7CamCtrl13CCamDammyEye3D1Ev
   WHAT IT DOES: Complete object destructor of the third eye camera (inline). */
/* @implements 0x0f3f08 us _ZN7CamCtrl13CCamDammyEye3D0Ev
   WHAT IT DOES: Deleting destructor of the third eye camera. */

}
