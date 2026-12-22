/* The TV style replay camera, CamCtrl::CCamTV (retail 0x07f600 to 0x081dcc): its reset, the
   static tuning values built at start up from the unit conversions, and the inline
   destructors emitted with its vtable. */

/* Degrees to radians, and the speed unit conversion. */
extern float g_degToRad;
extern float g_speedUnitFactor;

/* The course collision areas of the map manager. */
struct CourseAreas {
    int WrapIndex(int pos);
    float WrapDistance(float pos);
    int FindNearestPointBetween(int a, int b, float x, float z);
    void GetRoadPosition(float fx, float fz, float *x, float *y, float *z) __asm__("_ZN11CourseAreas15GetRoadPositionEPfS0_S0_ff");
    void ProjectOnRoad(int n, float *side, float *pos, float x, float z);
    int road;
    int danmen;
    int length;
};

/* The camera sway: eight arms stepped each frame (its own object file). */
struct CamSway {
    void SetDefault();
    void Step(float t);
    int armCount;
};

namespace CamCtrl {
union Angle;
}
extern "C" CamCtrl::Angle *WrapAngleSplitTurn(CamCtrl::Angle *);
/* The eased ramp of x over [0, 1]. */
extern "C" float HalfSineRamp(float x);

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

enum { VX, VY, VZ, VW };
struct Vec4 {
    float v[4];
    void operator+=(const Vec4 &o)
    {
        v[VX] += o.v[VX];
        v[VY] += o.v[VY];
        v[VZ] += o.v[VZ];
    }
};

/* Takes the point x, y, z off v, one coordinate after the other. */
static inline void ctv01_Less(Vec4 &v, const float &x, const float &y, const float &z)
{
    v.v[VX] -= x;
    v.v[VY] -= y;
    v.v[VZ] -= z;
}

/* A vector scaled, as a point (w = 1). */
static inline Vec4 operator*(float t, const Vec4 &v)
{
    Vec4 r;
    r.v[VX] = t * v.v[VX];
    r.v[VY] = t * v.v[VY];
    r.v[VZ] = t * v.v[VZ];
    r.v[VW] = 1.0f;
    return r;
}

/* The sum and difference of two vectors, as points (w = 1). */
static inline Vec4 operator+(const Vec4 &a, const Vec4 &b)
{
    Vec4 r;
    r.v[VX] = a.v[VX] + b.v[VX];
    r.v[VY] = a.v[VY] + b.v[VY];
    r.v[VZ] = a.v[VZ] + b.v[VZ];
    r.v[VW] = 1.0f;
    return r;
}
static inline Vec4 operator-(const Vec4 &a, const Vec4 &b)
{
    Vec4 r;
    r.v[VX] = a.v[VX] - b.v[VX];
    r.v[VY] = a.v[VY] - b.v[VY];
    r.v[VZ] = a.v[VZ] - b.v[VZ];
    r.v[VW] = 1.0f;
    return r;
}

/* The same with the other point given by its coordinates. */
static inline Vec4 Minus(const Vec4 &a, const float &x, const float &y, const float &z)
{
    Vec4 r;
    r.v[VX] = a.v[VX] - x;
    r.v[VY] = a.v[VY] - y;
    r.v[VZ] = a.v[VZ] - z;
    r.v[VW] = 1.0f;
    return r;
}
static inline Vec4 Plus(const Vec4 &a, const float &x, const float &y, const float &z)
{
    Vec4 r;
    r.v[VX] = a.v[VX] + x;
    r.v[VY] = a.v[VY] + y;
    r.v[VZ] = a.v[VZ] + z;
    r.v[VW] = 1.0f;
    return r;
}

/* A car's replay camera data. */
struct TVCar {
    char p0[12];
    float courseHeight;
    float pos;
    float side;             /* place across the course */
    char p24[60];
    int lapsDone;
};
struct TVOwner {
    char p0[144];
    Vec4 pos;
    Vec4 *Pos() { return &pos; }
    char p160[48];
    struct {
        int v[4];
    } rot;
    void *State() { return &rot; }
    char p224[1904];
    TVCar car;
};

/* A shot's look: on, a mode, and its two turn angles. */
struct TVLook {
    int on;
    int mode;
    float start;
    float fov;
    float a, b;
    float startAngle;
};

/* A shot's eased move: frames to speed up, at speed and to slow down, its start time and
   end, and whether it keeps its value. */
struct TVMove {
    int cruise;
    int accel;
    int decel;
    float start;
    float target;
    int keep;
};

/* A shot's zoom: frames to ease in, frames to blend the aim back, its value and start. */
struct TVZoom {
    int frames;
    int blend;
    float value;
    float start;
};

/* A shot's eased turn of the aim: frames at speed, to speed up and to slow down, its start
   time, the aim's distance, the start and end of its two angles, and which way the second
   angle turns (on: up, off: down). */
struct TVTurn {
    int cruise;
    int accel;
    int decel;
    float start;
    float dist;
    float a0, a1;
    float b0, b1;
    int up;
};

/* A camera shot. */
struct TVPoint {
    char p0[12];
    float x, y, z;
};
struct Vec3 {
    float x, y, z;
};
/* A shot's eased glide: frames at speed, to speed up and to slow down, its start time,
   whether the target is still to be put on the course, the target, and whether it keeps
   the current position as its start. */
struct TVGlide {
    int cruise;
    int accel;
    int decel;
    float start;
    int retarget;
    Vec3 tgt;
    int keep;
};
struct TVShot {
    char p0[8];
    int fixed;
    Vec3 pos;
    char p24[16];
    char ramp[16];
    /* The shot's look: on, a mode, and its two turn angles. */
    TVLook look;
    /* The shot's zoom: frames to ease to its value (negative: none), frames to blend the
       aim back, the value and its start time. */
    TVZoom zoom;
    TVMove move;
    /* The shot's glide to its target. */
    TVGlide glide;
    /* The shot's turn of the aim. */
    TVTurn turn;
    /* The sway's and the shake's strengths, and the aim's three turn angles. */
    float sway[3];
    float shake[4];
    float ang[3];
    float lookHeight;
    float fixedCoursePos;
    /* Where the look point comes from: the shot position, the followed object or lookPoint. */
    int lookFrom;
    Vec3 lookPoint;
    float fovOffset;
    int keepLevel;
    float lensParam;
    int viewValue276;
    char p280[4];
    int cameraValue284;
    float followDistance;
    char p292[12];
    int cameraValue304;
    char p308[4];
};

typedef ::CourseAreas CourseAreas;
struct MapMgr {
    CourseAreas *Areas() { return &areas; }
    char p0[12240];
    CourseAreas areas;
};

/* The course's TV camera data: per lap, a list of shots and their start times. */
struct TVCameraData;

/* The extended parameter block of a TV camera. */
struct TVParam {
    CamParam base;
    TVCameraData *cameraData;
};

/* A sub-object of the camera with a reset method elsewhere. */
typedef ::CamSway TVTimer;


/* An angle, passed by value in an integer register. */
union Angle {
    float f;
    int i;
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

/* The lens data of the camera's view. */
struct TVView {
    float px, py, pz;
    char p12[468];
    float halfFov;
    float aspect;
    float nearDistance;
    char p492[4];
    float lensScale;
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
    float keptX, keptY, keptZ;
    char p700[4];
    float coursePos;
    float fov;
    float lensParam;
    int keepLevel;
    char p720[16];
    float lensValue736;
    int shotValue740;
    float followDistance;
};

class CCamTV : public CCamProto {
public:
    TVShot *SearchTVCameraData();
    void ResetGlide();
    void StepGlide();
    void StepTurn();
    void ResetSway();
    void StepLookBlend();
    void StepZoom();
    void UpdateShake(struct Mat34 *out, float t, float ry, float rx, float lim);
    void StepMove();
    float StepTiming();
    void PlaceFixedShot();
    void UpdateSway(struct Mat34 *out, float t, float ry, float rx);
    void ResetProgress();
    void Aim();

    virtual ~CCamTV() {}
    virtual void Set(const CamParam *p);
    virtual void Reset();
    virtual void Start(int *arg);
    virtual void ApplyToView();
    virtual void Step();
    virtual void Stop();

    void ResetShake();
    void AimChange();
    void ResetLookAngle();
    void DebugDisplay();
    void EndStepNothing1();
    void EndStepNothing2();
    void InitTurn();
    Vec4 LookAheadOffset();
    Vec4 &ShotPos() { return shotPos; }
    Vec4 &LookPos() { return look; }
    Vec4 &LookRot() { return aim; }

    TVCameraData *shotData;
    TVShot *shot;
    TVCar *car;
    TVTimer t40;
    char p44[192];
    float sway1X, sway1Y;
    TVTimer t244;
    char p248[192];
    float swayX, swayY;
    int frames;
    char p452[12];
    Vec4 shotPos;
    Vec4 look;
    Vec4 aim;
    float fieldOfView;
    float coursePos;
    float lensParam;
    float viewValue524;
    float fullFov;
    float shotCoursePos;
    int clearedAtSet536;
    int shotValue540;
    int lapsWrapped;
    int cut;
    char p552[4];
    int keepLevel;
    int shotValue560;
    char p564[12];
    Vec4 lookDir;
    float lookShare;
    float zoomShare;
    float lensSaved;
    int zoomFrame;
    int blendFrame;
    int lookBlend;
    int lookHold;
    char p620[4];
    struct Quad {
        int v[4];
    };
    Vec4 aimDir, aimTarget;
    float rampValue;
    float lookAheadScale;
    char p664[8];
    Vec4 glidePos;
    int glideFrame;
    Angle turnAngleA;
    Angle turnAngleB;
    int turnFrame;
    float shakeMix;
    float shakeBase;
    float progress;
    float shakeFade;
    float shakeFromAim;
    int moveFrame;
    float lookAngle;
    float savedLensParam;
    float period;
    int timedMode;
    int shotChanged;
    int shotIndex;
    int fixedMode;
    char p756[12];
    Quad ownerFrame;
};

}

extern CamCtrl::MapMgr g_mapManager;

/* The three fixed shots: the two selectable ones and the one before the start. */
extern CamCtrl::TVShot g_tvFixedShots[2];
extern const CamCtrl::TVShot g_tvStartShot;
/* The current lap, and the race time. */
extern int g_tvLap;
extern float g_tvClock;
extern "C" int iprintf(const char *, ...);
extern "C" void exit(int) __attribute__((noreturn));

namespace CamCtrl {

/* @implements 0x07f600 us _ZN7CamCtrl6CCamTV3SetEPKNS_8CamParamE
   WHAT IT DOES: Sets the camera up from a parameter block: the base parameters, the car
   followed and its position, the first shot (its position snapped to the course when the
   shot is not fixed, and its target likewise), then resets every part of the camera and
   finds the course area 1000 units either side of the car. */
void CCamTV::Set(const CamParam *cp)
{
    const TVParam *p = (const TVParam *)cp;
    TVShot *s;
    int pos, a, b;
    CCamProto::Set(cp);
    CourseAreas *areas = g_mapManager.Areas();
    shotData = p->cameraData;
    car = &((TVOwner *)param.v[2])->car;
    coursePos = car->pos;
    shotCoursePos = car->pos;
    lapsWrapped = car->lapsDone;
    frames = 0;
    s = SearchTVCameraData();
    shot = s;
    period = (float)areas->length * 0.5f;
    if (s->fixed == 1) {
        float tmp;
        areas->GetRoadPosition(s->pos.x, s->pos.z, &s->pos.x, &tmp, &s->pos.z);
        shot->fixed = 0;
    } else {
        shotPos.v[VX] = s->pos.x;
        shotPos.v[VY] = s->pos.y;
        shotPos.v[VZ] = s->pos.z;
    }
    TVGlide *g = &shot->glide;
    if (g->retarget != 0) {
        float tmp;
        g_mapManager.Areas()->GetRoadPosition(g->tgt.x, g->tgt.z, &g->tgt.x, &tmp, &g->tgt.z);
        g->retarget = 0;
    }
    ResetGlide();
    StepGlide();
    InitTurn();
    StepTurn();
    ResetSway();
    ResetShake();
    lookShare = 0;
    zoomShare = 0;
    ResetProgress();
    Aim();
    aimTarget = aimDir;
    viewValue524 = 1.0f;
    lensParam = 0;
    pos = (int)car->pos;
    shot = 0;
    shotValue540 = 0;
    clearedAtSet536 = 0;
    keepLevel = 0;
    shotValue560 = 0;
    timedMode = 0;
    shotIndex = 0;
    fixedMode = 0;
    a = pos - 1000;
    b = pos + 1000;
    a = areas->WrapIndex(a);
    b = areas->WrapIndex(b);
    shotCoursePos = (float)areas->FindNearestPointBetween(a, b, shotPos.v[VX], shotPos.v[VZ]);
}

/* @implements 0x07f818 us _ZN7CamCtrl6CCamTV5ResetEv
   WHAT IT DOES: Resets the camera as the base camera does. */
void CCamTV::Reset()
{
    CCamProto::Reset();
}

/* @implements 0x0802f0 us _ZN7CamCtrl6CCamTV4StopEv
   WHAT IT DOES: Stops the camera: clears a flag on the object it follows. */
void CCamTV::Stop()
{
    ((int *)param.v[0])[185] = 0;
}

/* @implements 0x0802fc us _ZN7CamCtrl6CCamTV18SearchTVCameraDataEv
   WHAT IT DOES: Finds the shot to show (CCamTV::SearchTVCameraData): one of the two fixed
   shots when the camera is in a fixed mode, the start shot before the first lap, else the
   first entry of the lap's shot list whose time is not yet reached (or is negative). Notes
   whether the shot changed since the last search. Stops the game on a lap past 6. */
TVShot *CCamTV::SearchTVCameraData()
{
    if (fixedMode == 1)
        return &g_tvFixedShots[0];
    if (fixedMode == 2)
        return &g_tvFixedShots[1];
    int lap = g_tvLap;
    if (lap == 0)
        return (TVShot *)&g_tvStartShot;
    if (lap < 7) {
        int base = (int)shotData;
        int i = 0;
        int *e = (int *)(*(int *)(base + 32 + lap * 8) + base);
    next:
        if (0.0f <= *(float *)&e[2] && *(float *)&e[2] < g_tvClock) {
            i++;
            e += 2;
            goto next;
        }
        if (i != shotIndex)
            shotChanged = 1;
        else
            shotChanged = 0;
        TVShot *r = (TVShot *)(e[1] + base);
        shotIndex = i;
        return r;
    }
    iprintf("!!!ERROR!!! No Such Data Lap %d @CCamTV::SearchTVCameraData\n", lap);
    exit(1);
}

/* @implements 0x080b48 us _ZN7CamCtrl6CCamTV10ResetGlideEv
   WHAT IT DOES: Clears a counter. */
void CCamTV::ResetGlide()
{
    glideFrame = 0;
}

/* @implements 0x081604 us _ZN7CamCtrl6CCamTV13ResetProgressEv
   WHAT IT DOES: Clears two words. */
void CCamTV::ResetProgress()
{
    progress = 0;
    shakeMix = 0;
}

/* @implements 0x0817e0 us _ZN7CamCtrl6CCamTV9ResetSwayEv
   WHAT IT DOES: Resets the sub-object at 244. */
void CCamTV::ResetSway()
{
    t244.SetDefault();
}

/* @implements 0x081360 us _ZN7CamCtrl6CCamTV10ResetShakeEv
   WHAT IT DOES: Resets the sub-object at 40 and clears a word. */
void CCamTV::ResetShake()
{
    t40.SetDefault();
    shakeFade = 0;
}

}

/* The time scale, pi, and the sway unit (one over 32768). */
extern float g_camTimeScale;
extern float g_pi;
extern float g_swayUnitToRadian;
/* Frames per unit of the shot moves. */
extern float g_shotFrameStep;

namespace CamCtrl {

/* An angle kept in range by WrapAngleSplitTurn; zero by default. */
union EAngle {
    float a;
    EAngle() : a(0) {}
    EAngle(float r) : a(r) { WrapAngleSplitTurn((Angle *)this); }
};

/* Euler angles with their axis order. */
struct Euler {
    EAngle a[3];
    int order;
    Euler(EAngle x, EAngle y, EAngle z, int o)
    {
        a[0] = x;
        a[1] = y;
        a[2] = z;
        order = o;
    }
};

/* The 3x3 matrix with rows padded to four floats. */
struct Mat34 {
    float m[3][4];
};

}

extern "C" void _ZN5Mat34C1ERK5Euler(CamCtrl::Mat34 *m, const CamCtrl::Euler &e);

namespace CamCtrl {

/* @implements 0x08140c us _ZN7CamCtrl6CCamTV11UpdateShakeEPNS_5Mat34Effff
   WHAT IT DOES: Advances the camera shake by t and builds the shake rotation: the shake
   strength (blended from the values at 720 and 708 by 704, over lim times 0.03 and at
   most 1) eased and scaled by the shake's fade-in at 716, turns the shake's two components
   by rx and ry into angles (order 4) in out; then fades the shake in a step (0.2 of the
   time scale) up to 1. */
void CCamTV::UpdateShake(Mat34 *out, float t, float ry, float rx, float lim)
{
    float x = shakeFromAim * (1.0f - shakeMix);
    x = x + shakeBase * shakeMix;
    float l = lim * 0.03f;
    if (l < x)
        x = 1.0f;
    else
        x = x / l;
    x = HalfSineRamp(x) * shakeFade * 16.0f * g_pi * g_swayUnitToRadian;
    t40.Step(t * g_camTimeScale);
    float *sw = &sway1X;
    Mat34 m;
    _ZN5Mat34C1ERK5Euler(&m, Euler(EAngle(rx * sway1X * x), EAngle(ry * sw[1] * x), EAngle(0.0f), 4));
    *out = m;
    shakeFade = shakeFade + g_camTimeScale * 0.2f;
    if (1.0f < shakeFade)
        shakeFade = 1.0f;
}

/* @implements 0x0817fc us _ZN7CamCtrl6CCamTV10UpdateSwayEPNS_5Mat34Efff
   WHAT IT DOES: Advances the camera sway by t and builds the sway rotation: the sway's two
   components scaled by rx and ry into angles (16 sway units to the radian step), turned
   about the first two axes (order 4) into out. */
void CCamTV::UpdateSway(Mat34 *out, float t, float ry, float rx)
{
    t244.Step(t * g_camTimeScale);
    float ax = rx * swayX * 16.0f * g_pi * g_swayUnitToRadian;
    float ay = ry * swayY * 16.0f * g_pi * g_swayUnitToRadian;
    Mat34 m;
    _ZN5Mat34C1ERK5Euler(&m, Euler(EAngle(ax), EAngle(ay), EAngle(0.0f), 4));
    *out = m;
}

/* @implements 0x081944 us _ZN7CamCtrl6CCamTV8StepMoveEv
   WHAT IT DOES: Runs the shot's eased move once its start time comes round (time wrapped
   by twice the period at 736, or at once in the timed mode at 740): counts the move's
   frame up by 5 to its end, starts the value from the look's base, and adds this frame's
   share of the distance: ramping up over the speed-up frames, full while at speed, and
   ramping down over the slow-down frames.
   HOW: the slow-down share is made in steps in one variable. */
void CCamTV::StepMove()
{
    TVMove *m = &shot->move;
    TVLook *lk = &shot->look;
    if (m->cruise == 0)
        return;
    float d = g_tvClock - m->start;
    while (d < 0.0f)
        d += period * 2.0f;
    if ((timedMode != 0 && m->start <= g_tvClock) || d <= period) {
        if (moveFrame == 0 && m->keep == 0)
            lookAngle = lk->startAngle;
        int total = m->cruise + m->accel + m->decel;
        if (moveFrame < total) {
            moveFrame += 5;
            if (total < moveFrame)
                moveFrame = total;
        }
        int t = moveFrame;
        float sp = (m->target - lk->startAngle) /
                   (((float)(m->accel + m->decel) * 0.5f + (float)m->cruise) / g_shotFrameStep);
        if (t < m->accel)
            lookAngle += sp * ((float)t / (float)m->accel);
        else if (t < m->accel + m->cruise)
            lookAngle += sp;
        else {
            float f = (float)(t - m->accel - m->cruise);
            f /= (float)m->decel;
            f = 1.0f - f;
            lookAngle += sp * f;
        }
    }
}

/* @implements 0x081938 us _ZN7CamCtrl6CCamTV14ResetLookAngleEv
   WHAT IT DOES: Clears two words. */
void CCamTV::ResetLookAngle()
{
    moveFrame = 0;
    lookAngle = 0;
}

}

extern "C" {
void Vec3NormalizeInl(CamCtrl::Vec4 *out, void *in);
float Vec3LengthInl(CamCtrl::Vec4 *v);
}
extern float g_aimChangeScale;
extern float g_tvSpeedUnit;
struct Ramp;
extern "C" float _Z8ReadRampP4Rampf(Ramp *r, float x);
// Declared void here (the body returns out): an unused v0 result held v0 over the next insn
// in local-alloc and swapped LookAheadOffset's two %hi registers.
extern "C" void GetCarCourseDirection(float *out, void *c, const float *d);
struct Tune;
extern Tune g_tvRampFar;
extern Tune g_tvRampNear;
/* The zoom ramp over distance. */
extern Ramp g_tvLookRamp;
/* The camera's height above the car. */
extern float g_cameraHeight;
extern "C" void _Z10RotatePair5AngleRfS0_(CamCtrl::Angle a, float *x, float *y);
extern "C" CamCtrl::Vec4 QuatRotateVector(const void *q, const CamCtrl::Vec4 *b);

namespace CamCtrl {

/* @implements 0x08138c us _ZN7CamCtrl6CCamTV9AimChangeEv
   WHAT IT DOES: The distance between the two stored positions, scaled. */
void CCamTV::AimChange()
{
    Vec4 a, b;
    Vec3NormalizeInl(&a, &aimDir);
    Vec3NormalizeInl(&b, &aimTarget);
    a.v[VX] = a.v[VX] - b.v[VX];
    a.v[VY] = a.v[VY] - b.v[VY];
    a.v[VZ] = a.v[VZ] - b.v[VZ];
    shakeFromAim = Vec3LengthInl(&a) * g_aimChangeScale;
}

/* @implements 0x0803dc us _ZN7CamCtrl6CCamTV12DebugDisplayEv
   WHAT IT DOES: Debug display of the camera state (compiled out). */
void CCamTV::DebugDisplay()
{
}

/* @implements 0x0803e4 us _ZN7CamCtrl6CCamTV15LookAheadOffsetEv
   WHAT IT DOES: The camera's aim offset: the course direction at the car, looking ahead by
   the shot's ramp read at the value at 656, scaled by half of 80 over the speed unit (at
   most 1, which is kept at 660). */
Vec4 CCamTV::LookAheadOffset()
{
    float d = _Z8ReadRampP4Rampf((Ramp *)((char *)shot + 40), rampValue);
    Vec4 v;
    GetCarCourseDirection(&v.v[VX], car, &d);
    float k = 80.0f / g_tvSpeedUnit;
    Vec4 r = v;
    if (1.0f < k)
        k = 1.0f;
    lookAheadScale = k;
    float h = k * 0.5f;
    r.v[VX] *= h;
    r.v[VY] *= h;
    r.v[VZ] *= h;
    return r;
}

/* Makes v the point x, y, z. */
static inline void ctv01_SetPoint(Vec4 &v, float x, float y, float z)
{
    v.v[VX] = x;
    v.v[VY] = y;
    v.v[VZ] = z;
    v.v[VW] = 1.0f;
}

/* The point x, y, z. */
static inline Vec4 ctv01_Point(float x, float y, float z)
{
    Vec4 r;
    r.v[VX] = x;
    r.v[VY] = y;
    r.v[VZ] = z;
    r.v[VW] = 1.0f;
    return r;
}

/* The followed car's position, as the car keeps it (a type of its own, not the camera's Vec4). */
struct ctv01_Owner {
    char p0[144];
    Vec3 pos;
};

/* RotatePair (src/system/Vector3.cpp). */
void ctv01_TurnPair(Angle a, float *x, float *y) __asm__("_Z10RotatePair5AngleRfS0_");

/* Makes v the point (0, 0, -1). */
static inline void ctv01_SetBack(Vec4 &v)
{
    ctv01_SetPoint(v, 0.0f, 0.0f, -1.0f);
}

/* @draft 0x0804bc us _ZN7CamCtrl6CCamTV3AimEv
   WHAT IT DOES: Aims the camera: the followed object's position less the shot position
   (the height raised by 350, the car's and the shot's heights, then halved) and its
   length; then, when the shot has a look set, its mode and a unit vector turned by the
   shot's two angles, carried into the object's frame for mode 2.
   HOW: the look direction is set as a point (straight back, w = 1), turned in place, and the
   carried one is assigned to the member itself.
   REMAINING DIFFERENCE: 4 words: v0 and v1 are swapped in the last test of the shot's kind (retail
   has the shot in v1, the 2 in v0 and the kind in a1).
   WHAT IT NEEDS: exactly one insn between the loads of the shot and of its kind when local-alloc runs
   (the 2 does not count, it is moved down to the branch first). None: the shot takes v0, as here. Two:
   the shot takes a1 and the kind v1. Here sched1 issues both lifted arguments of the last call (a2, a0)
   ahead of the shot: priority 7 against 6. So either one argument is issued before the shot and one
   after it (both at 6), or something else stands between the loads and is gone after reload.
   MEASURED: an arm of the call that ends in a jump is not the answer, as was written here before: both
   arguments then fall between the loads (`lookBlend = 0` in an else arm: shot a1, kind v1).
   TRIED, same 4 words: a local or the look's pointer cleared in an else arm of either test,
   a switch (also with the other kinds named), early returns, a local shot, a
   named result, a second reference to the direction, a quaternion operator returning the vector, the
   look part as a member of its own, an int result of RotatePair.
   TRIED, further off: result through a pointer (10), both turns in one inline (35), a conditional
   expression or an inline returning the vector (460 bytes), lookBlend stored in both arms (424
   bytes), an int result with a return in the else arm (436 bytes, two callers lost).
   An else arm that copies lookDir onto itself: through two references or pointers of an inline helper
   the compiler drops the arm before sched1 (10 words); through one reference its stores stay (448
   bytes). The call written in both arms of a test on the look's mode: 424 bytes.
   A braced vector after the call, for a compiled out drawing helper: its stores stay (464 bytes).
   An else arm that stores rampValue or lookBlend again: the store stays (424 bytes), since its label
   makes the pass after reload forget what memory holds. lookDir = lookDir in the else arm of the last
   test, the angles or the car's rotation as objects of their own: the same 4 words.
   An arm that combine or regmove empties is no answer: regmove is followed by a flow graph cleanup, so the
   arm must still hold an instruction at sched1.
   Written again from the listing alone, the plain form gives the same 4 words. Also the same 4: a float
   result with nothing returned at the end (the callers stay exact; an int, bool or reference result
   loses two), the carried direction as a const local, a const result of QuatRotateVector or of an inline
   around it. Further off: the look distance returned from the arm without a look (428 bytes), the
   carried direction stored twice (432; its w alone twice, 10 words), the direction made as a point and
   assigned (472). A returned value leaves its USE and CLOBBER in the block behind the arm, which does
   not reach the arm: float with nothing returned, the same 4; float returned only without a look, 428;
   int, a reference or this returned at the end, 424, two callers lost.
   Also the same 4: the test of the kind in an inline that returns true or false, the result through a
   pointer to a local. Further off: that inline as one expression (6), one variable for both reads of
   the shot (10) or for the look and the kind (9), an inline that does the test and the turn (424).
   WAITS: no
   entry: this; exit: aimDir, rampValue, lookBlend and, with a look, lookHold and lookDir set */
void CCamTV::Aim()
{
    aimDir = *((TVOwner *)param.v[2])->Pos();
    aimDir.v[VY] = (aimDir.v[VY] + (g_cameraHeight + car->courseHeight + shot->lookHeight)) * 0.5f;
    ctv01_Less(aimDir, shotPos.v[VX], shotPos.v[VY], shotPos.v[VZ]);
    rampValue = Vec3LengthInl(&aimDir);
    TVLook *lk = &shot->look;
    lookBlend = lk->on;
    if (lookBlend != 0) {
        ctv01_SetBack(lookDir);
        lookHold = lk->mode;
        ctv01_TurnPair(Rad(lk->a).a, &lookDir.v[VY], &lookDir.v[VZ]);
        ctv01_TurnPair(Rad(lk->b).a, &lookDir.v[VZ], &lookDir.v[VX]);
        if (shot->fixed == 2)
            lookDir = QuatRotateVector(((TVOwner *)param.v[2])->State(), &lookDir);
    }
}

/* @implements 0x081610 us _ZN7CamCtrl6CCamTV10StepTimingEv
   WHAT IT DOES: Steps the shot's timing from the frame count at 448: the eased progress
   over 600 frames (kept at 712), the span left after the two offsets, the previous zoom
   saved; eases the value at 512 toward the distance ramp (near or far set by 40000) over
   the first 150 frames, and returns the zoom: easing in over the first 150 frames, out
   until 750, scaled by the distance ramp (0 before the start and after 750).
   HOW: x and n are worked on in place, one operation a statement; each distance ramp has a call
   of its own, which the compiler joins. */
float CCamTV::StepTiming()
{
    progress = (float)frames / 600.0f;
    if (progress < 0.0f)
        progress = 0.0f;
    else if (1.0f < progress)
        progress = 1.0f;
    progress = HalfSineRamp(progress);
    float k = 1.0f - (lookShare + zoomShare);
    shakeBase = shakeFromAim;
    shakeMix = 0;
    if (0 < frames) {
        float d = rampValue;
        float a;
        if (40000.0f < d)
            a = _Z8ReadRampP4Rampf((Ramp *)&g_tvRampFar, d);
        else
            a = _Z8ReadRampP4Rampf((Ramp *)&g_tvRampNear, d);
        float x = (float)frames;
        x /= 150.0f;
        if (1.0f < x)
            x = 1.0f;
        x = HalfSineRamp(x);
        x *= k;
        fieldOfView = a * x + fieldOfView * (1.0f - x);
        int c = frames;
        float n = (float)c;
        if (c < 150) {
            n /= 150.0f;
            n = HalfSineRamp(n) * k;
            return n * _Z8ReadRampP4Rampf(&g_tvLookRamp, rampValue);
        }
        if (c < 750) {
            n -= 150.0f;
            n /= 600.0f;
            n = 1.0f - HalfSineRamp(n);
            n *= k;
            return n * _Z8ReadRampP4Rampf(&g_tvLookRamp, rampValue);
        }
    }
    return 0.0f;
}

/* @implements 0x080660 us _ZN7CamCtrl6CCamTV13StepLookBlendEv
   WHAT IT DOES: Runs the shot's look blend: while the look is on and its time has come
   round, first counts down the hold at 616 and then the blend at 612 by 5 frames; the
   eased share left (kept at 592) mixes the look direction at 576 with the camera's
   own direction (normalised, or straight ahead when it has no length) into 624, and
   sets the look angle at 728 and blends half the look's value into 512.
   HOW: the camera's own direction is added to the look direction in place, one coordinate
   stored before the next is read.
   WAITS: no
   entry: this; exit: lookShare and, while blending, aimDir, lookAngle and fieldOfView set */
void CCamTV::StepLookBlend()
{
    TVLook *lk = &shot->look;
    if (lookBlend != 0) {
        float d = g_tvClock - lk->start;
        while (d < 0.0f)
            d += period * 2.0f;
        if ((timedMode != 0 && lk->start <= g_tvClock) || d <= period) {
            if (0.0f < (float)lookHold) {
                lookHold -= 5;
            } else {
                lookBlend -= 5;
                if (lookBlend < 0)
                    lookBlend = 0;
            }
        }
        lookShare = HalfSineRamp((float)lookBlend / (float)lk->on);
        Vec4 dir = aimDir;
        float len = Vec3LengthInl(&dir);
        if (len <= 0.0f) {
            ctv01_SetPoint(dir, 0.0f, 0.0f, 0.0f);
        } else {
            dir.v[VX] /= len;
            dir.v[VY] /= len;
            dir.v[VZ] /= len;
        }
        float share = lookShare;
        aimDir = share * lookDir;
        aimDir += (1.0f - share) * dir;
        lookAngle = lookShare * lk->startAngle;
        fieldOfView = lk->fov * 0.5f * lookShare + fieldOfView * (1.0f - lookShare);
    } else {
        lookShare = 0.0f;
    }
}

/* @implements 0x0808d0 us _ZN7CamCtrl6CCamTV8StepZoomEv
   WHAT IT DOES: Runs the shot's zoom once its start time comes round (time wrapped by twice
   the period at 736, or at once in the timed mode at 740); otherwise clears the zoom state.
   On its first frame keeps the lens value at 600; a negative frame count restores it.
   Otherwise counts the zoom frame at 604 up by 5 to its end and eases the lens value at 512
   toward half the zoom's value by the eased share (kept at 596). Then counts the blend frame
   at 608 up by 5 to its end and moves the aim at 624 back toward the one at 640 by the eased
   share; once the blend is over the aim is the one at 640. */
void CCamTV::StepZoom()
{
    TVZoom *z = &shot->zoom;
    if (z->frames != 0) {
        float d = g_tvClock - z->start;
        while (d < 0.0f)
            d += period * 2.0f;
        if ((timedMode != 0 && g_tvClock < z->start) || period < d) {
            zoomFrame = 0;
            blendFrame = 0;
            zoomShare = 0;
        } else {
            if (zoomFrame == 0)
                lensSaved = fieldOfView;
            if (z->frames < 0) {
                zoomFrame = -1;
                fieldOfView = lensSaved;
            } else {
                if (zoomFrame < z->frames) {
                    zoomFrame += 5;
                    if (z->frames < zoomFrame)
                        zoomFrame = z->frames;
                }
                zoomShare = HalfSineRamp((float)zoomFrame / (float)z->frames);
                fieldOfView = z->value * 0.5f * zoomShare + fieldOfView * (1.0f - zoomShare);
            }
            if (blendFrame < z->blend) {
                blendFrame += 5;
                if (z->blend < blendFrame)
                    blendFrame = z->blend;
                zoomShare = HalfSineRamp((float)blendFrame / (float)z->blend);
                Vec4 v = Minus(aimDir, aimTarget.v[VX], aimTarget.v[VY], aimTarget.v[VZ]);
                aimDir = Plus((1.0f - zoomShare) * v, aimTarget.v[VX], aimTarget.v[VY], aimTarget.v[VZ]);
            } else {
                aimDir = aimTarget;
            }
        }
    } else {
        zoomShare = 0;
    }
}

}

/* The followed car's matrix, and a point carried by a matrix. */
namespace Car {
struct Mat43p {
    float m[4][4];
};
class CCarBufferPSP {
public:
    Mat43p GetMatrix() const __asm__("_ZNK3Car13CCarBufferPSP9GetMatrixEv");
};
}
extern "C" void Vec3SetTransformedPointMat43pWrap(CamCtrl::Vec4 *out, Car::Mat43p *m, CamCtrl::Vec4 *v);

namespace CamCtrl {

/* The point v carried by the matrix m. */
static inline Vec4 ctv01_Carry(const Car::Mat43p &m, const Vec4 &v)
{
    Vec4 r;
    Vec3SetTransformedPointMat43pWrap(&r, (Car::Mat43p *)&m, (Vec4 *)&v);
    return r;
}

/* @implements 0x080b50 us _ZN7CamCtrl6CCamTV9StepGlideEv
   WHAT IT DOES: Runs the shot's glide once its start time comes round (time wrapped by
   twice the period at 736, or at once in the timed mode at 740): on its first frame (unless
   the glide keeps the current position) starts the glide position at 672 from the shot
   position, carried by the car's matrix for a car-relative shot; counts the glide frame at
   688 up by 5 to its end; takes the speed toward the target (the distance over the glide's
   frames counting the ease frames as half), carried into the car's frame for a
   car-relative shot; and moves the glide position by the speed, eased up over the speed-up
   frames and down over the slow-down frames. The shot position follows it.
   HOW: each carry has its own point and matrix; the speed is written through a reference, so its
   address is made for the first frame's carry too.
   WAITS: no
   entry: this; exit: glideFrame, glidePos and shotPos stepped */
void CCamTV::StepGlide()
{
    TVGlide *g = &shot->glide;
    if (g->cruise != 0) {
        float d = g_tvClock - g->start;
        while (d < 0.0f)
            d += period * 2.0f;
        if ((timedMode != 0 && g->start <= g_tvClock) || d <= period) {
            if (glideFrame == 0 && g->keep == 0) {
                if (shot->fixed == 2) {
                    Vec4 p;
                    ctv01_SetPoint(p, shot->pos.x, shot->pos.y, shot->pos.z);
                    Car::Mat43p m = ((const Car::CCarBufferPSP *)param.v[2])->GetMatrix();
                    glidePos = ctv01_Carry(m, p);
                } else {
                    glidePos.v[VX] = shot->pos.x;
                    glidePos.v[VY] = shot->pos.y;
                    glidePos.v[VZ] = shot->pos.z;
                }
            }
            int total = g->cruise + g->accel + g->decel;
            if (glideFrame < total) {
                glideFrame += 5;
                if (total < glideFrame)
                    glideFrame = total;
            }
            float n = ((float)(g->accel + g->decel) * 0.5f + (float)g->cruise) / g_shotFrameStep;
            Vec4 v;
            Vec4 &step = v;
            step.v[VX] = (g->tgt.x - shot->pos.x) / n;
            step.v[VY] = (g->tgt.y - shot->pos.y) / n;
            step.v[VZ] = (g->tgt.z - shot->pos.z) / n;
            if (shot->fixed == 2) {
                Car::Mat43p m = ((const Car::CCarBufferPSP *)param.v[2])->GetMatrix();
                v = ctv01_Carry(m, v);
                ctv01_Owner *o = (ctv01_Owner *)param.v[2];
                v.v[VX] -= o->pos.x;
                v.v[VY] -= o->pos.y;
                v.v[VZ] -= o->pos.z;
            }
            int t = glideFrame;
            if (t < g->accel) {
                float f = (float)t / (float)g->accel;
                glidePos.v[VX] += v.v[VX] * f;
                glidePos.v[VY] += v.v[VY] * f;
                glidePos.v[VZ] += v.v[VZ] * f;
            } else if (t < g->accel + g->cruise) {
                glidePos += v;
            } else {
                float f = (float)(t - g->accel - g->cruise);
                f /= (float)g->decel;
                f = 1.0f - f;
                glidePos.v[VX] += v.v[VX] * f;
                glidePos.v[VY] += v.v[VY] * f;
                glidePos.v[VZ] += v.v[VZ] * f;
            }
            shotPos = glidePos;
        }
    }
}

/* @implements 0x080f90 us _ZN7CamCtrl6CCamTV8StepTurnEv
   HOW: the turn frames value is divided in a statement of its own, and the slow-down share is
   made in steps in one variable.
   WHAT IT DOES: Runs the shot's aim turn: while its start time has come round (time wrapped
   by twice the period at 736, or at once in the timed mode at 740) counts the turn frame
   at 700 up by 5 to its end. Takes the two angles' speeds (each angle's distance over the
   turn's frames, counting the ease frames as half; the second angle's distance wrapped
   into a half turn either side and then made to turn the shot's way), and turns the
   angles at 692 and 696 by them, eased up over the speed-up frames and down over the
   slow-down frames (kept wrapped). Then moves the shot position by the aim: the shot's
   distance straight back turned by the two angles, carried into the car's frame (or the
   frame at 768) for a car-relative shot. */
void CCamTV::StepTurn()
{
    TVTurn *t = &shot->turn;
    if (t->cruise == 0)
        return;
    int total = t->accel + t->cruise + t->decel;
    float d = g_tvClock - t->start;
    while (d < 0.0f)
        d += period * 2.0f;
    if ((timedMode != 0 && t->start <= g_tvClock) || d <= period) {
        if (turnFrame < total) {
            turnFrame += 5;
            if (total < turnFrame)
                turnFrame = total;
        }
    }
    float n = (float)(t->accel + t->decel) * 0.5f + (float)t->cruise;
    n /= g_shotFrameStep;
    float db = t->b1 - t->b0;
    while (g_pi < db)
        db -= g_pi * 2.0f;
    while (db < -g_pi)
        db += g_pi * 2.0f;
    if (t->up != 0) {
        while (db < 0.0f)
            db += g_pi * 2.0f;
    } else {
        while (0.0f < db)
            db -= g_pi * 2.0f;
    }
    float sb = db / n;
    float sa = (t->a1 - t->a0) / n;
    if (turnFrame < t->accel) {
        float f = (float)turnFrame / (float)t->accel;
        turnAngleA.f += sa * f;
        WrapAngleSplitTurn(&turnAngleA);
        turnAngleB.f += sb * f;
        WrapAngleSplitTurn(&turnAngleB);
    } else if (turnFrame <= t->accel + t->cruise) {
        turnAngleA.f += sa;
        WrapAngleSplitTurn(&turnAngleA);
        turnAngleB.f += sb;
        WrapAngleSplitTurn(&turnAngleB);
    } else if (turnFrame < total) {
        float f = (float)(turnFrame - t->accel - t->cruise);
        f /= (float)t->decel;
        f = 1.0f - f;
        turnAngleA.f += sa * f;
        WrapAngleSplitTurn(&turnAngleA);
        turnAngleB.f += sb * f;
        WrapAngleSplitTurn(&turnAngleB);
    }
    Vec4 dir;
    dir.v[VZ] = -t->dist;
    dir.v[VW] = 1.0f;
    dir.v[VX] = 0;
    dir.v[VY] = 0;
    _Z10RotatePair5AngleRfS0_(turnAngleA, &dir.v[VY], &dir.v[VZ]);
    _Z10RotatePair5AngleRfS0_(turnAngleB, &dir.v[VZ], &dir.v[VX]);
    int fx = shot->fixed;
    if (fx == 2)
        dir = QuatRotateVector(((TVOwner *)param.v[2])->State(), &dir);
    else if (fx == 3)
        dir = QuatRotateVector(&ownerFrame, &dir);
    shotPos += dir;
}

/* @implements 0x0817d0 us _ZN7CamCtrl6CCamTV15EndStepNothing1Ev
   WHAT IT DOES: Debug display (compiled out). */
void CCamTV::EndStepNothing1()
{
}

/* @implements 0x0817d8 us _ZN7CamCtrl6CCamTV15EndStepNothing2Ev
   WHAT IT DOES: Debug display (compiled out). */
void CCamTV::EndStepNothing2()
{
}

/* @implements 0x080f04 us _ZN7CamCtrl6CCamTV8InitTurnEv
   WHAT IT DOES: Takes the shot's two angles (wrapped) and the followed object's four word
   state, and clears a counter. */
void CCamTV::InitTurn()
{
    char *s = (char *)shot + 160;
    turnFrame = 0;
    turnAngleA = Rad(*(float *)(s + 20)).a;
    turnAngleB = Rad(*(float *)(s + 28)).a;
    ownerFrame = *(Quad *)((TVOwner *)param.v[2])->State();
}

}

extern float g_courseViewDistance;
/* The race in progress (its course position at 44). */
struct TVRace {
    char p0[20];
    int replay;
    char p24[20];
    float coursePos;
};
extern TVRace *g_raceInfo;
extern "C" void SetLensSetting(int n, CamCtrl::TVView *v);

namespace CamCtrl {

/* A lens step: below the field of view key, the view's distance scale. */
struct LensStep {
    float key;
    float val;
};

}

extern "C" float TanRational(float);
extern CamCtrl::LensStep g_lensSteps[6];

namespace CamCtrl {

/* @implements 0x07f8cc us _ZN7CamCtrl6CCamTV11ApplyToViewEv
   WHAT IT DOES: Puts the camera's state on its view: half the field of view and its zoom,
   the shot position, the aim, the course position (moved along the course), the lens and
   tracking values, and the followed distance (the car's own position when the shot's is
   negative); during a lap, the view's distance scale looked up from twice the field of
   view in the lens steps (interpolated between steps), times 1000. */
void CCamTV::ApplyToView()
{
    TVView *v = (TVView *)param.v[0];
    v->halfFov = fieldOfView * 0.5f;
    v->lensScale = 1.0f / TanRational(v->halfFov);
    TVView *w = (TVView *)param.v[0];
    w->px = shotPos.v[VX];
    w->py = shotPos.v[VY];
    w->pz = shotPos.v[VZ];
    w->angleX = aim.v[VX];
    w->angleY = aim.v[VY];
    w->angleZ = aim.v[VZ];
    coursePos = g_mapManager.Areas()->WrapDistance(coursePos);
    TVView *u = (TVView *)param.v[0];
    u->coursePos = coursePos;
    u->keptX = look.v[VX];
    u->keptY = look.v[VY];
    u->keptZ = look.v[VZ];
    u->lapsDone = lapsWrapped;
    u->keepLevel = keepLevel;
    u->fov = fullFov;
    u->shotValue740 = shot->viewValue276;
    u->lensParam = lensParam;
    u->followDistance = shot->followDistance < 0.0f ? ((TVOwner *)param.v[2])->car.pos : shotCoursePos;
    u->lensValue736 = viewValue524;
    u->cameraCut = cut;
    if (g_tvLap != 0) {
        float x = u->halfFov * 2.0f;
        float r = g_lensSteps[5].val;
        LensStep *e = g_lensSteps;
        for (int i = 0; i < 6; i++, e++) {
            if (e->key < x) {
                if (i == 0) {
                    r = e->val;
                } else {
                    float t = (x - e->key) / (e[-1].key - e->key);
                    r = e[-1].val * t + e->val * (1.0f - t);
                }
                break;
            }
        }
        u->nearDistance = r * 1000.0f;
    }
}

}

/* The half turn (pi). */
extern float g_halfTurn;
extern "C" {
void Vec3TransformBankE100(CamCtrl::Vec4 *out, CamCtrl::Mat34 *m, CamCtrl::Vec4 *v);
CamCtrl::Euler DirectionToEuler(CamCtrl::Vec4 v);
CamCtrl::Mat34 *Mat3Mul(CamCtrl::Mat34 *d, const CamCtrl::Mat34 *a, const CamCtrl::Mat34 *b);
void Mat34ToEulerDup(CamCtrl::Vec4 *o, const CamCtrl::Mat34 *m, int order);
}

namespace CamCtrl {

/* @implements 0x07fa84 us _ZN7CamCtrl6CCamTV4StepEv
   WHAT IT DOES: Steps the camera once a frame. When the shot to show changes it takes the
   new shot (placing a fixed mode's shot first), puts its position on the course or carries
   it by the car's matrix, puts its glide target on the course and restarts every part of
   the camera. It then takes the shot position (carried by the car's matrix for a
   car-relative shot), the course position (counting the laps it wraps past), finds the
   shot's course area, runs the glide and the turn, aims at the followed object (raised by
   the camera height, the car's and the shot's heights), adds the look-ahead offset, takes
   the distance and the lens from the shot's ramp, runs the zoom, the shake strength, the
   look blend and the timing; turns the aim by the sway and the shake (blended between the
   shot's strengths and fixed ones by the zoom) and the shot's three angles into the view
   angles, and sets the lens, the look point and the remaining shot values.
   HOW: both car-relative shots make their point from three coordinates taken as values and
   carry it by the car's matrix; the new shot's 272 is taken before 524 is cleared.
   WAITS: no
   entry: this; exit: the whole camera state stepped */
void CCamTV::Step()
{
    TVShot *s = SearchTVCameraData();
    cut = 0;
    if (s != shot) {
        cut = 1;
        if (fixedMode != 0)
            PlaceFixedShot();
        shot = s;
        if (s->fixed == 1) {
            float tmp;
            g_mapManager.Areas()->GetRoadPosition(s->pos.x, s->pos.z, &s->pos.x, &tmp, &s->pos.z);
            shot->fixed = 0;
        } else if (s->fixed == 2) {
            Vec4 p = ctv01_Point(s->pos.x, s->pos.y, s->pos.z);
            Car::Mat43p m = ((Car::CCarBufferPSP *)param.v[2])->GetMatrix();
            Vec4 q = ctv01_Carry(m, p);
            shotPos = q;
        }
        TVGlide *g = &shot->glide;
        if (g->retarget != 0) {
            float tmp;
            g_mapManager.Areas()->GetRoadPosition(g->tgt.x, g->tgt.z, &g->tgt.x, &tmp, &g->tgt.z);
            g->retarget = 0;
        }
        lensParam = shot->lensParam;
        viewValue524 = 0;
        shotValue540 = shot->cameraValue284;
        shotValue560 = shot->cameraValue304;
        InitTurn();
        StepTurn();
        Aim();
        aimTarget = aimDir;
        ResetGlide();
        ResetLookAngle();
        shakeFade = 0;
        DebugDisplay();
    }
    if (shot->fixed == 2) {
        Vec4 p = ctv01_Point(shot->pos.x, shot->pos.y, shot->pos.z);
        Car::Mat43p m = ((Car::CCarBufferPSP *)param.v[2])->GetMatrix();
        Vec4 q = ctv01_Carry(m, p);
        shotPos = q;
    } else {
        shotPos.v[VX] = shot->pos.x;
        shotPos.v[VY] = shot->pos.y;
        shotPos.v[VZ] = shot->pos.z;
    }
    float prev = coursePos;
    if (shot->fixedCoursePos == 0.0f)
        coursePos = ((TVOwner *)param.v[2])->car.pos;
    else
        coursePos = shot->fixedCoursePos;
    float d = coursePos - prev;
    int n;
    if (d < -g_halfTurn)
        n = 1;
    else if (g_halfTurn < d)
        n = -1;
    else
        n = 0;
    lapsWrapped += n;
    if (g_raceInfo->replay != 0) {
        CourseAreas *areas = g_mapManager.Areas();
        if (cut == 1) {
            int pos = (int)car->pos;
            int a = pos - 1000;
            int b = pos + 1000;
            a = areas->WrapIndex(a);
            b = areas->WrapIndex(b);
            shotCoursePos = (float)areas->FindNearestPointBetween(a, b, shotPos.v[VX], shotPos.v[VZ]);
        } else {
            float side;
            areas->ProjectOnRoad((int)shotCoursePos, &side, &shotCoursePos, shotPos.v[VX], shotPos.v[VZ]);
        }
    }
    StepGlide();
    StepTurn();
    aimDir = *((TVOwner *)param.v[2])->Pos();
    aimDir.v[VY] = g_cameraHeight + car->courseHeight + shot->lookHeight * (1.0f - progress);
    ctv01_Less(aimDir, shotPos.v[VX], shotPos.v[VY], shotPos.v[VZ]);
    Vec4 v = LookAheadOffset();
    aimDir += v;
    rampValue = Vec3LengthInl(&aimDir);
    fieldOfView = _Z8ReadRampP4Rampf((Ramp *)((char *)shot + 24), rampValue) * 0.5f;
    StepZoom();
    AimChange();
    aimTarget = aimDir;
    StepLookBlend();
    float z = StepTiming();
    float a, c;
    if (1.0f < z) {
        a = 0.0f;
        c = 1.0f;
    } else {
        a = 1.0f - z;
        c = z;
    }
    v = aimDir;
    Mat34 sw;
    UpdateSway(&sw, shot->sway[0] * a + c * 2.6f, shot->sway[1] * a + z * 0.8f,
             shot->sway[2] * a + z * 0.5f);
    Vec4 r;
    Vec3TransformBankE100(&r, &sw, &v);
    v = r;
    Mat34 sh;
    UpdateShake(&sh, shot->shake[0] * a + c * 3.0f, shot->shake[1] * a + z * 2.4f,
             shot->shake[2] * a + z * 1.4f, shot->shake[3] * a + z * 3.0f);
    Vec3TransformBankE100(&r, &sh, &v);
    v = r;
    Euler e = DirectionToEuler(v);
    Mat34 m;
    _ZN5Mat34C1ERK5Euler(&m, e);
    Euler turn(EAngle(shot->ang[0]), EAngle(shot->ang[1]), EAngle(shot->ang[2] + lookAngle), 4);
    Mat34 t;
    _ZN5Mat34C1ERK5Euler(&t, turn);
    Mat34 mt;
    Mat3Mul(&mt, &m, &t);
    m = mt;
    Vec4 out;
    Mat34ToEulerDup(&out, &m, 4);
    aim = out;
    fullFov = fieldOfView + shot->fovOffset;
    switch (shot->lookFrom) {
    case 0:
        look = shotPos;
        break;
    case 1:
        look = *((TVOwner *)param.v[2])->Pos();
        break;
    case 2:
        look.v[VX] = shot->lookPoint.x;
        look.v[VY] = shot->lookPoint.y;
        look.v[VZ] = shot->lookPoint.z;
        break;
    }
    keepLevel = shot->keepLevel;
    if (keepLevel != 0)
        *(Angle *)&aim.v[VZ] = Rad(0.0f).a;
    EndStepNothing1();
    EndStepNothing2();
}

/* @implements 0x07f834 us _ZN7CamCtrl6CCamTV5StartEPi
   WHAT IT DOES: Starts the camera: puts lens setting 4 on the view, takes its far distance
   (300, or the course value times 1000 when the course setting is on) and marks the view and
   the previous camera's view.
   HOW: each arm stores the distance itself; the compiler joins the two stores. */
void CCamTV::Start(int *arg)
{
    TVView *v = (TVView *)param.v[0];
    v->lens = 1;
    v->firstPerson = 0;
    SetLensSetting(4, v);
    TVView *w = (TVView *)param.v[0];
    savedLensParam = w->lensParam;
    if (g_tvLap == 0)
        w->nearDistance = 300.0f;
    else
        w->nearDistance = g_courseViewDistance * 1000.0f;
    TVView *o = (TVView *)param.v[1];
    w->cameraCut = 1;
    w->cameraMode = 4;
    if (o)
        o->cameraMode = -1;
}

/* @implements 0x081b10 us _ZN7CamCtrl6CCamTV14PlaceFixedShotEv
   WHAT IT DOES: Places the fixed shot of the current fixed mode on the course: in mode 1
   at the followed car (0.8 in from its side, height taken from the object, kind 3); in
   mode 2 five across at the race position with its height raised 4000, aimed at a point
   1.5 the other side raised 2200, with fixed spans of 450.
   HOW: each mode takes the course areas' address at its start, mode 1 after the car.
   GetRoadPosition is declared with its two floats ahead of the pointers (the registers are the
   same, but the moves into them follow the order of the declaration).
   WAITS: no
   entry: this; exit: the mode's entry of g_tvFixedShots placed */
void CCamTV::PlaceFixedShot()
{
    if (fixedMode == 1) {
        TVOwner *o = (TVOwner *)param.v[2];
        CourseAreas *areas = g_mapManager.Areas();
        float pos = o->car.pos;
        float side = o->car.side - 0.8f;
        if (pos < 0.0f)
            pos = 0.0f;
        areas->GetRoadPosition(side, pos, &g_tvFixedShots[0].pos.x, &g_tvFixedShots[0].pos.y,
                               &g_tvFixedShots[0].pos.z);
        g_tvFixedShots[0].pos.y = ((TVOwner *)param.v[2])->pos.v[VY];
        g_tvFixedShots[0].fixed = 3;
    } else if (fixedMode == 2) {
        CourseAreas *areas = g_mapManager.Areas();
        float pos = g_raceInfo->coursePos;
        if (pos < 0.0f)
            pos = 0.0f;
        areas->GetRoadPosition(5.0f, pos, &g_tvFixedShots[1].pos.x, &g_tvFixedShots[1].pos.y,
                               &g_tvFixedShots[1].pos.z);
        g_tvFixedShots[1].pos.y = g_tvFixedShots[1].pos.y + 4000.0f;
        g_tvFixedShots[1].glide.start = g_raceInfo->coursePos - 10.0f;
        g_tvFixedShots[1].glide.tgt = g_tvFixedShots[1].pos;
        g_tvFixedShots[1].glide.accel = 450;
        g_tvFixedShots[1].glide.decel = 450;
        g_tvFixedShots[1].glide.cruise = 0;
        g_tvFixedShots[1].glide.retarget = 0;
        g_tvFixedShots[1].glide.keep = 0;
        areas->GetRoadPosition(-1.5f, pos, &g_tvFixedShots[1].glide.tgt.x, &g_tvFixedShots[1].glide.tgt.y,
                               &g_tvFixedShots[1].glide.tgt.z);
        g_tvFixedShots[1].glide.tgt.y = g_tvFixedShots[1].glide.tgt.y + 2200.0f;
    }
}

/* @implements 0x081d94 us _ZN7CamCtrl6CCamTVD1Ev
   WHAT IT DOES: Complete object destructor (inline, emitted with the vtable): restores the
   base vtable. */
/* @implements 0x081da4 us _ZN7CamCtrl6CCamTVD0Ev
   WHAT IT DOES: Deleting destructor: restores the base vtable and frees the object. */

}

/* The camera's speed and aim tuning, in run time units. */
float g_tvSpeedUnit = g_speedUnitFactor * 150.0f;
struct Tune {
    float a, b, c, d;
};
Tune g_tvRampFar = {g_degToRad * 0.4f, 300000.0f, g_degToRad * 1.65f, 40000.0f};
Tune g_tvRampNear = {g_degToRad * 1.65f, 40000.0f, g_degToRad * 6.0f, 5000.0f};

/* @implements 0x081cc4 us __static_initialization_and_destruction_0
   WHAT IT DOES: Converts the camera's tuning values at start up. */
/* @implements 0x081d74 us _GLOBAL__I
   WHAT IT DOES: Runs the above. */
