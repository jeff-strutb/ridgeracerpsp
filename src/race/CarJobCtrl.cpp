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
    int vtable;
    int cols;
    int count;
    int p12[3];
    int *index;
    void *Get(const char *col, const char *row, int colAdd, int rowAdd);
};
}
typedef DB::CDataBase CTable;
extern CTable g_raceDataBase;
extern CTable g_courseDataBase;
extern unsigned char g_cellCopy[];
extern const int s_cellSize[];
extern "C" char *_ZN2DB9CDataBase6LookupEPKciPij(CTable *t, char *name, int i, int *index, int count);

/* A row of a table as the lookups pass it on. */
struct Row {
    char *rec;
    int unread4;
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
    char p0[472];
    int raceProgress;
};

struct Pad;
/* The car's settings: how it changes gear, and whether its nitro runs out (+10088 set keeps the
   charge at 300, see CarSteerStep in CarDriveStep.cpp). One type: retail stores the first before it
   reads the second, and neither store holds back the reads of int members. */
enum CarSetting { Automatic = 0, Manual = 1, NitroLimited = 0, NitroEndless = 1 };
/* A vector of four floats. */
struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

/* A car (made elsewhere); its constructors are those of the player's car and the two kinds of
   other cars. */
struct CCar {
    virtual ~CCar();
    virtual void Start();
    virtual void StepCar();
    virtual void v3();
    virtual void v4();
    virtual void v5();
    virtual void v6();
    virtual void v7();
    virtual void v8();
    virtual void v9();
    virtual void v10();
    virtual void v11();
    virtual void Stop();
    virtual void v56();
    virtual int v60();
    virtual void v64();
    virtual int v68();
    virtual void v72();
    int Active() { return active; }
    /* Keeps the two per-car values of the list of cars (+5776, +5780). */
    void SetListValues(int a, int b)
    {
        colour = a;
        light = b;
    }
    /* Gives the car its input record. */
    void SetPad(Pad *p) { inputProxy = p; }
    char p4[72];
    int active;
    int type;
    char p84[16];
    int linkId;
    char p104[6];
    char name[14];         /* the player's name (net races) */
    int replayState;
    char p128[2016];
    float progress;
    char p2148[880];
    int dyn;
    char p3032[2744];
    int colour;
    int light;
    char p5784[8];
    char p5792[472];
    int raceProgress;
    char p6268[668];
    CarSub *ahead1;
    CarSub *ahead2;
    char p6944[20];
    int gapToAhead1;
    int gapToAhead2;
    char p6972[20];
    CarSub *behind1;
    CarSub *behind2;
    char p7000[20];
    int gapToBehind1;
    int gapToBehind2;
    char p7028[792];
    CarSetting transmission;
    char p7824[1880];
    int nitroFreq;
    char p9708[4];
    float boostTime;
    float boostFactor;
    int paceOn;
    char p9724[196];
    float timeScaleBase;
    float speedFactor;
    char p9928[160];
    CarSetting nitroSupply;
    char p10092[24];
    Pad *inputProxy;           /* the input record */
    Vec4 eyeOffset;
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

/* One entry of the list of cars to make: the car's row name in the car table (none for no car)
   and its index. */
struct CarEntry {
    char *car;
    int index;
};

/* What the race passes in: its mode and course, then the player's and the other cars. */
struct CarSetup {
    int mode;
    int course;
};
struct CarList {
    CarEntry my[2];
    int gridSlot;
    int unread20;
    int myLinkId;          /* the player's net member number */
    int unread28;
    CarSetting myTransmission[2];
    CarSetting myNitroSupply[2];
    CarEntry other[13];
    int otherGridSlot[13];
    int linkId[13];        /* each other car's net member number */
    int bodyColour;
    int secondBodyColour;
    int lightColour;
    int secondLightColour;
    int otherBodyColour[13];
    int otherLightColour[13];
    char name[13][20];     /* the net members' names */
};

extern "C" {
void RidgeCarSetupRace(void *car, int type, int a, CarEntry n, int b, float z, float x, int last);
void RidgeMycarLoadSpec(void *car, int v);
void RidgeCarPlaceAtStart(void *car);
void RidgeCarLoadPointLists(void *car, char *rec);
void RidgeCarSetWord9904(void *car, int v);
void SettleCarGroup(int n, CCar **list, int nMine, CCar *mine, int nOther, CCar *other);
}
extern void *g_bodyRecord;
extern char g_bodyRecordStorage[];

/* The rubber banding table of the game (made elsewhere): three rows of curve points, one per
   kind of other car (the first row also keeps the slopes), and more floats and ints as seen
   by the other functions. */
union Tune {
    float f[64];
    int i[64];
};
extern Tune g_comcarPace;

/* Reads one of the curve points of row j of the table (the row of a car that is not 0, 1 or 2
   is left unread). */
static inline float Top(int j)
{
    float r;
    switch (j) {
    case 0: r = g_comcarPace.f[14]; break;
    case 1: r = g_comcarPace.f[41]; break;
    case 2: r = g_comcarPace.f[54]; break;
    }
    return r;
}
static inline float Hi(int j)
{
    float r;
    switch (j) {
    case 0: r = g_comcarPace.f[16]; break;
    case 1: r = g_comcarPace.f[43]; break;
    case 2: r = g_comcarPace.f[56]; break;
    }
    return r;
}
static inline float Lo(int j)
{
    float r;
    switch (j) {
    case 0: r = g_comcarPace.f[15]; break;
    case 1: r = g_comcarPace.f[42]; break;
    case 2: r = g_comcarPace.f[55]; break;
    }
    return r;
}
static inline float SlopeUp(int j)
{
    float r;
    switch (j) {
    case 0: r = g_comcarPace.f[17]; break;
    case 1: r = (g_comcarPace.f[41] - 1.0f) / (g_comcarPace.f[43] - g_comcarPace.f[42]); break;
    case 2: r = (g_comcarPace.f[54] - 1.0f) / (g_comcarPace.f[56] - g_comcarPace.f[55]); break;
    }
    return r;
}
static inline float Bot(int j)
{
    float r;
    switch (j) {
    case 0: r = g_comcarPace.f[10]; break;
    case 1: r = g_comcarPace.f[38]; break;
    case 2: r = g_comcarPace.f[51]; break;
    }
    return r;
}
static inline float Lo2(int j)
{
    float r;
    switch (j) {
    case 0: r = g_comcarPace.f[11]; break;
    case 1: r = g_comcarPace.f[39]; break;
    case 2: r = g_comcarPace.f[52]; break;
    }
    return r;
}
static inline float Hi2(int j)
{
    float r;
    switch (j) {
    case 0: r = g_comcarPace.f[12]; break;
    case 1: r = g_comcarPace.f[40]; break;
    case 2: r = g_comcarPace.f[53]; break;
    }
    return r;
}
static inline float SlopeDown(int j)
{
    float r;
    switch (j) {
    case 0: r = g_comcarPace.f[13]; break;
    case 1: r = (1.0f - g_comcarPace.f[38]) / (g_comcarPace.f[40] - g_comcarPace.f[39]); break;
    case 2: r = (1.0f - g_comcarPace.f[51]) / (g_comcarPace.f[53] - g_comcarPace.f[52]); break;
    }
    return r;
}

extern int g_stateSendTick;
extern char g_netRacePacketReady;
extern char g_gamePacketProc[];

/* A car's state as exchanged between consoles. */
struct CarState {
    float speed;
    float rate;
    float maxSpeed;
    float minSpeed;
    int clearedAtRestart16;
    int clearedAtRestart20;
    char p24[8];
    int frames;
    bool boosting;
    bool rearBottomed;
    bool skidding;
    bool gas;
    bool brake;
    bool shifting;
    bool catchUpFast;
    Vec4 pos;
    Vec4 vel;
    Vec4 rot;

    void Init()
    {
        speed = 0;
        rate = 0;
        maxSpeed = 2000.0f;
        minSpeed = 0;
        catchUpFast = 1;
    }
    void TakeCar(CCar *car);
};
class CNetRacePacket {
public:
    void SendCarState(unsigned int ch, CarState *car, char *b);
};
extern CNetRacePacket g_netRacePacket;

extern "C" {
void ApplyRubberBand(int n, void *me, void *cars);
void RidgeMycarReadInput(CCar *);
void RidgeCarSetReplayState(void *car, int a, int b);
void StepAndLevelCarGroup(int n, CCar *player, CCar *c);
void StepCarGroupPhysics(int n, CCar **cars);
void FinishCarGroupStep(int n, CCar **cars);
void CollideCars(int n, CCar **cars);
void SyncRemoteCars(int n, CCar *cars, int flag);
void _ZN3Car9CRidgeCarC2ERKS0_(void *dst, void *src);
int RidgeMycarBuildDirections(void *);
void RidgeCarTrackPeakSpeed(void *);
void RidgeCarPlaceWheelsUnlessType1(void *);
extern "C" void _ZN3RRP11CRidgeMycarD1Ev(void *);
}
extern char g_ridgeMycarVtable[];

/* A copy of a car on the stack. The player's car class copies its base class (made elsewhere),
   sets its own vtable, then copies its two members (the copy constructor the compiler writes:
   the input record pointer, and the vector as one 16-byte block). */
struct CCarCopy {
    char m[10116];
    Pad *inputProxy;
    Vec4 eyeOffset;
    CCarCopy(CCar *c)
    {
        _ZN3Car9CRidgeCarC2ERKS0_(this, c);
        *(void **)this = g_ridgeMycarVtable;
        inputProxy = c->inputProxy;
        eyeOffset = c->eyeOffset;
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
    memcpy(g_cellCopy, rec, s_cellSize[1]);
    return g_cellCopy[0];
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
    memcpy(g_cellCopy, rec, size);
    int each = g_cellCopy[0];
    int mode = s->mode;
    carEach = each;
    memcpy(g_cellCopy, g_raceDataBase.Get("SequenceNumber", (char *)mode, 0, 0), size);
    switch (g_cellCopy[0]) {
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
                RidgeMycarReadInput(&myCars[i]);
                RidgeCarSetReplayState(&myCars[i], myCars->replayState, 0);
                myCars[i].StepCar();
                CCar *car = &myCars[i];
                if (car->type == 0x1001) {
                    int id = car->linkId;
                    if (++g_stateSendTick % 3 == 0) {
                        CCarCopy tmp(car);
                        CCar *list[1];
                        list[0] = (CCar *)&tmp;
                        StepCarGroupPhysics(1, list);
                        if (((CCar *)&tmp)->active && RidgeMycarBuildDirections(&tmp))
                            RidgeCarTrackPeakSpeed(&tmp);
                        FinishCarGroupStep(1, list);
                        RidgeCarPlaceWheelsUnlessType1(&tmp);
                        CarState st;
                        st.Init();
                        st.TakeCar((CCar *)&tmp);
                        if (g_netRacePacketReady == 7)
                            g_netRacePacket.SendCarState(id, &st, g_gamePacketProc);
                    }
                }
            }
        }
    }
    if (otherCars) {
        for (int i = 0; i < otherCarCount; i++) {
            if (otherCars[i].Active())
                RidgeCarSetReplayState(&otherCars[i], myCars->replayState, 0);
        }
        if (otherCars->type == 0x2002) {
            SyncRemoteCars(otherCarCount, otherCars, 0);
            StepAndLevelCarGroup(otherCarCount, myCars, otherCars);
        } else
            StepAndLevelCarGroup(otherCarCount, myCars, otherCars);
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
                if (0.0f < otherCars[j].boostTime && myCars->replayState != 2) {
                    otherCars[j].boostTime = otherCars[j].boostTime - 0.016666668f;
                    otherCars[j].speedFactor = f * otherCars[j].boostFactor;
                } else
                    otherCars[j].speedFactor = f;
            }
        } else {
            float d = (float)GetOtherCar(g_comcarPace.i[60])->raceProgress * 0.009765f - (float)GetMyCar(0)->raceProgress * 0.009765f;
            float f = 1.0f;
            if (0.0f < d) {
                if (g_comcarPace.f[16] < d)
                    f = g_comcarPace.f[14];
                else if (g_comcarPace.f[15] < d)
                    f = (d - g_comcarPace.f[15]) * g_comcarPace.f[17] + 1.0f;
            } else {
                if (d < g_comcarPace.f[11])
                    f = g_comcarPace.f[10];
                else if (d < g_comcarPace.f[12])
                    f = (d - g_comcarPace.f[12]) * g_comcarPace.f[13] + 1.0f;
            }
            for (int j = 0; j < otherCarCount; j++) {
                if (0.0f < otherCars[j].boostTime && myCars->replayState != 2) {
                    otherCars[j].boostTime = otherCars[j].boostTime - 0.016666668f;
                    otherCars[j].speedFactor = f * otherCars[j].boostFactor;
                } else
                    otherCars[j].speedFactor = f;
            }
        }
    }
    StepCarGroupPhysics(myCarCount + otherCarCount, allCars);
    if (stepFlags & 2) {
        CollideCars(myCarCount + otherCarCount, allCars);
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
    FinishCarGroupStep(myCarCount + otherCarCount, allCars);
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
        SyncRemoteCars(otherCarCount, otherCars, 1);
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
        myCars[i].Stop();
    for (i = 0; i < otherCarCount; i++)
        otherCars[i].Stop();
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
void _ZN3RRP12CRidgeComcar13SetupFromSpecEP4Spec(void *car, int spec);
void *GetComCarLine(void);
}
extern CCar *g_playerCar;

/* Reads from the game database whether the computer cars of a race mode are paced each on its
   own; the key is in a local, as in Sequence. */
static inline int CarEach(int mode)
{
    const char *name = "CCar_Each";
    void *rec = g_raceDataBase.Get(name, (char *)mode, 0, 0);
    memcpy(g_cellCopy, rec, s_cellSize[1]);
    return g_cellCopy[0];
}

/* @draft 0x03bc38 us _ZN14CCarJobCtrlPSP16BuildCircuitCarsEP7CarList
   WHAT IT DOES: Builds the cars of a circuit race (sequences 1, 4 and 5): the player's car and
   the computer cars of the list. Each car is placed on its start grid slot (the course
   table's GridRzp_0/GridRxp_0 columns at twice the slot), the player's car as type 1, each
   computer car as type 2 on the side its lateral offset gives; the computer cars get their
   two list values and, in modes with CCar_Each, a free pace (-1). Then the models are built,
   the cars set up from their specs and the course's point lists, the computer cars given the
   course's computer car line and their boost time, boost factor and time scale from the pace
   table, and each its rival slot. The tables go to SettleCarGroup.
   HOW: as BuildTimeAttackCars, with a loop over the computer cars.
   The input record goes through an inline setter: its `this` is a value, so the store's address
   adds base first, as retail. The grid column names are in locals, as the key in CourseRow.
   WAITS: no
   entry: the list of cars; exit: the car arrays and tables built, g_playerCar set
   Remaining difference (4 of 450 words): the first list value (l->otherBodyColour[i]) waits for its store in
   a1 in retail and in a2 here, and the high half of "CCar_Each" then takes v1 for v0. The first
   scheduling pass forms the key's address in a1 before that store, which waits two cycles for the
   store ahead of it. With the high half of the key's or of g_playerCar's address still in the loop
   the address would come after it, but PRE takes both out, as they are certain on every round.
   The key as a direct argument, the database as a reference, g_playerCar set before the two list
   values and a bool result give the same words; the car in a local and the pace set by a choice of
   two values are worse. */
void CCarJobCtrlPSP::BuildCircuitCars(CarList *l)
{
    float rz, rx;

    BuildCars(l, 0);
    {
        Row r = CourseRow(raceMode);
        const char *key = "GridRzp_0";
        void *rec = g_courseDataBase.Get(key, r.rec, l->gridSlot * 2, 0);
        memcpy(g_cellCopy, rec, s_cellSize[4]);
        rz = *(float *)g_cellCopy;
    }
    {
        Row r = CourseRow(raceMode);
        const char *key = "GridRxp_0";
        void *rec = g_courseDataBase.Get(key, r.rec, l->gridSlot * 2, 0);
        memcpy(g_cellCopy, rec, s_cellSize[4]);
        rx = *(float *)g_cellCopy;
    }
    RidgeCarSetupRace(myCars, 1, 1, l->my[0], (Rand(startSeed) + Rand(startSeed)) >> 1, rz, rx, -1);
    myCars->SetListValues(l->bodyColour, l->lightColour);
    for (int i = 0; i < otherCarCount; i++) {
        {
            Row r = CourseRow(raceMode);
            const char *key = "GridRzp_0";
            void *rec = g_courseDataBase.Get(key, r.rec, l->otherGridSlot[i] * 2, 0);
            memcpy(g_cellCopy, rec, s_cellSize[4]);
            rz = *(float *)g_cellCopy;
        }
        {
            Row r = CourseRow(raceMode);
            const char *key = "GridRxp_0";
            void *rec = g_courseDataBase.Get(key, r.rec, l->otherGridSlot[i] * 2, 0);
            memcpy(g_cellCopy, rec, s_cellSize[4]);
            rx = *(float *)g_cellCopy;
        }
        RidgeCarSetupRace(&otherCars[i], 2, 0, l->other[i], (Rand(startSeed) + Rand(startSeed)) >> 1,
                          rz, rx, rz < 0.0f ? -1 : 0);
        otherCars[i].SetListValues(l->otherBodyColour[i], l->otherLightColour[i]);
        g_playerCar = myCars;
        if (CarEach(raceMode))
            otherCars[i].nitroFreq = -1;
    }
    BuildCarModels();
    RidgeMycarLoadSpec(myCars, myCars->dyn);
    RidgeCarPlaceAtStart(myCars);
    myCars->transmission = l->myTransmission[0];
    myCars->nitroSupply = l->myNitroSupply[0];
    {
        Row r = CourseRow(raceMode);
        RidgeCarLoadPointLists(myCars, r.rec);
    }
    RidgeCarSetWord9904(myCars, 0);
    RidgeCarSetReplayState(myCars, myCars->replayState, 0);
    g_bodyRecord = g_bodyRecordStorage;
    myCars->Start();
    Pad *line = (Pad *)GetComCarLine();
    for (int i = 0; i < otherCarCount; i++) {
        _ZN3RRP12CRidgeComcar13SetupFromSpecEP4Spec(&otherCars[i], otherCars[i].dyn);
        RidgeCarPlaceAtStart(&otherCars[i]);
        otherCars[i].SetPad(line);
        {
            Row r = CourseRow(raceMode);
            RidgeCarLoadPointLists(&otherCars[i], r.rec);
        }
        RidgeCarSetWord9904(&otherCars[i], 0);
        RidgeCarSetReplayState(&otherCars[i], otherCars[i].replayState, 0);
        otherCars[i].timeScaleBase = g_comcarPace.f[44 + i];
        otherCars[i].boostFactor = g_comcarPace.f[31 + i];
        otherCars[i].boostTime = g_comcarPace.f[18 + i];
        otherCars[i].Start();
    }
    /* Each computer car's rival slot (1 to 3): its place in the pace table's list of the three
       rival cars, 0 when it is not one of them (written on every pass that does not match). */
    for (int i = 0; i < otherCarCount; i++) {
        for (int j = 0; j < 3; j++) {
            if (g_comcarPace.i[60 + j] == i) {
                otherCars[i].paceOn = j + 1;
                break;
            } else
                otherCars[i].paceOn = 0;
        }
    }
    SettleCarGroup(myCarCount + otherCarCount, sortedCars, myCarCount, myCars, otherCarCount, otherCars);
}

/* Loads the player's car's spec from the record it keeps. */
static inline void cjc01LoadSpec(CCar *car)
{
    RidgeMycarLoadSpec(car, car->dyn);
}

/* Sets the car's replay state again to the one it has. */
static inline void cjc01KeepReplayState(CCar *car)
{
    RidgeCarSetReplayState(car, car->replayState, 0);
}

/* @implements 0x03c340 us _ZN14CCarJobCtrlPSP19BuildTimeAttackCarsEP7CarList
   WHAT IT DOES: Builds the cars of a race with no other cars (sequence 2): makes two player's
   cars and uses one or two of them (two when the list has a second), fills the car tables,
   reads the start grid offsets of the player's grid slot from the course table, sets each car
   up at a random point (type 1, the second 0x8001) with its database entry and its two list
   values, runs the per-car set up routines on the cars and hands the tables to SettleCarGroup.
   HOW: the record is fetched before the copy, so the copy's other arguments do not live across
   the Get. The car count is set in two arms, as retail branches there. The second car's name is
   a pointer: retail reads it (+8) ahead of the two int stores of SetListValues, which an int read
   may not pass; tested through a local of its own each time, which keeps the arm in line. The second car's own fields are read through
   the car's address (retail: myCars + 10144, then +3028, +124, +7820 and +10088), so the calls
   that need them are inline steps on the car; its start and its active word are reached from
   the array (+10144 and +10220).
   WAITS: no
   entry: the list of cars; exit: the car arrays and tables built, the cars started */
void CCarJobCtrlPSP::BuildTimeAttackCars(CarList *l)
{
    int i;
    float rz, rx;

    if (l->my[1].car)
        myCarCount = 2;
    else
        myCarCount = 1;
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
        void *rec = g_courseDataBase.Get("GridRzp_0", r.rec, l->gridSlot * 2, 0);
        memcpy(g_cellCopy, rec, s_cellSize[4]);
        rz = *(float *)g_cellCopy;
    }
    {
        Row r = CourseRow(raceMode);
        void *rec = g_courseDataBase.Get("GridRxp_0", r.rec, l->gridSlot * 2, 0);
        memcpy(g_cellCopy, rec, s_cellSize[4]);
        rx = *(float *)g_cellCopy;
    }
    RidgeCarSetupRace(myCars, 1, 1, l->my[0], (Rand(startSeed) + Rand(startSeed)) >> 1, rz, rx, -1);
    myCars->SetListValues(l->bodyColour, l->lightColour);
    char *second = l->my[1].car;
    if (second) {
        RidgeCarSetupRace(&myCars[1], 0x8001, 1, l->my[1], (Rand(startSeed) + Rand(startSeed)) >> 1, rz, rx, -1);
        myCars[1].SetListValues(l->secondBodyColour, l->secondLightColour);
    }
    BuildCarModels();
    cjc01LoadSpec(myCars);
    RidgeCarPlaceAtStart(myCars);
    myCars->transmission = l->myTransmission[0];
    myCars->nitroSupply = l->myNitroSupply[0];
    {
        Row r = CourseRow(raceMode);
        RidgeCarLoadPointLists(myCars, r.rec);
    }
    RidgeCarSetWord9904(myCars, 0);
    cjc01KeepReplayState(myCars);
    g_bodyRecord = g_bodyRecordStorage;
    myCars->Start();
    char *secondName = l->my[1].car;
    if (secondName) {
        cjc01LoadSpec(&myCars[1]);
        RidgeCarPlaceAtStart(&myCars[1]);
        CCar *second = &myCars[1];
        second->transmission = l->myTransmission[1];
        second->nitroSupply = l->myNitroSupply[1];
        {
            Row r = CourseRow(raceMode);
            RidgeCarLoadPointLists(&myCars[1], r.rec);
        }
        RidgeCarSetWord9904(&myCars[1], 0);
        cjc01KeepReplayState(&myCars[1]);
        myCars[1].Start();
        myCars[1].active = 0x8001;
    }
    SettleCarGroup(myCarCount + otherCarCount, sortedCars, myCarCount, myCars, otherCarCount, otherCars);
}


/* The net session (src/system/NetSession.cpp): its table of members after 168 bytes. */
struct NetMember {
    char p0[12];
    char mac[6];
    char p18[22];
};
struct CNetSession {
    char p0[168];
    NetMember ent[8];
    NetMember *FindMemberByNumber(int n);
};
extern CNetSession g_netSession;
extern char g_noMemberAddress[];        /* the six bytes used when a member is not found */
extern "C" void _ZN3Car13CCarBufferPSP14SetColourBytesEPKc(CCar *car, const char *c);

/* The address bytes of the session's first member, this machine. */
static inline const char *cjc01OwnMac(CNetSession *session)
{
    return session->ent[0].mac;
}

/* @implements 0x03c8c8 us _ZN14CCarJobCtrlPSP16BuildNetRaceCarsEP7CarList
   WHAT IT DOES: Builds the cars of a net race (sequence 3): the player's car and one net car
   per other member. Each car is placed on its start grid slot as in a circuit race, the
   player's car as type 0x1001, each other as type 0x2002 on the side its lateral offset
   gives; every car gets its two list values, its member number, the six bytes of its member's
   entry (the MAC address; a fixed default when the member is gone) as its colour bytes and
   its member's name. Then the models are built and the cars set up from their specs and the
   course's point lists, the net cars given the course's computer car line. The tables go to
   SettleCarGroup.
   HOW: as BuildCircuitCars, without the pace table.
   The member's colour bytes call is written in both arms of the member test: retail loads
   otherCars before the test and adds the car's offset after the join, as merged tails do.
   WAITS: no
   entry: the list of cars; exit: the car arrays and tables built, g_playerCar set
   The player's own address bytes come from an inline step on the session: retail forms the
   session's address and then adds 180. */
void CCarJobCtrlPSP::BuildNetRaceCars(CarList *l)
{
    float rz, rx;

    BuildCars(l, 1);
    {
        Row r = CourseRow(raceMode);
        const char *key = "GridRzp_0";
        void *rec = g_courseDataBase.Get(key, r.rec, l->gridSlot * 2, 0);
        memcpy(g_cellCopy, rec, s_cellSize[4]);
        rz = *(float *)g_cellCopy;
    }
    {
        Row r = CourseRow(raceMode);
        const char *key = "GridRxp_0";
        void *rec = g_courseDataBase.Get(key, r.rec, l->gridSlot * 2, 0);
        memcpy(g_cellCopy, rec, s_cellSize[4]);
        rx = *(float *)g_cellCopy;
    }
    RidgeCarSetupRace(myCars, 0x1001, 1, l->my[0], (Rand(startSeed) + Rand(startSeed)) >> 1, rz, rx, -1);
    myCars->SetListValues(l->bodyColour, l->lightColour);
    myCars->linkId = l->myLinkId;
    _ZN3Car13CCarBufferPSP14SetColourBytesEPKc(myCars, cjc01OwnMac(&g_netSession));
    strcpy(myCars->name, l->name[0]);
    for (int i = 0; i < otherCarCount; i++) {
        {
            Row r = CourseRow(raceMode);
            void *rec = g_courseDataBase.Get("GridRzp_0", r.rec, l->otherGridSlot[i] * 2, 0);
            memcpy(g_cellCopy, rec, s_cellSize[4]);
            rz = *(float *)g_cellCopy;
        }
        {
            Row r = CourseRow(raceMode);
            void *rec = g_courseDataBase.Get("GridRxp_0", r.rec, l->otherGridSlot[i] * 2, 0);
            memcpy(g_cellCopy, rec, s_cellSize[4]);
            rx = *(float *)g_cellCopy;
        }
        RidgeCarSetupRace(&otherCars[i], 0x2002, 0, l->other[i], (Rand(startSeed) + Rand(startSeed)) >> 1,
                          rz, rx, rz < 0.0f ? -1 : 0);
        otherCars[i].SetListValues(l->otherBodyColour[i], l->otherLightColour[i]);
        otherCars[i].linkId = l->linkId[i];
        g_playerCar = myCars;
        NetMember *m = g_netSession.FindMemberByNumber(l->linkId[i]);
        if (m)
            _ZN3Car13CCarBufferPSP14SetColourBytesEPKc(&otherCars[i], m->mac);
        else
            _ZN3Car13CCarBufferPSP14SetColourBytesEPKc(&otherCars[i], g_noMemberAddress);
        strcpy(otherCars[i].name, l->name[i]);
    }
    BuildCarModels();
    RidgeMycarLoadSpec(myCars, myCars->dyn);
    RidgeCarPlaceAtStart(myCars);
    myCars->transmission = l->myTransmission[0];
    myCars->nitroSupply = l->myNitroSupply[0];
    {
        Row r = CourseRow(raceMode);
        RidgeCarLoadPointLists(myCars, r.rec);
    }
    RidgeCarSetWord9904(myCars, 0);
    RidgeCarSetReplayState(myCars, myCars->replayState, 0);
    g_bodyRecord = g_bodyRecordStorage;
    myCars->Start();
    Pad *line = (Pad *)GetComCarLine();
    for (int i = 0; i < otherCarCount; i++) {
        _ZN3RRP12CRidgeComcar13SetupFromSpecEP4Spec(&otherCars[i], otherCars[i].dyn);
        RidgeCarPlaceAtStart(&otherCars[i]);
        otherCars[i].SetPad(line);
        {
            Row r = CourseRow(raceMode);
            RidgeCarLoadPointLists(&otherCars[i], r.rec);
        }
        RidgeCarSetWord9904(&otherCars[i], 0);
        RidgeCarSetReplayState(&otherCars[i], otherCars[i].replayState, 0);
        otherCars[i].Start();
    }
    SettleCarGroup(myCarCount + otherCarCount, sortedCars, myCarCount, myCars, otherCarCount, otherCars);
}
