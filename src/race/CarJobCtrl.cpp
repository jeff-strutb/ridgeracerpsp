/* The car job controller object file (retail 0x03a2fc to 0x03cf94, "CCarJobCtrlPSP"). It owns
   the cars of a race: the player's cars and the other cars (rivals or ghosts), each kept in an
   array of 10144-byte car objects. It reads the race mode's sequence from the game database,
   builds the car arrays for it, keeps a table of every car and a copy of it sorted by the cars'
   race position, and runs and frees them. */

extern "C" {
void *memcpy(void *, const void *, unsigned int);
char *strcpy(char *, const char *);
void Printf(void *log, int level, const char *fmt, ...);
unsigned int sceKernelGetSystemTimeLow(void);
}
extern char g_logBuffer[];

/* A table of the game database (made elsewhere). */
namespace DB {
struct CDataBase {
    int m0;
    int m4;
    int count;
    int m12[3];
    int *index;
    void *Get(const char *col, const char *row, int colAdd, int rowAdd);
};
}
typedef DB::CDataBase CTable;
extern CTable g_raceDataBase;
extern CTable g_courseDataBase;
extern unsigned char g_cellValue[];
extern const int s_cellSize[];
extern "C" char *_ZN2DB9CDataBase6LookupEPKciPij(CTable *t, char *name, int i, int *index, int count);

/* A row of a table as the lookups pass it on. */
struct Row {
    char *rec;
    int m4;
};

/* The time, read through a volatile local. */
static inline unsigned Now()
{
    volatile unsigned t = sceKernelGetSystemTimeLow();
    return t;
}

/* A car's sub object (made elsewhere): a car points at the sub objects of the cars around it
   in the race order. */
struct CarSub {
    char m0[472];
    int m472;
};

struct Pad;
/* A vector of four floats. */
struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

/* A car (made elsewhere); its constructors are those of the player's car and the two kinds of
   other cars. */
struct CCar {
    virtual ~CCar();
    virtual void v1();
    virtual void v2();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void f_v13();
    virtual void v56();
    virtual int v60();
    virtual void v64();
    virtual int v68();
    virtual void v72();
    int Active() { return active; }
    /* Keeps the two per-car values of the list of cars (+5776, +5780). */
    void SetListValues(int a, int b)
    {
        m5776 = a;
        m5780 = b;
    }
    /* Gives the car its input record. */
    void SetPad(Pad *p) { m10116 = p; }
    char m4[72];
    int active;
    int type;
    char m84[16];
    int linkId;
    char m104[6];
    char name[14];         /* the player's name (net races) */
    int m124;
    char m128[2016];
    float progress;
    char m2148[880];
    int m3028;
    char m3032[2744];
    int m5776;
    int m5780;
    char m5784[8];
    char m5792[472];
    int raceProgress;
    char m6268[668];
    CarSub *ahead1;
    CarSub *ahead2;
    char m6944[20];
    int gapToAhead1;
    int gapToAhead2;
    char m6972[20];
    CarSub *behind1;
    CarSub *behind2;
    char m7000[20];
    int gapToBehind1;
    int gapToBehind2;
    char m7028[792];
    int m7820;
    char m7824[1880];
    int m9704;
    char m9708[4];
    float boostTime;
    float boostFactor;
    int m9720;
    char m9724[196];
    float m9920;
    float speedFactor;
    char m9928[160];
    int m10088;
    char m10092[24];
    Pad *m10116;           /* the input record */
    Vec4 m10128;
} __attribute__((aligned(16)));

/* The player's cars and the other cars. */
struct CCarMine : CCar {
};
struct CCarOther : CCar {
};

extern "C" {
void CarBufferReleaseModel(CCar *);
extern "C" void _ZN3Car13CCarBufferPSP13LoadResourcesEv(CCar *);
extern "C" void _ZN3Car13CCarBufferPSP10BuildModelEv(CCar *);
extern "C" void _ZN3RRP11CRidgeMycarC1Ev(void *);
extern "C" void _ZN3RRP12CRidgeNetcarC1Ev(void *);
extern "C" void _ZN3RRP12CRidgeComcarC1Ev(void *);
}

/* The array elements as they are built: each runs the car kind's own constructor. */
struct CMyCar {
    char m[10144];
    CMyCar() { _ZN3RRP11CRidgeMycarC1Ev(this); }
    ~CMyCar() { ((CCar *)this)->~CCar(); }
} __attribute__((aligned(16)));
struct CRivalCar {
    char m[10144];
    CRivalCar() { _ZN3RRP12CRidgeNetcarC1Ev(this); }
    ~CRivalCar() { ((CCar *)this)->~CCar(); }
} __attribute__((aligned(16)));
struct CGhostCar {
    char m[10144];
    CGhostCar() { _ZN3RRP12CRidgeComcarC1Ev(this); }
    ~CGhostCar() { ((CCar *)this)->~CCar(); }
} __attribute__((aligned(16)));

/* One entry of the list of cars to make. */
struct CarEntry {
    int car;
    int m4;
};

/* What the race passes in: its mode and course, then the player's and the other cars. */
struct CarSetup {
    int mode;
    int course;
};
struct CarList {
    CarEntry my[2];
    int m16;
    int m20;
    int myLinkId;          /* the player's net member number */
    int m28;
    int m32;
    int m36;
    int m40;
    int m44;
    CarEntry other[13];
    int m152[13];
    int linkId[13];        /* each other car's net member number */
    int m256;
    int m260;
    int m264;
    int m268;
    int m272[13];
    int m324[13];
    char name[13][20];     /* the net members' names */
};

extern "C" {
void RidgeCarSetupRace(void *car, int type, int a, CarEntry n, int b, int last, float d, float f);
void RidgeMycarLoadSpec(void *car, int v);
void f_0ba4a4(void *car);
void RidgeCarLoadPointLists(void *car, char *rec);
void f_0b9e04(void *car, int v);
void f_0c42ac(int n, CCar **list, int nMine, CCar *mine, int nOther, CCar *other);
}
extern void *g_bodyRecord;
extern char D_2456e0[];

/* The rubber banding table of the game (made elsewhere): three rows of curve points, one per
   kind of other car (the first row also keeps the slopes), and more floats and ints as seen
   by the other functions. */
union Tune {
    float f[64];
    int i[64];
};
extern Tune D_240af4;

/* Reads one of the curve points of row j of the table (the row of a car that is not 0, 1 or 2
   is left unread). */
static inline float Top(int j)
{
    float r;
    switch (j) {
    case 0: r = D_240af4.f[14]; break;
    case 1: r = D_240af4.f[41]; break;
    case 2: r = D_240af4.f[54]; break;
    }
    return r;
}
static inline float Hi(int j)
{
    float r;
    switch (j) {
    case 0: r = D_240af4.f[16]; break;
    case 1: r = D_240af4.f[43]; break;
    case 2: r = D_240af4.f[56]; break;
    }
    return r;
}
static inline float Lo(int j)
{
    float r;
    switch (j) {
    case 0: r = D_240af4.f[15]; break;
    case 1: r = D_240af4.f[42]; break;
    case 2: r = D_240af4.f[55]; break;
    }
    return r;
}
static inline float SlopeUp(int j)
{
    float r;
    switch (j) {
    case 0: r = D_240af4.f[17]; break;
    case 1: r = (D_240af4.f[41] - 1.0f) / (D_240af4.f[43] - D_240af4.f[42]); break;
    case 2: r = (D_240af4.f[54] - 1.0f) / (D_240af4.f[56] - D_240af4.f[55]); break;
    }
    return r;
}
static inline float Bot(int j)
{
    float r;
    switch (j) {
    case 0: r = D_240af4.f[10]; break;
    case 1: r = D_240af4.f[38]; break;
    case 2: r = D_240af4.f[51]; break;
    }
    return r;
}
static inline float Lo2(int j)
{
    float r;
    switch (j) {
    case 0: r = D_240af4.f[11]; break;
    case 1: r = D_240af4.f[39]; break;
    case 2: r = D_240af4.f[52]; break;
    }
    return r;
}
static inline float Hi2(int j)
{
    float r;
    switch (j) {
    case 0: r = D_240af4.f[12]; break;
    case 1: r = D_240af4.f[40]; break;
    case 2: r = D_240af4.f[53]; break;
    }
    return r;
}
static inline float SlopeDown(int j)
{
    float r;
    switch (j) {
    case 0: r = D_240af4.f[13]; break;
    case 1: r = (1.0f - D_240af4.f[38]) / (D_240af4.f[40] - D_240af4.f[39]); break;
    case 2: r = (1.0f - D_240af4.f[51]) / (D_240af4.f[53] - D_240af4.f[52]); break;
    }
    return r;
}

extern int D_2408f4;
extern char D_24186d;
extern char g_gamePacketProc[];

/* A car's state as exchanged between consoles. */
struct CarState {
    float m0;
    float m4;
    float m8;
    float m12;
    int m16;
    int m20;
    char m24[8];
    int m32;
    bool m36;
    bool m37;
    bool m38;
    bool m39;
    bool m40;
    bool m41;
    bool m42;
    Vec4 pos;
    Vec4 vel;
    Vec4 rot;

    void Init()
    {
        m0 = 0;
        m4 = 0;
        m8 = 2000.0f;
        m12 = 0;
        m42 = 1;
    }
    void f_0849a4(CCar *car);
};
class CNetRacePacket {
public:
    void f_083fa8(unsigned int ch, CarState *car, char *b);
};
extern CNetRacePacket D_241804;

extern "C" {
void ApplyRubberBand(int n, void *me, void *cars);
void f_0bfe38(CCar *);
void f_0b9d28(void *car, int a, int b);
void f_0c3514(int n, CCar *player, CCar *c);
void f_0c3e34(int n, CCar **cars);
void f_0c40b4(int n, CCar **cars);
void f_0c7dc4(int n, CCar **cars);
void f_0c38f8(int n, CCar *cars, int flag);
void CRidgeCarC2ERKS0_(void *dst, void *src);
int RidgeMycarBuildDirections(void *);
void RidgeCarTrackPeakSpeed(void *);
void f_0b6dd4(void *);
extern "C" void _ZN3RRP11CRidgeMycarD1Ev(void *);
}
extern char D_1acd08[];

/* A copy of a car on the stack. The player's car class copies its base class (made elsewhere),
   sets its own vtable, then copies its two members (the copy constructor the compiler writes:
   the input record pointer, and the vector as one 16-byte block). */
struct CCarCopy {
    char m[10116];
    Pad *m10116;
    Vec4 m10128;
    CCarCopy(CCar *c)
    {
        CRidgeCarC2ERKS0_(this, c);
        *(void **)this = D_1acd08;
        m10116 = c->m10116;
        m10128 = c->m10128;
    }
    ~CCarCopy() { _ZN3RRP11CRidgeMycarD1Ev(this); }
} __attribute__((aligned(16)));

struct CCarJobCtrlPSP {
    int raceMode;
    int raceCourse;
    int stepFlags;
    int myCarCount;
    int otherCarCount;
    CCarMine *myCars;
    CCarOther *otherCars;
    CCar **allCars;
    CCar **sortedCars;
    int startSeed;
    int raceSeed;
    int stepTime;
    int carEach;

    CCarJobCtrlPSP();
    ~CCarJobCtrlPSP();
    void Init(CarSetup *s, int a, CarList *l);
    void Step();
    void Shutdown();
    CCar *GetMyCar(int i);
    CCar *GetOtherCar(int i);
    CCar *GetCarBySlot(int i);
    int GetSlotOfMyCar(int i);
    void Clear();
    void BuildCars(CarList *l, int ghost);
    void FreeCars();
    void SortCars();
    void BuildCarModels();
    void BuildCircuitCars(CarList *l);
    void BuildTimeAttackCars(CarList *l);
    void BuildNetRaceCars(CarList *l);
};

/* @implements 0x03a2fc us CCarJobCtrlPSPC2E
   WHAT IT DOES: Constructs the controller with everything empty. */
/* @implements 0x03a31c us CCarJobCtrlPSPC1E
   WHAT IT DOES: The complete-object copy of the constructor above. */
CCarJobCtrlPSP::CCarJobCtrlPSP()
{
    startSeed = 0;
    Clear();
}

/* @implements 0x03a33c us CCarJobCtrlPSPD2E
   WHAT IT DOES: Destroys the controller: frees the two car tables and the two car arrays (each
   car destroyed). */
/* @implements 0x03a42c us CCarJobCtrlPSPD1E
   WHAT IT DOES: The complete-object copy of the destructor above. */
CCarJobCtrlPSP::~CCarJobCtrlPSP()
{
    if (sortedCars)
        delete[] sortedCars;
    if (allCars)
        delete[] allCars;
    delete[] otherCars;
    delete[] myCars;
}

/* Reads the sequence number of a race mode from the game database. */
static inline int Sequence(int mode)
{
    /* The key in a local: its address is formed before the database's, which ends the high
       half's life one insn sooner and gives it s6 ahead of the list argument in Init. */
    const char *name = "SequenceNumber";
    void *rec = g_raceDataBase.Get(name, (char *)mode, 0, 0);
    memcpy(g_cellValue, rec, s_cellSize[1]);
    return g_cellValue[0];
}

/* @implements 0x03a51c us _ZN14CCarJobCtrlPSP4InitEP8CarSetupiP7CarList
   WHAT IT DOES: Sets the controller up for a race: clears it, keeps the race mode and course
   and the random seed, reads the mode's car flags and sequence number from the game database
   and builds the cars the sequence needs (logging an error for an unknown sequence), then
   sorts the cars. */
void CCarJobCtrlPSP::Init(CarSetup *s, int seed, CarList *l)
{
    Clear();
    raceMode = s->mode;
    raceCourse = s->course;
    raceSeed = seed;
    startSeed = seed;
    void *rec = g_raceDataBase.Get("CCar_Each", (char *)raceMode, 0, 0);
    int size = s_cellSize[1];
    memcpy(g_cellValue, rec, size);
    int each = g_cellValue[0];
    int mode = s->mode;
    carEach = each;
    memcpy(g_cellValue, g_raceDataBase.Get("SequenceNumber", (char *)mode, 0, 0), size);
    switch (g_cellValue[0]) {
    case 1:
    case 4:
    case 5:
        stepFlags = 3;
        BuildCircuitCars(l);
        break;
    case 2:
        stepFlags = 1;
        BuildTimeAttackCars(l);
        break;
    case 3:
        stepFlags = 3;
        BuildNetRaceCars(l);
        break;
    default: {
        int mode = s->mode;
        Printf(g_logBuffer, 0x4000, "Error(%s): %s = %d, %s = %d\n", "CCarJobCtrlPSP::Init", "mode_num", mode,
                 "sequence", Sequence(mode));
        break;
    }
    }
    SortCars();
}

/* @implements 0x03a70c us _ZN14CCarJobCtrlPSP4StepEv
   WHAT IT DOES: Runs the cars for one frame, timing it. The cars in use are started (the
   player's cars also run the rubber band against the other cars and, when the car is in the
   state 0x1001, every third frame a copy of it is stepped to send its state over the wireless
   link), the other cars are started and ranked against the player, the table of every car is
   sorted, the neighbours of each car in the race order are recorded, the other cars' speed
   factors are worked out from their distance to the player through the rubber band table, and
   every car is stepped through the virtual steps (the collision steps first when the mode
   has bit 2). */
void CCarJobCtrlPSP::Step()
{
    if (stepFlags == 0)
        return;
    unsigned start = Now();
    if (myCars) {
        for (int i = 0; i < myCarCount; i++) {
            if (myCars[i].Active()) {
                ApplyRubberBand(otherCarCount, myCars, otherCars);
                f_0bfe38(&myCars[i]);
                f_0b9d28(&myCars[i], myCars->m124, 0);
                myCars[i].v2();
                CCar *car = &myCars[i];
                if (car->type == 0x1001) {
                    int id = car->linkId;
                    if (++D_2408f4 % 3 == 0) {
                        CCarCopy tmp(car);
                        CCar *list[1];
                        list[0] = (CCar *)&tmp;
                        f_0c3e34(1, list);
                        if (((CCar *)&tmp)->active && RidgeMycarBuildDirections(&tmp))
                            RidgeCarTrackPeakSpeed(&tmp);
                        f_0c40b4(1, list);
                        f_0b6dd4(&tmp);
                        CarState st;
                        st.Init();
                        st.f_0849a4((CCar *)&tmp);
                        if (D_24186d == 7)
                            D_241804.f_083fa8(id, &st, g_gamePacketProc);
                    }
                }
            }
        }
    }
    if (otherCars) {
        for (int i = 0; i < otherCarCount; i++) {
            if (otherCars[i].Active())
                f_0b9d28(&otherCars[i], myCars->m124, 0);
        }
        if (otherCars->type == 0x2002) {
            f_0c38f8(otherCarCount, otherCars, 0);
            f_0c3514(otherCarCount, myCars, otherCars);
        } else
            f_0c3514(otherCarCount, myCars, otherCars);
    }
    SortCars();
    if (otherCarCount > 0 && GetMyCar(0)->type == 1) {
        int n = myCarCount + otherCarCount;
        for (int i = 0; i < n; i++) {
            {
                CCar *me = allCars[i];
                CCar *p1 = allCars[(i + n - 1) % n];
                if (p1) {
                    me->ahead1 = (CarSub *)((char *)p1 + 5792);
                    me->gapToAhead1 = me->raceProgress - p1->raceProgress;
                } else
                    me->ahead1 = 0;
            }
            {
                CCar *me = allCars[i];
                CCar *p2 = n < 3 ? 0 : allCars[(i + n - 2) % n];
                if (p2) {
                    me->ahead2 = (CarSub *)((char *)p2 + 5792);
                    me->gapToAhead2 = me->raceProgress - p2->raceProgress;
                } else
                    me->ahead2 = 0;
            }
            {
                CCar *me = allCars[i];
                CCar *n1 = allCars[(i + 1) % n];
                if (n1) {
                    me->behind1 = (CarSub *)((char *)n1 + 5792);
                    me->gapToBehind1 = n1->raceProgress - me->raceProgress;
                } else
                    me->behind1 = 0;
            }
            {
                CCar *me = allCars[i];
                CCar *n2 = n < 3 ? 0 : allCars[(i + 2) % n];
                if (n2) {
                    me->behind2 = (CarSub *)((char *)n2 + 5792);
                    me->gapToBehind2 = n2->raceProgress - me->raceProgress;
                } else
                    me->behind2 = 0;
            }
        }
        if (carEach) {
            for (int j = 0; j < otherCarCount; j++) {
                float d = (float)GetOtherCar(j)->raceProgress * 0.009765f - (float)GetMyCar(0)->raceProgress * 0.009765f;
                float f = 1.0f;
                if (0.0f < d) {
                    if (Hi(j) < d)
                        f = Top(j);
                    else if (Lo(j) < d)
                        f = (d - Lo(j)) * SlopeUp(j) + 1.0f;
                } else {
                    if (d < Lo2(j))
                        f = Bot(j);
                    else if (d < Hi2(j))
                        f = (d - Hi2(j)) * SlopeDown(j) + 1.0f;
                }
                if (0.0f < otherCars[j].boostTime && myCars->m124 != 2) {
                    otherCars[j].boostTime = otherCars[j].boostTime - 0.016666668f;
                    otherCars[j].speedFactor = f * otherCars[j].boostFactor;
                } else
                    otherCars[j].speedFactor = f;
            }
        } else {
            float d = (float)GetOtherCar(D_240af4.i[60])->raceProgress * 0.009765f - (float)GetMyCar(0)->raceProgress * 0.009765f;
            float f = 1.0f;
            if (0.0f < d) {
                if (D_240af4.f[16] < d)
                    f = D_240af4.f[14];
                else if (D_240af4.f[15] < d)
                    f = (d - D_240af4.f[15]) * D_240af4.f[17] + 1.0f;
            } else {
                if (d < D_240af4.f[11])
                    f = D_240af4.f[10];
                else if (d < D_240af4.f[12])
                    f = (d - D_240af4.f[12]) * D_240af4.f[13] + 1.0f;
            }
            for (int j = 0; j < otherCarCount; j++) {
                if (0.0f < otherCars[j].boostTime && myCars->m124 != 2) {
                    otherCars[j].boostTime = otherCars[j].boostTime - 0.016666668f;
                    otherCars[j].speedFactor = f * otherCars[j].boostFactor;
                } else
                    otherCars[j].speedFactor = f;
            }
        }
    }
    f_0c3e34(myCarCount + otherCarCount, allCars);
    if (stepFlags & 2) {
        f_0c7dc4(myCarCount + otherCarCount, allCars);
        if (myCars) {
            for (int i = 0; i < myCarCount; i++) {
                if (myCars[i].Active() && myCars[i].v60())
                    myCars[i].v64();
            }
        }
        if (otherCars) {
            for (int i = 0; i < otherCarCount; i++) {
                if (otherCars[i].Active() && otherCars[i].v60())
                    otherCars[i].v64();
            }
        }
    }
    if (myCars) {
        for (int i = 0; i < myCarCount; i++) {
            if (myCars[i].Active() && myCars[i].v68())
                myCars[i].v72();
        }
    }
    if (otherCars) {
        for (int i = 0; i < otherCarCount; i++) {
            if (otherCars[i].Active() && otherCars[i].v68())
                otherCars[i].v72();
        }
    }
    f_0c40b4(myCarCount + otherCarCount, allCars);
    if (myCars) {
        for (int i = 0; i < myCarCount; i++) {
            if (myCars[i].Active())
                myCars[i].v11();
        }
    }
    if (otherCars) {
        for (int i = 0; i < otherCarCount; i++) {
            if (otherCars[i].Active())
                otherCars[i].v11();
        }
    }
    if (myCars->type == 0x1001)
        f_0c38f8(otherCarCount, otherCars, 1);
    start = Now() - start;
    stepTime = start;
}

/* @implements 0x03b400 us _ZN14CCarJobCtrlPSP8ShutdownEv
   WHAT IT DOES: Shuts the cars down: a virtual call on every car, then each car's own stop
   routine, then frees the arrays and clears the controller. */
void CCarJobCtrlPSP::Shutdown()
{
    int i;
    for (i = 0; i < myCarCount; i++)
        myCars[i].f_v13();
    for (i = 0; i < otherCarCount; i++)
        otherCars[i].f_v13();
    for (i = 0; i < myCarCount; i++)
        CarBufferReleaseModel(&myCars[i]);
    for (i = 0; i < otherCarCount; i++)
        CarBufferReleaseModel(&otherCars[i]);
    FreeCars();
    Clear();
}

/* @implements 0x03b518 us _ZN14CCarJobCtrlPSP8GetMyCarEi
   WHAT IT DOES: Returns the player's car with the given index. */
CCar *CCarJobCtrlPSP::GetMyCar(int i)
{
    return &myCars[i];
}

/* @implements 0x03b530 us _ZN14CCarJobCtrlPSP11GetOtherCarEi
   WHAT IT DOES: Returns the other car with the given index. */
CCar *CCarJobCtrlPSP::GetOtherCar(int i)
{
    return &otherCars[i];
}

/* @implements 0x03b548 us _ZN14CCarJobCtrlPSP12GetCarBySlotEi
   WHAT IT DOES: Returns the car in the given slot of the table of every car. */
CCar *CCarJobCtrlPSP::GetCarBySlot(int i)
{
    return allCars[i];
}

/* @implements 0x03b55c us _ZN14CCarJobCtrlPSP14GetSlotOfMyCarEi
   WHAT IT DOES: Returns the slot of the given player's car in the table of every car (its
   race position once sorted); 0 when there is no table, -1 with a warning when it is not in
   it. */
int CCarJobCtrlPSP::GetSlotOfMyCar(int n)
{
    if (allCars) {
        CCar *me = GetMyCar(n);
        int count = myCarCount + otherCarCount;
        int i;
        for (i = 0; i < count; i++) {
            if (me == GetCarBySlot(i))
                return i;
        }
        Printf(g_logBuffer, 16, "Warning(%s): %s\n", "CCarJobCtrlPSP::GetMyCarPosition", "Buffer not found");
        return -1;
    }
    return 0;
}
/* @implements 0x03b614 us _ZN14CCarJobCtrlPSP5ClearEv
   WHAT IT DOES: Clears the controller's mode, counts, arrays and tables. */
void CCarJobCtrlPSP::Clear()
{
    stepFlags = 0;
    myCarCount = 0;
    otherCarCount = 0;
    myCars = 0;
    otherCars = 0;
    allCars = 0;
    sortedCars = 0;
    startSeed = 0;
    raceSeed = 0;
    stepTime = 0;
}

/* @implements 0x03b640 us _ZN14CCarJobCtrlPSP9BuildCarsEP7CarListi
   WHAT IT DOES: Builds the car arrays from the list of cars to make: counts the player's cars
   (at most 2) and the other cars (at most 13), makes the player's cars and then the other cars
   (rivals, or ghosts when the flag is clear), and fills the table of every car and its sorted
   copy with the player's cars first. With no player's car it logs an error. */
void CCarJobCtrlPSP::BuildCars(CarList *l, int rival)
{
    int i;
    int n = 0;
    for (i = 0; i < 2; i++) {
        if (!l->my[i].car)
            break;
        n++;
    }
    if (n > 0) {
        myCarCount = n;
        myCars = (CCarMine *)new CMyCar[n];
    } else {
        Printf(g_logBuffer, 16, "Error(%s): %s = %d\n", "CCarJobCtrlPSP::CreateBuffers", "m_iNumMyCars", n);
    }
    for (i = 0, n = 0; i < 13; i++) {
        if (!l->other[i].car)
            break;
        n++;
    }
    if (n > 0) {
        otherCarCount = n;
        if (rival)
            otherCars = (CCarOther *)new CRivalCar[n];
        else
            otherCars = (CCarOther *)new CGhostCar[n];
    } else {
        otherCarCount = 0;
        otherCars = 0;
    }
    allCars = new CCar *[myCarCount + otherCarCount];
    for (i = 0; i < myCarCount; i++)
        allCars[i] = &myCars[i];
    for (i = 0; i < otherCarCount; i++)
        allCars[myCarCount + i] = &otherCars[i];
    sortedCars = new CCar *[myCarCount + otherCarCount];
    for (i = 0; i < myCarCount; i++)
        sortedCars[i] = &myCars[i];
    for (i = 0; i < otherCarCount; i++)
        sortedCars[myCarCount + i] = &otherCars[i];
}

/* @implements 0x03b9bc us _ZN14CCarJobCtrlPSP8FreeCarsEv
   WHAT IT DOES: Frees the two car tables and the two car arrays (each car destroyed) and
   clears their pointers and counts. */
void CCarJobCtrlPSP::FreeCars()
{
    if (sortedCars)
        delete[] sortedCars;
    sortedCars = 0;
    if (allCars)
        delete[] allCars;
    allCars = 0;
    delete[] otherCars;
    otherCars = 0;
    otherCarCount = 0;
    delete[] myCars;
    myCars = 0;
    myCarCount = 0;
}

/* @implements 0x03bab8 us _ZN14CCarJobCtrlPSP8SortCarsEv
   WHAT IT DOES: Sorts the table of every car by each car's race progress, highest first (an
   insertion sort from the end); with no table it only warns, in the modes that sort. */
void CCarJobCtrlPSP::SortCars()
{
    if (allCars == 0) {
        if (stepFlags & 2)
            Printf(g_logBuffer, 16, "Warning(%s): %s = %d, (%s)\n", "CCarJobCtrlPSP::Sorting", "m_iMode", stepFlags,
                     "Nothing SortCarBuffers");
        return;
    }
    if (stepFlags & 2) {
        int n = myCarCount + otherCarCount;
        int i;
        for (i = n - 1; i > 0; i--) {
            CCar *c = allCars[i - 1];
            float k = c->progress;
            int j;
            for (j = i; j < n; j++) {
                CCar *o = allCars[j];
                if (!(k < o->progress))
                    break;
                allCars[j - 1] = o;
            }
            if (j != i)
                allCars[j - 1] = c;
        }
    }
}

/* @implements 0x03bbb4 us _ZN14CCarJobCtrlPSP14BuildCarModelsEv
   WHAT IT DOES: Runs two per-car routines on every car of the second table. */
void CCarJobCtrlPSP::BuildCarModels()
{
    int i;
    for (i = 0; i < myCarCount + otherCarCount; i++) {
        _ZN3Car13CCarBufferPSP13LoadResourcesEv(sortedCars[i]);
        _ZN3Car13CCarBufferPSP10BuildModelEv(sortedCars[i]);
    }
}


/* The course's row of the course table (rec 0 when the course is not in the database). */
static inline Row CourseRow(int course)
{
    Row r;
    /* The key in a local, as in Sequence: its high half is formed before the database's. */
    const char *key = "CourseNumber";
    char *rec = (char *)g_raceDataBase.Get(key, (char *)course, 0, 0);
    if (rec)
        r.rec = _ZN2DB9CDataBase6LookupEPKciPij(&g_courseDataBase, rec, 0, g_courseDataBase.index, g_courseDataBase.count);
    else
        r.rec = 0;
    return r;
}

/* The game's random step. */
static inline unsigned Rand(int &seed)
{
    seed = seed * 0x19660d + 0x3c6ef35f;
    return seed;
}

extern "C" {
void f_0c0b3c(void *car, int spec);
void *GetComCarLine(void);
}
extern CCar *g_playerCar;

/* @draft 0x03bc38 us _ZN14CCarJobCtrlPSP16BuildCircuitCarsEP7CarList
   WHAT IT DOES: Builds the cars of a circuit race (sequences 1, 4 and 5): the player's car and
   the computer cars of the list. Each car is placed on its start grid slot (the course
   table's GridRzp_0/GridRxp_0 columns at twice the slot), the player's car as type 1, each
   computer car as type 2 on the side its lateral offset gives; the computer cars get their
   two list values and, in modes with CCar_Each, a free pace (-1). Then the models are built,
   the cars set up from their specs and the course's point lists, the computer cars given the
   course's computer car line and their boost time, boost factor and time scale from the pace
   table, and each its rival slot. The tables go to f_0c42ac.
   HOW: as BuildTimeAttackCars, with a loop over the computer cars.
   Remaining difference (33 of 450 words): the order of the rx grid read's address set up
   (retail forms g_courseDataBase's high half in s2 before `move a2,v1`), which register the
   loop's spilled Rand constants come back into (a1 in retail, a2 here) and the raceMode load
   before the m10088 store at +0x460 (retail does not order them, which an int store to the
   car would). Causes not yet named. (The input record goes through an inline setter: its
   `this` is a value, so the store's address adds base first, as retail.)
   WAITS: no
   entry: the list of cars; exit: the car arrays and tables built, g_playerCar set */
void CCarJobCtrlPSP::BuildCircuitCars(CarList *l)
{
    float rz, rx;

    BuildCars(l, 0);
    {
        Row r = CourseRow(raceMode);
        void *rec = g_courseDataBase.Get("GridRzp_0", r.rec, l->m16 * 2, 0);
        memcpy(g_cellValue, rec, s_cellSize[4]);
        rz = *(float *)g_cellValue;
    }
    {
        Row r = CourseRow(raceMode);
        void *rec = g_courseDataBase.Get("GridRxp_0", r.rec, l->m16 * 2, 0);
        memcpy(g_cellValue, rec, s_cellSize[4]);
        rx = *(float *)g_cellValue;
    }
    RidgeCarSetupRace(myCars, 1, 1, l->my[0], (Rand(startSeed) + Rand(startSeed)) >> 1, -1, rz, rx);
    myCars->SetListValues(l->m256, l->m264);
    for (int i = 0; i < otherCarCount; i++) {
        {
            Row r = CourseRow(raceMode);
            void *rec = g_courseDataBase.Get("GridRzp_0", r.rec, l->m152[i] * 2, 0);
            memcpy(g_cellValue, rec, s_cellSize[4]);
            rz = *(float *)g_cellValue;
        }
        {
            Row r = CourseRow(raceMode);
            void *rec = g_courseDataBase.Get("GridRxp_0", r.rec, l->m152[i] * 2, 0);
            memcpy(g_cellValue, rec, s_cellSize[4]);
            rx = *(float *)g_cellValue;
        }
        RidgeCarSetupRace(&otherCars[i], 2, 0, l->other[i], (Rand(startSeed) + Rand(startSeed)) >> 1,
                          rz < 0.0f ? -1 : 0, rz, rx);
        otherCars[i].SetListValues(l->m272[i], l->m324[i]);
        g_playerCar = myCars;
        void *rec = g_raceDataBase.Get("CCar_Each", (char *)raceMode, 0, 0);
        memcpy(g_cellValue, rec, s_cellSize[1]);
        if (g_cellValue[0])
            otherCars[i].m9704 = -1;
    }
    BuildCarModels();
    RidgeMycarLoadSpec(myCars, myCars->m3028);
    f_0ba4a4(myCars);
    myCars->m7820 = l->m32;
    myCars->m10088 = l->m40;
    {
        Row r = CourseRow(raceMode);
        RidgeCarLoadPointLists(myCars, r.rec);
    }
    f_0b9e04(myCars, 0);
    f_0b9d28(myCars, myCars->m124, 0);
    g_bodyRecord = D_2456e0;
    myCars->v1();
    Pad *line = (Pad *)GetComCarLine();
    for (int i = 0; i < otherCarCount; i++) {
        f_0c0b3c(&otherCars[i], otherCars[i].m3028);
        f_0ba4a4(&otherCars[i]);
        otherCars[i].SetPad(line);
        {
            Row r = CourseRow(raceMode);
            RidgeCarLoadPointLists(&otherCars[i], r.rec);
        }
        f_0b9e04(&otherCars[i], 0);
        f_0b9d28(&otherCars[i], otherCars[i].m124, 0);
        otherCars[i].m9920 = D_240af4.f[44 + i];
        otherCars[i].boostFactor = D_240af4.f[31 + i];
        otherCars[i].boostTime = D_240af4.f[18 + i];
        otherCars[i].v1();
    }
    /* Each computer car's rival slot (1 to 3): its place in the pace table's list of the three
       rival cars, 0 when it is not one of them (written on every pass that does not match). */
    for (int i = 0; i < otherCarCount; i++) {
        for (int j = 0; j < 3; j++) {
            if (D_240af4.i[60 + j] == i) {
                otherCars[i].m9720 = j + 1;
                break;
            } else
                otherCars[i].m9720 = 0;
        }
    }
    f_0c42ac(myCarCount + otherCarCount, sortedCars, myCarCount, myCars, otherCarCount, otherCars);
}

/* @draft 0x03c340 us _ZN14CCarJobCtrlPSP19BuildTimeAttackCarsEP7CarList
   WHAT IT DOES: Builds the cars of a race with no other cars (sequence 2): makes two player's
   cars and uses one or two of them (two when the list has a second), fills the car tables,
   reads the start grid offsets of the player's grid slot from the course table, sets each car
   up at a random point (type 1, the second 0x8001) with its database entry and its two list
   values, runs the per-car set up routines on the cars and hands the tables to f_0c42ac.
   Remaining difference (1412 vs 1416 bytes): the database reads now match (the record is
   fetched before the copy, so the copy's other arguments do not live across the Get; the
   high halves of "CourseNumber" and g_raceDataBase sit in s8 and s7 as in retail). What is
   left starts at the first line: retail sets myCarCount with a branch (beqz, li v0,2) and
   this build if-converts the ternary to 2 - (x == 0), keeping the constants 2 and 1 in s0
   and s5 for later; that shifts `this` from s2 to s3 and every saved register after it. */
void CCarJobCtrlPSP::BuildTimeAttackCars(CarList *l)
{
    int i;
    float rz, rx;

    myCarCount = l->my[1].car ? 2 : 1;
    myCars = (CCarMine *)new CMyCar[2];
    otherCarCount = 0;
    otherCars = 0;
    allCars = new CCar *[myCarCount];
    for (i = 0; i < myCarCount; i++)
        allCars[i] = &myCars[i];
    sortedCars = new CCar *[myCarCount];
    for (i = 0; i < myCarCount; i++)
        sortedCars[i] = &myCars[i];
    {
        Row r = CourseRow(raceMode);
        void *rec = g_courseDataBase.Get("GridRzp_0", r.rec, l->m16 * 2, 0);
        memcpy(g_cellValue, rec, s_cellSize[4]);
        rz = *(float *)g_cellValue;
    }
    {
        Row r = CourseRow(raceMode);
        void *rec = g_courseDataBase.Get("GridRxp_0", r.rec, l->m16 * 2, 0);
        memcpy(g_cellValue, rec, s_cellSize[4]);
        rx = *(float *)g_cellValue;
    }
    RidgeCarSetupRace(myCars, 1, 1, l->my[0], (Rand(startSeed) + Rand(startSeed)) >> 1, -1, rz, rx);
    myCars->SetListValues(l->m256, l->m264);
    if (l->my[1].car) {
        RidgeCarSetupRace(&myCars[1], 0x8001, 1, l->my[1], (Rand(startSeed) + Rand(startSeed)) >> 1, -1, rz, rx);
        myCars[1].SetListValues(l->m260, l->m268);
    }
    BuildCarModels();
    RidgeMycarLoadSpec(myCars, myCars->m3028);
    f_0ba4a4(myCars);
    myCars->m7820 = l->m32;
    myCars->m10088 = l->m40;
    {
        Row r = CourseRow(raceMode);
        RidgeCarLoadPointLists(myCars, r.rec);
    }
    f_0b9e04(myCars, 0);
    f_0b9d28(myCars, myCars->m124, 0);
    g_bodyRecord = D_2456e0;
    myCars->v1();
    if (l->my[1].car) {
        RidgeMycarLoadSpec(&myCars[1], myCars[1].m3028);
        f_0ba4a4(&myCars[1]);
        myCars[1].m7820 = l->m36;
        myCars[1].m10088 = l->m44;
        {
            Row r = CourseRow(raceMode);
            RidgeCarLoadPointLists(&myCars[1], r.rec);
        }
        f_0b9e04(&myCars[1], 0);
        f_0b9d28(&myCars[1], myCars[1].m124, 0);
        myCars[1].v1();
        myCars[1].active = 0x8001;
    }
    f_0c42ac(myCarCount + otherCarCount, sortedCars, myCarCount, myCars, otherCarCount, otherCars);
}


/* The net session (src/system/NetSession.cpp): its table of members after 168 bytes. */
struct NetMember {
    char m0[12];
    char mac[6];
    char m18[22];
};
struct CNetSession {
    char m0[168];
    NetMember ent[8];
    NetMember *FindMemberByNumber(int n);
};
extern CNetSession g_netSession;
extern char D_241808[];        /* the six bytes used when a member is not found */
extern "C" void _ZN3Car13CCarBufferPSP14SetColourBytesEPKc(CCar *car, const char *c);

/* @draft 0x03c8c8 us _ZN14CCarJobCtrlPSP16BuildNetRaceCarsEP7CarList
   WHAT IT DOES: Builds the cars of a net race (sequence 3): the player's car and one net car
   per other member. Each car is placed on its start grid slot as in a circuit race, the
   player's car as type 0x1001, each other as type 0x2002 on the side its lateral offset
   gives; every car gets its two list values, its member number, the six bytes of its member's
   entry (the MAC address; a fixed default when the member is gone) as its colour bytes and
   its member's name. Then the models are built and the cars set up from their specs and the
   course's point lists, the net cars given the course's computer car line. The tables go to
   f_0c42ac.
   HOW: as BuildCircuitCars, without the pace table.
   Remaining difference (1736 vs 1740 bytes, 332 of 435 words, nearly all register names):
   global-alloc ranks the first loop's three pointers differently. Here (greg dump) the
   list-entry pointer l + 8i has priority 555 and takes s3, the list `l` 422 takes s4 and the
   car offset i * 10144 410 takes s5; retail has the offset in s3, l + 8i in s4 and l in s5, so
   its offset ranks above both. Also in the member's colour bytes call retail loads otherCars
   before the member test and adds the offset after the join (as if the argument's sum were
   left unforced until the registers are loaded); this build adds it before the test, and
   with the pointer in a local first both come after. Not yet worked further.
   WAITS: no
   entry: the list of cars; exit: the car arrays and tables built, g_playerCar set */
void CCarJobCtrlPSP::BuildNetRaceCars(CarList *l)
{
    float rz, rx;

    BuildCars(l, 1);
    {
        Row r = CourseRow(raceMode);
        void *rec = g_courseDataBase.Get("GridRzp_0", r.rec, l->m16 * 2, 0);
        memcpy(g_cellValue, rec, s_cellSize[4]);
        rz = *(float *)g_cellValue;
    }
    {
        Row r = CourseRow(raceMode);
        void *rec = g_courseDataBase.Get("GridRxp_0", r.rec, l->m16 * 2, 0);
        memcpy(g_cellValue, rec, s_cellSize[4]);
        rx = *(float *)g_cellValue;
    }
    RidgeCarSetupRace(myCars, 0x1001, 1, l->my[0], (Rand(startSeed) + Rand(startSeed)) >> 1, -1, rz, rx);
    myCars->SetListValues(l->m256, l->m264);
    myCars->linkId = l->myLinkId;
    _ZN3Car13CCarBufferPSP14SetColourBytesEPKc(myCars, g_netSession.ent[0].mac);
    strcpy(myCars->name, l->name[0]);
    for (int i = 0; i < otherCarCount; i++) {
        {
            Row r = CourseRow(raceMode);
            void *rec = g_courseDataBase.Get("GridRzp_0", r.rec, l->m152[i] * 2, 0);
            memcpy(g_cellValue, rec, s_cellSize[4]);
            rz = *(float *)g_cellValue;
        }
        {
            Row r = CourseRow(raceMode);
            void *rec = g_courseDataBase.Get("GridRxp_0", r.rec, l->m152[i] * 2, 0);
            memcpy(g_cellValue, rec, s_cellSize[4]);
            rx = *(float *)g_cellValue;
        }
        RidgeCarSetupRace(&otherCars[i], 0x2002, 0, l->other[i], (Rand(startSeed) + Rand(startSeed)) >> 1,
                          rz < 0.0f ? -1 : 0, rz, rx);
        otherCars[i].SetListValues(l->m272[i], l->m324[i]);
        otherCars[i].linkId = l->linkId[i];
        g_playerCar = myCars;
        NetMember *m = g_netSession.FindMemberByNumber(l->linkId[i]);
        _ZN3Car13CCarBufferPSP14SetColourBytesEPKc(&otherCars[i], m ? m->mac : D_241808);
        strcpy(otherCars[i].name, l->name[i]);
    }
    BuildCarModels();
    RidgeMycarLoadSpec(myCars, myCars->m3028);
    f_0ba4a4(myCars);
    myCars->m7820 = l->m32;
    myCars->m10088 = l->m40;
    {
        Row r = CourseRow(raceMode);
        RidgeCarLoadPointLists(myCars, r.rec);
    }
    f_0b9e04(myCars, 0);
    f_0b9d28(myCars, myCars->m124, 0);
    g_bodyRecord = D_2456e0;
    myCars->v1();
    Pad *line = (Pad *)GetComCarLine();
    for (int i = 0; i < otherCarCount; i++) {
        f_0c0b3c(&otherCars[i], otherCars[i].m3028);
        f_0ba4a4(&otherCars[i]);
        otherCars[i].SetPad(line);
        {
            Row r = CourseRow(raceMode);
            RidgeCarLoadPointLists(&otherCars[i], r.rec);
        }
        f_0b9e04(&otherCars[i], 0);
        f_0b9d28(&otherCars[i], otherCars[i].m124, 0);
        otherCars[i].v1();
    }
    f_0c42ac(myCarCount + otherCarCount, sortedCars, myCarCount, myCars, otherCarCount, otherCars);
}
