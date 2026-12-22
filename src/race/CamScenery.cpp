/* The scenery replay camera, CamCtrl::CCamScenery (retail 0x0f4a68 to 0x0f52a4): a camera at
   one of the course's scenery points (a table of 152-byte points) with two sways, looking at
   the point's target. Its out of line virtual methods and the inline destructors and show
   method emitted with its vtable. */

/* The course collision areas of the map manager. */
struct CourseAreas {
    int WrapIndex(int pos);
    int FindNearestPointBetween(int a, int b, float x, float z);
    void ProjectOnRoad(int area, float *side, float *at, float x, float z);
    int m0;
};

/* The camera sway (src/race/CamSway.cpp). */
struct CamSway {
    void SetDefault();
    void Step(float t);
    char p0[196];
    float swayX;
    float swayY;
};

namespace CamCtrl {
union Angle;
}
extern "C" void WrapAngleSplitTurn(CamCtrl::Angle *);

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

struct V3 {
    float x, y, z;
};

struct Vec4 {
    float x, y, z, w;
};

/* An angle, passed by value in an integer register. */
union Angle {
    float f;
    int i;
};

/* A car as the camera reads it. */
struct SCar {
    char p0[2144];
    float courseDistance;  /* distance along the course */
    char p2148[64];
    int lapsDone;    /* the car's setting */
};

/* A scenery point (152 bytes): the camera moves from pos to pos1 and its target from at to
   at1 over a timed move (start, then accel, cruise and decel frames), with the lens going
   from fov to fov1. */
struct SPoint {
    V3 pos;
    V3 pos1;
    V3 at;
    V3 at1;
    float ang[3];  /* the fixed turn */
    V3 base;       /* the kept eye, unless zero */
    float fov;
    float fov1;
    float swayRate;     /* the sways' time scale */
    float swayY;     /* sway amplitudes */
    float swayX;
    float swayZ;
    float coursePos;     /* the view's distance, unless zero */
    int start;
    int accel;
    int cruise;
    int decel;
    char p116[4];
    float lensParam;
    char p124[28];
};

/* The table header: its +24 word is the table's offset from the header. */
struct SHeader {
    char p0[24];
    SPoint *off;
};
struct SParam {
    CamParam base;
    SHeader *table;
};

/* The view the camera drives. */
struct SView {
    union {
        V3 pos;
        Vec4 eye;   /* the same words copied whole */
    };
    char p16[464];
    float halfFov;   /* lens angle */
    char p484[4];
    float nearDistance;   /* far distance */
    char p492[4];
    float lensScale;   /* lens scale */
    char p500[72];
    int lapsDone;
    char p576[32];
    V3 lookAngles;      /* the point looked at */
    char p620[40];
    int cameraMode;
    int cameraCut;
    int lens;
    int firstPerson;
    char p676[12];
    union {
        V3 posKept;
        Vec4 eyeKept;    /* the eye, kept */
    };
    float coursePos;
    float fov;
    float m712;
    char p716[20];
    int m736;
};

typedef ::CamSway CamSway;
typedef ::CourseAreas CourseAreas;
struct MapMgr {
    CourseAreas *Areas() { return &areas; }
    char p0[12240];
    CourseAreas areas;
};

/* A 3x4 matrix. */
struct M34 {
    float m[12];
};

/* An angle wrapped into range. */
struct Rad {
    Angle a;
    Rad(float f)
    {
        a.f = f;
        WrapAngleSplitTurn(&a);
    }
};

/* Rotation angles and their axis order. */
struct Rot {
    Rad r[3];
    int order;
};

}

extern "C" {
CamCtrl::Rot DirectionToEuler(CamCtrl::Vec4 v);
void _ZN5Mat34C1ERK5Euler(CamCtrl::M34 *m, const CamCtrl::Rot &e);
CamCtrl::M34 *Mat3Mul(CamCtrl::M34 *d, const CamCtrl::M34 *a, const CamCtrl::M34 *b);
void Mat34ToEulerDup(CamCtrl::Vec4 *o, const CamCtrl::M34 *m, int order);
}

/* The time scale, pi and the sway's least amplitude. */
extern float g_camTimeScale;
extern float g_pi;
extern float g_scenerySwayLeast;

namespace CamCtrl {

/* The rotation as a matrix. */
inline M34 FromRot(const Rot &e)
{
    M34 m;
    _ZN5Mat34C1ERK5Euler(&m, e);
    return m;
}

/* The product of two matrices. */
inline M34 Mul(const M34 &a, const M34 &b)
{
    M34 r;
    Mat3Mul(&r, &a, &b);
    return r;
}

/* Puts the eye on a view. */
inline void SetEye(SView *v, const Vec4 &eye)
{
    v->pos.x = eye.x;
    v->pos.y = eye.y;
    v->pos.z = eye.z;
}

/* The value t of the way from a to b (read where they are, a first). */
inline float Lerp(const float &a, const float &b, float t)
{
    float from = a;
    return (b - from) * t + from;
}

/* Puts the look angles of a on the three angles at to. */
static inline void csn01_SetAngles(Angle *to, const Vec4 &a)
{
    to[0].f = a.x;
    to[1].f = a.y;
    to[2].f = a.z;
}

/* Takes x, y, z off v. */
static inline void csn01_Less(Vec4 &v, float x, float y, float z)
{
    v.x -= x;
    v.y -= y;
    v.z -= z;
}

}

extern CamCtrl::MapMgr g_mapManager;

extern "C" {
void SetLensSetting(int n, CamCtrl::SView *v);
float TanRational(float a);
}

namespace CamCtrl {

class CCamScenery : public CCamProto {
public:
    virtual ~CCamScenery() {}
    virtual void Set(const CamParam *p);
    virtual void Reset();
    virtual void Start(int *arg);
    virtual void ApplyToView();
    virtual void Step() {}
    virtual void Stop();

    SView *View() { return (SView *)param.v[0]; }

    SPoint *table;
    SPoint *cur;
    CamSway sway;
    CamSway sway2;
    int moveFrame;
    float coursePos;
};

/* @implements 0x0f4a68 us _ZN7CamCtrl11CCamScenery3SetEPKNS_8CamParamE
   WHAT IT DOES: Takes the parameter block and finds the point table from its header. */
void CCamScenery::Set(const CamParam *p)
{
    CCamProto::Set(p);
    SHeader *h = ((const SParam *)p)->table;
    table = (SPoint *)((int)h->off + (int)h);
}

/* @implements 0x0f4aa8 us _ZN7CamCtrl11CCamScenery5ResetEv
   WHAT IT DOES: Resets the base camera. */
void CCamScenery::Reset()
{
    CCamProto::Reset();
}

/* @implements 0x0f4ac4 us _ZN7CamCtrl11CCamScenery5StartEPi
   WHAT IT DOES: Starts the camera at point *arg: marks the view, resets both sways and runs
   the first ahead by 50, puts lens setting 5 on the view, places it at the point with the
   point's lens angle (and its scale), aims it at the point's target, finds the course area
   around the followed car (1000 either side of it) that the point looks onto, sets a near
   distance of 3500, marks the previous camera's view and takes the point's view setting.
   HOW: the course areas' address is taken where it is first used; the scheduler moves its high
   half up to the sway call.
   WAITS: no
   entry: this, arg the point's index; exit: cur, coursePos, moveFrame and the view set */
void CCamScenery::Start(int *arg)
{
    SView *v = View();
    v->lens = 1;
    v->firstPerson = 0;
    sway.SetDefault();
    sway2.SetDefault();
    sway.Step(50.0f);
    cur = &table[*arg];
    SetLensSetting(5, View());
    SPoint *e = cur;
    SView *w = View();
    w->pos.x = e->pos.x;
    w->pos.y = e->pos.y;
    w->pos.z = e->pos.z;
    w->halfFov = e->fov * 0.5f * 0.5f;
    w->lensScale = 1.0f / TanRational(w->halfFov);
    SPoint *f = cur;
    SView *u = View();
    SCar *car = (SCar *)param.v[2];
    u->lookAngles.x = f->at.x;
    u->lookAngles.y = f->at.y;
    u->lookAngles.z = f->at.z;
    int d = (int)car->courseDistance;
    int lo = d - 1000;
    int hi = d + 1000;
    CourseAreas *areas = g_mapManager.Areas();
    lo = areas->WrapIndex(lo);
    hi = areas->WrapIndex(hi);
    coursePos = areas->FindNearestPointBetween(lo, hi, cur->pos.x, cur->pos.z);
    SView *t = View();
    SView *o = (SView *)param.v[1];
    t->cameraCut = 1;
    t->nearDistance = 3500.0f;
    moveFrame = 0;
    t->cameraMode = 5;
    if (o)
        o->cameraMode = -1;
    t->m736 = 0;
    t->m712 = cur->lensParam;
}

/* @draft 0x0f4c7c us _ZN7CamCtrl11CCamScenery11ApplyToViewEv
   WHAT IT DOES: Steps the camera by 5 frames along the point's timed move: the share of the
   move done (eased in over the accel frames, linear while cruising, eased out over the decel
   frames) places the eye between the point's two positions, its target between the two
   targets and the lens between the two angles. The view is aimed along eye to target, swayed
   by the two sways (stronger while moving) and turned by the point's fixed angles, the eye is
   kept (or the point's base eye), the view's distance is the car's (or the point's), and the
   course area under the eye is updated.
   HOW: the not started move is an arm of its own, which puts the other four after the epilogue.
   REMAINING DIFFERENCE: the share and the speed are zero at entry, as in retail, but the second arm
   then comes in line, where retail has it after the epilogue. Also: the view's angles are stored through a pointer of their own, li a2,4 is one
   place early, and the y of the eye is loaded later in the aim.
   WAITS: no
   entry: this; exit: moveFrame, coursePos and the view set */
void CCamScenery::ApplyToView()
{
    float share = 0.0f, speed = 0.0f;
    moveFrame += 5;
    SPoint *e = cur;
    float total = (float)(e->accel + e->decel) * 0.5f + (float)e->cruise;
    if (moveFrame <= e->start) {
        share = 0.0f;
        speed = share;
    } else if (moveFrame <= e->start + e->accel) {
        speed = (float)(moveFrame - e->start) / (float)e->accel;
        share = speed * speed * 0.5f * (float)e->accel / total;
    } else if (moveFrame <= e->start + e->accel + e->cruise) {
        share = (float)(moveFrame - e->start - e->accel) / (float)e->cruise;
        speed = 1.0f;
        share = ((float)e->accel * 0.5f + share * (float)e->cruise) / total;
    } else if (moveFrame <= e->start + e->accel + e->cruise + e->decel) {
        float gone = (float)(moveFrame - e->start - e->accel - e->cruise) / (float)e->decel;
        speed = 1.0f - gone;
        share = (float)e->accel * 0.5f + (float)e->cruise +
                (float)e->decel * 0.5f * (1.0f - speed * speed);
        share /= total;
    } else {
        share = 1.0f;
    }
    float *sw = &sway2.swayX;
    SView *v = View();
    float amp = g_scenerySwayLeast + (1.0f - g_scenerySwayLeast) * speed;
    v->halfFov = Lerp(e->fov, e->fov1, share) * 0.5f * 0.5f;
    v->lensScale = 1.0f / TanRational(v->halfFov);
    SPoint *c = cur;
    SView *u = View();
    Vec4 p;
    p.x = Lerp(c->pos.x, c->pos1.x, share);
    p.y = Lerp(c->pos.y, c->pos1.y, share);
    p.z = Lerp(c->pos.z, c->pos1.z, share);
    SetEye(u, p);
    Vec4 d;
    d.x = Lerp(c->at.x, c->at1.x, share);
    d.y = Lerp(c->at.y, c->at1.y, share);
    d.z = Lerp(c->at.z, c->at1.z, share);
    csn01_Less(d, p.x, p.y, p.z);
    Rot r = DirectionToEuler(d);
    M34 m = FromRot(r);
    sway2.Step(cur->swayRate * g_camTimeScale);
    r.r[0] = Rad(amp * cur->swayX * sway2.swayX * 16.0f * g_pi * 3.0517578125e-05f);
    r.r[1] = Rad(amp * cur->swayY * sw[1] * 16.0f * g_pi * 3.0517578125e-05f);
    sway.Step(cur->swayRate * g_camTimeScale);
    r.r[2] = Rad(amp * cur->swayZ * sway.swayX * 16.0f * g_pi * 3.0517578125e-05f);
    m = Mul(m, FromRot(r));
    r.r[0] = Rad(cur->ang[0]);
    r.r[1] = Rad(cur->ang[1]);
    r.r[2] = Rad(cur->ang[2]);
    m = Mul(m, FromRot(r));
    Vec4 out;
    SView *w = View();
    Mat34ToEulerDup(&out, &m, 4);
    SPoint *g = cur;
    csn01_SetAngles((Angle *)&w->lookAngles.x, out);
    SView *t = View();
    if (g->base.x == 0.0f) {
        t->eyeKept = t->eye;
    } else {
        t->posKept.x = g->base.x;
        t->posKept.y = g->base.y;
        t->posKept.z = g->base.z;
    }
    SCar *car = (SCar *)param.v[2];
    if (g->coursePos != 0.0f)
        t->coursePos = g->coursePos;
    else
        t->coursePos = car->courseDistance;
    t->lapsDone = car->lapsDone + 1;
    t->fov = t->halfFov + t->halfFov;
    float side;
    g_mapManager.Areas()->ProjectOnRoad((int)coursePos, &side, &coursePos, p.x, p.z);
}

/* @implements 0x0f525c us _ZN7CamCtrl11CCamScenery4StopEv
   WHAT IT DOES: Stops the camera: nothing to do. */
void CCamScenery::Stop()
{
}

/* @implements 0x0f5264 us _ZN7CamCtrl11CCamSceneryD1Ev
   WHAT IT DOES: Complete object destructor (inline, emitted with the vtable): restores the
   base vtable. */
/* @implements 0x0f5274 us _ZN7CamCtrl11CCamSceneryD0Ev
   WHAT IT DOES: Deleting destructor: restores the base vtable and frees the object. */
/* @implements 0x0f529c us _ZN7CamCtrl11CCamScenery4StepEv
   WHAT IT DOES: Shows the camera: nothing to do (inline, emitted with the vtable). */

}
