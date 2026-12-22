/* Car event dispatch object file (retail 0x0be874 to 0x0bf190, object 228): builds a car's
   collision frame. The car's last movement is run against the walls of its course area; when it
   hit one, the contact is kept in the car and in the global body record, and the car's
   direction and velocity are turned along the wall. */

/* A vector on a 16-byte boundary. Its parts are an array: two parts reached through different
   pointers may be the same one to the compiler, which keeps their stores in order. */
enum { VX, VY, VZ, VW };
struct Vec4 {
    float v[4];
    Vec4() {}
    Vec4(float a, float b, float c, float d)
    {
        v[VX] = a;
        v[VY] = b;
        v[VZ] = c;
        v[VW] = d;
    }
    Vec4 operator-() const { return Vec4(-v[VX], -v[VY], -v[VZ], 1.0f); }
    void Set(float a, float b, float c, float d)
    {
        v[VX] = a;
        v[VY] = b;
        v[VZ] = c;
        v[VW] = d;
    }
    /* Sets y and z, for turning them round: the course data has them the other way up. */
    void SetYZ1(float b, float c)
    {
        v[VY] = b;
        v[VZ] = c;
        v[VW] = 1.0f;
    }
} __attribute__((aligned(16)));

/* The same vector as whole words. */
struct VecWords {
    int w[4];
};

/* An angle as a member: one float in a class of its own. */
struct CarAngle {
    float a;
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
    void SetPos(Vec4 p)
    {
        Vec4 *row = &pos;
        *row = p;
    }
};

struct PlaneList;

/* The course areas (src/race/CourseAreas.cpp). */
class CourseAreas {
public:
    float GetGroundHeightAndNormal(float x, float z, Vec4 *normal);
};

struct MapManager {
    char p0[12240];
    CourseAreas areas;
    CourseAreas *Areas() { return &areas; }
};

/* The physics record of a car (+5792). */
struct CarPhys {
    Vec4 pos;       /* 0 */
    float pitch;    /* 16 */
    float heading;  /* 20 */
    float roll;
    float p28;
    Vec4 lastPos;   /* 32 */
    float lastPitch;    /* 48 */
    float lastHeading;  /* 52 */
    char p56[136];
    Vec4 velocity;  /* 192 */
    char p208[220];
    int section;
    char p432[12];
    float lateral;
    char p448[22];
    short hitWall;  /* 470 */
};

/* The car's motion record (+2128). */
struct CarMotion {
    float x, z;     /* 0 */
    char p8[104];
    int area;       /* 112 */
};

struct Car {
    char p0[1856];
    Vec4 wallPush;     /* the contact's second correction */
    Vec4 contactPush;     /* the contact's correction */
    int hitKind;    /* 1888: 0 none */
    int clearedAtSetup1892;
    CarAngle wallHitAngle; /* angle and speed of the contact */
    float wallHitDamage;
    Vec4 wallDirection;     /* the wall's direction */
    char p1920[208];
    CarMotion motion;       /* 2128 */
    char p2244[512];
    char walls[3036];       /* 2756: the plane list */
    CarPhys phys;           /* 5792 */
};

/* The collision part of the global body record (+1056). */
struct BodyContact {
    Vec4 pos;
    char p16[24];
    int section;
    float lateral;
    char p48[16];
    Vec4 edge0;     /* 64 */
    Vec4 edge0Up;   /* 80 */
    Vec4 edge1;     /* 96 */
    Vec4 edge1Up;   /* 112 */
    Vec4 side0;     /* 128 */
    Vec4 side1;     /* 144 */
    Placement place;        /* 160 */
    char p224[32];
    Vec4 turn;      /* 256: x pitch, y yaw */
    Mat34 rot;      /* 272 */
    char p320[48];
    Vec4 velocity;  /* 368 */
    Vec4 Pos() const { return pos; }
    Placement Place() const { return place; }
};

struct BodyRecord {
    char p0[1056];
    BodyContact contact;    /* 1056 */
};

extern BodyRecord *g_bodyRecord;
extern MapManager g_mapManager;

extern "C" {
float sqrtf(float);
float Atan2Poly(float y, float x);
Vec4 *Vec3ScaleSelf(Vec4 *v, float s);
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
extern "C" int PushOutlineFromWalls(PlaneList *const list, const Vec4 *to, float toAngle, const Vec4 *from,
                                    float fromAngle, Vec4 *push, Vec4 *slide, float *contactAngle,
                                    float *speed, Vec4 *edgeDir, Vec4 *end0, Vec4 *end1);

/* The arc sine of s through the two argument arc tangent. */
static inline float AsinPoly(float s)
{
    return Atan2Poly(s, sqrtf(1.0f - s * s));
}

/* @implements 0x0bef6c us PlaceMatrixAlongDirection
   WHAT IT DOES: Places a matrix along a direction: works out the turn and the pitch of dir,
   builds the rotation from them and stores it, with the opposite of pos as the position row,
   in place. All three are by-value copies, so nothing reaches the caller (the function is a
   leftover; its first argument is not used).
   HOW: the rotation is declared after the opposite position is made, so the temporary of that
   expression takes the stack slot between the two.
   WAITS: no
   entry: list, dir, pos, place (by value); exit: none */
extern "C" void PlaceMatrixAlongDirection(void *list, Vec4 dir, Vec4 pos, Placement place)
{
    float yaw = -Atan2Poly(dir.v[VX], dir.v[VZ]);
    float pitch = Atan2Poly(dir.v[VY], sqrtf(dir.v[VX] * dir.v[VX] + dir.v[VZ] * dir.v[VZ]));
    Vec4 back;
    back = -pos;
    Mat34 rot;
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
   HOW: vectors are arrays of four on a 16-byte boundary; y and z are turned by SetYZ1 at the call
   site; the position and the placement go to PlaceMatrixAlongDirection as copies.
   WAITS: no
   entry: the event list, the car; exit: none
   Remaining difference (1772 of 1784 bytes): retail writes the zero z and w of out again before
   the third copy and loads them back; here the first schedule moves the second pair up to the first
   one, and the pass after reload drops it as a repeat.
   Cause: retail had a block boundary between the copy to wallPush and the pair, gone after reload.
   A test whose arm only repeats stores already made does that: `if (kind != 0) wallPush = out` again
   gives all of the first part's instructions, 4 bytes too long in all, but has no sense as source.
   Two things stay open with it. The four words of out are in t3, t1, t0, a3 in retail, in a0, a1,
   v0, v1 here: something that is gone now held the lower registers. And with a contact the 1 for
   hitWall is held in v1 across the copies in retail, so the last word of dir needs s0 and the edge
   pointers move up; here it is set next to its store. That leaves s8 for the address of slide, the
   word too many.
   Tried: a loop that never runs, on either side of wallHitDamage (three instructions back, other
   order of the first stores); the pair, or all of out, cleared as doubles (worse); speed as a struct
   like the angle; hitWall set first, before wallDirection or last (same registers for the copies);
   the two stores in both arms of a test; all four words cleared again; 0.95 in a local; wallPush
   copied onto itself under a test of kind (the arm goes after reload: 1788 bytes); out cleared as
   whole words (1776, 1760) or with memset (1764); the pair cleared with memset: it then stays behind
   the copies as in retail, but the words read back are known to be 0 and are not loaded (1780). */
extern "C" void CarBuildFrameBlock(void *list, Car *car)
{
    BodyRecord *body = g_bodyRecord;
    BodyContact *c = &body->contact;
    CarPhys *ph = &car->phys;
    CarMotion *mo = &car->motion;
    PlaneList *walls = (PlaneList *)car->walls;

    c->lateral = ph->lateral;
    c->section = ph->section;
    c->turn.Set(0.0f, 0.0f, 0.0f, 0.0f);
    ph->hitWall = 0;
    CollectPlanes(walls, mo->area, mo->x, mo->z);

    Vec4 to = ph->pos;
    to.SetYZ1(-to.v[VY], -to.v[VZ]);
    Vec4 from;
    *(VecWords *)&from = *(VecWords *)&ph->lastPos;
    float toAngle = car->phys.heading;
    float fromAngle = car->phys.lastHeading;
    Vec4 push, slide, dir, endA, endB, up, out;
    CarAngle angle;
    float speed;
    Vec3ScaleSelf(&to, 1000.0f);
    from.SetYZ1(-from.v[VY], -from.v[VZ]);
    Vec3ScaleSelf(&from, 1000.0f);
    int kind = PushOutlineFromWalls(walls, &to, toAngle, &from, fromAngle, &push, &slide, &angle.a, &speed,
                                    &dir, &endA, &endB);

    out.Set(0.0f, 0.0f, 0.0f, 0.0f);
    car->wallHitAngle.a = 0.0f;
    car->contactPush = out;
    car->wallPush = out;
    car->wallHitDamage = 0.0f;
    out.v[VZ] = 0.0f;
    out.v[VW] = 0.0f;
    car->wallDirection = out;
    car->hitKind = 0;
    if (kind != 0) {
        car->wallHitAngle = angle;
        car->contactPush = push;
        car->wallPush = slide;
        car->wallHitDamage = speed;
        car->wallDirection = dir;
        ph->hitWall = 1;
        car->hitKind = kind;
        endB.v[VY] = endA.v[VY] =
            g_mapManager.Areas()->GetGroundHeightAndNormal(endA.v[VX], endA.v[VZ], &up);
        push.SetYZ1(-push.v[VY], -push.v[VZ]);
        Vec3ScaleSelf(&push, 0.001f);
        slide.SetYZ1(-slide.v[VY], -slide.v[VZ]);
        Vec3ScaleSelf(&slide, 0.001f);
        dir.SetYZ1(-dir.v[VY], -dir.v[VZ]);
        Vec3ScaleSelf(&dir, 0.001f);
        endA.SetYZ1(-endA.v[VY], -endA.v[VZ]);
        Vec3ScaleSelf(&endA, 0.001f);
        endB.SetYZ1(-endB.v[VY], -endB.v[VZ]);
        Vec3ScaleSelf(&endB, 0.001f);
        up.SetYZ1(-up.v[VY], -up.v[VZ]);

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
        PlaceMatrixAlongDirection(list, out, c->Pos(), c->Place());

        c->turn.v[VX] = AsinPoly(out.v[VY]);
        c->turn.v[VY] = Atan2Poly(-out.v[VX], out.v[VZ]);
        Mat34 &rot = c->rot;
        rot.SetIdentity();
        rot.RotatePlane(Angle(c->turn.v[VY]), 2, 0);
        rot.RotatePlane(Angle(c->turn.v[VX]), 1, 2);
        c->velocity = Vec3TransformBankE100(rot, ph->velocity);
        Vec4 *along = &c->velocity;
        c->velocity.v[VX] *= 0.95f;
        c->velocity.v[VZ] = -8.0f;
        if (c->velocity.v[VY] < 0.0f)
            c->velocity.v[VY] = 0.0f;
        ph->velocity = Vec3TransformM100(rot, *along);
        Vec3AddSelf(&ph->pos, &push);
    }
}
