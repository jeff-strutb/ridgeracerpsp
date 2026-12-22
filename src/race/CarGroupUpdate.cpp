/* The per frame update of the race's cars (retail 0x0c2f24 to 0x0c4444): the cars are sorted
   into the ones that are driven normally and the ones that are not (by a flag the leveling
   step sets), and each virtual step of the car is run over a group before the next step
   starts. The wireless race keeps the last state received from each remote console in static
   buffers and smooths each remote car towards it. The leveling step decides, from the angle
   of each car relative to the player, which cars are the ones to step normally. */

namespace DB {
class CDataBase {
public:
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int add, int *names, unsigned int n);
};
}

extern "C" {
void *memcpy(void *, const void *, unsigned int) throw();
int puts(const char *fmt, ...);
float sqrtf(float);
float AngleDiffWrap(const float *a, const float *b);
}

/* A table of the game database (made elsewhere) and the buffer its records are copied to. */
struct CTable {
    int vtable;
    int cols;
    int count;
    int p12[3];
    int *index;
};
extern CTable g_raceDataBase;
extern unsigned char g_cellCopy[];
extern const int s_cellSize[]; /* the database's field sizes by type; [1] is a byte's */
extern int g_raceRivals; /* the rivals record; its first word is the database row */

/* A position or velocity vector. */
struct Vec4 {
    float x, y, z, w;
} __attribute__((aligned(16)));
struct Rot4 {
    float x, y, z, w;
} __attribute__((aligned(16)));

/* A sub object of the car at +2128. */
struct CarSub {
    char p0[16];
    float courseT;
    float lateral;
    float courseStep;
};

/* A race car (made elsewhere): its virtual steps are named by their vtable offsets. */
struct CCar {
    virtual ~CCar();
    virtual void v8();
    virtual void v12();
    virtual void v16();
    virtual void v20();
    virtual void v24();
    virtual void v28();
    virtual void v32();
    virtual void v36();
    virtual void v40();
    virtual void v44();
    virtual void v48();
    virtual void v52();
    virtual void v56();
    virtual void v60();
    virtual void v64();
    virtual void v68();
    virtual void v72();
    virtual void v76();
    virtual void v80();
    virtual void v84();
    virtual void v88();
    virtual void v92();
    virtual void v96();
    virtual void v100();
    virtual void v104();
    virtual void v108();
    virtual void v112();
    virtual void v116();
    virtual void v120();
    virtual void v124();
    virtual void v128();
    virtual void v132();
    virtual void v136();
    virtual void v140();
    virtual void v144();
    virtual void v148();
    virtual void v152();
    virtual void v156();
    virtual void v160();
    virtual void v164();
    virtual void v168();
    virtual void v172();
    virtual void v176();
    virtual void v180();
    virtual void v184();
    virtual void v188();
    virtual void v192();
    virtual void v196();
    virtual void v200();
    virtual void v204();
    virtual void v208(float a, float b, float c);
    virtual void v212();
    char p4[72];
    int active;
    int carType;
    char p84[16];
    int linkId;
    char p104[24];
    int hidden;
    char p132[1996];
    CarSub sub;
    char p2156[7980];
    int lastStateTime;
    int waitingFirstState;
};

/* Per car tuning of a global car group (the 3 floats of the global g_comcarPace at +228). */
struct CarGroup {
    char p0[228];
    float x, y, z;
};
extern CarGroup g_comcarPace;

/* A car's state as exchanged between consoles. */
struct CarState {
    float speed;
    float rate;
    float maxSpeed;
    float minSpeed;
    float clearedAtRestart16;
    float clearedAtRestart20;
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
    Rot4 rot;

    void Init()
    {
        speed = 0;
        rate = 0;
        maxSpeed = 2000.0f;
        minSpeed = 0;
        catchUpFast = 1;
    }
    /* Starts the smoothing again. */
    void Restart()
    {
        speed = 0;
        rate = 0;
        maxSpeed = 2000.0f;
        minSpeed = 0;
        clearedAtRestart16 = 0;
        clearedAtRestart20 = 0;
    }
    void FromCar(CCar *car);
    void ApplyToCar(CCar *car);
    void Extrapolate(int t);
    void StepTowardsState(CarState *s);
    void UpdateFollowRate(CarState *s);
};

/* The race packet object (g_netRacePacket) and the game packet processor (g_gamePacketProc). */
struct CNetRacePacket {
    int ReceiveCarState(unsigned int ch, CarState *car, char *b);
};
extern CNetRacePacket g_netRacePacket;
extern int g_gamePacketProc;
extern int g_remoteStatesReceived;
extern int g_carMovedFrames[8];

extern "C" {
void RidgeCarSetReplayState(void *car, int a, int b);
void GroupStepFindPolygon(void *);
void GroupStepFollowSegments(void *);
void GroupStepChooseMode(void *);
void GroupStepLocateWheels(void *);
void GroupStepProjectWheels(void *);
void GroupStepWheelHeights(void *);
void GroupStepWheelGround(void *);
void GroupStepBody(void *);
void GroupStepBlendOffRoad(void *);
void GroupStepFinish(void *);
void StepOnFlatGround(void *);
void StepBodyOnly(void *);
}

/* @implements 0x0c2f24 us StepGroupedCars
   WHAT IT DOES: Steps n cars (an array of car objects) through one frame: the cars that are
   active are split by their flag at +128 into the normal ones and the others; the normal
   ones run steps 156 to 204 and 80, the others step 156, 208 (with fixed arguments), 212 and
   80. */
void StepGroupedCars(int n, CCar *c)
{
    CCar *a[16];
    CCar *b[16];
    int na = 0;
    int nb = 0;
    int i;
    if (n <= 0) return;
    for (i = 0; i < n; i++, c++) {
        if (c->active) {
            if (!c->hidden)
                a[na++] = c;
            else
                b[nb++] = c;
        }
    }
    for (i = 0; i < na; i++) a[i]->v156();
    for (i = 0; i < na; i++) a[i]->v160();
    for (i = 0; i < na; i++) a[i]->v164();
    for (i = 0; i < na; i++) a[i]->v168();
    for (i = 0; i < na; i++) a[i]->v172();
    for (i = 0; i < na; i++) a[i]->v176();
    for (i = 0; i < na; i++) a[i]->v180();
    for (i = 0; i < na; i++) a[i]->v184();
    for (i = 0; i < na; i++) a[i]->v188();
    for (i = 0; i < na; i++) a[i]->v192();
    for (i = 0; i < na; i++) a[i]->v196();
    for (i = 0; i < na; i++) a[i]->v200();
    for (i = 0; i < na; i++) a[i]->v204();
    for (i = 0; i < na; i++) a[i]->v80();
    for (i = 0; i < nb; i++) b[i]->v156();
    for (i = 0; i < nb; i++) b[i]->v208(1.024f, 1.0f, 0.0f);
    for (i = 0; i < nb; i++) b[i]->v212();
    for (i = 0; i < nb; i++) b[i]->v80();
}

/* The value, or the least one allowed. */
static inline float cgu01AtLeast(float v, float least)
{
    return v > least ? v : least;
}

/* Sets or clears a car's leveling flag from its angle to the player in proportion to its speed:
   above `on` the flag is set, below `off` it is cleared. */
static inline void cgu01Level(CCar *car, float d, float speed, float on, float off)
    __attribute__((always_inline));
static inline void cgu01Level(CCar *car, float d, float speed, float on, float off)
{
    d = d / speed;
    if (d < 0.0f)
        d = -d;
    if (!car->hidden) {
        if (d > on)
            car->hidden = 1;
    } else {
        if (d < off)
            car->hidden = 0;
    }
}

/* @implements 0x0c32f0 us LevelGroupedCars
   WHAT IT DOES: Decides which of n cars are in the leveling state: the game database says
   whether the race mode levels cars ("CCar_Each", then "CCar_Level"). A car that is not in
   use is flagged, one that is not a normal car is cleared, and for the others the angle to
   the player car, in proportion to its speed (at least 42.667), is compared to a threshold
   pair for each side to set or clear the flag at +128.
   HOW: the threshold pair is chosen by the angle's side, then one test serves both sides.
   The cell found and the size of a byte cell are locals, the size read once after the first
   lookup and used for both copies: that puts it in s2, ahead of the cell value's address.
   WAITS: no
   entry: n, player, c (n cars); exit: none */
void LevelGroupedCars(int n, CCar *player, CCar *c)
{
    int i;
    const char *row = (const char *)g_raceRivals;
    void *each = ((DB::CDataBase *)&g_raceDataBase)->Get("CCar_Each", row, 0, 0);
    int size = s_cellSize[1];
    memcpy(g_cellCopy, each, size);
    if (g_cellCopy[0]) {
        const char *mode = (const char *)g_raceRivals;
        void *level = ((DB::CDataBase *)&g_raceDataBase)->Get("CCar_Level", mode, 0, 0);
        memcpy(g_cellCopy, level, size);
        if (!g_cellCopy[0]) {
            for (i = 0; i < n; i++)
                c[i].hidden = 0;
            return;
        }
    }
    CarSub *ps = &player->sub;
    for (i = 0; i < n; i++) {
        if (!c[i].active) {
            c[i].hidden = 1;
            continue;
        }
        if (c[i].carType != 2) {
            c[i].hidden = 0;
            continue;
        }
        float ref = ps->courseT;
        float d = AngleDiffWrap(&ref, &c[i].sub.courseT);
        CarSub *s = &c[i].sub;
        float speed, on, off;
        if (d < 0.0f) {
            speed = cgu01AtLeast(s->courseStep, 42.66670227f);
            on = 5.0f;
            off = 4.5f;
        } else {
            speed = cgu01AtLeast(s->courseStep, 42.66670227f);
            on = 3.0f;
            off = 2.5f;
        }
        cgu01Level(&c[i], d, speed, on, off);
    }
}

/* @implements 0x0c3514 us StepAndLevelCarGroup
   WHAT IT DOES: Levels the cars (LevelGroupedCars) and then steps them as StepGroupedCars does, except that
   the cars that are not normal get the global group vector g_comcarPace as step 208's arguments.
   Returns the number of normal cars. */
int StepAndLevelCarGroup(int n, CCar *player, CCar *c)
{
    CCar *a[16];
    CCar *b[16];
    int na = 0;
    int nb = 0;
    int i;
    if (n <= 0) return 0;
    LevelGroupedCars(n, player, c);
    for (i = 0; i < n; i++) {
        if (c[i].active) {
            if (!c[i].hidden)
                a[na++] = &c[i];
            else
                b[nb++] = &c[i];
        }
    }
    for (i = 0; i < na; i++) a[i]->v156();
    for (i = 0; i < na; i++) a[i]->v160();
    for (i = 0; i < na; i++) a[i]->v164();
    for (i = 0; i < na; i++) a[i]->v168();
    for (i = 0; i < na; i++) a[i]->v172();
    for (i = 0; i < na; i++) a[i]->v176();
    for (i = 0; i < na; i++) a[i]->v180();
    for (i = 0; i < na; i++) a[i]->v184();
    for (i = 0; i < na; i++) a[i]->v188();
    for (i = 0; i < na; i++) a[i]->v192();
    for (i = 0; i < na; i++) a[i]->v196();
    for (i = 0; i < na; i++) a[i]->v200();
    for (i = 0; i < na; i++) a[i]->v204();
    for (i = 0; i < na; i++) a[i]->v80();
    for (i = 0; i < nb; i++) b[i]->v156();
    for (i = 0; i < nb; i++) b[i]->v208(g_comcarPace.x, g_comcarPace.y, g_comcarPace.z);
    for (i = 0; i < nb; i++) b[i]->v212();
    for (i = 0; i < nb; i++) b[i]->v80();
    return na;
}

/* Whether two points differ. */
static inline bool cgu01Differ(const Vec4 &a, const Vec4 &b)
{
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

/* @implements 0x0c3e34 us StepCarGroupPhysics
   WHAT IT DOES: Steps the physics sub objects (at +2128) of n cars given as an array of
   pointers: the cars that are in use are split into the normal ones and the others (the
   cars of kind 0x2002, or without bit 0 and with the flag at +128), and the normal ones run ten
   physics steps one after the other over the group, the others the one step of their kind.
   HOW: the remote car is sorted out first, which is the order retail sets the two array pointers
   up in; each group is filled from two places.
   WAITS: no
   entry: n, cars; exit: none */
void StepCarGroupPhysics(int n, CCar **cars)
{
    CCar *a[16];
    CCar *b[16];
    int na = 0;
    int nb = 0;
    int i;
    if (n <= 0) return;
    for (i = 0; i < n; i++) {
        CCar *p = cars[i];
        if (p->active) {
            if (p->carType == 0x2002)
                b[nb++] = p;
            else if (p->carType & 1) {
                a[na++] = p;
                continue;
            } else if (!p->hidden) {
                a[na++] = p;
                continue;
            } else
                b[nb++] = p;
        }
    }
    for (i = 0; i < na; i++) GroupStepFindPolygon(&a[i]->sub);
    for (i = 0; i < na; i++) GroupStepFollowSegments(&a[i]->sub);
    for (i = 0; i < na; i++) GroupStepChooseMode(&a[i]->sub);
    for (i = 0; i < na; i++) GroupStepLocateWheels(&a[i]->sub);
    for (i = 0; i < na; i++) GroupStepProjectWheels(&a[i]->sub);
    for (i = 0; i < na; i++) GroupStepWheelHeights(&a[i]->sub);
    for (i = 0; i < na; i++) GroupStepWheelGround(&a[i]->sub);
    for (i = 0; i < na; i++) GroupStepBody(&a[i]->sub);
    for (i = 0; i < na; i++) GroupStepBlendOffRoad(&a[i]->sub);
    for (i = 0; i < na; i++) GroupStepFinish(&a[i]->sub);
    for (i = 0; i < nb; i++) {
        if (b[i]->carType == 0x2002)
            StepBodyOnly(&b[i]->sub);
        else
            StepOnFlatGround(&b[i]->sub);
    }
}

/* @implements 0x0c40b4 us FinishCarGroupStep
   WHAT IT DOES: Runs virtual steps 16 to 44 of the cars in use that are of an odd kind or
   not flagged, over a group of n cars given as an array of pointers, one step after
   another.
   HOW: the cars are sorted as StepCarGroupPhysics sorts them, without its test for a remote car; the second
   group is filled and not used.
   The "continue" after each of the first two appends decides the order of the blocks and which of
   the count and its test gets s2.
   WAITS: no
   entry: n, cars; exit: none */
void FinishCarGroupStep(int n, CCar **cars)
{
    CCar *a[16];
    CCar *b[16];
    int na = 0;
    int nb = 0;
    int i;
    if (n <= 0) return;
    for (i = 0; i < n; i++) {
        CCar *p = cars[i];
        if (p->active) {
            if (p->carType & 1) {
                a[na++] = p;
                continue;
            }
            if (p->hidden) {
                b[nb++] = p;
                continue;
            }
            a[na++] = p;
        }
    }
    for (i = 0; i < na; i++) a[i]->v16();
    for (i = 0; i < na; i++) a[i]->v20();
    for (i = 0; i < na; i++) a[i]->v24();
    for (i = 0; i < na; i++) a[i]->v28();
    for (i = 0; i < na; i++) a[i]->v32();
    for (i = 0; i < na; i++) a[i]->v36();
    for (i = 0; i < na; i++) a[i]->v40();
    for (i = 0; i < na; i++) a[i]->v44();
}

/* @implements 0x0c42ac us SettleCarGroup
   WHAT IT DOES: Runs 20 sub steps of a frame: each starts the cars in use of the array arr2
   (RidgeCarSetReplayState and virtual step 12), runs the group steps (FinishCarGroupStep) on list1, then runs virtual
   step 48 on the cars in use of arr2 and arr3. At the end it levels arr3 against arr2. */
void SettleCarGroup(int n1, CCar **list1, int n2, CCar *arr2, int n3, CCar *arr3)
{
    for (int k = 0; k < 20; k++) {
        if (arr2) {
            for (int i = 0; i < n2; i++) {
                if (arr2[i].active) {
                    RidgeCarSetReplayState(&arr2[i], 2, 0);
                    arr2[i].v12();
                }
            }
        }
        FinishCarGroupStep(n1, list1);
        if (arr2) {
            for (int i = 0; i < n2; i++) {
                if (arr2[i].active) arr2[i].v48();
            }
        }
        if (arr3) {
            for (int i = 0; i < n3; i++) {
                if (arr3[i].active) arr3[i].v48();
            }
        }
    }
    LevelGroupedCars(n3, arr2, arr3);
}

/* The length of a vector. */
static inline float Length(const Vec4 &v)
{
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* A state that is initialised when constructed (the buffers below). */
struct BufState : CarState {
    BufState() { Init(); }
};

/* @implements 0x0c38f8 us SyncRemoteCars
   WHAT IT DOES: Keeps the states of the remote cars of a wireless race, for n cars (at most
   8; logs an error otherwise). The three static buffers hold the newest state received for each
   car (newest), the one before it (previous) and the smoothed state the car is driven from
   (current). With flag clear it reads each remote car's (kind 0x2002) newest packet, keeps a
   newer one and brings the state forward by the time since it was sent, and drives the car
   from the smoothed state. With flag set it takes each car's state for sending, and counts
   down a 60 frame timer (g_carMovedFrames) restarted whenever the car's position changed.
   HOW: the two positions are compared by an inline test that takes them by reference; the two
   speeds are worked out and not used.
   The last call names the car as &cars[i], not by the local: the car's size is then used twice in
   the loop and is moved out first, which leaves the high half of g_remoteStatesReceived to the
   second loop pass, after the loop's counters.
   WAITS: no
   entry: n, cars, flag (send); exit: none */
void SyncRemoteCars(int n, CCar *cars, int flag)
{
    if (n >= 9) {
        puts("ERROR : iBufNum>MAX_NET_CAR_NUM");
        return;
    }
    static BufState newest[7];
    static BufState previous[7];
    static BufState current[7];
    if (!flag) {
        for (int i = 0; i < n; i++) {
            CCar *car = &cars[i];
            int link = car->linkId;
            if (car->carType == 0x2002) {
                BufState got;
                int time;
                int r = g_netRacePacket.ReceiveCarState(link, &got, (char *)&time);
                if (r != -1 && car->lastStateTime < time) {
                    g_remoteStatesReceived++;
                    newest[i] = got;
                    previous[i] = newest[i];
                    car->lastStateTime = time;
                    if (car->waitingFirstState) {
                        current[i] = newest[i];
                        current[i].Restart();
                        car->waitingFirstState = 0;
                    }
                    newest[i].Extrapolate(g_gamePacketProc - time);
                    current[i].UpdateFollowRate(&newest[i]);
                } else if (!car->waitingFirstState) {
                    newest[i] = previous[i];
                    newest[i].Extrapolate(g_gamePacketProc - car->lastStateTime);
                }
                if (!car->waitingFirstState) {
                    current[i].StepTowardsState(&newest[i]);
                    current[i].ApplyToCar(&cars[i]);
                }
            }
        }
    } else {
        BufState now;
        for (int i = 0; i < n; i++) {
            now.FromCar(&cars[i]);
            if (cgu01Differ(now.pos, current[i].pos)) {
                Length(current[i].vel);
                Length(now.vel);
                g_carMovedFrames[i] = 60;
            }
            g_carMovedFrames[i]--;
            if (g_carMovedFrames[i] < 0)
                g_carMovedFrames[i] = 0;
            current[i].FromCar(&cars[i]);
        }
    }
}
