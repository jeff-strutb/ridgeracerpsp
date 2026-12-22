/* The race car base class, Car::CRidgeCar (retail 0x0b6754 to 0x0bb350, object 218, plus the
   gap row 219 at 0x0bb350 to 0x0bb480). Its base object and its three sub-objects are built
   in order: the base, the vtable pointer, the sub-object at +7680, the one at +7996 and the
   one at +8064. The race car base also holds the per frame physics step, the course and
   collision checks, the drift and the cornering loss. */

extern "C" {
void CarBufferPSP_base_ctor(void *) __asm__("_ZN3Car13CCarBufferPSPC2Ev");
void CarBufferPSP_base_dtor(void *) __asm__("_ZN3Car13CCarBufferPSPD2Ev");
void CarDriveBlockConstruct(void *);
void CarDriveBlockDestruct(void *);
void CarLimitsConstruct(void *);
void CarLimitsDestruct(void *);
void CarWheels_ctor(void *) __asm__("_ZN9CarWheelsC1Ev");
void CarWheelsDestruct(void *);
void CarUpdateWheels(void *);
void RidgeCarCalcOrientation(void *);
void RidgeCarBookkeeping(void *);
void RidgeCarOpenDriveGate(void *);
float CarSpeedCurveSetTable(void *cp, float *v);
void RidgeCarCalcBodyMatrix(void *);
void RidgeCarCalcCourseZones(void *);
void RidgeCarCalcHeading(void *);
void CarPhysicsStep(void *);
void QuatToEulerDup(void *out, void *m, int axis);
void CarLimitsUpdate(void *o, float a, float b);
void Vec3ScaleInl(void *out, void *m, float f);
void *Vec3AddSelf(void *d, void *b);
float Vec3LengthInl(void *v);
void CarBlockApplySteering(void *o, float a, float b, float c, float d, float e, float g, float h);
void Vec3SetTransformedPointMat43pWrap(void *out, void *m, void *v);
void CarBuildFrameBlock(void *list, void *car);
float *WrapAngleSplitTurn(float *a);
void *Vec3ScaleSelf(void *v, float len);

void CourseAreas8f_0e2f9c(void *m, float a, float b, int i, float *o1, float *o2);
int CourseAreas8f_0e2690(void *m, int i);
float CourseAreas8f_0e2260(void *m, int i);
float Atan2Poly(float x, float z);
void Vec3TransformBankE100(void *out, void *m, void *v);
float AngleDifference(float a, float b);
void *Vec3SubSelf(void *d, void *b);
void Vec3SubInl(void *out, void *a, void *b);
void Vec3CrossInl(void *out, void *a, void *b);
void Vec3NormalizeSelf(void *v);
void CarRotationTurn(void *out, void *v, void *step);
void EulerToQuatDup(void *quat, const void *euler);
void _ZN3Car13CCarBufferPSP13SetupHitStateEv(void *c);
void CourseAreas8f_0e2d10(void *m, float *x, float *y, float *z, float side, float d);
}

struct MapMgr {
    char head[12240];
    char areas[1];
};
/* The start of the course areas object: the road line and its point count, which the race car
   reads as volatile (see RidgeCarUpdateCoursePosition). */
struct CourseRing {
    void *road;
    void *sections;
    volatile int count;
};
extern MapMgr g_mapManager;
struct CTable {
    int vtable;
    int cols;
    int count;
    int p12[3];
    int *index;
};
extern CTable g_carDataBase;
extern CTable g_courseDataBase;
extern unsigned char g_cellCopy[];
extern const int s_cellSize[];
extern "C" {
char *DataBaseGet(CTable *t, const char *field, char *rec, int a, int i) __asm__("_ZN2DB9CDataBase3GetEPKcS2_ii");
char *DataBaseLookup(CTable *t, char *key, int i, int *index, int count) __asm__("_ZN2DB9CDataBase6LookupEPKciPij");
void *memcpy(void *d, const void *s, unsigned int n) throw();
}
extern char D_1acab8[];
extern char g_carEventList[];

/* A database record handle: kept in memory because it has two words. */
struct DbRec {
    char *p;
    int q;
};

/* A field of the car at a byte offset. */
#define FLT(p, o) (*(float *)((char *)(p) + (o)))
#define INT(p, o) (*(int *)((char *)(p) + (o)))
/* A word read as an integer or as a float (the retail code copies these through integer registers). */
union FloatBits {
    float f;
    long i;
};

/* A 16-byte vector whose words are copied through integer registers. */
struct V4w {
    FloatBits x, y, z, w;
};

extern void *g_bodyRecord;
extern "C" float sqrtf(float);
extern "C" {
void Vec3TransformM100(void *out, void *m, void *v);
void *_ZN5Mat3411SetIdentityEv(void *m);
void *_ZN5Mat3411RotatePlaneE5Angleii(void *m, FloatBits angle, int i, int j);
void *_ZN6Mat43p11SetIdentityEv(void *m);
}

#define CHR(p, o) (*(signed char *)((char *)(p) + (o)))

/* The base object (its constructor and destructor are in another object file). */
struct CarBase {
    CarBase() { CarBufferPSP_base_ctor(this); }
    ~CarBase() { CarBufferPSP_base_dtor(this); }
};

/* The vtable pointer. It is stored after the base object is built and before the members. */
struct CarVt : CarBase {
    void *vptr;
    CarVt() { vptr = D_1acab8; }
};

/* The sub-object at +7680 (316 bytes). */
struct SubA {
    SubA() { CarDriveBlockConstruct(this); }
    ~SubA() { CarDriveBlockDestruct(this); }
    char p[316];
};

/* The sub-object at +7996 (68 bytes). */
struct SubB {
    SubB() { CarLimitsConstruct(this); }
    ~SubB() { CarLimitsDestruct(this); }
    char p[68];
};

/* The sub-object at +8064. */
struct SubC {
    SubC() { CarWheels_ctor(this); }
    ~SubC() { CarWheelsDestruct(this); }
    char p[1024];
};

/* An angle wrapped by WrapAngleSplitTurn when it is made from a value (zero by default). */
struct Angle {
    FloatBits v;
    Angle() { v.f = 0.0f; }
    Angle(float x)
    {
        v.f = x;
        WrapAngleSplitTurn(&v.f);
    }
    void operator*=(float s)
    {
        v.f *= s;
        WrapAngleSplitTurn(&v.f);
    }
    Angle operator-() const { return Angle(-v.f); }
    /* By reference: the angle is then read as a plain float, not as a part of the union. */
    const float &Value() const { return v.f; }
};

/* The order the three turns are applied in. */
enum RotOrder { ROT_XYZ, ROT_4 = 4 };

/* Three angles (pitch, heading, roll) and the order they are applied in. */
struct Rot3 {
    Angle a[3];
    RotOrder w;
    Rot3(float x, float y, float z)
    {
        a[0] = Angle(x);
        a[1] = Angle(y);
        a[2] = Angle(z);
        w = ROT_XYZ;
    }
    Rot3(Angle x, Angle y, Angle z, int order)
    {
        a[0] = x;
        a[1] = y;
        a[2] = z;
        w = (RotOrder)order;
    }
    void Set(Angle x, Angle y, Angle z, int order)
    {
        a[0] = x;
        a[1] = y;
        a[2] = z;
        w = (RotOrder)order;
    }
};

#define SHT(p, o) (*(short *)((char *)(p) + (o)))
#define USH(p, o) (*(unsigned short *)((char *)(p) + (o)))

namespace Car {

/* The race car base. */
struct CRidgeCar : CarVt {
    char p4[5788];
    char ph[1888];         /* 5792: the physics record */
    SubA a;                /* 7680 */
    SubB b;                /* 7996 */
    SubC c;                /* 8064 */

    CRidgeCar();
    ~CRidgeCar() { vptr = D_1acab8; }
};

CRidgeCar::CRidgeCar()
{
    CHR(this, 7692) = 0;
    INT(this, 7692) &= 0xfffff8ff;
    INT(this, 7692) &= 0xffffc7ff;
    INT(this, 7692) &= 0xffffbfff;
    INT(this, 7692) &= 0xffff7fff;
    INT(this, 7692) &= 0xfffeffff;
}


}

/* @implements 0x0b6754 us _ZN3Car9CRidgeCarC2Ev
   WHAT IT DOES: Base object constructor: builds the base object, the vtable pointer, the three
   sub-objects in order, then clears the state bits in the flag word at +7692. */
/* @implements 0x0b682c us _ZN3Car9CRidgeCarC1Ev
   WHAT IT DOES: Complete object constructor, the same as the base object one. */

/* @implements 0x0b6904 us RidgeCarBaseDestructor
   WHAT IT DOES: Base object destructor: stores the vtable pointer, then destroys the sub-objects
   at +8064, +7996 and +7680 in turn, then the base object. */
/* @implements 0x0b6990 us RidgeCarCompleteDestructor
   WHAT IT DOES: Complete object destructor, the same as the base object one. */

/* @implements 0x0b6ab0 us RidgeCarStart
   WHAT IT DOES: An empty function. */
extern "C" void RidgeCarStart(void *c)
{
    (void)c;
}

/* @implements 0x0b6a1c us RidgeCarDeletingDestructor
   WHAT IT DOES: The deleting destructor: runs the destructor on the car and frees it.
   Remaining difference: not yet compared. */
extern "C" void RidgeCarDeletingDestructor(void *p)
{
    Car::CRidgeCar *c = (Car::CRidgeCar *)p;
    c->~CRidgeCar();
    operator delete(p);
}

/* @implements 0x0b6ab8 us RidgeCarStop
   WHAT IT DOES: An empty function. */
extern "C" void RidgeCarStop(void *c)
{
    (void)c;
}

/* @implements 0x0b6ac0 us RidgeCarStep
   WHAT IT DOES: Copies the two floats at +144 and +152 into +2128 and +2132, takes the second
   float of QuatToEulerDup's result for axis 4 of the matrix at +208 into +2136, then calls CarPhysicsStep on
   the pair at +2128. */
extern "C" void RidgeCarStep(void *cp)
{
    char *c = (char *)cp;
    float out[2];
    float a = FLT(c, 144);
    float b = FLT(c, 152);
    FLT(c, 2128) = a;
    FLT(c, 2132) = b;
    QuatToEulerDup(out, c + 208, 4);
    FLT(c, 2136) = out[1];
    CarPhysicsStep(c + 2128);
}

/* @implements 0x0b6b10 us RidgeCarUpdateWheels
   WHAT IT DOES: Calls CarUpdateWheels on the car. */
extern "C" void f_0bd880_b(void *c);
extern "C" void RidgeCarUpdateWheels(void *c)
{
    CarUpdateWheels(c);
}

/* @implements 0x0b6b2c us RidgeCarUpdateOrientation
   WHAT IT DOES: Calls RidgeCarCalcOrientation on the car. */
extern "C" void RidgeCarUpdateOrientation(void *c)
{
    RidgeCarCalcOrientation(c);
}

/* @implements 0x0b6b48 us RidgeCarUpdateCoursePosition
   WHAT IT DOES: Updates the car's course position: stores the truncated course coordinate at
   +2144 as the record's segment (+428), keeping the old one at +432. When the segment
   changed, adds the step (wrapped to half the course's segment count either way) times 102
   to the distance at +472, sets the moved flag at +436, and when the distance moved since +496
   is 100 or more adds it to the odometer at +492 (capped at 2000000000) and resyncs +496.
   Then stores the ground speed (the length of x and z of the velocity at +9952) at +496 of
   the global body record, the full speed at +1096 of the record and that speed times 3.6 at
   +1092, and two values scaled by 3.125 at +7816+96 and +7816+88.
   HOW: the point count is read as volatile: retail keeps the address in two steps (g_mapManager,
   then +12240) and loads +8 from it, where combine folds a plain read into one lw 12248. */
extern "C" void RidgeCarUpdateCoursePosition(void *cp)
{
    char *c = (char *)cp;
    char *ph = c + 5792;
    char *q = c + 7816;
    char *g = (char *)g_bodyRecord;
    int old = INT(ph, 428);
    int k = (int)FLT(c, 2144);
    INT(ph, 432) = old;
    INT(ph, 428) = k;
    INT(ph, 436) = 0;
    if (old != k) {
        MapMgr *mp = &g_mapManager;
        CourseRing *ring = (CourseRing *)mp->areas;
        int n = ring->count;
        int d = k - old;
        int h = n >> 1;
        if (h < d)
            d -= n;
        if (d < -h)
            d += n;
        int nd = INT(ph, 472) + d * 102;
        int diff = nd - INT(ph, 496);
        if (diff < 0)
            diff = -diff;
        INT(ph, 436) = 1;
        INT(ph, 472) = nd;
        if (diff / 100 > 0) {
            INT(ph, 492) += diff;
            if (INT(ph, 492) > 1999999999)
                INT(ph, 492) = 2000000000;
            INT(ph, 496) = INT(ph, 472);
        }
    }
    V4w s = *(V4w *)(c + 9952);
    float h = sqrtf(s.x.f * s.x.f + s.z.f * s.z.f);
    FLT(g, 496) = h;
    float l = sqrtf(h * h + s.y.f * s.y.f);
    FLT(ph, 1096) = l;
    FLT(ph, 1092) = l * 3.6f;
    FLT(q, 96) = FLT(ph, 232) * 3.125f;
    FLT(q, 88) = FLT(ph, 1096) * 3.125f;
}

/* @implements 0x0b6d1c us RidgeCarApplySteering
   WHAT IT DOES: Passes the car's speed, lateral values and the body's height and the follower
   offset to CarBlockApplySteering at +8064.
   Remaining difference: not yet compared. */
extern "C" void RidgeCarApplySteering(void *cp)
{
    char *c = (char *)cp;
    char *ph = c + 5792;
    float a = FLT(c, 6024);
    float b = FLT(ph, 1096);
    float f = FLT(c, 7836);
    float d = FLT(ph, 1136);
    float g = FLT(ph, 1108);
    CarBlockApplySteering(c + 8064, a, b, f, d, b, g, a);
}

/* @implements 0x0b6d58 us RidgeCarUpdateLimits
   WHAT IT DOES: Passes two of the physics record's floats to CarLimitsUpdate at +7996.
   Remaining difference: not yet compared. */
extern "C" void RidgeCarUpdateLimits(void *cp)
{
    char *c = (char *)cp;
    char *ph = c + 5792;
    CarLimitsUpdate(c + 7996, FLT(ph, 1096), FLT(ph, 1088));
}

/* @implements 0x0b6d80 us RidgeCarUpdateBodyMatrix
   WHAT IT DOES: Calls RidgeCarCalcBodyMatrix on the car. */
extern "C" void RidgeCarUpdateBodyMatrix(void *c)
{
    RidgeCarCalcBodyMatrix(c);
}

/* @implements 0x0b6d9c us RidgeCarUpdateCourseZones
   WHAT IT DOES: Calls RidgeCarCalcCourseZones on the car. */
extern "C" void RidgeCarUpdateCourseZones(void *c)
{
    RidgeCarCalcCourseZones(c);
}

/* @implements 0x0b6db8 us RidgeCarUpdateHeading
   WHAT IT DOES: Calls RidgeCarCalcHeading on the car. */
extern "C" void RidgeCarUpdateHeading(void *c)
{
    RidgeCarCalcHeading(c);
}

/* @implements 0x0b6dd4 us RidgeCarPlaceWheelsUnlessType1
   WHAT IT DOES: Calls the car's virtual slot 19 unless the car's state at +128 is 1.
   Remaining difference: not yet compared. */
extern "C" void RidgeCarPlaceWheelsUnlessType1(void *c)
{
    if (INT(c, 128) != 1) {
        typedef void (*VFn)(void *);
        (*(VFn *)(*(char **)c + 76))(c);
    }
}

/* @implements 0x0b6e08 us RidgeCarUpdateAll
   WHAT IT DOES: Calls RidgeCarBookkeeping, RidgeCarCalcBodyMatrix, RidgeCarCalcCourseZones and RidgeCarCalcHeading on the car in that order.
   Remaining difference: not yet compared. */
extern "C" void RidgeCarUpdateAll(void *c)
{
    RidgeCarBookkeeping(c);
    RidgeCarCalcBodyMatrix(c);
    RidgeCarCalcCourseZones(c);
    RidgeCarCalcHeading(c);
}

/* A position or direction read from the physics record and turned to the course's axes. */
struct Rcb01Vec {
    float x, y, z, w;
    void FlipYZ()
    {
        float ny = -y;
        float nz = -z;
        y = ny;
        z = nz;
        w = 1.0f;
    }
};

/* The fields of the car's spec, physics record and wheels the course step uses. */
struct Rcb01Spec {
    int kind;
    int drive;                  /* bit 0 = wheels 2 and 3, bit 1 = wheels 0 and 1 */
};
struct Rcb01Phys {
    Rcb01Vec pos;
    char gap0[412];
    int segment;                /* road segment under the car */
    int prevSegment;
    int segmentMoved;
    float roadMetres;           /* place within the segment */
    float sideMetres;
    float segmentShare;         /* 0 to 1 within the segment */
    float cleared[2];           /* set to 0 each step; no reader known */
    char gap1[12];
    int distance;               /* 102 per segment from the start line */
    float roadMetresCopy;
    int courseHundredths;
    int distanceHundredths;
    int prevDistanceHundredths;
    int odometer;
    int odometerDistance;
    char gap2[76];
    float matBody[12];
    char gap3[272];
    Rcb01Vec groundNormal;
    char gap4[56];
    short frontDown;            /* wheels 0 and 1 both touch the ground */
    short rearDown;             /* wheels 2 and 3 */
    int drivenDown;             /* a driven pair touches the ground */
    char gap5[124];
    float courseRate;           /* segments a second */
    Rcb01Spec *spec;
};
struct Rcb01Wheel {
    char gap0[128];
    int contact;
    char gap1[236];
};
struct Rcb01Car {
    char gap0[2144];
    float course;               /* the course coordinate: segment and share */
    float side;
    char gap1[60];
    int startOffset;            /* negative behind the start line */
    char gap2[40];
    float prevCourse;
    char gap3[3532];
    Rcb01Phys ph;
    char gap4[1164];
    Rcb01Wheel wheel[4];
};

/* The start of the course areas object. */
struct Rcb01Course {
    void *road;
    void *sections;
    int segments;
};

/* An angle that is zero until it is set. The zero goes through Put's parameter, so it is one
   value for the loop over an array of them and for a later comparison with 0. */
struct Rcb01Angle {
    FloatBits v;
    Rcb01Angle() { Put(0.0f); }
    void Put(float x) { v.f = x; }
};

/* Three angles and the order they are applied in, for EulerToQuatDup. */
struct Rcb01Rot {
    Rcb01Angle a[3];
    long order;
    Rcb01Rot(Angle x, Angle y, Angle z, long n)
    {
        a[0].v = x.v;
        a[1].v = y.v;
        a[2].v = z.v;
        order = n;
    }
};

/* @implements 0x0b6e44 us RidgeCarCalcBodyMatrix
   WHAT IT DOES: Builds the body matrix of the physics record from the ground's normal: the
   pitch (the negated angle of z and -y) and the roll (of x against the length of y and z)
   rotate an identity matrix. Then notes which axles stand on the ground (both wheels of a
   pair) and whether a driven one does, clears two words (+452, +456), and splits the course
   coordinate into the share of its segment and metres (1.024 a segment), with the distance and
   the coordinate in hundredths and the speed along the course in segments a second.
   HOW: an axle's flag is the and of its two wheels' contact words, kept as a short.
   WAITS: no
   entry: c = the car; exit: nothing */
extern "C" void RidgeCarCalcBodyMatrix(void *cp)
{
    Rcb01Car *c = (Rcb01Car *)cp;
    Rcb01Wheel *wheel = c->wheel;
    Rcb01Phys *ph = &c->ph;

    Rot3 r(0.0f, 0.0f, 0.0f);
    r.a[0] = Angle(-Atan2Poly(ph->groundNormal.z, -ph->groundNormal.y));
    float len = sqrtf(ph->groundNormal.y * ph->groundNormal.y + ph->groundNormal.z * ph->groundNormal.z);
    r.a[2] = Angle(Atan2Poly(ph->groundNormal.x, len));
    float *m = ph->matBody;
    _ZN5Mat3411SetIdentityEv(m);
    _ZN5Mat3411RotatePlaneE5Angleii(m, r.a[2].v, 0, 1);
    _ZN5Mat3411RotatePlaneE5Angleii(m, r.a[0].v, 1, 2);

    /* The axles on the ground. */
    ph->drivenDown = 0;
    ph->frontDown = wheel[0].contact & wheel[1].contact;
    ph->rearDown = wheel[2].contact & wheel[3].contact;
    if ((ph->spec->drive & 1) && ph->rearDown != 0)
        ph->drivenDown = 1;
    if ((ph->spec->drive & 2) && ph->frontDown != 0)
        ph->drivenDown = 1;

    /* The place on the course. */
    ph->cleared[0] = 0.0f;
    ph->cleared[1] = 0.0f;
    float share = c->course - (float)(int)c->course;
    ph->prevDistanceHundredths = ph->distanceHundredths;
    ph->segmentShare = share;
    float metres = share * 1.024f;
    ph->sideMetres = c->side * 1.024f;
    ph->roadMetres = metres;
    ph->roadMetresCopy = metres;
    ph->distanceHundredths = ph->distance + (int)(metres * 100.0f);
    ph->courseHundredths = (int)(c->course * 100.0f);
    ph->courseRate = (c->course - c->prevCourse) / 0.016666668f;
}

void operator delete(void *);

extern "C" void RidgeCarBaseDestructor(void *p)
{
    ((Car::CRidgeCar *)p)->~CRidgeCar();
}

extern "C" void RidgeCarCompleteDestructor(void *p)
{
    ((Car::CRidgeCar *)p)->~CRidgeCar();
}

/* @draft 0x0b708c us RidgeCarLocateOnCourse
   WHAT IT DOES: Finds the car's road segment and its distance from the start line: turns the
   record's position to the course's axes in millimetres, asks the course areas for the segment
   at it, walks the course from segment 0 to that segment at 102 a step (less a whole lap when
   the car stands behind the line), clears the odometer and builds the body matrix.
   HOW: the position is a copy of the record's vector, turned in place.
   Remaining difference (2 of 77 words): the place along the road is truncated in f0, the register
   it was loaded in; here in f1. Two values of one block never share a register that way, so
   retail's whole number is set more than once or used in more than one block. Holding the
   segment number in the same variable before the first call gives f0, but its load then moves
   the vector's code.
   WAITS: no
   entry: c = the car; exit: nothing */
extern "C" void RidgeCarLocateOnCourse(void *cp)
{
    Rcb01Car *c = (Rcb01Car *)cp;
    Rcb01Phys *ph = &c->ph;
    MapMgr *mp = &g_mapManager;
    Rcb01Course *course = (Rcb01Course *)mp->areas;
    int distance = 0;
    int segment = 0;
    Rcb01Vec v = ph->pos;
    float side;
    float along;

    v.FlipYZ();
    Vec3ScaleSelf(&v, 1000.0f);
    CourseAreas8f_0e2f9c(course, v.x, v.z, ph->segment, &side, &along);
    ph->prevSegment = ph->segment = CourseAreas8f_0e2690(course, (int)along);
    for (;;) {
        distance += 102;
        if (ph->segment == segment)
            break;
        segment++;
        segment = CourseAreas8f_0e2690(course, segment);
    }
    if (c->startOffset < 0)
        distance -= course->segments * 102;
    ph->odometerDistance = ph->distance = distance;
    ph->odometer = 0;
    RidgeCarCalcBodyMatrix(c);
}

/* @implements 0x0b71c0 us RidgeCarCalcOrientation
   WHAT IT DOES: Sets up the car's orientation: copies the vector at +2192 into +6688 (y and z
   negated, w 1.0), transforms it by the matrix at +6560 into the global body record's +48,
   takes the heading angle (the negated angle of its z and -y) into +6624 and the pitch angle
   (of x against the length of y and z, which goes to +560 of the body record) into +6632,
   both wrapped by WrapAngleSplitTurn. Then builds the matrix at +6416 from identity rotated by the two
   negated angles, and transforms the vectors at +6016 and +6048 by it into +864 and +880 of
   the physics record. The transform helpers are declared void here: retail's copies after
   them allocate v0 first, so the calls do not set v0. */
extern "C" void RidgeCarCalcOrientation(void *cp)
{
    char *c = (char *)cp;
    char *ph = c + 5792;
    char *g = (char *)g_bodyRecord;
    V4w tmp;
    FloatBits t1;
    FloatBits t2;
    FloatBits t3;
    FloatBits t4;
    char *v = c + 6688;
    *(V4w *)(ph + 896) = *(V4w *)(c + 2192);
    float y = FLT(c, 6692);
    float z = FLT(c, 6696);
    FLT(v, 4) = -y;
    FLT(v, 8) = -z;
    FLT(v, 12) = 1.0f;
    Vec3TransformM100(&tmp, c + 6560, v);
    *(V4w *)(g + 48) = tmp;
    t1.f = -Atan2Poly(FLT(g, 56), -FLT(g, 52));
    WrapAngleSplitTurn(&t1.f);
    *(FloatBits *)(c + 6624) = t1;
    float len = sqrtf(FLT(g, 52) * FLT(g, 52) + FLT(g, 56) * FLT(g, 56));
    FLT(g, 560) = len;
    t2.f = Atan2Poly(FLT(g, 48), len);
    WrapAngleSplitTurn(&t2.f);
    *(FloatBits *)(c + 6632) = t2;
    char *m = c + 6416;
    _ZN5Mat3411SetIdentityEv(m);
    t3.f = -FLT(c, 6624);
    WrapAngleSplitTurn(&t3.f);
    _ZN5Mat3411RotatePlaneE5Angleii(m, t3, 1, 2);
    t4.f = -FLT(c, 6632);
    WrapAngleSplitTurn(&t4.f);
    _ZN5Mat3411RotatePlaneE5Angleii(m, t4, 0, 1);
    Vec3TransformBankE100(&tmp, m, c + 6016);
    *(V4w *)(ph + 864) = tmp;
    Vec3TransformBankE100(&tmp, m, c + 6048);
    *(V4w *)(ph + 880) = tmp;
}

/* Three angles and an order word (a wheel's Euler angles). */
struct Euler {
    Angle a[3];
    long w;
    void Set(Angle x, Angle y, Angle z)
    {
        a[0] = x;
        a[1] = y;
        a[2] = z;
        w = 0;
    }
};

/* A float vector on a 16-byte boundary. Its parts are an array: two parts reached through
   different pointers may be the same one to the compiler, so the first part's store (made off the
   car) stays ahead of the others' (made off the vector), and a part is read again after a store
   to another vector. */
enum { VX, VY, VZ, VW };
struct V4f {
    float v[4];
    void Set(float nx, float ny, float nz, float nw)
    {
        v[VX] = nx;
        v[VY] = ny;
        v[VZ] = nz;
        v[VW] = nw;
    }
    void SetYZ1(float ny, float nz)
    {
        v[VY] = ny;
        v[VZ] = nz;
        v[VW] = 1.0f;
    }
} __attribute__((aligned(16)));

/* An orientation quaternion, a class of its own: its copy does not wait for the vectors'. */
struct CarQuat {
    float v[4];
} __attribute__((aligned(16)));

/* A vector rounded through whole numbers. */
struct IVec4 {
    int x, y, z, w;
};

/* A 4x4 matrix and the 3x4 rotation part. */
struct M44 {
    float m[4][4];
};
struct M34 {
    float m[3][4];
};

/* The world to body matrix with the position last. */
struct BodyMat {
    M34 rot;
    V4f origin;
};

/* A collision corner of the car model. */
struct HitCorner {
    float x, z;
};

/* The car's measured sizes in millimetres, percents and metres (80 bytes, copied from the spec). */
struct CarDims {
    char gap0[4];
    float length;
    float width;
    float height;
    float centreHeight;         /* share of the height */
    float frontRide;            /* added to the front wheel radius */
    float rearRide;
    float frontTrackExtra;
    float rearTrackExtra;
    float frontShare;           /* percent of the wheelbase ahead of the origin */
    float frontValueA;
    float frontValueB;
    float chaseEyeRaise;
    float chaseEyeBack;
    float frontTravel;
    float rearTravel;
    float frontLift;
    float rearLift;
    float frontRadiusExtra;
    float rearRadiusExtra;
};

/* The nitro tuning values (40 bytes). */
struct NitroTune {
    char gap0[4];
    float startLevel;
    int riseFrames;
    float peakLevel;
    int holdFrames;
    float startCharge;
    float chargeRate;
    float highSpeed;
    float lowSpeed;
    float gripFloor;
};

/* The car's spec record. */
struct CarSpec {
    int kind;
    int drive;                  /* 1 = front wheels, 2 = rear wheels */
    char gap0[260];
    NitroTune nitro;
    CarDims dims;
};

/* The car model's collision corners. */
struct CarHitData {
    char gap0[128];
    HitCorner corner[4];
};

/* The car model's measured wheel positions. */
struct CarDimensions {
    char gap0[44];
    float wheelbase;
    float frontTrack;
    float frontRadius;
    char gap1[4];
    float rearTrack;
    float rearRadius;
};

/* The physics record of the race car (+5792): metres, y and z pointing the other way from the
   drawn car. */
struct PhysRecord {
    V4f pos;
    Rot3 rot;                   /* pitch, heading, roll */
    V4f prevPos;
    Rot3 prevRot;
    V4f corner[4];              /* the hit corners in body space */
    V4f cornerWorld[4];
    V4f vel;
    V4f accel;
    V4f localVel;               /* z = forward speed */
    V4f force;                  /* per unit of mass, body space */
    V4f angVel;
    V4f angAccel;
    V4f torque;
    char gap0[16];
    V4f prevMoveRate;
    V4f prevLocalVel;
    V4f prevVel;
    V4f loadAccel;
    V4f gravity;
    V4f down;
    char gap1[12];
    int segment;
    int prevSegment;
    char gap2[28];
    int wrongWay;
    short spinning;
    short collided;
    char gap3[52];
    float lift;
    M34 matA;
    M34 matBody;
    M34 matGround;
    M34 matB;
    M34 matC;
    BodyMat body;               /* world to body, position last */
    char gap4[16];
    V4f extForce;
    V4f groundVel;
    V4f groundAngVel;
    V4f groundNormal;
    float yawRate;
    float slide;
    char gap5[56];
    V4f bodyOffset;
    float velHeading;
    float prevVelHeading;
    float slideLimit;
    char gap6[16];
    int wheelsDown;
    char gap7[12];
    short jumpState;
    short jumpTimer;
    char gap8[20];
    float mass;
    char gap9[8];
    float sideLimit;
    char gap10[4];
    float gripLimit;
    char gap11[12];
    float speed;
    char gap12[4];
    CarSpec *spec;
    char gap13[12];
    V4f sideForce;
    char gap14[140];
    float inertiaX;
    float inertiaY;
    float inertiaZ;
    float ratioX;
    float ratioY;
    float ratioZ;
    char gap15[4];
    int sliding;
    char gap16[580];
};

/* One wheel of the wheel block (368 bytes). */
struct WheelRec {
    V4f pos;
    V4f mount;
    char gap0[80];
    V4f load;
    int contact;
    int surface;                /* kind of ground under it, 0 = the road */
    float radius;
    char gap1[132];
    V4f hub;
    float rest;
    float spring;
    char gap2[12];
    float travel;
    char gap3[20];
    float sink;
    char gap4[32];
};

/* The wheel block (+8064). */
struct WheelBlock {
    WheelRec wheel[4];
    int drive;
    int driveState;
    float spin;
};

/* The engine and gear block (+7816). */
struct Follower {
    char gap0[16];
    int gear;
    char gap1[24];
    float rpm;
    char gap2[88];
    float driveRadius;
    char gap3[4];
    float boostPressure;
    char gap4[16];
    int shiftState;
};

/* The race car, as the functions below use it. */
struct RaceCar {
    char *vptr;
    char gap0[140];
    V4f pos;
    V4f vel;
    V4f accel;
    float speed;
    char gap1[12];
    CarQuat rot;                /* orientation quaternion */
    V4f angAccel;
    V4f angVel;
    V4f wheelPos[4];
    char gap2[64];
    Rot3 wheelRot[4];
    V4f wheelBasePos[4];
    Rot3 wheelBaseRot[4];
    char gap3[1168];
    float gas;                  /* three bits of the input word */
    float brake;
    int gear;
    float rpm;
    char gap4[16];
    float slip[4];              /* the slip ratio, per wheel */
    float boostShare;
    int jumpEvent;
    int jumpIndex;
    char gap5[12];
    int meterGear;
    float meterRpm;
    char gap6[4];
    int wrongWay;
    float boostPressure;
    float boostGauge[3];
    char gap7[216];
    float wheelSlip[4];
    float wheelTravel[4];
    float rearBottomed;
    float groundClearance;
    char gap8[4];
    int boostState;
    char gap9[4];
    float wheelTurn;
    int shiftState;
    char gap10[4];
    float course[3];            /* the course position state: x, z, heading */
    float groundY;
    char gap11[48];
    V4f groundNormal;
    char gap12[52];
    float prevGroundY;
    char gap13[488];
    CarHitData *hit;
    char gap14[572];
    CarDimensions *dimensions;
    char gap15[2460];
    PhysRecord ph;
    char gap16[8];
    CarSpec *spec;
    unsigned int input;
    CarDims dims;
    NitroTune nitro;
    Follower follower;
    char gap17[80];
    WheelBlock wheels;
    char gap18[20];
    float startDist;
    float startSide;
    int startIndex;
    char gap19[4];
    int jumpPoint;
    char gap20[136];
    V4f bodyOffset;
    float frontHeight;
    float rearHeight;
    float wheelHeight[4];
    float wheelSpin;
    float keptRpm;
    int keptGear;
    char gap21[108];
    float invMass;
    char gap22[4];
    float groundDrop;
    float gripFactor;
    char gap23[4];
    int wrongWayFrames;
    int replayState;
    char gap24[12];
    float timeScale;
    float timeScaleInv;
    float stepTime;
    float stepRate;
    float stepTimeInv;
    char gap25[4];
    V4f frameVel;
    V4f frameAccel;
    V4f frameAngVel;
    V4f frameAngAccel;
    float wheelbase;
    float frontRadius;
    float rearRadius;
    float frontTrack;
    float rearTrack;
    float boostLevel;
    char gap26[4];
    int nitroState;
    float boostCharge;
    int boostSlot;
    float boostHold;
    float boostHoldStep;
    char gap27[12];
    float boostRiseStep;
    float gripSpeedGain;
    float boostFallGain;
    char gap28[4];
    float slipRatio;
    char gap29[8];
    float jumpScore;
    float airTime;
    char gap30[4];
};

/* The body record: working vectors shared by the physics steps. */
struct BodyRecord {
    V4f sum;
    V4f step;
    V4f local;
    V4f up;
    V4f move;
    char gap0[96];
    V4f turn;
    char gap1[112];
    M34 slideMat;
    char gap2[144];
    float drag;
    float dragSpeed;
};

extern "C" void CarPhysPlaceWheels(void *course, const V4f &pos, const float *xs, const float *zs, int index, float heading, float dist);

/* A vector given in one axis system, stored in the other (y and z change sign). */
static inline void SetFlipped(V4f &out, float x, float y, float z)
{
    out.Set(x, -y, -z, 1.0f);
}

/* A scaled copy of a direction. */
static inline void SetScaled(V4f &out, const V4f &a, float s)
{
    out.Set(a.v[VX] * s, a.v[VY] * s, a.v[VZ] * s, 1.0f);
}

static inline float Abs(float x)
{
    float size = x;
    if (x < 0.0f)
        size = -x;
    return size;
}

/* A wheel's height in the drawn car's axes: its hub moved by the suspension, in millimetres. */
static inline float HeightInMm(const V4f &hub, float travel)
{
    return -(hub.v[VY] + travel) * 1000.0f;
}

/* The rolling drag a wheel adds by the kind of surface under it (1 to 7; 0 is the road). */
static const float s_surfaceDrag[7] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f, 0.2f };

/* @implements 0x0b73b4 us RidgeCarCalcMotion
   WHAT IT DOES: The force half of the car's physics step. Turns the velocity by the slide angle
   (+916) in the ground's plane, then adds up the force per unit of mass in body space (+240):
   the side force shared by the wheels on the ground, the four wheel loads, gravity, the outside
   force (+848), the air drag (0.15 * 1.7 * 1.225 * speed squared, along the velocity) and the
   rolling drag of the wheels on the ground with the surface kinds of s_surfaceDrag. Turns it to
   the world, steps the jump state (+1036: 1 jump point reached, 2 waiting to leave the ground, 3
   in the air, which scores the air time over 0.2 s when the car lands), integrates the velocity,
   lifts the car by the drop of the ground under it, and builds the torque from the wheel loads
   and the weight shift of the measured acceleration (+368), rounded to a thousandth, and from it
   the angular velocity. The outside force is cleared at the end.
   HOW: working vectors live in the body record (g_bodyRecord). The step's two clamps of the
   weight shift both write the z part, from the x part, so the first is lost; retail does the
   same.
   The counter of the first two loops is one variable: its value after the wheel loop, 4, stays
   in the counter's register (s3) and serves the test of the wheels on the ground.
   WAITS: no
   entry: c = the car, the second argument is not used; exit: nothing */
extern "C" void RidgeCarCalcMotion(void *cp, int unused)
{
    RaceCar *c = (RaceCar *)cp;
    PhysRecord *ph = &c->ph;
    WheelBlock *w = &c->wheels;
    BodyRecord *g = (BodyRecord *)g_bodyRecord;
    V4f t;
    V4f sum;
    V4f r;
    IVec4 n;
    int i;

    Vec3TransformM100(&t, &ph->body, &ph->vel);
    g->local = t;
    Vec3TransformBankE100(&t, &ph->matGround, &g->local);
    ph->groundVel = t;
    if (ph->slide != 0.0f) {
        _ZN5Mat3411SetIdentityEv(&g->slideMat);
        Angle turn(-ph->slide);
        _ZN5Mat3411RotatePlaneE5Angleii(&g->slideMat, turn.v, 2, 0);
        Vec3TransformBankE100(&t, &g->slideMat, &ph->groundVel);
        g->local = t;
        Vec3TransformM100(&t, &ph->matGround, &g->local);
        g->local = t;
        Vec3TransformBankE100(&t, &ph->body, &g->local);
        ph->vel = t;
    }

    /* The force per unit of mass. */
    ph->force.Set(0.0f, 0.0f, 0.0f, 0.0f);
    g->step.Set(0.0f, 0.0f, 0.0f, 0.0f);
    Vec3ScaleInl(&t, &ph->sideForce, c->invMass * 0.25f);
    g->step = t;
    Vec3ScaleInl(&t, &g->step, (float)ph->wheelsDown);
    ph->force = t;
    g->sum.Set(0.0f, 0.0f, 0.0f, 0.0f);
    for (i = 0; i < 4; i++)
        Vec3AddSelf(&g->sum, &w->wheel[i].load);
    Vec3ScaleInl(&t, &g->sum, c->invMass);
    g->step = t;
    Vec3AddSelf(&ph->force, &g->step);
    g->step = ph->gravity;
    if (c->timeScale < 1.0f)
        Vec3ScaleSelf(&g->step, c->timeScaleInv);
    if (ph->wheelsDown == 4)
        g->step.v[VX] = 0.0f;
    Vec3AddSelf(&ph->force, &g->step);
    if (ph->wheelsDown != 0) {
        Vec3TransformM100(&t, &ph->matGround, &ph->extForce);
        g->step = t;
        Vec3ScaleSelf(&g->step, c->invMass);
        Vec3AddSelf(&ph->force, &g->step);
    }

    /* The air drag. */
    ph->lift = 0.0f;
    float speed = ph->speed * c->timeScaleInv;
    g->local = ph->localVel;
    if (0.0f < Vec3LengthInl(&g->local)) {
        Vec3NormalizeSelf(&g->local);
        g->drag = (1.225f - ph->lift) * 0.15f * speed * speed * 1.7f;
        Vec3ScaleInl(&t, &g->local, -(g->drag * c->invMass));
        g->step = t;
        Vec3AddSelf(&ph->force, &g->step);
    }

    /* The rolling drag. */
    if (ph->wheelsDown != 0) {
        float v = ph->speed;
        if (v < 0.0f)
            v = -v;
        g->dragSpeed = v * c->timeScaleInv;
        g->dragSpeed = g->dragSpeed < 1.0f ? g->dragSpeed : 1.0f;
        g->drag = g->dragSpeed * 0.196f;
        if (10.0f < ph->speed) {
            WheelRec *wheel = w->wheel;
            for (i = 0; i < 4; i++, wheel++) {
                int kind = wheel->surface;
                if (kind > 0 && wheel->contact != 0)
                    g->drag += s_surfaceDrag[kind - 1] * 9.8f * g->dragSpeed;
            }
        }
        float forward = ph->localVel.v[VZ] * c->timeScaleInv;
        if (0.0f < forward)
            g->drag = -g->drag;
        else if (forward < -5.0f)
            g->drag = g->drag * 50.0f;
        else
            g->drag = g->drag * ((2.0f - forward) * 10.0f);
        ph->force.v[VZ] += g->drag;
    }
    Vec3TransformBankE100(&t, &ph->body, &ph->force);
    ph->accel = t;

    /* The jump state. */
    c->jumpEvent = 0;
    c->jumpScore = 0.0f;
    if (ph->wheelsDown != 4) {
        switch (ph->jumpState) {
        case 0:
            break;
        case 1:
            ph->jumpState = 2;
            ph->jumpTimer = 30;
        case 2:
            if (ph->wheelsDown == 0) {
                ph->jumpState = 3;
                c->jumpEvent = 1;
                c->jumpIndex = c->jumpPoint;
            }
            if (ph->jumpTimer > 0) {
                ph->jumpTimer--;
            } else {
                ph->jumpState = 0;
                ph->jumpTimer = 0;
            }
            break;
        case 3:
            c->airTime += 0.016666668f;
            c->jumpEvent = 2;
            break;
        }
    } else if (ph->jumpState >= 2) {
        ph->jumpState = 0;
        c->jumpEvent = 3;
        float air = c->airTime - 0.2f;
        if (0.0f < air) {
            float score = air * 3.57f;
            if (1.0f < score)
                score = 1.0f;
            c->jumpScore = score;
        }
        c->airTime = 0.0f;
    }

    /* The velocity. */
    ph->prevVel = ph->vel;
    ph->prevLocalVel = ph->localVel;
    Vec3ScaleInl(&t, &ph->accel, c->stepTime);
    g->step = t;
    Vec3AddSelf(&ph->vel, &g->step);
    Vec3ScaleInl(&t, &ph->accel, c->timeScale);
    c->frameAccel = t;
    float drop = c->prevGroundY - c->groundY;
    float push = drop - c->groundDrop;
    if (0.0f < push) {
        push *= c->stepRate * 0.001f;
        ph->vel.v[VY] += push * c->gripFactor;
    }
    c->groundDrop = drop;
    Vec3TransformM100(&t, &ph->body, &ph->vel);
    ph->localVel = t;

    /* The torque of the wheel loads. */
    ph->torque.Set(0.0f, 0.0f, 0.0f, 1.0f);
    t.Set(0.0f, 0.0f, 0.0f, 0.0f);
    sum.Set(0.0f, 0.0f, 0.0f, 0.0f);
    for (int k = 0; k < 4; k++) {
        Vec3CrossInl(&r, &w->wheel[k].load, &w->wheel[k].mount);
        t = r;
        Vec3AddSelf(&sum, &t);
    }
    ph->torque.v[VX] = sum.v[VX];
    ph->torque.v[VZ] = sum.v[VZ];

    /* The weight shift of the measured acceleration. */
    Vec3SubInl(&r, &ph->pos, &ph->prevPos);
    g->local = r;
    Vec3ScaleSelf(&g->local, c->stepRate);
    Vec3SubInl(&r, &g->local, &ph->prevMoveRate);
    g->step = r;
    Vec3TransformM100(&r, &ph->body, &g->step);
    ph->loadAccel = r;
    ph->prevMoveRate = g->local;
    Vec3ScaleInl(&r, &ph->loadAccel, ph->mass * c->stepRate);
    g->local = r;
    if (ph->wheelsDown != 4)
        g->local.v[VX] = 0.0f;
    float side = g->local.v[VX];
    float none = 0.0f;
    g->sum.v[VY] = none;
    g->sum.v[VW] = none;
    g->sum.v[VZ] = g->local.v[VZ] * 4.0f;
    g->sum.v[VX] = side;
    float share;
    if (0.0f <= side) {
        float limit = ph->sideLimit * 4.0f;
        share = side < limit ? side : limit;
        g->sum.v[VX] = share * 0.25f;
    } else {
        float limit = -ph->sideLimit * 4.0f;
        share = limit < side ? side : limit;
        g->sum.v[VX] = share * 0.25f;
    }
    float *shift = &g->sum.v[VZ];
    *shift = g->sum.v[VX] < ph->gripLimit ? g->sum.v[VX] : ph->gripLimit;
    *shift = -ph->gripLimit < g->sum.v[VX] ? g->sum.v[VX] : -ph->gripLimit;
    ph->torque.v[VX] -= g->sum.v[VZ] * w->wheel[0].mount.v[VY];
    ph->torque.v[VZ] += g->sum.v[VX] * w->wheel[0].mount.v[VY];

    /* Rounded to a thousandth. */
    Vec3ScaleSelf(&ph->torque, 1000.0f);
    n.x = (int)ph->torque.v[VX];
    n.y = (int)ph->torque.v[VY];
    n.z = (int)ph->torque.v[VZ];
    ph->torque.Set((float)n.x, (float)n.y, (float)n.z, 1.0f);
    Vec3ScaleSelf(&ph->torque, 0.001f);

    /* The angular velocity. */
    if (ph->collided != 0)
        ph->angVel.Set(0.0f, 0.0f, 0.0f, 1.0f);
    ph->angAccel.v[VX] = ph->torque.v[VX] / ph->inertiaX + ph->ratioX * ph->angVel.v[VY] * ph->angVel.v[VZ];
    ph->angAccel.v[VY] = 0.0f;
    ph->angAccel.v[VZ] = ph->torque.v[VZ] / ph->inertiaZ + ph->ratioZ * ph->angVel.v[VX] * ph->angVel.v[VY];
    Vec3ScaleInl(&r, &ph->angAccel, c->stepTime);
    g->up = r;
    Vec3ScaleInl(&r, &ph->angAccel, c->timeScale);
    c->frameAngAccel = r;
    Vec3AddSelf(&ph->angVel, &g->up);
    ph->extForce.Set(0.0f, 0.0f, 0.0f, 0.0f);
}

/* @implements 0x0b7ff4 us RidgeCarIntegrate
   WHAT IT DOES: The position half of the car's physics step. Turns the angular velocity and the
   yaw rate (+912) into this step's rotation, rounded to a thousandth of a radian, and applies it
   to the car's angles with CarRotationTurn. In the air the pitch is held within a quarter of pi and the
   roll within 0.15 pi, and the spin dies down. Then moves the position by the velocity (rounded
   the same way; while the replay state is 2 only the height moves and the velocity is cleared),
   keeps the heading of the velocity, and rebuilds the world to body matrix from the three angles
   and the position, with the gravity and the down direction in body space.
   HOW: angles are made with the Angle class, which wraps the value when it is built. The order
   word is an enum, a wheel count an int and an angle's whole word a long: stores and loads of the
   three do not wait for each other. The turn takes the angles through Value(), so the order
   word's store does not wait for those loads either. */
extern "C" void RidgeCarIntegrate(void *cp)
{
    RaceCar *c = (RaceCar *)cp;
    PhysRecord *ph = &c->ph;
    BodyRecord *g = (BodyRecord *)g_bodyRecord;
    V4f v;

    g->up.Set(0.0f, 1.0f, 0.0f, 1.0f);
    ph->prevRot = ph->rot;
    Vec3ScaleInl(&v, &ph->angVel, c->stepTimeInv);
    g->turn = v;
    Vec3ScaleInl(&v, &ph->angVel, c->timeScaleInv);
    c->frameAngVel = v;
    Angle yaw(ph->yawRate);
    yaw *= c->timeScale;
    g->turn.v[VY] += yaw.v.f;
    Rot3 r(Angle(g->turn.v[VX]), Angle(g->turn.v[VY]), Angle(g->turn.v[VZ]), 0);
    IVec4 n;
    g->turn.Set(r.a[0].Value(), r.a[1].Value(), r.a[2].Value(), 1.0f);
    Vec3ScaleSelf(&g->turn, 1000.0f);
    n.x = (int)g->turn.v[VX];
    n.y = (int)g->turn.v[VY];
    n.z = (int)g->turn.v[VZ];
    g->turn.Set((float)n.x, (float)n.y, (float)n.z, 1.0f);
    Vec3ScaleSelf(&g->turn, 0.001f);
    v.Set(ph->rot.a[0].v.f, ph->rot.a[1].v.f, ph->rot.a[2].v.f, 1.0f);
    V4f q = g->turn;
    CarRotationTurn(&v, &v, &q);
    ph->rot.Set(Angle(v.v[VX]), Angle(v.v[VY]), Angle(v.v[VZ]), 0);
    if (ph->wheelsDown == 0) {
        float maxPitch = 0.7853981852531433f;
        float maxRoll = 0.4712389409542084f;
        if (maxPitch < ph->rot.a[0].v.f)
            ph->rot.a[0] = Angle(maxPitch);
        if (ph->rot.a[0].v.f < -maxPitch)
            ph->rot.a[0] = Angle(-maxPitch);
        if (maxRoll < ph->rot.a[2].v.f)
            ph->rot.a[2] = Angle(maxRoll);
        if (ph->rot.a[2].v.f < -maxRoll)
            ph->rot.a[2] = Angle(-maxRoll);
        ph->angVel.v[VX] *= 0.98f;
        ph->angVel.v[VZ] *= 0.95f;
        ph->yawRate *= 0.98f;
    }

    /* The position. */
    ph->prevPos = ph->pos;
    Vec3ScaleInl(&q, &ph->vel, c->stepTime);
    g->move = q;
    Vec3ScaleInl(&q, &ph->vel, c->timeScale);
    c->frameVel = q;
    Vec3ScaleSelf(&g->move, 1000.0f);
    n.x = (int)g->move.v[VX];
    n.y = (int)g->move.v[VY];
    n.z = (int)g->move.v[VZ];
    g->move.Set((float)n.x, (float)n.y, (float)n.z, 1.0f);
    Vec3ScaleSelf(&g->move, 0.001f);
    if (c->replayState == 2) {
        ph->pos.v[VY] += g->move.v[VY];
        ph->vel.v[VX] = 0.0f;
        ph->vel.v[VZ] = 0.0f;
    } else {
        Vec3AddSelf(&ph->pos, &g->move);
    }
    ph->prevVelHeading = ph->velHeading;
    ph->velHeading = Atan2Poly(ph->vel.v[VZ], ph->vel.v[VX]);

    /* The world to body matrix. */
    _ZN6Mat43p11SetIdentityEv(&ph->body);
    M34 m;
    _ZN5Mat3411SetIdentityEv(&m);
    Angle roll(-ph->rot.a[2].v.f);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, roll.v, 0, 1);
    Angle pitch(-ph->rot.a[0].v.f);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, pitch.v, 1, 2);
    Angle heading(-ph->rot.a[1].v.f);
    _ZN5Mat3411RotatePlaneE5Angleii(&m, heading.v, 2, 0);
    ph->body.rot = m;
    V4f *origin = &ph->body.origin;
    *origin = ph->pos;
    g->up.Set(0.0f, 1.0f, 0.0f, 1.0f);
    Vec3TransformM100(&q, &ph->body, &g->up);
    g->move = q;
    SetScaled(q, g->move, 9.8f);
    ph->gravity = q;
    ph->down = g->move;
}

/* @implements 0x0b86ac us RidgeCarBookkeeping
   WHAT IT DOES: The car's per frame bookkeeping: runs CarUpdateWheels and RidgeCarCalcOrientation, stores the
   truncated course coordinate at +2144 as the record's segment (+428, the old one at +432),
   adds the wrapped segment step times 102 to the distance at +472 when it changed and sets
   the moved flag at +436. Then stores the ground speed at +496 of the global body record,
   the full speed at +1096 of the record and that speed times 3.6 at +1092, the values scaled
   by 3.125 at +7816+96 and +7816+88, and passes the speeds to the sub-objects at +8064
   (CarBlockApplySteering) and +7996 (CarLimitsUpdate).
   HOW: the point count is read as volatile, see RidgeCarUpdateCoursePosition. */
extern "C" void RidgeCarBookkeeping(void *cp)
{
    char *c = (char *)cp;
    char *ph = c + 5792;
    char *q = c + 7816;
    char *sb = c + 7996;
    char *g = (char *)g_bodyRecord;
    CarUpdateWheels(c);
    RidgeCarCalcOrientation(c);
    int old = INT(ph, 428);
    int k = (int)FLT(c, 2144);
    INT(ph, 432) = old;
    INT(ph, 428) = k;
    if (old != k) {
        MapMgr *mp = &g_mapManager;
        CourseRing *ring = (CourseRing *)mp->areas;
        int n = ring->count;
        int d = k - old;
        int h = n >> 1;
        if (h < d)
            d -= n;
        if (d < -h)
            d += n;
        INT(ph, 472) += d * 102;
    }
    if (INT(ph, 432) != INT(ph, 428))
        INT(ph, 436) = 1;
    else
        INT(ph, 436) = 0;
    V4w s = *(V4w *)(c + 9952);
    float h = sqrtf(s.x.f * s.x.f + s.z.f * s.z.f);
    FLT(g, 496) = h;
    float l = sqrtf(h * h + s.y.f * s.y.f);
    FLT(ph, 1096) = l;
    FLT(ph, 1092) = l * 3.6f;
    FLT(q, 96) = FLT(ph, 232) * 3.125f;
    FLT(q, 88) = FLT(ph, 1096) * 3.125f;
    CarBlockApplySteering(c + 8064, FLT(q, 96), FLT(q, 80), FLT(q, 20), FLT(ph, 1136), FLT(ph, 1096),
             FLT(ph, 1108), FLT(ph, 232));
    CarLimitsUpdate(sb, FLT(ph, 1096), FLT(ph, 1088));
}

/* The car's name in the database and its index. */
struct CarName {
    char *rec;
    int index;
};

/* An orientation quaternion. */
struct Quat {
    float v[4];
    Quat(float x, float y, float z, float w)
    {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = w;
    }
};

/* A position. */
struct Vec4 {
    float x, y, z, w;
    Vec4(float a, float b, float c, float d)
    {
        x = a;
        y = b;
        z = c;
        w = d;
    }
};

extern "C" {
void *memset(void *d, int v, unsigned int n) throw();
void _ZN3Car13CCarBufferPSP5ResetEv(void *c);
void _ZN3Car13CCarBufferPSP5SetupEii7CarNamei4Quat4Vec4(void *c, int type, int a, CarName n, int b, Quat q, Vec4 p);
void RidgeCarClearState(void *p);
void CarBlockClearUnit(void *p);
void CarBlockClear(void *p);
float CourseAreas8f_0e26dc(void *m, float d);
void RidgeCarLoadDriftValues(void *c);
void RidgeCarSetWord9904(void *c, int v);
}

/* Zeroes a 16-byte vector field. */
static inline void zero4(char *v)
{
    FLT(v, 0) = 0.0f;
    FLT(v, 4) = 0.0f;
    FLT(v, 8) = 0.0f;
    FLT(v, 12) = 0.0f;
}

/* Zeroes a 16-byte block of words (int typed, so its stores stay ordered with the car's other
   word stores). */
static inline void zero4i(char *v)
{
    INT(v, 0) = 0;
    INT(v, 4) = 0;
    INT(v, 8) = 0;
    INT(v, 12) = 0;
}

/* @implements 0x0b8884 us RidgeCarCalcHeading
   WHAT IT DOES: Finds the car's heading angles: the angle of the velocity and of the body's
   direction in the physics record (+960, +964), then, against the road direction at the
   course position, sets the two flags at +468 and +464 when the car points more than a quarter
   turn away from the road, and stores the lateral offset term at +1024.
   HOW: one variable holds both angle differences, so it outlives the first size taken from it and
   the two keep separate registers. */
extern "C" void RidgeCarCalcHeading(void *cp)
{
    char *c = (char *)cp;
    char *ph = c + 5792;
    FloatBits t[4];
    FloatBits u[4];
    FLT(ph, 960) = Atan2Poly(FLT(c, 6656), FLT(c, 6664));
    Vec3TransformBankE100(u, c + 6416, c + 5984);
    t[0].i = u[0].i;
    t[2].i = u[2].i;
    t[1].i = u[1].i;
    t[3].i = u[3].i;
    FLT(ph, 964) = Atan2Poly(t[2].f, t[0].f);
    MapMgr *mp = &g_mapManager;
    float road = CourseAreas8f_0e2260(mp->areas, (int)FLT(c, 2144));
    float d = AngleDifference(Atan2Poly(-t[0].f, t[2].f), road);
    float off = d;
    if (d < 0.0f)
        off = -d;
    if (1.5707963705f < off)
        *(short *)(ph + 468) = 1;
    else
        *(short *)(ph + 468) = 0;
    d = AngleDifference(FLT(ph, 20), road);
    if (d < 0.0f)
        d = -d;
    if (1.5707963705f < d)
        INT(ph, 464) = 1;
    else
        INT(ph, 464) = 0;
    FLT(ph, 1024) = -FLT(c, 2140) * 0.0010000000474974513f - FLT(ph, 4);
}

extern "C" {
unsigned int Random1(void);
float CourseAreas8f_0e3b3c(void *m, float a, float b);
}

/* @implements 0x0b89e8 us RidgeCarCalcCourseZones
   WHAT IT DOES: The course zone checks. While no zone is held (+1036 of the record is 0) the
   grip factor at +9900 is 1.0, and at 27.78 or more with the spin flag (+468) clear the car's
   course and lateral coordinates are tested against the zone table at +9592: an entry the car
   is inside holds the zone (its index at +9588, the segment at +1040, its factor at +9900).
   A held zone is released when the car is more than 10.0 from its segment. Then the factor at
   +9668 is 1.5 or the value of the table at +9644 the car is inside, and unless the word at
   +9672 is 255 (which sets +2112 to 1) the table at +9676 decides a hit: the countdown at
   +9692 is started from a random value (negative on a hit), counted towards zero, and the
   flag at +2112 is toggled when it runs out. */
extern "C" void RidgeCarCalcCourseZones(void *cp)
{
    char *c = (char *)cp;
    char *ph = c + 5792;
    MapMgr *mp = &g_mapManager;
    char *areas = mp->areas;
    if (SHT(ph, 1036) == 0) {
        FLT(c, 9900) = 1.0f;
        if (FLT(ph, 1096) >= 27.78f && SHT(ph, 468) == 0) {
            int a = (int)FLT(c, 2144);
            int b = (int)FLT(c, 2256);
            for (int i = 0; i < INT(c, 9584); i++) {
                if (a < INT(c, 9592 + i * 4))
                    break;
                if (b < INT(c, 9608 + i * 4)) {
                    INT(c, 9588) = i;
                    SHT(ph, 1036) = 1;
                    INT(ph, 1040) = INT(ph, 428);
                    FLT(c, 9900) = FLT(c, 9624 + i * 4);
                }
            }
        }
    }
    if (SHT(ph, 1036) == 1) {
        int seg = CourseAreas8f_0e2690(areas, INT(ph, 1040));
        float d = CourseAreas8f_0e3b3c(areas, FLT(c, 2144), (float)seg);
        if (d < 0.0f)
            d = -d;
        if (10.0f < d)
            SHT(ph, 1036) = 0;
    }
    FLT(c, 9668) = 1.5f;
    int x = (int)FLT(c, 2144);
    int z = (int)FLT(c, 2256);
    int n = INT(c, 9640);
    for (int i = 0; i < n; i++) {
        if (x < INT(c, 9644 + i * 4))
            break;
        if (z < INT(c, 9652 + i * 4))
            FLT(c, 9668) = FLT(c, 9660 + i * 4);
    }
    if (INT(c, 9672) == 255) {
        INT(c, 2112) = 1;
        return;
    }
    int hit = 0;
    int flip = 0;
    int hx = (int)FLT(c, 2144);
    int hz = (int)FLT(c, 2256);
    for (int i = 0; i < INT(c, 9672); i++) {
        if (hx < INT(c, 9676 + i * 4))
            break;
        if (hz < INT(c, 9684 + i * 4))
            hit = 1;
    }
    int k = INT(c, 9692);
    if (k == 0) {
        if (hit == 0) {
            if (INT(c, 2112) == 1) {
                k = Random1() % 10;
                k = INT(c, 9692) = k + 1;
            }
        } else if (INT(c, 2112) == 0) {
            k = Random1() % 10;
            k = INT(c, 9692) = ~k;
        }
    }
    if (k != 0) {
        if (k > 0) {
            if (hit == 1) {
                INT(c, 9692) = 0;
            } else {
                INT(c, 9692) = k - 1;
                if (k - 1 <= 0) {
                    flip = 1;
                    INT(c, 9692) = 0;
                }
            }
        } else {
            if (hit == 0) {
                INT(c, 9692) = 0;
            } else {
                INT(c, 9692) = k + 1;
                if (k + 1 >= 0) {
                    INT(c, 9692) = 0;
                    flip = 1;
                }
            }
        }
    }
    if (flip == 1)
        INT(c, 2112) = 1 - INT(c, 2112);
}

/* @implements 0x0b8d1c us RidgeCarNothing
   WHAT IT DOES: An empty function. */
extern "C" void RidgeCarNothing(void *c)
{
    (void)c;
}

/* @implements 0x0b8d24 us RidgeCarSetupRace
   WHAT IT DOES: Sets the race car up for a race: runs the car buffer's reset (_ZN3Car13CCarBufferPSP5ResetEv) and
   set up (_ZN3Car13CCarBufferPSP5SetupEii7CarNamei4Quat4Vec4, with an identity orientation and a zero position), stores the type and the
   database name, clears the physics record, sets the not-type-bit-0 flag at +6208, resets
   the sub-objects at +7816, +7996 and +8064, clears the block at +7696, takes the road point
   of the start distance from the course areas into +9572 with the second float at +9576 and
   the last word at +9580, clears the course zone tables (the zone factor at +9668 is 1.0),
   reads the drift values from the database (RidgeCarLoadDriftValues), clears the vectors and matrices from
   +9728 to +9840 and the step values, and sets the timing constants (1/60 and 60) and the
   1.0 scales from +9920 to +10040, clearing the rest up to +10112. */
extern "C" void RidgeCarSetupRace(void *cp, int type, int a, CarName n, int b, float d, float f, int last)
{
    char *c = (char *)cp;
    _ZN3Car13CCarBufferPSP5ResetEv(c);
    CarName nm = n;
    _ZN3Car13CCarBufferPSP5SetupEii7CarNamei4Quat4Vec4(c, type, a, nm, b, Quat(0.0f, 0.0f, 0.0f, 1.0f), Vec4(0.0f, 0.0f, 0.0f, 0.0f));
    INT(c, 80) = type;
    *(CarName *)(c + 92) = n;
    memset(c + 5792, 0, 1888);
    INT(c, 6208) = !(type & 1);
    RidgeCarClearState(c + 7816);
    CarBlockClearUnit(c + 7996);
    CarBlockClear(c + 8064);
    memset(c + 7696, 0, 80);
    INT(c, 7776) = 0;
    INT(c, 7780) = 0;
    INT(c, 7784) = 0;
    INT(c, 7788) = 0;
    INT(c, 7792) = 0;
    INT(c, 7796) = 0;
    INT(c, 7800) = 0;
    INT(c, 7804) = 0;
    INT(c, 7808) = 0;
    INT(c, 7812) = 0;
    MapMgr *mp = &g_mapManager;
    FLT(c, 9572) = CourseAreas8f_0e26dc(mp->areas, d);
    FLT(c, 9576) = f;
    INT(c, 9580) = last;
    INT(c, 9584) = 0;
    INT(c, 9588) = 0;
    for (int i = 0; i < 4; i++) {
        INT(c, 9592 + i * 4) = 0;
        INT(c, 9608 + i * 4) = 0;
        INT(c, 9624 + i * 4) = 0;
    }
    INT(c, 9640) = 0;
    for (int i = 0; i < 2; i++) {
        INT(c, 9644 + i * 4) = 0;
        INT(c, 9652 + i * 4) = 0;
        INT(c, 9660 + i * 4) = 0;
    }
    FLT(c, 9668) = 1.0f;
    INT(c, 9672) = 0;
    for (int i = 0; i < 2; i++) {
        INT(c, 9676 + i * 4) = 0;
        INT(c, 9684 + i * 4) = 0;
    }
    INT(c, 9692) = 0;
    INT(c, 9696) = 0;
    INT(c, 9700) = 0;
    INT(c, 9704) = 0;
    INT(c, 9708) = 0;
    INT(c, 9712) = 0;
    INT(c, 9716) = 0;
    INT(c, 9720) = 0;
    INT(c, 9724) = 0;
    RidgeCarLoadDriftValues(c);
    zero4i(c + 9728);
    INT(c, 9776) = 0;
    INT(c, 9744) = 0;
    INT(c, 9748) = 0;
    INT(c, 9752) = 0;
    INT(c, 9756) = 0;
    INT(c, 9760) = 0;
    INT(c, 9764) = 0;
    INT(c, 9768) = 0;
    INT(c, 9772) = 0;
    _ZN5Mat3411SetIdentityEv(c + 9792);
    _ZN5Mat3411SetIdentityEv(c + 9840);
    INT(c, 9888) = 0;
    INT(c, 9892) = 0;
    INT(c, 9896) = 0;
    INT(c, 9900) = 0;
    RidgeCarSetWord9904(c, 0);
    INT(c, 9908) = 0;
    INT(c, 9912) = 0;
    INT(c, 9916) = 0;
    FLT(c, 9920) = 1.0f;
    FLT(c, 9924) = 1.0f;
    FLT(c, 9928) = 1.0f;
    FLT(c, 9932) = 1.0f;
    FLT(c, 9936) = 0.016666668f;
    FLT(c, 9940) = 59.999996f;
    FLT(c, 9944) = 0.016666668f;
    FLT(c, 9948) = 0.0f;
    zero4(c + 9952);
    zero4(c + 9968);
    zero4(c + 9984);
    zero4(c + 10000);
    FLT(c, 10016) = 1.0f;
    FLT(c, 10020) = 1.0f;
    FLT(c, 10024) = 1.0f;
    FLT(c, 10028) = 1.0f;
    FLT(c, 10032) = 1.0f;
    FLT(c, 10036) = 1.0f;
    FLT(c, 10040) = 1.0f;
    INT(c, 10044) = 0;
    INT(c, 10048) = 0;
    INT(c, 10052) = 0;
    INT(c, 10056) = 0;
    INT(c, 10060) = 0;
    INT(c, 10064) = 0;
    INT(c, 10068) = 0;
    INT(c, 10072) = 0;
    INT(c, 10076) = 0;
    INT(c, 10080) = 0;
    INT(c, 10084) = 0;
    INT(c, 10088) = 0;
    INT(c, 10092) = 0;
    INT(c, 10096) = 0;
    INT(c, 10100) = 0;
    INT(c, 10104) = 0;
    INT(c, 10108) = 0;
    INT(c, 10112) = 0;
}

/* @implements 0x0b9098 us Matrix44CopyRotation
   WHAT IT DOES: Copies the first three entries of each row of a 4x4 matrix and sets the last
   column to zero, except the bottom right entry which is 1.0. */
extern "C" void Matrix44CopyRotation(float *dst, float *src)
{
    for (int i = 0; i < 4; i++)
        for (int k = 0; k < 3; k++)
            dst[i * 4 + k] = src[i * 4 + k];
    FLT(dst, 28) = 0.0f;
    FLT(dst, 44) = 0.0f;
    FLT(dst, 60) = 1.0f;
    FLT(dst, 12) = 0.0f;
}

/* @draft 0x0b90ec us RidgeCarLoadPointLists
   WHAT IT DOES: Reads the car's three point lists from the game database: when the car has a
   record key it finds that record, then reads the jump points ("JumpPointNum" and per point
   the start and end angles and the ratio), the steer points ("SteerPointNum", same fields) and
   the headlight points ("HeadLightPointNum", start and end angles). The jump list is at
   +9584, the steer list at +9640 and the headlight list at +9672. A headlight count of 255
   sets the flag at +2112 instead.
   HOW: DataBaseGet finds each cell, memcpy copies its value through g_cellCopy
   Remaining difference (2 of 241 words): at the start of the second block retail issues lui v0
   before lw a2, here the lw comes first. The two tie in sched2 (same priority, two dependents each)
   and the order sched1 left decides; what puts the address first there is not found. */
extern "C" void RidgeCarLoadPointLists(void *cp, char *key)
{
    char *c = (char *)cp;
    DbRec r;
    if (key != 0)
        r.p = DataBaseLookup(&g_courseDataBase, key, 0, g_courseDataBase.index, g_courseDataBase.count);
    else
        r.p = 0;
    memcpy(g_cellCopy, DataBaseGet(&g_courseDataBase, "JumpPointNum", r.p, 0, 0), s_cellSize[1]);
    INT(c, 9584) = g_cellCopy[0];
    for (int i = 0; i < INT(c, 9584); i++) {
        char *e = c + 4 * i;
        char *p = DataBaseGet(&g_courseDataBase, "JumpStartRzp0", r.p, i * 3, 0);
        int n = s_cellSize[2];
        memcpy(g_cellCopy, p, n);
        INT(e, 9592) = *(short *)g_cellCopy;
        memcpy(g_cellCopy, DataBaseGet(&g_courseDataBase, "JumpEndRzp0", r.p, i * 3, 0), n);
        INT(e, 9608) = *(short *)g_cellCopy;
        memcpy(g_cellCopy, DataBaseGet(&g_courseDataBase, "JumpRatio0", r.p, i * 3, 0), s_cellSize[4]);
        FLT(e, 9624) = *(float *)g_cellCopy;
    }
    memcpy(g_cellCopy, DataBaseGet(&g_courseDataBase, "SteerPointNum", r.p, 0, 0), s_cellSize[1]);
    INT(c, 9640) = g_cellCopy[0];
    for (int i = 0; i < INT(c, 9640); i++) {
        char *e = c + 4 * i;
        char *p = DataBaseGet(&g_courseDataBase, "SteerStartRzp0", r.p, i * 3, 0);
        int n = s_cellSize[2];
        memcpy(g_cellCopy, p, n);
        INT(e, 9644) = *(short *)g_cellCopy;
        memcpy(g_cellCopy, DataBaseGet(&g_courseDataBase, "SteerEndRzp0", r.p, i * 3, 0), n);
        INT(e, 9652) = *(short *)g_cellCopy;
        memcpy(g_cellCopy, DataBaseGet(&g_courseDataBase, "SteerRatio0", r.p, i * 3, 0), s_cellSize[4]);
        FLT(e, 9660) = *(float *)g_cellCopy;
    }
    INT(c, 9692) = 0;
    memcpy(g_cellCopy, DataBaseGet(&g_courseDataBase, "HeadLightPointNum", r.p, 0, 0), s_cellSize[1]);
    int heads = g_cellCopy[0];
    INT(c, 9672) = heads;
    if (heads == 255) {
        INT(c, 2112) = 1;
    } else {
        for (int i = 0; i < INT(c, 9672); i++) {
            char *e = c + 4 * i;
        char *p = DataBaseGet(&g_courseDataBase, "HeadLightStartRzp0", r.p, i * 2, 0);
            int n = s_cellSize[2];
            memcpy(g_cellCopy, p, n);
            INT(e, 9676) = *(short *)g_cellCopy;
            memcpy(g_cellCopy, DataBaseGet(&g_courseDataBase, "HeadLightEndRzp0", r.p, i * 2, 0), n);
            *(long *)(e + 9684) = *(short *)g_cellCopy;
        }
    }
}

extern "C" void Mat43p_ctor(void *m, float s) __asm__("_ZN6Mat43pC1Ef");
extern "C" void QuatToMat34(void *m, const void *q);

/* A point moved by the car's body offset at +9728, w set to 1.0. All three are vectors of the array
   kind: in sched2 every load may be one of the result's parts, so the loads come before the
   stores and have more dependants than the sums. */
static inline void BodyOffset(V4f &r, char *c, const V4f &p)
{
    r.v[VX] = p.v[VX] + ((V4f *)(c + 9728))->v[VX];
    r.v[VY] = p.v[VY] + ((V4f *)(c + 9728))->v[VY];
    r.v[VZ] = p.v[VZ] + ((V4f *)(c + 9728))->v[VZ];
    r.v[VW] = 1.0f;
}

/* @draft 0x0b94b0 us RidgeCarLoadDriftValues
   WHAT IT DOES: Reads the car's drift and nitro tuning values from the game database: when the
   car has a record key (+92) it finds that record, then copies the "DriftType", "Grade",
   "NitroFreq", "NitroTrigger" and "CorneringLossRatio" fields into +9696, +9700, +9704, +9708
   and +9724 of the car.
   HOW: the record handle is a two word struct (DbRec), so it lives in memory and is read again
   for each field; the byte size is read after the first field is found.
   Remaining difference (412 bytes against 404): this build addresses the database's fields from
   its high part (one extra pointer) and tests the key in v1 before copying it to a1; retail
   forms the database's address once and loads the key straight into a1. Cause: sched1 moves the
   call's arguments up into the entry block here, in retail nothing moves between blocks. That
   motion stops at 100 instructions and this function has 96, so retail had about five more
   then, perhaps one for each field read. */
extern "C" void RidgeCarLoadDriftValues(void *cp)
{
    char *c = (char *)cp;
    DbRec r;
    char *key = *(char **)(c + 92);
    if (key != 0)
        r.p = DataBaseLookup(&g_carDataBase, key, 0, g_carDataBase.index, g_carDataBase.count);
    else
        r.p = 0;
    char *type = DataBaseGet(&g_carDataBase, "DriftType", r.p, 0, 0);
    int n = s_cellSize[1];
    memcpy(g_cellCopy, type, n);
    INT(c, 9696) = g_cellCopy[0];
    memcpy(g_cellCopy, DataBaseGet(&g_carDataBase, "Grade", r.p, 0, 0), n);
    INT(c, 9700) = g_cellCopy[0];
    memcpy(g_cellCopy, DataBaseGet(&g_carDataBase, "NitroFreq", r.p, 0, 0), n);
    INT(c, 9704) = g_cellCopy[0];
    memcpy(g_cellCopy, DataBaseGet(&g_carDataBase, "NitroTrigger", r.p, 0, 0), n);
    INT(c, 9708) = g_cellCopy[0];
    memcpy(g_cellCopy, DataBaseGet(&g_carDataBase, "CorneringLossRatio", r.p, 0, 0), s_cellSize[4]);
    FLT(c, 9724) = *(float *)g_cellCopy;
}

/* @implements 0x0b9644 us RidgeCarPlaceWheels
   WHAT IT DOES: Places the body and the wheels: each wheel offset's height (+260 + 16 i) is
   the front (+9744) or rear (+9748) ride height plus the wheel's own (+9752 + 4 i), also kept
   at +452 + 16 i. Sets the front and rear wheel angles at +384 and +400 (steering from the
   records at +8112 and +8480, spin +9768) and the single angles at +416, +432, +516 and +532.
   Builds the body matrix from the orientation quaternion (+208) and the offset position,
   keeps it at +1152 (4x3) and +576 (4x4), then moves each wheel to its offset position (less
   the ride height) transformed by the body matrix, keeping the previous positions at +2000.
   HOW: every vector is of the array kind: once registers are given out each load of a sum may be
   one of the result's parts, so it has more dependants than a sum and is issued before it, and
   the 1.0 waits for the last load. */
extern "C" void RidgeCarPlaceWheels(void *cp)
{
    char *c = (char *)cp;
    M44 mat;
    V4f v;
    M34 t;
    Euler *fr = (Euler *)(c + 384);
    Euler *rr = (Euler *)(c + 400);
    FLT(c, 260) = FLT(c, 9744) + FLT(c, 9752);
    FLT(c, 276) = FLT(c, 9744) + FLT(c, 9756);
    FLT(c, 292) = FLT(c, 9748) + FLT(c, 9760);
    FLT(c, 308) = FLT(c, 9748) + FLT(c, 9764);
    FLT(c, 452) = FLT(c, 260);
    FLT(c, 468) = FLT(c, 276);
    FLT(c, 484) = FLT(c, 292);
    FLT(c, 500) = FLT(c, 308);
    Angle sf(-FLT(c, 8112));
    fr->Set(sf, Angle(FLT(c, 9768)), Angle(0.0f));
    Angle sr(-FLT(c, 8480));
    rr->Set(sr, Angle(FLT(c, 9768)), Angle(0.0f));
    *(Angle *)(c + 416) = Angle(-FLT(c, 8848));
    *(Angle *)(c + 432) = Angle(-FLT(c, 9216));
    *(Angle *)(c + 516) = Angle(FLT(c, 9768));
    *(Angle *)(c + 532) = Angle(FLT(c, 9768));
    Mat43p_ctor(&mat, 1.0f);
    BodyOffset(v, c, *(V4f *)(c + 144));
    *(V4f *)mat.m[3] = v;
    QuatToMat34(&t, c + 208);
    *(M34 *)mat.m = t;
    *(M44 *)(c + 1152) = mat;
    Matrix44CopyRotation((float *)(c + 576), (float *)&mat);
#define wp ((V4f *)(c + 320))
    for (int i = 0; i < 4; i++) {
        ((V4f *)(c + 2000))[i] = wp[i];
        BodyOffset(v, c, ((V4f *)(c + 256))[i]);
        wp[i] = v;
        wp[i].v[VY] = wp[i].v[VY] - (i < 2 ? FLT(c, 9744) : FLT(c, 9748));
        Vec3SetTransformedPointMat43pWrap(&v, &mat, &wp[i]);
        wp[i] = v;
    }
#undef wp
}

/* @implements 0x0b99c8 us RidgeCarGetHitFlag
   WHAT IT DOES: Returns the car's hit flag, the word at +1952 that CarCollision sets on both cars of a hit. */
extern "C" int RidgeCarGetHitFlag(void *c)
{
    return INT(c, 1952);
}

/* @implements 0x0b99d0 us RidgeCarMove
   WHAT IT DOES: Moves the car: adds the velocity at +1936 to the position at +144, then adds
   the velocity scaled by 0.001 (y and z negated, w 1.0) to the physics record's position.
   Unless the car's state at +80 is 1 with a mode word at +2108 other than 0 or 3, it also
   adds the vector at +1920 scaled by 0.06 (y and z negated) to the record's +192. Then takes
   the length of the +1920 vector scaled by 0.06, signed by the float at +1960, and stores it
   at +10112 when its size is larger than the size of the value there. */
extern "C" void RidgeCarMove(void *cp)
{
    char *c = (char *)cp;
    char *ph = c + 5792;
    V4w v;
    V4w t;
    Vec3AddSelf(c + 144, c + 1936);
    Vec3ScaleInl(&v, c + 1936, 0.001f);
    v.y.f = -v.y.f;
    v.z.f = -v.z.f;
    v.w.f = 1.0f;
    Vec3AddSelf(ph, &v);
    if (INT(c, 80) != 1 || INT(c, 2108) == 0 || INT(c, 2108) == 3) {
        Vec3ScaleInl(&t, c + 1920, 0.06f);
        v.y.i = t.y.i;
        v.z.i = t.z.i;
        v.x.i = t.x.i;
        v.y.f = -v.y.f;
        v.z.f = -v.z.f;
        v.w.f = 1.0f;
        Vec3AddSelf(ph + 192, &v);
    }
    Vec3ScaleInl(&t, c + 1920, 0.06f);
    v = t;
    float f1 = Vec3LengthInl(&v);
    if (FLT(c, 1960) < 0.0f)
        f1 = -f1;
    float f0 = FLT(c, 10112);
    if (f0 < 0.0f)
        f0 = -f0;
    float f3 = f1 < 0.0f ? -f1 : f1;
    if (f0 < f3)
        FLT(c, 10112) = f1;
}

/* @implements 0x0b9b8c us RidgeCarBuildDirections
   WHAT IT DOES: When the car's state at +128 is not 1, sets four vectors in the physics record
   at +64 (each 16 bytes): each is a matrix row transformed by Vec3SetTransformedPointMat43pWrap, with y and z negated,
   w set to 1.0, then scaled by Vec3ScaleSelf to length 1000. Then calls CarBuildFrameBlock on the list at
   g_carEventList and returns the word at +1888; returns 0 otherwise.
   The row is copied from the local result as a struct of three floats (`*(V3f *)(p + 128) = o`): a block move,
   so the three word loads come first in retail's order, and the float negations still depend on the stores. */
extern "C" int RidgeCarBuildDirections(void *cp)
{
    char *c = (char *)cp;
    int r = 0;
    char *b = c + 5792;
    if (INT(c, 128) != 1) {
        float one = 1.0f;
        for (int n = 0; n < 4; n++) {
            char *p = b + n * 16;
            struct V3f {
                float x, y, z;
            } o;
            Vec3SetTransformedPointMat43pWrap(&o, c + 6560, p + 64);
            *(V3f *)(p + 128) = o;
            FLT(p, 132) = -FLT(p, 132);
            FLT(p, 136) = -FLT(p, 136);
            FLT(p, 140) = one;
            Vec3ScaleSelf(p + 128, 1000.0f);
        }
        CarBuildFrameBlock(g_carEventList, c);
        r = INT(c, 1888);
    }
    return r;
}

/* @implements 0x0b9c78 us RidgeCarTrackPeakSpeed
   WHAT IT DOES: Takes a vector from the car's field at +1856 scaled by 0.06 and its length
   along the car's heading, and stores the sign-corrected value at +10112 when it is larger. */
extern "C" void RidgeCarTrackPeakSpeed(void *cp)
{
    char *c = (char *)cp;
    struct V4 {
        float x, y, z, w;
    };
    V4 v;
    V4 out;
    Vec3ScaleInl(&out, c + 1856, 0.06f);
    v = out;
    float f1 = Vec3LengthInl(&v);
    if (FLT(c, 1896) < 0.0f)
        f1 = -f1;
    float f0 = FLT(c, 10112);
    float f3 = f1;
    if (f0 < 0.0f)
        f0 = -f0;
    if (f1 < 0.0f)
        f3 = -f1;
    if (f0 < f3)
        FLT(c, 10112) = f1;
}

/* @draft 0x0b9d28 us RidgeCarSetReplayState
   WHAT IT DOES: When the second argument is zero, reads the word at +9912, runs RidgeCarOpenDriveGate
   when that word is 2 and the first argument is 0, then stores the first argument at +7948
   and +9912 and the old word at +9916. Otherwise stores the old word at +9916 and switches on
   the first argument: case 0 sets +9912 and +9916 to 2, case 2 runs RidgeCarOpenDriveGate and clears
   +9912 when the word is 2, case 4 sets +9912 to 1; then stores the word at +7948.
   Retail's jump table (kReplayStateJumpTable) has 7 entries, so cases 1, 3, 5 and 6 are listed empty; the old word lives in a2 itself; sched2 reverses independent stores, so the first arm's stores are written 9912, 9916, 7948.
   Remaining difference: one word (the jump table's data now matches since the functions follow address order): the table index shift reads s1 in retail and a1 here. Postreload leaves both uses as s1; the a1 comes from copyprop_hardreg_forward (cprop_registers), which carries s1 == a1 from block 0 into the bounds-check block and on into the dispatch block (each has one predecessor laid out before it). Retail's dispatch block did not inherit that value, so in retail it must have had a second predecessor or an earlier-laid-out source. The .rodata word after the table: retail has RidgeCarLoadDriftValues's "DriftType" strings at 0x1ac900, before the table at 0x1ac944, then the floats; here RidgeCarLoadDriftValues is defined after this function, so its strings land after the table. That is source order in this file, not this function. */
extern "C" void RidgeCarSetReplayState(void *cp, int a1, int a2)
{
    char *c = (char *)cp;
    if (a2 == 0) {
        a2 = INT(c, 9912);
        if (a2 == 2 && a1 == 0) {
            RidgeCarOpenDriveGate(c);
            a2 = INT(c, 9912);
        }
        INT(c, 9912) = a1;
        INT(c, 9916) = a2;
        INT(c, 7948) = a1;
        return;
    }
    a2 = INT(c, 9912);
    INT(c, 9916) = a2;
    switch (a1) {
    case 0:
        INT(c, 9912) = INT(c, 9916) = 2;
        a2 = 2;
        break;
    case 1:
    case 3:
    case 5:
    case 6:
        break;
    case 2:
        if (a2 == 2) {
            RidgeCarOpenDriveGate(c);
            a2 = 0;
            INT(c, 9912) = 0;
        }
        break;
    case 4:
        INT(c, 9912) = 1;
        a2 = 1;
        break;
    default:
        break;
    }
    INT(c, 7948) = a2;
}

/* @implements 0x0b9e04 us RidgeCarSetWord9904
   WHAT IT DOES: Stores the second argument at +9904 of the car. */
extern "C" void RidgeCarSetWord9904(void *c, int v)
{
    INT(c, 9904) = v;
}

/* @implements 0x0b9e0c us RidgeCarOpenDriveGate
   WHAT IT DOES: Stores 1.0 at +7836 of the car (the follower's offset field). */
extern "C" void RidgeCarOpenDriveGate(void *c)
{
    FLT(c, 7836) = 1.0f;
}

/* @implements 0x0b9e1c us RidgeCarPublishState
   WHAT IT DOES: Copies the step's results from the physics record to the fields the rest of the
   game reads: the wheel spin, gear, engine speed and pedals (three bits each of the input word),
   the boost share, the slip ratio of each wheel, the wheel travel, the three nitro gauges (the
   charge in hundreds, spread over the gauges from the current one on), the rear suspension
   bottoming out, the wrong way flag (after 300 frames, not for a sliding car), then the
   position, the orientation quaternion, velocity, acceleration, angular acceleration and angular
   velocity in the drawn car's axes and millimetres, the speed, the four wheel heights and the
   height over the ground.
   HOW: the gear and the engine speed are chained assignments that end at the car's own field.
   The zero of the angle triple and of the last comparison is one value (f22), see Rcb01Angle.
   The quaternion is a class of its own, so its copy does not wait for the vectors' stores.
   WAITS: no
   entry: c = the car; exit: nothing */
extern "C" void RidgeCarPublishState(void *cp)
{
    RaceCar *c = (RaceCar *)cp;
    PhysRecord *ph = &c->ph;
    WheelBlock *w = &c->wheels;
    Follower *f = &c->follower;
    V4f t;

    c->wheelSpin = w->spin;
    unsigned int input = c->input;
    c->gear = c->meterGear = c->keptGear = f->gear + 1;
    c->rpm = c->meterRpm = c->keptRpm = f->rpm;
    c->boostPressure = f->boostPressure;
    c->gas = (float)((input >> 8) & 7) / 7.0f;
    c->brake = (float)((input >> 11) & 7) / 7.0f;
    c->boostShare = (c->boostLevel - 1.0f) * c->boostFallGain;
    c->boostShare = c->boostShare < 1.0f ? c->boostShare : 1.0f;
    c->shiftState = f->shiftState;
    c->wheelTurn = ph->localVel.v[VZ] * c->stepTime / c->rearRadius;
    c->slip[2] = c->slip[3] = c->slip[0] = c->slip[1] = c->wheelSlip[2] = c->wheelSlip[3] =
        c->wheelSlip[0] = c->wheelSlip[1] = c->slipRatio;
    for (int i = 0; i < 4; i++) {
        if (w->wheel[i].contact == 0)
            c->wheelTravel[i] = 0.0f;
        else
            c->wheelTravel[i] = 1.0f - w->wheel[i].travel / w->wheel[i].rest;
    }

    /* The nitro gauges. */
    float hold = c->boostHold;
    float charge = c->boostCharge;
    int slot = c->boostSlot;
    if (hold != 0.0f) {
        c->boostGauge[slot] = hold < 100.0f ? hold : 100.0f;
    } else {
        c->boostGauge[slot] = charge < 100.0f ? charge : 100.0f;
        charge = 0.0f < charge - 100.0f ? charge - 100.0f : 0.0f;
    }
    slot = (slot + 1) % 3;
    c->boostGauge[slot] = charge < 100.0f ? charge : 100.0f;
    slot = (slot + 1) % 3;
    float rest = 0.0f < charge - 100.0f ? charge - 100.0f : 0.0f;
    c->boostGauge[slot] = rest < 100.0f ? rest : 100.0f;

    if (c->replayState != 2) {
        c->rearBottomed = 0.0f;
        if (w->wheel[2].travel <= 0.0f && w->wheel[2].contact != 0)
            c->rearBottomed = 0.5f;
        if (w->wheel[3].travel <= 0.0f && w->wheel[3].contact != 0)
            c->rearBottomed += 0.5f;
        c->boostState = c->nitroState;
        if (ph->wrongWay == 1) {
            c->wrongWayFrames++;
            if (c->ph.sliding == 0 && c->wrongWayFrames > 300)
                c->wrongWay = 1;
        } else {
            c->wrongWay = 0;
            c->wrongWayFrames = 0;
        }
    }

    /* The drawn car's position and motion. */
    Vec3SubInl(&t, &ph->pos, &ph->bodyOffset);
    c->pos = t;
    c->pos.SetYZ1(-c->pos.v[VY], -c->pos.v[VZ]);
    Vec3ScaleSelf(&c->pos, 1000.0f);
    CarQuat q;
    Rcb01Rot r(-ph->rot.a[0], ph->rot.a[1], ph->rot.a[2], 4);
    EulerToQuatDup(&q, &r);
    c->rot = q;
    c->vel = c->frameVel;
    c->vel.SetYZ1(-c->vel.v[VY], -c->vel.v[VZ]);
    Vec3ScaleSelf(&c->vel, 16.666669845581055f);
    c->accel = c->frameAccel;
    c->accel.SetYZ1(-c->accel.v[VY], -c->accel.v[VZ]);
    Vec3ScaleSelf(&c->accel, 0.2777833640575409f);
    c->angAccel = c->frameAngAccel;
    c->angAccel.SetYZ1(-c->angAccel.v[VY], -c->angAccel.v[VZ]);
    c->angVel = c->frameAngVel;
    c->angVel.SetYZ1(-c->angVel.v[VY], -c->angVel.v[VZ]);
    c->speed = ph->speed * 16.666669845581055f;
    c->wheelHeight[1] = HeightInMm(w->wheel[0].hub, w->wheel[0].travel);
    c->wheelHeight[0] = HeightInMm(w->wheel[1].hub, w->wheel[1].travel);
    c->wheelHeight[3] = HeightInMm(w->wheel[2].hub, w->wheel[2].travel);
    c->wheelHeight[2] = HeightInMm(w->wheel[3].hub, w->wheel[3].travel);
    c->groundClearance = c->pos.v[VY] - c->groundY;
    c->groundClearance = 0.0f < c->groundClearance ? c->groundClearance : 0.0f;
}

extern "C" void RidgeCarSyncPhysicsRecord(void *cp);

/* @implements 0x0ba4a4 us RidgeCarPlaceAtStart
   WHAT IT DOES: Builds the car's geometry and puts it on the start grid. Reads the wheelbase,
   tracks and wheel radii of the car model and the spec's sizes (CarDims), sets the four wheel
   positions and angles, takes the road position and heading of the start distance and side
   (+9572, +9576) into the course position state, then builds the physics side in metres: the
   body offset, the four wheel hubs with their suspension, the hit corners, the spring rates that
   carry the car's weight at rest and the inertia of a box of the car's size. Sets the car's
   angles from the ground normal, publishes position and orientation, runs the virtual slots 19
   (wheel placement) and 21 (course distance), and sets the nitro tuning, from the spec record
   when its kind is 2, with the rates derived from it.
   HOW: the scaled sizes are read in the spec's order and stored front first, then rear. */
extern "C" void RidgeCarPlaceAtStart(void *cp)
{
    RaceCar *c = (RaceCar *)cp;
    PhysRecord *ph = &c->ph;
    WheelBlock *w = &c->wheels;
    V4f t;
    float xs[4];
    float ys[4];
    float zs[4];

    _ZN3Car13CCarBufferPSP13SetupHitStateEv(c);
    CarDimensions *d = c->dimensions;
    c->wheelbase = d->wheelbase;
    c->frontTrack = d->frontTrack;
    c->rearTrack = d->rearTrack;
    c->frontRadius = d->frontRadius * 0.001f;
    c->rearRadius = d->rearRadius * 0.001f;
    CarDims *s = &c->spec->dims;
    c->dims.frontRide = s->frontRide;
    c->dims.rearRide = s->rearRide;
    c->dims.frontTrackExtra = s->frontTrackExtra;
    c->dims.rearTrackExtra = s->rearTrackExtra;
    c->dims.frontShare = s->frontShare;
    c->dims.length = s->length;
    c->dims.width = s->width;
    c->dims.height = s->height;
    c->dims.centreHeight = s->centreHeight;
    c->dims.frontValueA = s->frontValueA;
    c->dims.frontValueB = s->frontValueB;
    c->dims.chaseEyeRaise = s->chaseEyeRaise;
    c->dims.chaseEyeBack = s->chaseEyeBack;
    float frontTravel = s->frontTravel;
    float rearTravel = s->rearTravel;
    float frontLift = s->frontLift;
    float rearLift = s->rearLift;
    float frontRadiusExtra = s->frontRadiusExtra;
    float rearRadiusExtra = s->rearRadiusExtra;
    c->dims.frontRadiusExtra = frontRadiusExtra * 0.001f;
    c->dims.rearRadiusExtra = rearRadiusExtra * 0.001f;
    c->dims.frontLift = frontLift * 0.001f;
    c->dims.frontTravel = -frontTravel * 0.001f;
    c->dims.rearLift = rearLift * 0.001f;
    c->dims.rearTravel = -rearTravel * 0.001f;
    if (ph->spec->drive & 1)
        c->follower.driveRadius = c->rearRadius;
    else
        c->follower.driveRadius = c->frontRadius;

    /* The wheel positions in the drawn car's axes. */
    c->frontHeight = c->frontRadius * 1000.0f + c->dims.frontRide;
    c->rearHeight = c->rearRadius * 1000.0f + c->dims.rearRide;
    float front = c->frontTrack + c->dims.frontTrackExtra;
    float rear = c->rearTrack + c->dims.rearTrackExtra;
    xs[0] = front * 0.5f;
    xs[1] = -front * 0.5f;
    xs[2] = rear * 0.5f;
    xs[3] = -rear * 0.5f;
    ys[0] = c->frontHeight;
    ys[1] = c->frontHeight;
    ys[2] = c->rearHeight;
    ys[3] = c->rearHeight;
    float wheelbase = c->wheelbase;
    float zf = -wheelbase * c->dims.frontShare * 0.01f;
    zs[0] = zf;
    zs[1] = zf;
    float zr = wheelbase + zf;
    zs[2] = zr;
    zs[3] = zr;
    for (int i = 0; i < 4; i++) {
        c->wheelBasePos[i].Set(xs[i], ys[i], zs[i], 1.0f);
        c->wheelPos[i].Set(xs[i], ys[i], zs[i], 1.0f);
        c->wheelRot[i].Set(Angle(0.0f), Angle(0.0f), Angle(0.0f), 0);
        c->wheelBaseRot[i].Set(Angle(0.0f), Angle(0.0f), Angle(0.0f), 0);
    }

    /* The place on the course. */
    MapMgr *mp = &g_mapManager;
    char *areas = mp->areas;
    float dist = CourseAreas8f_0e26dc(areas, c->startDist);
    float heading = CourseAreas8f_0e2260(areas, (int)dist);
    float x, y, z;
    CourseAreas8f_0e2d10(areas, &x, &y, &z, c->startSide, dist);
    c->pos.Set(x, y, z, 1.0f);
    V4f v = c->pos;
    CarPhysPlaceWheels(c->course, v, xs, zs, c->startIndex, heading, dist);
    CarPhysicsStep(c->course);
    c->bodyOffset.Set(0.0f, 0.0f, -(zs[2] - c->wheelbase * 0.5f), 1.0f);
    SetFlipped(t, 0.0f, c->dims.height * c->dims.centreHeight * 0.001f, 0.0f);
    ph->bodyOffset = t;

    /* The wheel hubs in metres. */
    SetFlipped(t, c->wheelPos[1].v[VX], c->wheelPos[1].v[VY] + c->dims.frontLift * 1000.0f + 100.0f, c->wheelPos[1].v[VZ]);
    Vec3ScaleSelf(&t, 0.001f);
    w->wheel[0].hub = t;
    SetFlipped(t, c->wheelPos[0].v[VX], c->wheelPos[0].v[VY] + c->dims.frontLift * 1000.0f + 100.0f, c->wheelPos[0].v[VZ]);
    Vec3ScaleSelf(&t, 0.001f);
    w->wheel[1].hub = t;
    SetFlipped(t, c->wheelPos[3].v[VX], c->wheelPos[3].v[VY] + c->dims.rearLift * 1000.0f + 100.0f, c->wheelPos[3].v[VZ]);
    Vec3ScaleSelf(&t, 0.001f);
    w->wheel[2].hub = t;
    SetFlipped(t, c->wheelPos[2].v[VX], c->wheelPos[2].v[VY] + c->dims.rearLift * 1000.0f + 100.0f, c->wheelPos[2].v[VZ]);
    Vec3ScaleSelf(&t, 0.001f);
    w->wheel[3].hub = t;
    for (int i = 0; i < 4; i++) {
        w->wheel[i].hub.v[VY] -= ph->bodyOffset.v[VY];
        if (i < 2) {
            w->wheel[i].travel = w->wheel[i].rest = c->dims.frontTravel;
            w->wheel[i].rest += c->dims.frontLift;
        } else {
            w->wheel[i].travel = w->wheel[i].rest = c->dims.rearTravel;
            w->wheel[i].rest += c->dims.rearLift;
        }
        if (i < 2)
            w->wheel[i].radius = c->frontRadius + c->dims.frontRadiusExtra;
        else
            w->wheel[i].radius = c->rearRadius + c->dims.rearRadiusExtra;
        w->wheel[i].mount.Set(w->wheel[i].hub.v[VX], -ph->bodyOffset.v[VY], w->wheel[i].hub.v[VZ], 1.0f);
        if (Abs(w->wheel[i].mount.v[VX]) < 0.1f) {
            if (w->wheel[i].mount.v[VX] < 0.0f)
                w->wheel[i].mount.v[VX] = -1.0f;
            else
                w->wheel[i].mount.v[VX] = 1.0f;
        }
        const HitCorner *corner = &c->hit->corner[i];
        ph->corner[i].Set(corner->x * 0.001f, w->wheel[i].hub.v[VY], corner->z * 0.001f, 1.0f);
        Vec3SubSelf(&ph->corner[i], &ph->bodyOffset);
        w->wheel[i].pos.Set(w->wheel[i].hub.v[VX], w->wheel[i].hub.v[VY] + w->wheel[i].travel, w->wheel[i].hub.v[VZ], 1.0f);
    }

    /* The springs that carry the car at rest, and the inertia. */
    float frontArm = -w->wheel[0].hub.v[VZ];
    float rearArm = w->wheel[2].hub.v[VZ];
    w->wheel[0].spring = ph->mass * rearArm / (frontArm + rearArm) * 9.8f * 0.5f;
    w->wheel[2].spring = ph->mass * frontArm / (frontArm + rearArm) * 9.8f * 0.5f;
    w->wheel[0].spring /= c->dims.frontTravel;
    w->wheel[2].spring /= c->dims.rearTravel;
    w->wheel[1].spring = w->wheel[0].spring;
    w->wheel[3].spring = w->wheel[2].spring;
    w->wheel[0].sink = 0.0f;
    w->wheel[1].sink = 0.0f;
    w->wheel[2].sink = 0.0f;
    w->wheel[3].sink = 0.0f;
    float share = ph->mass / 12.0f;
    float length = c->dims.length * 0.001f;
    float width = c->dims.width * 0.001f;
    float height = c->dims.height * 0.001f;
    length *= length;
    width *= width;
    height *= height;
    ph->inertiaX = (length + height) * share;
    ph->inertiaY = (length + width) * share;
    ph->inertiaZ = (width + height) * share;
    ph->ratioX = (ph->inertiaY - ph->inertiaZ) / ph->inertiaX;
    ph->ratioY = (ph->inertiaZ - ph->inertiaX) / ph->inertiaY;
    ph->ratioZ = (ph->inertiaX - ph->inertiaY) / ph->inertiaZ;

    /* The angles of the ground, and the drawn car's position. */
    ph->rot.Set(Angle(0.0f), Angle(0.0f), Angle(0.0f), 4);
    RidgeCarSyncPhysicsRecord(c);
    ph->groundNormal = c->groundNormal;
    ph->groundNormal.SetYZ1(-ph->groundNormal.v[VY], -ph->groundNormal.v[VZ]);
    Rot3 tilt(0.0f, 0.0f, 0.0f);
    tilt.a[0] = Angle(-Atan2Poly(ph->groundNormal.v[VZ], -ph->groundNormal.v[VY]));
    float len = sqrtf(ph->groundNormal.v[VY] * ph->groundNormal.v[VY] + ph->groundNormal.v[VZ] * ph->groundNormal.v[VZ]);
    tilt.a[2] = Angle(Atan2Poly(ph->groundNormal.v[VX], len));
    ph->rot.a[0] = Angle(-tilt.a[0].v.f);
    ph->rot.a[2] = Angle(-tilt.a[2].v.f);
    Vec3SubInl(&v, &ph->pos, &ph->bodyOffset);
    c->pos = v;
    c->pos.SetYZ1(-c->pos.v[VY], -c->pos.v[VZ]);
    Vec3ScaleSelf(&c->pos, 1000.0f);
    CarQuat q;
    Rot3 r(-ph->rot.a[0], ph->rot.a[1], ph->rot.a[2], 4);
    EulerToQuatDup(&q, &r);
    c->rot = q;
    typedef void (*VFn)(void *);
    (*(VFn *)(c->vptr + 76))(c);
    (*(VFn *)(c->vptr + 84))(c);

    /* The nitro. */
    c->groundDrop = 0.0f;
    w->drive = ph->spec->drive;
    w->driveState = 0;
    c->nitro.riseFrames = 50;
    c->nitro.holdFrames = 300;
    ph->yawRate = 0.0f;
    ph->slideLimit = 16.0f;
    c->nitro.startLevel = 1.0499999523162842f;
    c->nitro.peakLevel = 1.2f;
    c->nitro.chargeRate = 0.1f;
    c->nitro.highSpeed = 55.555599212646484f;
    c->nitro.lowSpeed = 33.33335876464844f;
    c->nitro.gripFloor = 0.2f;
    c->nitro.startCharge = 0.0f;
    if (c->spec->kind == 2) {
        NitroTune *tune = &c->spec->nitro;
        c->nitro.startLevel = tune->startLevel;
        c->nitro.riseFrames = tune->riseFrames;
        c->nitro.peakLevel = tune->peakLevel;
        c->nitro.holdFrames = tune->holdFrames;
        c->nitro.startCharge = tune->startCharge;
        c->nitro.chargeRate = tune->chargeRate;
        c->nitro.highSpeed = tune->highSpeed * 0.2777779996395111f;
        c->nitro.lowSpeed = tune->lowSpeed * 0.2777779996395111f;
        c->nitro.gripFloor = tune->gripFloor;
    }
    c->boostCharge = c->nitro.startCharge;
    c->boostRiseStep = (c->nitro.peakLevel - c->nitro.startLevel) / (float)c->nitro.riseFrames;
    c->boostHoldStep = 100.0f / (float)c->nitro.holdFrames;
    c->gripSpeedGain = 1.0f / (c->nitro.highSpeed - c->nitro.lowSpeed);
    c->boostFallGain = 1.0f / (c->nitro.peakLevel - 1.0f);
    _ZN5Mat3411SetIdentityEv(&ph->matA);
    _ZN5Mat3411SetIdentityEv(&ph->matBody);
    _ZN5Mat3411SetIdentityEv(&ph->matGround);
    _ZN5Mat3411SetIdentityEv(&ph->matB);
    _ZN5Mat3411SetIdentityEv(&ph->matC);
    _ZN6Mat43p11SetIdentityEv(&ph->body);
}

/* @implements 0x0bb154 us RidgeCarSyncPhysicsRecord
   WHAT IT DOES: Builds a vector from the car's words at +144, +148 and +152 (the last two
   negated, the w component 1.0), normalises it to length 0.001 with Vec3ScaleSelf and stores it in
   the physics record. Then stores the truncated word at +2144 into the record at +428, adds the
   word at +980 of the record to the float at +4 of the record, and writes the result of
   WrapAngleSplitTurn on the word at +2136 to +20 of the record. The record words are copied as
   the float/int union, so the reload of +5796 (the record's second word) stays after them. */
extern "C" void RidgeCarSyncPhysicsRecord(void *cp)
{
    char *c = (char *)cp;
    char *ph = c + 5792;
    FloatBits v[4];
    v[0].i = INT(c, 144);
    v[1].i = INT(c, 148);
    v[2].i = INT(c, 152);
    v[1].f = -v[1].f;
    v[2].f = -v[2].f;
    v[3].f = 1.0f;
    Vec3ScaleSelf(v, 0.001f);
    ((FloatBits *)ph)[0] = v[0];
    int k = (int)FLT(c, 2144);
    ((FloatBits *)ph)[3] = v[3];
    ((FloatBits *)ph)[1] = v[1];
    ((FloatBits *)ph)[2] = v[2];
    FLT(c, 5796) = FLT(c, 5796) + FLT(c, 6772);
    INT(ph, 428) = k;
    FloatBits t;
    t.f = FLT(c, 2136);
    WrapAngleSplitTurn(&t.f);
    INT(c, 5812) = t.i;
}

/* @implements 0x0bb220 us RidgeCarApplySpec
   WHAT IT DOES: Takes the spec record (the second argument). Stores 1.0 divided by its word at
   +12 at +9888 and stores the word at +12 at +1060 of the physics record. Then runs four
   records of 368 bytes from +8336 (each takes its +16 word into +36 and +40, adds the spec's
   +16 word to it, and sets +24 and +28 from the spec's +20 and +24 words scaled by 9.8 / 0.3
   and +32 to 10.0). Sets +1080 and +1072 to the physics record's +1060 times 9.8, calls
   CarSpeedCurveSetTable on +7816 with the spec's +28, stores the spec's +208 record at +8048, scales its
   +212 word by 1/3.6 when its +236 word is 0 (then sets that word to 1), and sets +9892 to
   1.0 divided by the word at +16 of that record.
   The word at +8048 is reached through the sub-object at +7996 (address taken before the call). */
extern "C" void RidgeCarApplySpec(void *cp, void *spec)
{
    char *c = (char *)cp;
    char *s = (char *)spec;
    char *ph = c + 5792;
    char *o = c + 7996;
    float inv = 1.0f / FLT(s, 12);
    FLT(ph, 1060) = FLT(s, 12);
    *(void **)(ph + 1104) = spec;
    FLT(c, 9888) = inv;
    char *p = c + 8336;
    for (int i = 3; i >= 0; i--) {
        float v = FLT(p, 16);
        FLT(p, 36) = v;
        FLT(p, 40) = v;
        FLT(p, 16) = v + FLT(s, 16);
        FLT(p, 24) = FLT(s, 20) * 9.8f / 0.3f;
        FLT(p, 28) = FLT(s, 24) * 9.8f / 0.3f;
        FLT(p, 32) = 10.0f;
        p += 368;
    }
    float t = FLT(ph, 1060) * 9.8f;
    FLT(ph, 1072) = t;
    FLT(ph, 1080) = t;
    CarSpeedCurveSetTable(c + 7816, (float *)(s + 28));
    char *a = s + 208;
    *(void **)(o + 52) = a;
    if (INT(a, 28) == 0) {
        INT(a, 28) = 1;
        FLT(a, 4) = FLT(a, 4) * 0.2777779996f;
    }
    INT(ph, 1272) = 0;
    char *q = *(char **)(o + 52);
    FLT(c, 9892) = 1.0f / FLT(q, 16);
}

/* @implements 0x0bb350 us RidgeCarClearState
   WHAT IT DOES: Clears the car's fields from +4 to +176 (the words at +140 are set to 1.0).
   Remaining difference: the constant is read from .rodata at 0x1acb30 and written as a literal;
   not yet compared. */
extern "C" void RidgeCarClearState(void *cp)
{
    char *c = (char *)cp;
    INT(c, 4) = 0;
    INT(c, 8) = 0;
    INT(c, 12) = 0;
    INT(c, 16) = 0;
    INT(c, 20) = 0;
    INT(c, 24) = 0;
    INT(c, 28) = 0;
    INT(c, 32) = 0;
    INT(c, 36) = 0;
    INT(c, 40) = 0;
    INT(c, 44) = 0;
    INT(c, 48) = 0;
    INT(c, 52) = 0;
    INT(c, 56) = 0;
    INT(c, 60) = 0;
    INT(c, 64) = 0;
    INT(c, 68) = 0;
    INT(c, 72) = 0;
    INT(c, 76) = 0;
    INT(c, 80) = 0;
    INT(c, 84) = 0;
    INT(c, 88) = 0;
    INT(c, 92) = 0;
    INT(c, 96) = 0;
    INT(c, 100) = 0;
    INT(c, 104) = 0;
    INT(c, 108) = 0;
    INT(c, 112) = 0;
    INT(c, 116) = 0;
    INT(c, 120) = 0;
    INT(c, 124) = 0;
    INT(c, 128) = 0;
    INT(c, 132) = 0;
    INT(c, 136) = 0;
    FLT(c, 140) = 1.0f;
    INT(c, 144) = 0;
    INT(c, 148) = 0;
    INT(c, 152) = 0;
    INT(c, 156) = 0;
    INT(c, 160) = 0;
    INT(c, 164) = 0;
    INT(c, 168) = 0;
    INT(c, 172) = 0;
    INT(c, 176) = 0;
}

/* @implements 0x0bb40c us CarSpeedCurveSetTable
   WHAT IT DOES: Stores the pointer to a 20 float table in the car, keeps the largest of its
   values at +152, stores that value over 15 at +160 and then overwrites it with the value
   capped at 2.0, which it returns. */
extern "C" float CarSpeedCurveSetTable(void *cp, float *v)
{
    char *c = (char *)cp;
    INT(c, 152) = 0;
    float *p = v + 1;
    INT(c, 0) = (int)v;
    for (int k = 19; k >= 0; k--) {
        float x = *p;
        float m = FLT(c, 152);
        float r = x < m ? m : x;
        FLT(c, 152) = r;
        p++;
    }
    float m = FLT(c, 152);
    FLT(c, 160) = m / 15.0f;
    float r = m < 2.0f ? m : 2.0f;
    FLT(c, 160) = r;
    return r;
}
