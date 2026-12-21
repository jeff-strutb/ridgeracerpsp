/* Car event dispatch object file (retail 0x0be874 to 0x0bf190, object 228): builds a car's
   collision frame. The car's last movement is run against the walls of its course area; when it
   hit one, the contact is kept in the car and in the global body record, and the car's
   direction and velocity are turned along the wall. */

/* A float and the word it is copied as. */
struct Vec4 {
    float x, y, z, w;
    Vec4() {}
    Vec4(float a, float b, float c, float d) : x(a), y(b), z(c), w(d) {}
    Vec4 operator-() const { return Vec4(-x, -y, -z, 1.0f); }
    void Set(float a, float b, float c, float d)
    {
        x = a;
        y = b;
        z = c;
        w = d;
    }
    /* Turns y and z round: the course data has them the other way up. */
    void Flip()
    {
        y = -y;
        z = -z;
        w = 1.0f;
    }
};

union Angle;
extern "C" Angle *WrapAngleSplitTurn(Angle *a);

/* An angle in radians, wrapped into one turn when made. */
union Angle {
    float a;
    Angle(float r) : a(r) { WrapAngleSplitTurn(this); }
};

/* The 3x4 matrix of the camera math library (src/system/Matrix34.cpp). */
struct Mat34 {
    float m[3][4];
    Mat34 &SetIdentity();
    Mat34 &RotatePlane(Angle a, int i, int j);
};

/* A rotation with a position row. */
struct Placement {
    Mat34 r;
    Vec4 pos;
    void SetPos(Vec4 p) { pos = p; }
};

struct PlaneList;

/* The course areas (src/race/CourseAreas.cpp). */
class CourseAreas {
public:
    float GetGroundHeightAndNormal(float x, float z, Vec4 *normal);
};

struct MapManager {
    char m0[12240];
    CourseAreas areas;
};

/* The physics record of a car (+5792). */
struct CarPhys {
    Vec4 pos;       /* 0 */
    char m16[16];
    Vec4 lastPos;   /* 32 */
    char m48[144];
    Vec4 velocity;  /* 192 */
    char m208[220];
    int m428;
    char m432[12];
    float m444;
    char m448[22];
    short hitWall;  /* 470 */
};

/* The car's motion record (+2128). */
struct CarMotion {
    float x, z;     /* 0 */
    char m8[104];
    int area;       /* 112 */
};

struct Car {
    char m0[1856];
    Vec4 m1856;     /* the contact's second correction */
    Vec4 m1872;     /* the contact's correction */
    int hitKind;    /* 1888: 0 none */
    int m1892;
    float m1896;    /* angle and speed of the contact */
    float m1900;
    Vec4 m1904;     /* the wall's direction */
    char m1920[208];
    CarMotion motion;       /* 2128 */
    char m2244[512];
    char walls[3036];       /* 2756: the plane list */
    CarPhys phys;           /* 5792 */
};

/* The collision part of the global body record (+1056). */
struct BodyContact {
    Vec4 m0;
    char m16[24];
    int m40;
    float m44;
    char m48[16];
    Vec4 edge0;     /* 64 */
    Vec4 edge0Up;   /* 80 */
    Vec4 edge1;     /* 96 */
    Vec4 edge1Up;   /* 112 */
    Vec4 side0;     /* 128 */
    Vec4 side1;     /* 144 */
    Placement place;        /* 160 */
    char m224[32];
    Vec4 turn;      /* 256: x pitch, y yaw */
    Mat34 rot;      /* 272 */
    char m320[48];
    Vec4 velocity;  /* 368 */
};

struct BodyRecord {
    char m0[1056];
    BodyContact contact;    /* 1056 */
};

extern BodyRecord *D_2456d0;
extern MapManager g_mapManager;

extern "C" {
float sqrtf(float);
float Atan2Poly(float y, float x);
void Vec3ScaleSelf(Vec4 *v, float s);
void Vec3AddSelf(Vec4 *d, const Vec4 *a);
void Vec3NormalizeSelf(Vec4 *v);
Vec4 Vec3AddInl(const Vec4 &a, const Vec4 &b);
Vec4 Vec3SubInl(const Vec4 &a, const Vec4 &b);
Vec4 Vec3CrossInl(const Vec4 &a, const Vec4 &b);
Vec4 Vec3TransformBankE100(const Mat34 &m, const Vec4 &v);
Vec4 Vec3TransformM100(const Mat34 &m, const Vec4 &v);
}

/* The planes of a course area near a point, and the outline test against them
   (src/race/TrackGeometry.cpp). */
int CollectPlanes(PlaneList *list, int area, float x, float z);
extern "C" int f_0b2f18(PlaneList *list, const Vec4 *to, const Vec4 *from, Vec4 *out3, Vec4 *out4,
                        float *angle, float *speed, Vec4 *dir, float toAngle, float fromAngle,
                        Vec4 *endA, Vec4 *endB);

/* The arc sine of s through the two argument arc tangent. */
static inline float AsinPoly(float s)
{
    return Atan2Poly(s, sqrtf(1.0f - s * s));
}

/* @draft 0x0bef6c us f_0bef6c
   WHAT IT DOES: Places a matrix along a direction: works out the turn and the pitch of dir,
   builds the rotation from them and stores it, with the opposite of pos as the position row,
   in place. All three are by-value copies, so nothing reaches the caller (the function is a
   leftover; its first argument is not used).
   WAITS: no
   entry: list, dir, pos, place (by value); exit: none
   Remaining difference: 544 of 548 bytes, 38 of 137 words; the cause was not looked for. */
extern "C" void f_0bef6c(void *list, Vec4 dir, Vec4 pos, Placement place)
{
    float yaw = -Atan2Poly(dir.x, dir.z);
    float pitch = Atan2Poly(dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z));
    Vec4 back;
    Mat34 rot;
    back = -pos;
    rot.SetIdentity();
    rot.RotatePlane(Angle(yaw), 2, 0);
    rot.RotatePlane(Angle(pitch), 1, 2);
    place.r = rot;
    place.SetPos(back);
}

/* @draft 0x0be874 us CarBuildFrameBlock
   WHAT IT DOES: Tests the car's last movement against the walls of its course area. The start
   and the end of the movement go to the test in units of a thousandth, with y and z turned
   round. Without a contact the car's contact values are cleared. With one they are kept in the
   car, the wall's two edges (at ground height, and raised along the ground normal) and the
   wall's normal go to the global body record, and the car's velocity is turned into the wall's
   frame, damped along the wall, made to leave it, turned back, and the correction is added to
   the car's position.
   WAITS: no
   entry: the event list, the car; exit: none
   Remaining difference: not known. This rewrite has not been graded: its tag did not
   carry the function's name in the one grade run. The draft before it was 1760 of 1784 bytes. */
extern "C" void CarBuildFrameBlock(void *list, Car *car)
{
    BodyRecord *body = D_2456d0;
    BodyContact *c = &body->contact;
    CarPhys *ph = &car->phys;
    CarMotion *mo = &car->motion;
    PlaneList *walls = (PlaneList *)car->walls;

    c->m44 = ph->m444;
    c->m40 = ph->m428;
    c->turn.Set(0.0f, 0.0f, 0.0f, 0.0f);
    ph->hitWall = 0;
    CollectPlanes(walls, mo->area, mo->x, mo->z);

    Vec4 to = ph->pos;
    Vec4 from = ph->lastPos;
    float toAngle = ph->pos.y;
    float fromAngle = ph->lastPos.y;
    Vec4 push, slide, dir, endA, endB, up, out;
    float angle, speed;
    to.Flip();
    Vec3ScaleSelf(&to, 1000.0f);
    from.Flip();
    Vec3ScaleSelf(&from, 1000.0f);
    int kind = f_0b2f18(walls, &to, &from, &push, &slide, &angle, &speed, &dir, toAngle, fromAngle,
                        &endA, &endB);

    out.Set(0.0f, 0.0f, 0.0f, 0.0f);
    car->m1896 = 0.0f;
    car->m1872 = out;
    car->m1856 = out;
    car->m1900 = 0.0f;
    out.z = 0.0f;
    out.w = 0.0f;
    car->m1904 = out;
    car->hitKind = 0;
    if (kind == 0)
        return;

    car->m1896 = angle;
    car->m1872 = push;
    car->m1856 = slide;
    car->m1900 = speed;
    car->m1904 = dir;
    ph->hitWall = 1;
    car->hitKind = kind;
    endA.y = endB.y = g_mapManager.areas.GetGroundHeightAndNormal(endA.x, endA.z, &up);
    push.Flip();
    Vec3ScaleSelf(&push, 0.001f);
    slide.Flip();
    Vec3ScaleSelf(&slide, 0.001f);
    dir.Flip();
    Vec3ScaleSelf(&dir, 0.001f);
    endA.Flip();
    Vec3ScaleSelf(&endA, 0.001f);
    endB.Flip();
    Vec3ScaleSelf(&endB, 0.001f);
    up.Flip();

    c->edge0 = endB;
    c->edge1 = endA;
    out = up;
    Vec3ScaleSelf(&out, 10.0f);
    c->edge0Up = Vec3AddInl(c->edge0, out);
    c->edge1Up = Vec3AddInl(c->edge1, out);
    c->side0 = Vec3SubInl(c->edge1, c->edge0Up);
    c->side1 = Vec3SubInl(c->edge1Up, c->edge0);
    out = Vec3CrossInl(c->side0, c->side1);
    Vec3NormalizeSelf(&out);
    f_0bef6c(list, out, c->m0, c->place);

    c->turn.x = AsinPoly(out.y);
    c->turn.y = Atan2Poly(-out.x, out.z);
    Mat34 &rot = c->rot;
    rot.SetIdentity();
    rot.RotatePlane(Angle(c->turn.y), 2, 0);
    rot.RotatePlane(Angle(c->turn.x), 1, 2);
    c->velocity = Vec3TransformBankE100(rot, ph->velocity);
    c->velocity.x *= 0.95f;
    c->velocity.z = -8.0f;
    if (c->velocity.y < 0.0f)
        c->velocity.y = 0.0f;
    ph->velocity = Vec3TransformM100(rot, c->velocity);
    Vec3AddSelf(&ph->pos, &push);
}
