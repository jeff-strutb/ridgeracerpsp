/* The fixed point replay camera, CamCtrl::CCamBurial (retail 0x0f27b4 to 0x0f2f5c): a camera
   placed at one of the course's fixed camera points (a table of 60-byte points: the camera
   position, the point it looks at and the lens angle) that turns to follow the nearest car
   and zooms on it. Its out of line virtual methods, the static tuning values built at start
   up from the speed unit, and the inline destructors and show method emitted with its
   vtable. */

/* The speed unit conversion and the camera tuning set elsewhere. */
extern float g_speedUnitFactor;
extern float g_burialZoomRange; /* how near a car must be to the point to zoom */
extern float g_burialFullZoomRange; /* the distance of full zoom */
extern float g_burialZoomCurve; /* the zoom curve */
extern float g_burialSwayStep; /* the sway's time step */
extern float g_burialZoomDecay; /* the zoom's decay */
extern float g_burialSwayAmplitude; /* the sway's angle scale */
extern float g_camTimeScale;
extern float g_burialFastSpeed, g_burialSlowSpeed;
extern float g_burialInViewRange; /* how close a car must come to a point's camera to be in view */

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
    Vec4(float a, float b, float c) : x(a), y(b), z(c), w(1.0f) {}
    void operator-=(const Vec4 &o)
    {
        x -= o.x;
        y -= o.y;
        z -= o.z;
    }
    Vec4 operator-(const Vec4 &o) const { return Vec4(x - o.x, y - o.y, z - o.z); }
};

/* A car as the camera reads it. */
struct BCar {
    char p0[144];
    Vec4 pos;
    Vec4 velocity;    /* the velocity */
    char p176[1968];
    const Vec4 &Pos() const { return pos; }
    float courseDistance;  /* distance along the course */
    char p2148[64];
    int lapsDone;    /* the car's setting */
};

struct V3 {
    float x, y, z;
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

/* A position as the point table keeps it. */
struct P3 {
    float x, y, z;
};

/* A fixed camera point (60 bytes). */
struct BPoint {
    P3 pos;
    V3 at;
    float fov;
    char p28[24];
    int inUse;      /* the point is in use */
    char p56[4];
};

/* The camera's parameter block: the view, the previous camera's view, the car and the
   point table (a header whose +20 word is the table's offset from the header). */
struct BHeader {
    char p0[20];
    BPoint *off;
};
struct BParam {
    CamParam base;
    BHeader *table;
};

/* Four words of a view, copied whole. */
struct Quad {
    float x, y, z, w;
};

/* The view the camera drives. */
struct BView {
    union {
        P3 pos;
        Quad eye;
    };
    char p16[464];
    float halfFov;   /* lens angle */
    char p484[4];
    float nearDistance;   /* the near clip distance (Start sets it to 300) */
    char p492[4];
    float lensScale;   /* lens scale */
    char p500[72];
    int lapsDone;
    char p576[32];
    V3 lookAngles;       /* the look angles */
    char p620[40];
    int cameraMode;
    int cameraCut;
    int lens;
    int firstPerson;
    char p676[12];
    Quad eyeKept;     /* the eye, kept */
    float coursePos;
    float fov;
};

/* The course collision areas of the map manager. */
struct CourseAreas {
    int m0;
};
struct MapMgr {
    CourseAreas *Areas() { return &m12240; }
    char m0[12240];
    CourseAreas m12240;
};

}

/* The replay cameras' sway (src/race/CamSway.cpp). */
union SwayAngle {
    float f;
    int i;
};
struct Arm {
    SwayAngle a;
    float speed;
    float len;
};
struct CamSway {
    int n;
    Arm arm[16];
    float swayX;
    float swayY;

    void SetDefault();
    void Step(float t);
};

extern CamCtrl::MapMgr g_mapManager;

extern "C" {
int _ZN11CourseAreas16FindNearestPointEff(CamCtrl::CourseAreas *areas, float x, float z);
int _ZN11CourseAreas9WrapIndexEi(CamCtrl::CourseAreas *areas, int pos);
int _ZN11CourseAreas23FindNearestPointBetweenEiiff(CamCtrl::CourseAreas *areas, int a, int b, float x, float z);
void _ZN11CourseAreas13ProjectOnRoadEiPfS0_ff(CamCtrl::CourseAreas *areas, int area, int *out, float *at, float x, float z);
CamCtrl::M34 *_ZN5Mat3411SetIdentityEv(CamCtrl::M34 *m);
CamCtrl::M34 *_ZN5Mat3411RotatePlaneE5Angleii(CamCtrl::M34 *m, CamCtrl::Angle a, int i, int j);
void SetLensSetting(int n, CamCtrl::BView *v);
CamCtrl::Angle *WrapAngleSplitTurn(CamCtrl::Angle *);
void Mat34ToEulerDup(CamCtrl::Vec4 *o, CamCtrl::M34 *m, int n);
float TanRational(float a);
float Vec3LengthInl(CamCtrl::Vec4 *v);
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

class CCamBurial : public CCamProto {
public:
    virtual ~CCamBurial() {}
    virtual void Set(const CamParam *p);
    virtual void Reset();
    virtual void Start(int *arg);
    virtual void ApplyToView();
    virtual void Step() {}
    virtual void Stop();
    int IsFollowedCarInView();

    BView *View() { return (BView *)param.v[0]; }
    BCar *Car() { return (BCar *)param.v[2]; }
    BCar **Cars() { return (BCar **)param.v[3]; }

    BPoint *table;
    BPoint *cur;
    CamSway sway;   /* 36 */
    float zoom;     /* the zoom */
    char p244[4];
    float pointCourseDistance;
};

/* @implements 0x0f27b4 us _ZN7CamCtrl10CCamBurial3SetEPKNS_8CamParamE
   WHAT IT DOES: Takes the parameter block and finds the point table from its header; no
   point is chosen yet. */
void CCamBurial::Set(const CamParam *p)
{
    CCamProto::Set(p);
    BHeader *h = ((const BParam *)p)->table;
    table = (BPoint *)((int)h->off + (int)h);
    cur = 0;
}

/* @implements 0x0f27f8 us _ZN7CamCtrl10CCamBurial5ResetEv
   WHAT IT DOES: Resets the base camera. */
void CCamBurial::Reset()
{
    CCamProto::Reset();
}

/* @implements 0x0f2814 us _ZN7CamCtrl10CCamBurial5StartEPi
   WHAT IT DOES: Starts the camera at point *arg: marks the view, resets the sway, puts lens
   setting 2 on the view, places it at the point with the point's lens angle (and its scale),
   gives it the point's look angles with a near distance of 300 and the area under the point,
   marks the previous camera's view, clears the zoom, and finds the course area around the
   followed car (1000 either side of it) that the point looks onto. */
void CCamBurial::Start(int *arg)
{
    BView *v = View();
    v->lens = 1;
    v->firstPerson = 0;
    sway.SetDefault();
    cur = &table[*arg];
    SetLensSetting(2, View());
    BPoint *e = cur;
    BView *w = View();
    w->pos.x = e->pos.x;
    w->pos.y = e->pos.y;
    w->pos.z = e->pos.z;
    w->halfFov = e->fov * 0.5f * 0.5f;
    w->lensScale = 1.0f / TanRational(w->halfFov);
    CourseAreas *areas = g_mapManager.Areas();
    BPoint *f = cur;
    BView *u = View();
    u->lookAngles.x = f->at.x;
    u->lookAngles.y = f->at.y;
    u->lookAngles.z = f->at.z;
    u->nearDistance = 300.0f;
    int ar = _ZN11CourseAreas16FindNearestPointEff(areas, f->pos.x, f->pos.z);
    BView *t = View();
    BView *o = (BView *)param.v[1];
    u->coursePos = ar;
    t->cameraCut = 1;
    t->cameraMode = 2;
    zoom = 0;
    if (o)
        o->cameraMode = -1;
    int d = (int)((BCar *)param.v[2])->courseDistance;
    int lo = d - 1000;
    int hi = d + 1000;
    lo = _ZN11CourseAreas9WrapIndexEi(areas, lo);
    hi = _ZN11CourseAreas9WrapIndexEi(areas, hi);
    int out[4];
    pointCourseDistance = _ZN11CourseAreas23FindNearestPointBetweenEiiff(areas, lo, hi, cur->pos.x, cur->pos.z);
    _ZN11CourseAreas13ProjectOnRoadEiPfS0_ff(areas, (int)pointCourseDistance, out, &pointCourseDistance, cur->pos.x, cur->pos.z);
}

/* @implements 0x0f29e0 us _ZN7CamCtrl10CCamBurial11ApplyToViewEv
   WHAT IT DOES: Steps the camera: finds the car nearest the point's camera; when it is
   nearer than the zoom distance, the zoom target grows as it comes closer (full inside the
   full zoom distance), scaled by the car's speed above a threshold, and the zoom keeps the
   larger of it and its current value. The sway steps, and the view is placed at the point,
   turned by the point's angles plus the sway (stronger with more zoom), with the point's
   lens halved twice and its scale; the zoom then decays, and the car's setting, the lens
   span and the eye are copied to the view. */
void CCamBurial::ApplyToView()
{
    Vec4 p, d;
    BPoint *e = cur;
    Vec4 at(e->pos.x, e->pos.y, e->pos.z);
    float best = g_burialZoomRange;
    BCar *near = Car();
    for (int i = 0; i < param.v[4]; i++) {
        p = Cars()[i]->Pos();
        d = p - at;
        float l = Vec3LengthInl(&d);
        if (l < best) {
            best = l;
            near = Cars()[i];
        }
    }
    if (best < g_burialZoomRange) {
        best -= g_burialFullZoomRange;
        if (best < 0.0f) {
            best = 1.0f;
        } else {
            best /= g_burialZoomRange - g_burialFullZoomRange;
            best = 1.0f - best;
            best *= g_burialZoomCurve * best;
        }
        float r = Vec3LengthInl(&near->velocity) - g_burialSlowSpeed;
        if (!(r < 0.0f)) {
            r /= g_burialFastSpeed - g_burialSlowSpeed;
            if (r > 1.0f)
                r = 1.0f;
            best *= r;
            if (best > 1.0f)
                best = 1.0f;
            if (zoom < best)
                zoom = best;
        }
    }
    Vec4 eye(cur->pos.x, cur->pos.y, cur->pos.z);
    float *sw = &sway.swayX;
    sway.Step(g_burialSwayStep * g_camTimeScale);
    float amp = (zoom + 0.01f) * 3.1415927f * g_burialSwayAmplitude;
    M34 m;
    _ZN5Mat3411SetIdentityEv(&m);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(cur->at.z).a, 0, 1);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(amp * sway.swayX + cur->at.x).a, 1, 2);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, Rad(amp * sw[1] + cur->at.y).a, 2, 0);
    Vec4 out;
    BView *v = View();
    Mat34ToEulerDup(&out, &m, 4);
    BPoint *g = cur;
    v->lookAngles.x = out.x;
    v->lookAngles.y = out.y;
    v->lookAngles.z = out.z;
    zoom *= g_burialZoomDecay;
    BView *u = View();
    u->pos.x = eye.x;
    u->pos.y = eye.y;
    u->pos.z = eye.z;
    u->halfFov = g->fov * 0.5f * 0.5f;
    u->lensScale = 1.0f / TanRational(u->halfFov);
    BView *w = View();
    BCar *c = Car();
    w->lapsDone = c->lapsDone;
    w->eyeKept = w->eye;
    w->fov = w->halfFov + w->halfFov;
}

/* @implements 0x0f2de0 us _ZN7CamCtrl10CCamBurial4StopEv
   WHAT IT DOES: Stops the camera: nothing to do. */
void CCamBurial::Stop()
{
}

/* @implements 0x0f2de8 us _ZN7CamCtrl10CCamBurial19IsFollowedCarInViewEv
   WHAT IT DOES: Returns 1 when a point is chosen, in use, and the followed car is closer to
   its camera than the in-view distance. */
int CCamBurial::IsFollowedCarInView()
{
    BPoint *e = cur;
    if (e && e->inUse) {
        Vec4 p = ((BCar *)param.v[2])->Pos();
        Vec4 q(e->pos.x, e->pos.y, e->pos.z);
        p -= q;
        if (Vec3LengthInl(&p) < g_burialInViewRange)
            return 1;
    }
    return 0;
}

}

/* The camera's speed tuning, in run time units. */
float g_burialFastSpeed = g_speedUnitFactor * 105.0f;
float g_burialSlowSpeed = g_speedUnitFactor * 75.0f;

/* @implements 0x0f2eac us __static_initialization_and_destruction_0
   WHAT IT DOES: Converts the camera's tuning values at start up. */
/* @implements 0x0f2efc us _GLOBAL__I
   WHAT IT DOES: Runs the above. */

namespace CamCtrl {
/* @implements 0x0f2f1c us _ZN7CamCtrl10CCamBurialD1Ev
   WHAT IT DOES: Complete object destructor (inline, emitted with the vtable): restores the
   base vtable. */
/* @implements 0x0f2f2c us _ZN7CamCtrl10CCamBurialD0Ev
   WHAT IT DOES: Deleting destructor: restores the base vtable and frees the object. */
/* @implements 0x0f2f54 us _ZN7CamCtrl10CCamBurial4StepEv
   WHAT IT DOES: Shows the camera: nothing to do (inline, emitted with the vtable). */
}
