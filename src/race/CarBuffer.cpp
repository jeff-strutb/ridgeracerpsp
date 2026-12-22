/* The car buffer object file (retail 0x0ec364 to 0x0edc98, "Car::CCarBufferPSP"): the base of
   every race car object. It holds the car's state as the model and the race read it (position,
   orientation quaternion, wheel positions and angles, the wheel matrices), the car model, the
   car's motion state and its dynamics block. It builds the car's matrices from that state,
   resets the state, sets a car up from its database record and loads its model, colour table,
   hit model and dynamics data by the record's type. */

struct CSequence;
struct Matrix;
void * FindNamedData(CSequence *, const char *);
void StoreTransform(Matrix *);

class CPackage;
class CSequence {
public:
    CPackage *FindScenePlayer(const char *name);
    void RequestScene(const char *name);
};

class CPackage {
public:
    void *FindFile(const char *name);
};

namespace DB {
class CDataBase {
public:
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int add, int *names, unsigned int n);
    int Find(const char *name, int *names, unsigned int n);
};
}

extern "C" {
void *memcpy(void *d, const void *s, unsigned int n) throw();
int sprintf(char *buf, const char *fmt, ...) throw();
void WrapAngleSplitTurn(void *a);
void CarPhysConstruct(void *m);
void CarPhysDestruct(void *m);
void CCarModelC1Ev(void *m);
void SetIdentityTransform(void);
void PaintBody(void *res, int r, int g, int b);
void ResetWheelEffects(void *car) __asm__("_Z17ResetWheelEffectsP7RaceCar");
}

/* A table of the game database (made elsewhere). */
struct CTable {
    int vtable;
    int cols;
    int count;
    int p12[3];
    int *index;
};
extern CTable g_carDataBase;
extern unsigned char g_cellCopy[];
extern const int s_cellSizeByte;
extern const int s_cellSize[];   /* the database's field sizes by type (s_cellSizeByte is [1]) */
extern char g_resourceName[];
extern char g_sequence[];

/* The first byte of the record last read from the database. */
static inline int rec_byte() { return g_cellCopy[0]; }

/* An angle in radians, kept in range by WrapAngleSplitTurn. */
union Angle {
    float a;
    Angle() : a(0) {}
    Angle(float r) : a(r) { WrapAngleSplitTurn(this); }
};

/* Euler angles with their axis order. */
struct Euler {
    Angle a[3];
    int order;
    Euler()
    {
        a[0] = Angle(0.0f);
        a[1] = Angle(0.0f);
        a[2] = Angle(0.0f);
        order = 0;
    }
    void Set(Angle x, Angle y, Angle z)
    {
        a[0] = x;
        a[1] = y;
        a[2] = z;
        order = 0;
    }
};

struct Quat {
    float v[4];
    Quat() {}
    Quat(float x, float y, float z, float w)
    {
        v[0] = x;
        v[1] = y;
        v[2] = z;
        v[3] = w;
    }
};

struct Vec3 {
    float x, y, z;
};

/* A position or direction, kept as an array: the stores through Set() are then elements of one
   member, which the scheduler orders against each other (four named members would count as
   never overlapping). */
struct Vec4 {
    float v[4];
    void Set(float a, float b, float c)
    {
        v[0] = a;
        v[1] = b;
        v[2] = c;
        v[3] = 1.0f;
    }
};

/* The 4x3 matrix with padded rows (the camera math library). */
struct Mat43p {
    float m[4][4];
    Mat43p() {}
    Mat43p(const Euler &e);
    Mat43p(const Quat &q);
    Mat43p &SetIdentity();
    Vec4 &T() { return *(Vec4 *)m[3]; }
};
extern "C" {
extern "C" void _ZN6Mat43pC1ERK5Euler(Mat43p *m, const Euler *e);
extern "C" void _ZN6Mat43pC1ERK4Quat(Mat43p *m, const Quat *q);
}
inline Mat43p::Mat43p(const Euler &e) { _ZN6Mat43pC1ERK5Euler(this, &e); }
inline Mat43p::Mat43p(const Quat &q) { _ZN6Mat43pC1ERK4Quat(this, &q); }

/* The 4x4 matrix. */
struct Mat44 {
    float m[4][4];
};

static inline void mat44_set(Mat44 &d, const Mat43p &s)
{
    d.m[0][0] = s.m[0][0];
    d.m[0][1] = s.m[0][1];
    d.m[0][2] = s.m[0][2];
    d.m[1][0] = s.m[1][0];
    d.m[1][1] = s.m[1][1];
    d.m[1][2] = s.m[1][2];
    d.m[2][0] = s.m[2][0];
    d.m[2][1] = s.m[2][1];
    d.m[2][2] = s.m[2][2];
    d.m[3][0] = s.m[3][0];
    d.m[3][1] = s.m[3][1];
    d.m[3][2] = s.m[3][2];
    d.m[0][3] = 0;
    d.m[1][3] = 0;
    d.m[2][3] = 0;
    d.m[3][3] = 1.0f;
}

/* A plain matrix slot. */
struct Mat {
    float m[4][4];
};

/* The car's name in the database and its index. */
struct CarName {
    char *rec;
    int index;
};

/* The car's colour and the name words after it, also written as plain bytes. */
union ColourName {
    struct {
        int colour;
        short words[8];
    } part;
    char bytes[20];
};

/* The car's motion state (made and destroyed elsewhere). */
struct CMotion {
    char p0[624];
    CMotion() { CarPhysConstruct(this); }
    ~CMotion() { CarPhysDestruct(this); }
};

/* The car's hit state, set up from its hit model. */
struct CHit {
    char p0[264];
    void SelectOutline(void *hit, int type) __asm__("SelectOutline");
};

/* The car model's renderer part, as far as this file reads it. */
struct CModelPart {
    char p0[1612];
    unsigned int colour2;
    unsigned int colour3;
    char p1620[92];
    void SetLight(unsigned int v) { colour3 = colour2 = v; }
};

/* The car model (CarModel.cpp). */
struct CCarModel {
    char p0[288];
    CModelPart model;
    char res[16];
    char p2016[720];
    CCarModel() { CCarModelC1Ev(this); }
    int SetupModel(void *data, int a, void *b, int colour);
    void Release();
};

/* The car's dynamics block: four sets of Euler angles among plain data. */
struct CCarDyn {
    char p0[16];
    Euler e16;
    char p32[16];
    Euler e48;
    char p64[768];
    Euler e832;
    char p848[96];
    Euler e944;
    CCarDyn();
};

namespace Car {

class CCarBufferPSP {
public:
    CCarBufferPSP();
    virtual ~CCarBufferPSP();
    virtual void Start();
    virtual void Step();
    virtual void UpdateWheels();
    virtual void UpdateOrientation();
    virtual void UpdateCoursePosition();
    virtual void ApplySteering();
    virtual void UpdateLimits();
    virtual void UpdateBodyMatrix();
    virtual void UpdateCourseZones();
    virtual void UpdateHeading();
    virtual void PlaceWheelsUnlessType1();
    virtual void Stop();
    virtual void EmptyCarSlot14();
    virtual int GetHitFlag();
    virtual void Move();
    virtual int BuildDirections();
    virtual void TrackPeakSpeed();

    void GetPosition(Vec3 &out) const;
    Mat43p GetMatrix() const;
    void GetMatrixInto(Mat43p &out) const;
    void GetMatrix44(Mat44 &out) const;
    Mat43p GetWheelMatrix(int i) const;
    void GetWheelMatrixInto(int i, Mat43p &out) const;
    void GetWheelMatrix44(int i, Mat44 &out) const;
    Mat43p GetSecondWheelMatrix(int i) const;
    void GetSecondWheelMatrixInto(int i, Mat43p &out) const;
    void GetSecondWheelMatrix44(int i, Mat44 &out) const;
    void SetColourBytes(const char *c);
    void Reset();
    void Setup(int type, int a, CarName name, int b, Quat q, Vec4 p);
    void SetupHitState();
    void LoadResources();
    void BuildModel();
    void ReleaseModel();

    char p4[72];
    int active;
    int carType;
    int ownCar;
    int randomValue;
    CarName name;
    int linkId;
    ColourName colourName;
    int replayState;
    int hidden;
    char p132[12];
    Vec4 pos;
    Vec4 vel;
    Vec4 accel;
    float speed;
    char p196[12];
    Quat rot;
    Vec4 angAccel;
    Vec4 angVel;
    Vec4 wheelPos[4];
    Vec4 wheel[4];
    Euler wheelAng[4];
    Vec4 wheel2[4];
    Euler wheelAng2[4];
    Mat world[9];
    Mat bodyMat[9];
    float brakeDiscGlow;
    float brakeDiscGlowLow;
    float brakeGlow;
    float braking;
    float gas;
    float brake;
    int gear;
    float rpm;
    float clearedAtSetup1760;
    float wallOffsetX;
    float wallOffsetY;
    float wallOffsetZ;
    float slip0;
    float slip1;
    float slip2;
    float slip3;
    float boostShare;
    int jumpEvent;
    int jumpIndex;
    int startGrade;
    float clearedOnReset1808;
    float clearedOnReset1812;
    int meterGear;
    float meterRpm;
    float clearedAtReset1824;
    int wrongWay;
    float boostPressure;
    float boostGauge0;
    float boostGauge1;
    float boostGauge2;
    char p1848[8];
    Vec4 wallPush;
    Vec4 contactPush;
    int hitKind;
    int clearedAtSetup1892;
    float wallHitAngle;
    float wallHitDamage;
    Vec4 wallDirection;
    Vec4 pushSum;
    Vec4 push;
    int carHit;
    int clearedAtSetup1956;
    float hitTurn;
    float hitStrength;
    int clearedAtReset1968;
    int clearedAtReset1972;
    int clearedAtReset1976;
    float clearedAtReset1980;
    float clearedAtReset1984;
    char p1988[12];
    Vec4 prevWheelPos[4];
    int wheelSlip[4];
    int wheelTravel[4];
    float rearBottomed;
    float groundClearance;
    int skidState;
    int boostState;
    int lamp;
    float wheelTurn;
    int shiftState;
    int effectFlags;
    CMotion motion;
    void *hit;
    CHit hitState;
    void *mdl;
    void *clut;
    void *dyn;
    char p3032[8];
    CCarModel model;
    int colour;
    int light;
    char p5784[8];
    CCarDyn dynamics;
};

}

using namespace Car;

/* @implements 0x0ec364 us _ZN3Car13CCarBufferPSPC2Ev
   WHAT IT DOES: Builds the car buffer: its wheel angles, motion state, car model and dynamics
   block, then resets the car's state. */
/* @implements 0x0ec4f0 us _ZN3Car13CCarBufferPSPC1Ev
   WHAT IT DOES: The same, as the complete object constructor. */
CCarBufferPSP::CCarBufferPSP() : randomValue(0)
{
    Reset();
}

/* @implements 0x0ec67c us _ZN3Car13CCarBufferPSPD2Ev
   WHAT IT DOES: Takes down the motion state. */
/* @implements 0x0ec6a4 us _ZN3Car13CCarBufferPSPD1Ev
   WHAT IT DOES: The same, as the complete object destructor. */
/* @implements 0x0ec6cc us _ZN3Car13CCarBufferPSPD0Ev
   WHAT IT DOES: The same, then frees the object. */
CCarBufferPSP::~CCarBufferPSP()
{
}

/* @implements 0x0ec708 us _ZNK3Car13CCarBufferPSP11GetPositionER4Vec3
   WHAT IT DOES: Returns the car's position. */
void CCarBufferPSP::GetPosition(Vec3 &out) const
{
    out.x = pos.v[0];
    out.y = pos.v[1];
    out.z = pos.v[2];
}

/* @implements 0x0ec724 us _ZNK3Car13CCarBufferPSP9GetMatrixEv
   WHAT IT DOES: Returns the car's matrix: its orientation, translated to its position. */
Mat43p CCarBufferPSP::GetMatrix() const
{
    Mat43p m(rot);
    m.T() = pos;
    return m;
}

/* @implements 0x0ec780 us _ZNK3Car13CCarBufferPSP13GetMatrixIntoER6Mat43p
   WHAT IT DOES: The same, into the given matrix. */
void CCarBufferPSP::GetMatrixInto(Mat43p &out) const
{
    out = Mat43p(rot);
    out.T() = pos;
}

/* @implements 0x0ec818 us _ZNK3Car13CCarBufferPSP11GetMatrix44ER5Mat44
   WHAT IT DOES: The same, as a 4x4 matrix. */
void CCarBufferPSP::GetMatrix44(Mat44 &out) const
{
    Mat43p m;
    GetMatrixInto(m);
    mat44_set(out, m);
}

/* @implements 0x0ec8b8 us _ZNK3Car13CCarBufferPSP14GetWheelMatrixEi
   WHAT IT DOES: Returns wheel i's matrix: its angles, translated to its position. */
Mat43p CCarBufferPSP::GetWheelMatrix(int i) const
{
    Mat43p m(wheelAng[i]);
    m.T() = wheelPos[i];
    return m;
}

/* @implements 0x0ec91c us _ZNK3Car13CCarBufferPSP18GetWheelMatrixIntoEiR6Mat43p
   WHAT IT DOES: The same, into the given matrix. */
void CCarBufferPSP::GetWheelMatrixInto(int i, Mat43p &out) const
{
    out = Mat43p(wheelAng[i]);
    out.T() = wheelPos[i];
}

/* @implements 0x0ec9c8 us _ZNK3Car13CCarBufferPSP16GetWheelMatrix44EiR5Mat44
   WHAT IT DOES: The same, as a 4x4 matrix. */
void CCarBufferPSP::GetWheelMatrix44(int i, Mat44 &out) const
{
    Mat43p m;
    GetWheelMatrixInto(i, m);
    mat44_set(out, m);
}

/* @implements 0x0eca68 us _ZNK3Car13CCarBufferPSP20GetSecondWheelMatrixEi
   WHAT IT DOES: Returns wheel i's matrix from the second set of wheel angles and positions. */
Mat43p CCarBufferPSP::GetSecondWheelMatrix(int i) const
{
    Mat43p m(wheelAng2[i]);
    m.T() = wheel2[i];
    return m;
}

/* @implements 0x0ecacc us _ZNK3Car13CCarBufferPSP24GetSecondWheelMatrixIntoEiR6Mat43p
   WHAT IT DOES: The same, into the given matrix. */
void CCarBufferPSP::GetSecondWheelMatrixInto(int i, Mat43p &out) const
{
    out = Mat43p(wheelAng2[i]);
    out.T() = wheel2[i];
}

/* @implements 0x0ecb78 us _ZNK3Car13CCarBufferPSP22GetSecondWheelMatrix44EiR5Mat44
   WHAT IT DOES: The same, as a 4x4 matrix. */
void CCarBufferPSP::GetSecondWheelMatrix44(int i, Mat44 &out) const
{
    Mat43p m;
    GetSecondWheelMatrixInto(i, m);
    mat44_set(out, m);
}

/* @implements 0x0ecc18 us _ZN3Car13CCarBufferPSP14SetColourBytesEPKc
   WHAT IT DOES: Copies the car's six colour bytes. */
void CCarBufferPSP::SetColourBytes(const char *c)
{
    memcpy(colourName.bytes, c, 6);
}

/* @draft 0x0ecc4c us _ZN3Car13CCarBufferPSP5ResetEv
   WHAT IT DOES: Resets the car's state: no record, the identity orientation at the origin, the
   wheels at (+-1000, 300, +-1000) with zero angles, and the wheel matrices from the current
   view matrix and the identity.
   HOW: clears the fields in order, then sets the angular velocity to (0, 1, 0), the two sets of wheel positions and
   the two sets of wheel angles, and fills the nine matrices of each set from one local. The
   empty name, the identity orientation and the two matrices are declared before the wheels are
   set: their stack slots (0, 16, 32, 96) come before those of the wheel angles (160 on).
   The colour and name words are a union, whose clears wait for the vectors' stores.
   Remaining difference: 2 of 434 words: the addresses of wheelPos[1] and wheelPos[2] are formed in
   the other order (same registers); the scheduler holds the two equal and takes the first written.
   Setting wheelPos[2] before wheelPos[1] gives 6 words: the stores follow the written order.
   WAITS: no
   entry: this; exit: nothing */
void CCarBufferPSP::Reset()
{
    CarName n;

    active = 0;
    carType = 0;
    ownCar = 0;
    n.rec = 0;
    name = n;
    linkId = -1;
    colourName.part.colour = 0;
    colourName.part.words[0] = 0;
    colourName.part.words[1] = 0;
    colourName.part.words[2] = 0;
    colourName.part.words[3] = 0;
    colourName.part.words[4] = 0;
    colourName.part.words[5] = 0;
    colourName.part.words[6] = 0;
    colourName.part.words[7] = 0;
    replayState = 0;
    hidden = 0;
    randomValue = 0;
    Quat q(0, 0, 0, 1.0f);
    Mat view;
    Mat43p id;
    rot = q;
    pos.Set(0, 0, 0);
    vel.Set(0, 0, 0);
    accel.Set(0, 0, 0);
    speed = 0;
    angAccel.Set(0, 0, 0);
    angVel.Set(0, 0, 0);
    gas = 0;
    brake = 0;
    gear = 1;
    rpm = 0;
    clearedAtSetup1760 = 0;
    wallOffsetX = wallOffsetY = wallOffsetZ = 1000000.0f;
    slip0 = 0;
    slip1 = 0;
    slip2 = 0;
    slip3 = 0;
    boostShare = 0;
    meterGear = 1;
    jumpEvent = 0;
    jumpIndex = 0;
    startGrade = 0;
    clearedOnReset1808 = 0;
    clearedOnReset1812 = 0;
    meterRpm = 0;
    clearedAtReset1824 = 0;
    wrongWay = 0;
    boostPressure = 0;
    boostGauge0 = 0;
    boostGauge1 = 0;
    boostGauge2 = 0;
    wallPush.Set(0, 0, 0);
    contactPush.Set(0, 0, 0);
    hitKind = 0;
    clearedAtSetup1892 = 0;
    wallHitAngle = 0;
    wallHitDamage = 0;
    wallDirection.Set(0, 0, 0);
    pushSum.Set(0, 0, 0);
    push.Set(0, 0, 0);
    carHit = 0;
    clearedAtSetup1956 = 0;
    hitTurn = 0;
    hitStrength = 0;
    clearedAtReset1968 = 0;
    clearedAtReset1972 = 0;
    clearedAtReset1976 = 0;
    clearedAtReset1980 = 0;
    clearedAtReset1984 = 0;
    for (int i = 0; i < 4; i++) {
        wheel[i].v[0] = 0;
        wheel[i].v[1] = 0;
        wheel[i].v[2] = 0;
        wheel[i].v[3] = 0;
        prevWheelPos[i].v[0] = 0;
        prevWheelPos[i].v[1] = 0;
        prevWheelPos[i].v[2] = 0;
        prevWheelPos[i].v[3] = 0;
        wheelSlip[i] = 0;
        wheelTravel[i] = 0;
    }
    rearBottomed = 0;
    groundClearance = 0;
    skidState = 0;
    boostState = 0;
    lamp = 0;
    wheelTurn = 0;
    shiftState = 0;
    effectFlags = 0;
    hit = 0;
    mdl = 0;
    clut = 0;
    dyn = 0;
    colour = 0;
    light = 0;
    angVel.Set(0, 1.0f, 0);
    wheelPos[0].Set(1000.0f, 300.0f, -1000.0f);
    wheelPos[1].Set(-1000.0f, 300.0f, -1000.0f);
    wheelPos[2].Set(1000.0f, 300.0f, 1000.0f);
    wheelPos[3].Set(-1000.0f, 300.0f, 1000.0f);
    wheelAng[0].Set(Angle(0.0f), Angle(0.0f), Angle(0.0f));
    wheelAng[1].Set(Angle(0.0f), Angle(0.0f), Angle(0.0f));
    wheelAng[2].Set(Angle(0.0f), Angle(0.0f), Angle(0.0f));
    wheelAng[3].Set(Angle(0.0f), Angle(0.0f), Angle(0.0f));
    wheel2[0].Set(1000.0f, 300.0f, -1000.0f);
    wheel2[1].Set(-1000.0f, 300.0f, -1000.0f);
    wheel2[2].Set(1000.0f, 300.0f, 1000.0f);
    wheel2[3].Set(-1000.0f, 300.0f, 1000.0f);
    wheelAng2[0].Set(Angle(0.0f), Angle(0.0f), Angle(0.0f));
    wheelAng2[1].Set(Angle(0.0f), Angle(0.0f), Angle(0.0f));
    wheelAng2[2].Set(Angle(0.0f), Angle(0.0f), Angle(0.0f));
    wheelAng2[3].Set(Angle(0.0f), Angle(0.0f), Angle(0.0f));
    brakeDiscGlow = 1.0f;
    brakeDiscGlowLow = 1.0f;
    brakeGlow = 0;
    braking = 0;
    SetIdentityTransform();
    StoreTransform((Matrix *)&view);
    for (int i = 0; i < 9; i++)
        world[i] = view;
    id.SetIdentity();
    for (int i = 0; i < 9; i++)
        bodyMat[i] = *(Mat *)&id;
}

/* @implements 0x0ed314 us _ZN3Car13CCarBufferPSP5SetupEii7CarNamei4Quat4Vec4
   WHAT IT DOES: Sets the car up: its type, record, orientation and position, with the
   velocities and the other motion values cleared, reads its effect type from the database and
   sets up its wheel effects.
   HOW: copies the arguments in, clears the motion fields, fetches the record's "EffectType"
   cell first and then copies it to the shared cell buffer, whose first byte is the type.
   WAITS: no
   entry: the car type, the second id, the record's name, the random value, the orientation and
   the position; exit: nothing */
void CCarBufferPSP::Setup(int type, int a, CarName n, int b, Quat q, Vec4 p)
{
    active = 1;
    carType = type;
    ownCar = a;
    name = n;
    randomValue = b;
    replayState = 0;
    rot = q;
    pos = p;
    vel.Set(0, 0, 0);
    accel.Set(0, 0, 0);
    angAccel.Set(0, 0, 0);
    angVel.Set(0, 0, 0);
    gas = 0;
    brake = 0;
    gear = 1;
    rpm = 0;
    clearedAtSetup1760 = 0;
    wallOffsetX = wallOffsetY = wallOffsetZ = 1000000.0f;
    slip0 = 0;
    slip1 = 0;
    slip2 = 0;
    slip3 = 0;
    clearedOnReset1808 = 0;
    clearedOnReset1812 = 0;
    meterGear = 1;
    meterRpm = 0;
    wallPush.Set(0, 0, 0);
    contactPush.Set(0, 0, 0);
    hitKind = 0;
    clearedAtSetup1892 = 0;
    wallHitAngle = 0;
    wallHitDamage = 0;
    pushSum.Set(0, 0, 0);
    push.Set(0, 0, 0);
    carHit = 0;
    clearedAtSetup1956 = 0;
    hitTurn = 0;
    hitStrength = 0;
    const char *key = "EffectType";
    char *cell = ((DB::CDataBase *)&g_carDataBase)->Get(key, name.rec, 0, 0);
    memcpy(g_cellCopy, cell, s_cellSizeByte);
    effectFlags = rec_byte();
    hit = 0;
    ResetWheelEffects(this);
}

/* @implements 0x0ed568 us _ZN3Car13CCarBufferPSP13SetupHitStateEv
   WHAT IT DOES: Sets up the hit state from the hit model for the car's type. */
void CCarBufferPSP::SetupHitState()
{
    hitState.SelectOutline(hit, carType);
}

/* The row number of a record in the car database. */
static inline int CarNumber(char *rec)
{
    return ((DB::CDataBase *)&g_carDataBase)->Find(rec, g_carDataBase.index, g_carDataBase.count);
}

/* @implements 0x0ed58c us _ZN3Car13CCarBufferPSP13LoadResourcesEv
   WHAT IT DOES: Loads the car's model, colour table, hit model and dynamics data: for the
   player's and the other cars by the record's car name ("<name>_M"), for a panel car by its
   panel type's numbered entries, and for type 0x4001 the "<record>_S" set with no dynamics.
   HOW: the car's row number is found through an inline that takes the record's name; the
   column name is held in a local. */
void CCarBufferPSP::LoadResources()
{
    char *rec = name.rec;
    if (rec == 0)
        return;
    switch (carType) {
    case 1:
    case 0x1001:
    case 0x8001: {
        const char *col = "CarName";
        sprintf(g_resourceName, "%s_M", ((DB::CDataBase *)&g_carDataBase)->Get(col, rec, 0, 0));
        mdl = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(g_resourceName))->FindFile("Mdl");
        sprintf(g_resourceName, "%s_M", name.rec);
        clut = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(g_resourceName))->FindFile("Clut");
        sprintf(g_resourceName, "%s_M", ((DB::CDataBase *)&g_carDataBase)->Get(col, name.rec, 0, 0));
        hit = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(g_resourceName))->FindFile("Hit");
        sprintf(g_resourceName, "%s_M", name.rec);
        dyn = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(g_resourceName))->FindFile("Dyn");
        break;
    }
    case 2:
    case 0x2002:
        memcpy(g_cellCopy, ((DB::CDataBase *)&g_carDataBase)->Get("PanelType", rec, 0, 0), s_cellSizeByte);
        sprintf(g_resourceName, "Mdl%d", g_cellCopy[0]);
        mdl = FindNamedData((CSequence *)g_sequence, g_resourceName);
        sprintf(g_resourceName, "Clut%d", CarNumber(name.rec));
        clut = FindNamedData((CSequence *)g_sequence, g_resourceName);
        memcpy(g_cellCopy, ((DB::CDataBase *)&g_carDataBase)->Get("PanelType", name.rec, 0, 0), s_cellSizeByte);
        sprintf(g_resourceName, "Hit%d", g_cellCopy[0]);
        hit = FindNamedData((CSequence *)g_sequence, g_resourceName);
        sprintf(g_resourceName, "Dyn%d", CarNumber(name.rec));
        dyn = FindNamedData((CSequence *)g_sequence, g_resourceName);
        break;
    case 0x4001:
        sprintf(g_resourceName, "%s_S", rec);
        mdl = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(g_resourceName))->FindFile("Mdl");
        sprintf(g_resourceName, "%s_S", name.rec);
        clut = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(g_resourceName))->FindFile("Clut");
        sprintf(g_resourceName, "%s_S", name.rec);
        hit = ((CPackage *)((CSequence *)g_sequence)->FindScenePlayer(g_resourceName))->FindFile("Hit");
        dyn = 0;
        break;
    }
}

/* @implements 0x0ed938 us _ZN3Car13CCarBufferPSP10BuildModelEv
   WHAT IT DOES: Builds the car model from the loaded model and colour table in the colour of
   the car's grade, and when the car has a colour and a light level sets the palette from the
   colour's three bytes and the model's light levels. */
void CCarBufferPSP::BuildModel()
{
    char *f = ((DB::CDataBase *)&g_carDataBase)->Get("Grade", name.rec, 0, 0);
    memcpy(g_cellCopy, f, s_cellSize[1]);
    model.SetupModel(mdl, 1, clut, rec_byte() % 3);
    if (colour >= 0 && light >= 0) {
        PaintBody(model.res, colour & 0xff, (colour >> 8) & 0xff, (colour >> 16) & 0xff);
        model.model.SetLight(light);
    }
}

/* @implements 0x0eda14 us _ZN3Car13CCarBufferPSP12ReleaseModelEv
   WHAT IT DOES: Releases the car model's resource (the callee's own description). */
void CCarBufferPSP::ReleaseModel()
{
    model.Release();
}

/* @implements 0x0eda30 us _ZN3Car13CCarBufferPSP5StartEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::Start() {}
/* @implements 0x0eda38 us _ZN3Car13CCarBufferPSP4StepEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::Step() {}
/* @implements 0x0eda40 us _ZN3Car13CCarBufferPSP12UpdateWheelsEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::UpdateWheels() {}
/* @implements 0x0eda48 us _ZN3Car13CCarBufferPSP17UpdateOrientationEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::UpdateOrientation() {}
/* @implements 0x0eda50 us _ZN3Car13CCarBufferPSP20UpdateCoursePositionEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::UpdateCoursePosition() {}
/* @implements 0x0eda58 us _ZN3Car13CCarBufferPSP13ApplySteeringEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::ApplySteering() {}
/* @implements 0x0eda60 us _ZN3Car13CCarBufferPSP12UpdateLimitsEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::UpdateLimits() {}
/* @implements 0x0eda68 us _ZN3Car13CCarBufferPSP16UpdateBodyMatrixEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::UpdateBodyMatrix() {}
/* @implements 0x0eda70 us _ZN3Car13CCarBufferPSP17UpdateCourseZonesEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::UpdateCourseZones() {}
/* @implements 0x0eda78 us _ZN3Car13CCarBufferPSP13UpdateHeadingEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::UpdateHeading() {}
/* @implements 0x0eda80 us _ZN3Car13CCarBufferPSP22PlaceWheelsUnlessType1Ev
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::PlaceWheelsUnlessType1() {}
/* @implements 0x0eda88 us _ZN3Car13CCarBufferPSP4StopEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::Stop() {}
/* @implements 0x0eda90 us _ZN3Car13CCarBufferPSP14EmptyCarSlot14Ev
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::EmptyCarSlot14() {}
/* @implements 0x0eda98 us _ZN3Car13CCarBufferPSP10GetHitFlagEv
   WHAT IT DOES: Empty query; returns 0. */
int CCarBufferPSP::GetHitFlag() { return 0; }
/* @implements 0x0edaa0 us _ZN3Car13CCarBufferPSP4MoveEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::Move() {}
/* @implements 0x0edaa8 us _ZN3Car13CCarBufferPSP15BuildDirectionsEv
   WHAT IT DOES: Empty query; returns 0. */
int CCarBufferPSP::BuildDirections() { return 0; }
/* @implements 0x0edab0 us _ZN3Car13CCarBufferPSP14TrackPeakSpeedEv
   WHAT IT DOES: Empty hook. */
void CCarBufferPSP::TrackPeakSpeed() {}

/* A file scope object whose construction needs no code. */
struct CEmpty {
    CEmpty() {}
};
static CEmpty D_empty;

/* @implements 0x0edab8 us __static_initialization_and_destruction_0
   WHAT IT DOES: This file's static set up, which has nothing to do. */
/* @implements 0x0edac0 us _GLOBAL__I__ZN3Car13CCarBufferPSPC2Ev
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x0edae0 us _ZN7CCarDynC1Ev
   (retail emits it after the static init, in a link once section; an out of line definition
   gives the same code)
   WHAT IT DOES: The dynamics block's constructor: clears its four sets of Euler angles. */
CCarDyn::CCarDyn()
{
}
