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

/* @draft 0x0c4498 us _ZN7CamCtrl8CCamEye15StartEPi
   DRAFT: 12 words. The view stores match; retail schedules the height product before the
   w and z stores (constants loaded 0.9, 1, -100), here the 1.0 store goes first. All store
   orders, a reference, a pointer, an inline Set and reloading the car were tried.
   Cycle 2026-11-16: the .rodata.cst4 pool follows source order and retail's is 300, 0.9, -100, 1.0,
   so z is written before w (13 -> 12 words, pool now equal). Left: sched2 issues the 1.0 load and
   w store ahead of the 0.9 load and multiply; retail the multiply first.
   WHAT IT DOES: Starts the camera: marks its view (and clears the previous camera's mark),
   sets a far distance of 300, and puts the eye's offset on the car (0.9 of its height up,
   100 forward) and takes a copy of it. */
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
    Vec4 &e = c->eyeOffset;
    e.x = 0;
    e.y = c->bodyHeight * 0.9f;
    e.z = -100.0f;
    e.w = 1.0f;
    Vec4 t = Car()->eyeOffset;
    ofs = t;
}

/* @draft 0x0c453c us _ZN7CamCtrl8CCamEye111ApplyToViewEv
   DRAFT: all the logic and the call sequence are in retail's order, and the stack frame
   layout (rot 0, the two points 16 and 32, the transform result 48, the up vector 64, the
   matrices 80/128/176, the angles 224, three eye copies 240) matches; 347/406 words differ,
   size 1624 vs 1608. What differs: (1) retail keeps one float zero in $f20 for the up
   vector's x and z (mtc1 zero + swc1 at the two stores); here, after the three Rad
   constructions, cse folds them to sw $0 (tried the Vec4 constructor, a chain, an inline
   Set, a zero helper; 2026-11-16 also `float z = 0.0f;` first, used for rot and u's x and z:
   no change at all, cse still folds it to sw $0 -- retail's mtc1 zero,$f20 sits between the
   first and second Rad calls); (2) retail defines the address of the product matrix (sp+128) after
   the first transform call so it shares the register of the result pointer (sp+48), seven
   saved registers; here it is hoisted before that call and an eighth (s7) is needed;
   (3) the height clamp: retail stores the clamped y in a branch-likely delay slot and
   reloads it, here a mov.s copy follows the store and a plain branch is used.
   WHAT IT DOES: Puts the camera on its view: the eye is the car's offset point and the look
   angles come from the car's orientation turned a fixed angle about one axis, nudged by the
   second parameter block and wrapped; the lens is 55 degrees halved and its scale, the
   car's setting, speed and position and the lens span are copied, and the eye is held at or
   above a height taken from the car's four heights. If a previous view exists, it is set up
   as the mirror of this one (look angles negated, eye raised by the screen's offset) with
   the screen's lens, aspect, far distance and clip rectangle. */
void CCamEye1::ApplyToView()
{
    Rot rot(0, 0, 0);
    Vec4 v1, v2, t;
    QuatRotateVector(&t, &Car()->q, &ofs);
    v1 = t;
    Vec4 u(0.0f, 1000.0f, 0.0f, 1.0f);
    QuatRotateVector(&t, &Car()->q, &u);
    v2 = t;
    v1.x += Car()->pos.x;
    v1.y += Car()->pos.y;
    v1.z += Car()->pos.z;
    v2.x += Car()->pos.x;
    v2.y += Car()->pos.y;
    v2.z += Car()->pos.z;
    M34 m;
    _ZN5Mat3411SetIdentityEv(&m);
    Angle ang;
    ang.f = 0.017444444f;
    WrapAngleSplitTurn(&ang);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, ang, 1, 2);
    m = Mul(FromQuat(Car()->q), m);
    Vec4 out;
    Mat34ToEulerDup(&out, &m, 4);
    *(Vec4 *)&rot = out;
    E1Aux *a = (E1Aux *)aux;
    rot.r[2].a.f += a->m20 * 1.5f * 9.5873e-05f * 1.5f;
    WrapAngleSplitTurn(&rot.r[2].a);
    rot.r[0].a.f += a->m36 * 0.00026844439f * 1.75f;
    WrapAngleSplitTurn(&rot.r[0].a);
    E1View *v = View();
    v->angleX = rot.r[0].a.f;
    v->angleY = rot.r[1].a.f;
    v->angleZ = rot.r[2].a.f;
    float h = 0;
    for (int i = 0; i < 4; i++)
        h += Car()->wheelHeight[i];
    float lim = h * 0.25f + 300.0f;
    if (v1.y < lim)
        v1.y = lim;
    SetEye(v, v1);
    float half = 0.5f;
    float lens = 0.9599311f;
    lens *= half;
    v->halfFov = lens;
    v->lensScale = 1.0f / TanRational(lens);
    v = View();
    E1Car *c = Car();
    E1View *p = Prev();
    v->lapsDone = c->lapsDone;
    v->coursePos = c->courseDistance;
    v->eyeKept = v->eye;
    v->fov = v->halfFov + v->halfFov;
    v->followDistance = c->courseDistance;
    if (p) {
        E1Screen *g = &D_23fefc;
        p->angleZ = -v->angleZ;
        p->angleY = v->angleY + 3.14159f;
        p->angleX = g->m24 / 180.0f * 3.14159f - v->angleX;
        Vec4 a = v->eye;
        Vec4 b = v->eye;
        b.y += g->m40 * 1000.0f;
        Vec4 d = v->eye;
        p->eye.x = a.x;
        p->eye.y = b.y;
        p->eye.z = d.z;
        p->halfFov = lens;
        p->lensScale = 1.0f / TanRational(lens);
        p = Prev();
        p->lapsDone = Car()->lapsDone;
        p->coursePos = Car()->courseDistance;
        p->followDistance = Car()->courseDistance;
        d = p->eye;
        p->eyeKept = d;
        p->aspect = (float)g->m12 / (float)g->m16 * g->m44;
        p->nearDistance = g->m28 * 1000.0f;
        p->farDistance = g->m32 * 1000.0f;
        float l2 = g->m36 / 180.0f * 3.14159f * half;
        p->halfFov = l2;
        float s = 1.0f / TanRational(l2);
        p = Prev();
        p->width = -g->m12 * p->m500;
        p->screenX = 2048;
        p->screenY = g->m20 + g->m16 / 2 + 1912;
        p->height = g->m16;
        View()->lensScale = s;
        p->m532 = (float)(g->m16 / 2 + 5);
        p->halfWidth = (float)-g->m12 * half;
        p->halfHeight = (float)g->m16 * half;
        p->m528 = (float)(g->m12 / 2 + 5);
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
