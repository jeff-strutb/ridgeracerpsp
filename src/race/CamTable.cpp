/* Replay camera settings and helpers (retail 0x0823f0 to 0x0828c4): the table of camera
   lens settings and its static initialisation, the wall hit test for a camera position, a
   clamped linear ramp and the angles that look along a direction. */

extern "C" void *memset(void *, int, unsigned int);

/* Degrees to radians. */
extern float g_degToRad;

/* A camera lens setting (52 bytes). */
struct CamLens {
    float fov;
    float lensParam;
    float unread8;
    int keepLevel;
    int viewValue16;
    int unread20;
    float viewValue24;
    int lens;
    float unread32;
    int unread36;
    float viewValue40;
    int viewValue44;
    int viewValue48;
};

/* The parts of a replay camera that a lens sets. */
struct CamView {
    char p0[480];
    float halfFov;
    char p484[12];
    float lensScale;
    char p500[168];
    int lens;
    char p672[4];
    int clearedByLens676;
    char p680[32];
    float lensParam;
    int keepLevel;
    int lensValue720;
    int lensValue724;
    float lensValue728;
    int lensValue732;
    float lensValue736;
};

extern "C" float TanRational(float);

extern CamLens g_lensSettings[9];

/* @implements 0x0823f0 us SetLensSetting
   WHAT IT DOES: Puts lens setting n on a camera: half the field of view and its zoom (one
   over its tangent), and the lens's other parameters. */
extern "C" void SetLensSetting(int n, CamView *__restrict v)
{
    CamLens *l = &g_lensSettings[n];
    v->clearedByLens676 = 0;
    v->halfFov = l->fov * 0.5f;
    float zoom = 1.0f / TanRational(v->halfFov);
    float a4 = l->lensParam;
    int a12 = l->keepLevel;
    int a48 = l->viewValue48;
    int a16 = l->viewValue16;
    float a24 = l->viewValue24;
    int a28 = l->lens;
    int a44 = l->viewValue44;
    float a40 = l->viewValue40; /* read last: sched1 issues the lens pointer's last use first */
    v->lensValue736 = a40;
    v->lensParam = a4;
    v->keepLevel = a12;
    v->lensValue720 = a48;
    v->lensValue724 = a16;
    v->lensValue728 = a24;
    v->lens = a28;
    v->lensValue732 = a44;
    v->lensScale = zoom;
}

/* The course collision areas of the map manager. */
struct CourseAreas {
    float GetGroundHeight(float x, float z);
};
struct MapMgr {
    CourseAreas *Areas() { return &areas; }
    char p0[12240];
    CourseAreas areas;
};
extern MapMgr g_mapManager;

/* The wall hit tester. */
struct PlaneList;
extern PlaneList g_cameraWalls;
int CollectPlanes(PlaneList *hit, int area, float x, float z);
extern "C" int PushOffPlanes(PlaneList *hit, float *pos, int a, float *out, float r);

/* The debug text buffer. */
extern char g_debugText[];

/* @implements 0x0828c4 us _Z14DebugPrintLinePciPKcz
   WHAT IT DOES: Debug text output (compiled out). */
inline void DebugPrintLine(char *buf, int line, const char *fmt, ...)
{
}

/* @implements 0x08249c us _Z18KeepCameraOffWallsPfiiS_
   WHAT IT DOES: Tests a camera position against the walls within 100 units (the corrected
   position goes to out) and keeps the camera at least 100 units above the ground. Returns
   the wall test's result. */
int KeepCameraOffWalls(float *pos, int a, int area, float *out)
{
    int hit;
    float g;
    CollectPlanes(&g_cameraWalls, area, pos[0], pos[2]);
    hit = PushOffPlanes(&g_cameraWalls, pos, a, out, 100.0f);
    g = g_mapManager.Areas()->GetGroundHeight(pos[0], pos[2]);
    if (pos[1] + 100.0f < g)
        out[1] = g + 100.0f;
    else
        out[1] = 0;
    if (hit)
        DebugPrintLine(g_debugText, 8, "HIT HIT HIT!!!!\n");
    return hit;
}

/* A ramp: hiVal at and above hi, loVal at and below lo, linear between. */
struct Ramp {
    float hiVal;
    float hi;
    float loVal;
    float lo;
};

/* @implements 0x082588 us _Z8ReadRampP4Rampf
   WHAT IT DOES: Reads a ramp at x. */
float ReadRamp(Ramp *r, float x)
{
    if (x <= r->lo)
        return r->loVal;
    if (r->hi <= x)
        return r->hiVal;
    return r->loVal + (r->hiVal - r->loVal) * ((x - r->lo) / (r->hi - r->lo));
}

/* An angle, passed by value in an integer register. */
union Angle {
    float f;
    int i;
};

extern "C" {
void WrapAngleSplitTurn(Angle *);
float Atan2Poly(float, float);
void Rotate2D(Angle, float *, float *);
}

/* An angle wrapped into range. */
struct Rad {
    Angle a;
    Rad(float f)
    {
        a.f = f;
        WrapAngleSplitTurn(&a);
    }
};

/* Rotation angles and their order. */
struct Rot {
    Angle r[3];
    int order;
};

struct Vec4 {
    float x, y, z, w;
};

/* Turns the point (a, b) by an angle. */
static inline void Turn(float angle, float *a, float *b)
{
    Rotate2D(Rad(angle).a, a, b);
}

/* @implements 0x0825dc us DirectionToEuler
   WHAT IT DOES: The rotation (order 4) that turns the forward axis to the direction v: the
   yaw from its x and z, then the pitch from its height after undoing the yaw.
   HOW: one variable counts the clearing loop and then holds the order, as in retail. */
extern "C" Rot DirectionToEuler(Vec4 v)
{
    Vec4 *p = &v;
    Rot r;
    Angle *a = r.r;
    int n = 2;
    for (; n != -1; --n) {
        a->f = 0;
        a++;
    }
    r.r[0] = Rad(0).a;
    r.r[1] = Rad(0).a;
    r.r[2] = Rad(0).a;
    n = 4;
    r.order = n;
    r.r[1] = Rad(Atan2Poly(-p->x, -p->z)).a;
    Turn(-r.r[1].f, &p->z, &p->x);
    r.r[0] = Rad(Atan2Poly(p->y, -p->z)).a;
    r.r[2] = Rad(0).a;
    return r;
}

/* The lens settings. */
CamLens g_lensSettings[9] = {
    {g_degToRad * 27.5f, 1.0f, 1.0f, 0, 0, 0, 0, 0, 1.0f, -1, 1.0f, 0, 0},
    {g_degToRad * 30.0f, 1.0f, 1.0f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 1, 1},
    {g_degToRad * 15.0f, 0.5f, 0.5f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 0, 0},
    {g_degToRad * 27.5f, 0.5f, 0.5f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 0, 0},
    {g_degToRad * 27.5f, 0.5f, 0.5f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 0, 0},
    {g_degToRad * 27.5f, 0.5f, 0.5f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 0, 0},
    {g_degToRad * 27.5f, 0, 0, 0, 0, 0, 0, 0, 1.0f, -1, 1.0f, 0, 0},
    {g_degToRad * 30.0f, 1.0f, 1.0f, 0, 0, 0, 0, 1, 1.0f, -1, 1.0f, 1, 1},
};

/* @implements 0x08271c us __static_initialization_and_destruction_0
   WHAT IT DOES: Fills in the lens settings at start up (the fields of view are in degrees
   converted at run time). */
/* @implements 0x0828a4 us _GLOBAL__I
   WHAT IT DOES: Runs the above. */
