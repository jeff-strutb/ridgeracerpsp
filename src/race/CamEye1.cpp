/* The first person (bumper) camera, CamCtrl::CCamEye1 (retail 0x0c4444 to 0x0c4bc4): its
   parameter set up, reset, start and per frame step, then the empty stop method and the
   inline destructors emitted with its vtable (the last three have no unwind entries, so the
   object file map splits them off as their own row). */

namespace CamCtrl {

/* An angle, passed by value in an integer register. */
union Angle {
    float f;
    int i;
};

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

/* A 3x4 matrix. */
struct M34 {
    float m[12];
};

/* The parameter block of a first person camera. */
struct Eye1Param {
    CamParam base;
    int m24;
    int m28;
    int aux;
};

}

extern "C" {
void WrapAngleSplitTurn(CamCtrl::Angle *);
float TanRational(float a);
void QuatRotateVector(CamCtrl::Vec4 *o, void *m, CamCtrl::Vec4 *v);
extern "C" void _ZN5Mat3411SetIdentityEv(CamCtrl::M34 *m);
extern "C" void _ZN5Mat3411RotatePlaneE5Angleii(CamCtrl::M34 *m, CamCtrl::Angle a, int i, int j);
void QuatToMat34(CamCtrl::M34 *m, void *q);
void MulMat44Mat44Mat44ColRow3(CamCtrl::M34 *o, CamCtrl::M34 *a, CamCtrl::M34 *b);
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

/* The followed car as the camera reads it. */
struct E1Car {
    char p0[144];
    Vec4 pos;
    char p160[48];
    float q[4];       /* 208, the orientation */
    char p224[1904];
    char p2128[16];
    float courseDistance;
    char p2148[64];
    int lapsDone;
    char p2216[264];
    float wheelHeight[4];
    char p2496[5212];
    float bodyHeight;
    char p7712[2416];
    Vec4 eyeOffset;   /* the eye's offset from the car */
};

/* The view the camera drives. */
struct E1View {
    Vec4 eye;
    char p16[464];
    float halfFov;    /* lens angle */
    float aspect;
    float nearDistance;    /* far distance */
    float farDistance;
    float lensScale;    /* lens scale */
    int m500, width, height, screenX, screenY;
    float halfWidth, halfHeight, m528, m532;
    char p536[36];
    int lapsDone;
    char p576[32];
    float angleX, angleY, angleZ;
    char p620[40];
    int cameraMode;
    int cameraCut;
    int lens;
    int firstPerson;
    char p676[12];
    Vec4 eyeKept;
    float coursePos;
    float fov;
    char p712[32];
    float followDistance;
};

/* Puts the eye on a view. */
inline void SetEye(E1View *v, const Vec4 &eye)
{
    v->eye.x = eye.x;
    v->eye.y = eye.y;
    v->eye.z = eye.z;
}

/* The camera's second parameter block, as the step reads it. */
struct E1Aux {
    char p0[20];
    float m20;
    char p24[12];
    float m36;
};

/* The screen set up. */
struct E1Screen {
    char p0[12];
    int m12, m16, m20;
    float m24, m28, m32, m36, m40, m44;
};

}

extern CamCtrl::E1Screen D_23fefc;

namespace CamCtrl {

class CCamEye1 : public CCamProto {
public:
    virtual ~CCamEye1() {}
    virtual void Set(const CamParam *p);
    virtual void Reset();
    virtual void Start(int *arg);
    virtual void ApplyToView();
    virtual void Stop() {}

    E1View *View() { return (E1View *)param.v[0]; }
    E1View *Prev() { return (E1View *)param.v[1]; }
    E1Car *Car() { return (E1Car *)param.v[2]; }

    int m28;
    Vec4 ofs;      /* 32 */
    int aux;
};

/* @implements 0x0c4444 us _ZN7CamCtrl8CCamEye13SetEPKNS_8CamParamE
   WHAT IT DOES: Takes the parameter block and keeps its extra word. */
void CCamEye1::Set(const CamParam *p)
{
    CCamProto::Set(p);
    aux = ((const Eye1Param *)p)->aux;
}

/* @implements 0x0c447c us _ZN7CamCtrl8CCamEye15ResetEv
   WHAT IT DOES: Resets the base camera. */
void CCamEye1::Reset()
{
    CCamProto::Reset();
}

/* Rotation angles with their axis order. */
struct ce101_Euler {
    Rad r[3];
    int order;
    ce101_Euler(float x, float y, float z)
    {
        r[0] = Rad(x);
        r[1] = Rad(y);
        r[2] = Rad(z);
        order = 0;
    }
};

/* The followed car's position, as the car keeps it (a type of its own, not the camera's Vec4). */
struct ce101_Pos {
    float x, y, z, w;
};
struct ce101_Car {
    char p0[144];
    ce101_Pos pos;
};
static inline ce101_Car *ce101_Followed(int car)
{
    return (ce101_Car *)car;
}

/* Makes v the point x, y, z. */
static inline void ce101_SetPoint(Vec4 &v, float x, float y, float z)
{
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = 1.0f;
}

/* @draft 0x0c4498 us _ZN7CamCtrl8CCamEye15StartEPi
   WHAT IT DOES: Starts the camera: marks its view (and clears the previous camera's mark),
   sets a near distance of 300, puts the eye's offset on the car (0.9 of its height up, 100
   forward) and takes a copy of it.
   HOW: the offset is set as a point, coordinates first and w = 1 last (the constant pool holds
   300, 0.9, -100, 1), then read back from the car through a local.
   WAITS: no
   entry: this, arg unused; exit: ofs and the car's eyeOffset set */
void CCamEye1::Start(int *arg)
{
    E1View *v = View();
    E1View *o = (E1View *)param.v[1];
    v->cameraMode = 0;
    v->lens = 0;
    v->firstPerson = 1;
    v->cameraCut = 1;
    if (o)
        o->cameraMode = 0;
    v->nearDistance = 300.0f;
    E1Car *c = Car();
    ce101_SetPoint(c->eyeOffset, 0.0f, c->bodyHeight * 0.9f, -100.0f);
    Vec4 t = Car()->eyeOffset;
    ofs = t;
}

/* @draft 0x0c453c us _ZN7CamCtrl8CCamEye111ApplyToViewEv
   WHAT IT DOES: Puts the camera on its view: the eye is the car's offset point and the look
   angles come from the car's orientation turned a fixed angle about one axis, nudged by the
   second parameter block and wrapped; the eye is held at or above the mean height of the four
   wheels plus 300. The lens is 55 degrees, halved, with its scale; the car's laps, course
   distance and the lens span are copied. If a previous view exists, it is set up as the mirror
   of this one (roll negated, turned half a turn, eye raised by the screen's offset) with the
   screen's lens, aspect, distances and clip rectangle.
   HOW: the zero of the up vector and the lowest height are one variable (one register at retail,
   kept across the calls). The mirror is an int test, so its body lies after the epilogue; every
   value of the mirror, its lens scale included, goes to the previous view.
   WAITS: no
   entry: this; exit: the view of param, and the previous view if there is one, filled in */
void CCamEye1::ApplyToView()
{
    ce101_Euler rot(0, 0, 0);
    Vec4 v1, v2, t;
    float lowest = 0.0f;
    QuatRotateVector(&t, &Car()->q, &ofs);
    v1 = t;
    Vec4 u(lowest, 1000.0f, lowest, 1.0f);
    QuatRotateVector(&t, &Car()->q, &u);
    v2 = t;
    v1.x += ce101_Followed(param.v[2])->pos.x;
    v1.y += ce101_Followed(param.v[2])->pos.y;
    v1.z += ce101_Followed(param.v[2])->pos.z;
    v2.x += ce101_Followed(param.v[2])->pos.x;
    v2.y += ce101_Followed(param.v[2])->pos.y;
    v2.z += ce101_Followed(param.v[2])->pos.z;
    M34 m;
    _ZN5Mat3411SetIdentityEv(&m);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(0.017444444f).a, 1, 2);
    m = Mul(FromQuat(Car()->q), m);
    Vec4 out;
    Mat34ToEulerDup(&out, &m, 4);
    rot = *(ce101_Euler *)&out;
    rot.r[2].a.f += ((E1Aux *)aux)->m20 * 1.5f * 9.5873e-05f * 1.5f;
    WrapAngleSplitTurn(&rot.r[2].a);
    rot.r[0].a.f += ((E1Aux *)aux)->m36 * 0.00026844439f * 1.75f;
    WrapAngleSplitTurn(&rot.r[0].a);
    E1View *v = View();
    v->angleX = rot.r[0].a.f;
    v->angleY = rot.r[1].a.f;
    v->angleZ = rot.r[2].a.f;
    float sum = 0.0f;
    for (int i = 0; i < 4; i++)
        sum += Car()->wheelHeight[i];
    lowest = sum * 0.25f;
    lowest += 300.0f;
    if (v1.y < lowest)
        v1.y = lowest;
    SetEye(v, v1);
    float lens = 0.9599311f;
    float half = 0.5f;
    lens *= half;
    v->halfFov = lens;
    v->lensScale = 1.0f / TanRational(lens);
    E1View *w = View();
    E1Car *c = Car();
    int prev = param.v[1];
    w->lapsDone = c->lapsDone;
    w->coursePos = c->courseDistance;
    w->eyeKept = w->eye;
    w->fov = w->halfFov + w->halfFov;
    w->followDistance = c->courseDistance;
    if (prev) {
        E1View *p = (E1View *)prev;
        E1Screen *g = &D_23fefc;
        p->angleX = g->m24 / 180.0f * 3.14159f - w->angleX;
        p->angleY = w->angleY + 3.14159f;
        p->angleZ = -w->angleZ;
        float lift = g->m40 * 1000.0f;
        Vec4 a = w->eye;
        Vec4 b = w->eye;
        float y = b.y + lift;
        Vec4 d = w->eye;
        p->eye.x = a.x;
        p->eye.y = y;
        p->eye.z = d.z;
        p->halfFov = lens;
        p->lensScale = 1.0f / TanRational(lens);
        c = Car();
        E1View *q = Prev();
        q->lapsDone = c->lapsDone;
        q->coursePos = c->courseDistance;
        q->followDistance = c->courseDistance;
        d = q->eye;
        q->eyeKept = d;
        q->aspect = (float)g->m12 / (float)g->m16 * g->m44;
        q->nearDistance = g->m28 * 1000.0f;
        q->farDistance = g->m32 * 1000.0f;
        q->halfFov = g->m36 / 180.0f * 3.14159f * half;
        q->lensScale = 1.0f / TanRational(q->halfFov);
        E1View *r = Prev();
        int across = -g->m12;
        int down = g->m16;
        int top = g->m20 + down / 2 + 1912;
        r->width = across * r->m500;
        r->screenX = 2048;
        r->screenY = top;
        r->height = down;
        r->halfWidth = (float)across * half;
        r->halfHeight = (float)down * half;
        r->m528 = (float)(g->m12 / 2 + 5);
        r->m532 = (float)(g->m16 / 2 + 5);
    }
}

/* @implements 0x0c4b84 us _ZN7CamCtrl8CCamEye14StopEv
   WHAT IT DOES: Stops the camera: nothing to do. */

/* @implements 0x0c4b8c us _ZN7CamCtrl8CCamEye1D1Ev
   WHAT IT DOES: Complete object destructor (inline, emitted with the vtable): restores the
   base vtable. */
/* @implements 0x0c4b9c us _ZN7CamCtrl8CCamEye1D0Ev
   WHAT IT DOES: Deleting destructor: as above, then frees the object. */

}
