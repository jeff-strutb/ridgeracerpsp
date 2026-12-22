/* The race car's copy constructors (retail 0x03cf94 to 0x03dd70, the gap object 99, no unwind
   info). The compiler writes both: the race car class (Car::CRidgeCar) and the base object below
   it each copy themselves member by member, emitted out of line in link once sections. Neither
   can throw (every member copy is trivial), so neither gets an unwind entry, which is why the
   object shows no .eh_frame CIE.

   The copy pattern gives the members. Scalars and plain arrays are members proper: they never
   wait for each other. A class or record is copied through a reference, so its words wait for
   the members and records whose types it holds: floats for a vector, ints for the name record,
   everything for a record of chars. A class object is copied without its tail padding (617, 2729,
   1880, 56 and 1500 bytes), and an array of a class with a constructor element by element in a
   counted loop. */

inline void *operator new(unsigned int, void *p) { return p; }

/* A 16-byte float vector. It has a constructor, so arrays of it are copied in a counted loop and a
   single one through a reference: its words wait for the car's float members and for each other,
   not for ints or for records of another type. */
struct CarVec {
    float v[4];
    CarVec();
} __attribute__((aligned(16)));

/* An orientation quaternion, a class of its own: its copy does not wait for the vectors'. */
struct CarQuat {
    float v[4];
    CarQuat();
} __attribute__((aligned(16)));

/* An angle, a class of one float: its copy waits for the float members, and they for it. */
struct CarAngle {
    float a;
    CarAngle();
};

/* Euler angles with their axis order. */
struct CarEuler {
    CarAngle a[3];
    long order;
    CarEuler();
};

/* Records of two and three floats, each copied as one member. */
struct CarPair {
    float a, b;
};
struct CarTriple {
    float a, b, c;
};

/* The car's name in the database and its index. */
struct CarName {
    char *rec;
    int index;
};

/* The car's six colour bytes, a byte aligned record. */
struct CarColours {
    signed char b[6];
};

/* The car's place on the course (CarPhys in CarPhysics.cpp): 617 bytes, the tail padding is not
   copied. */
struct CarCourse {
    float body[16];
    CarVec normal;
    float bank;
    int copied84[107];
    CarVec wheelNormal[4];
    CarVec probe;
    float saved[6];
    bool savedCheckHeight;
    CarCourse();
};

/* The hit state (264 bytes). */
struct CarHit {
    int copied0[66];
    CarHit();
};

/* The car model (2729 bytes). */
struct CarModel {
    int copied0[682];
    bool inJump;
    CarModel();
} __attribute__((aligned(16)));

/* The physics record (1880 bytes). */
struct CarDyn {
    CarVec pos;
    CarEuler rot;
    float copied32[230];
    CarVec copied960;
    int copied976[226];
    CarDyn();
};

/* The state at +7996 (56 bytes). */
struct CarLimits {
    float copied0[14];
    CarLimits();
};

/* One wheel (368 bytes) and the wheel block (1500 bytes). Its whole numbers are long, as the axis
   order of the angles is: the car's int arrays at +9592 and +9608 are read before the block's
   last words are stored. */
struct CarWheel {
    CarVec pos;
    CarVec mount;
    float copied32[20];
    CarVec load;
    long contact;
    long surface;
    float radius;
    long copied140[5];
    CarEuler tilt;
    float copied176[48];
    CarWheel();
};
struct CarWheels {
    CarWheel wheel[4];
    long drive;
    long driveState;
    float spin;
    CarEuler rot;
    CarWheels();
};

/* A 64-byte matrix element with a constructor. */
struct CarMtx {
    int m[16];
    CarMtx();
};

/* The car's random value: an object, cleared by its own constructor before the base object's body
   runs (0x0ec37c), so its copy waits for the ints before it and those after wait for it. */
struct CarRandom {
    int v;
    CarRandom();
};

#define A16 __attribute__((aligned(16)))

namespace Car {

/* The base object of the race car (7680 bytes). */
struct CCarBufferPSP {
    virtual ~CCarBufferPSP();
    int slide[4];
    int puff;
    int dist[4];
    unsigned char clearedWithSmoke40;
    float dustDist;
    unsigned char dustWheel;
    float exhaustDist;
    unsigned char flameOn, flameWait;
    short skid[2];
    short skidWait[4];
    float copied72;
    int active;             /* 76 */
    int carType;
    int ownCar;
    CarRandom randomValue;
    CarName name;           /* 92 */
    int linkId;
    CarColours colours;     /* 104 */
    char playerName[14];    /* 110 */
    int replayState, hidden;
    CarVec pos;             /* 144 */
    CarVec vel;             /* 160 */
    CarVec accel;           /* 176 */
    float speed;            /* 192 */
    CarQuat rot;            /* 208 */
    CarVec angAccel;        /* 224 */
    CarVec angVel;          /* 240 */
    CarVec wheelPos[4];
    CarVec wheel[4];
    CarEuler wheelRot[4];
    CarVec wheelBasePos[4];
    CarEuler wheelBaseRot[4];
    char world[576];
    CarMtx bodyMat[9];
    int brakeDiscGlow[2];
    float brakeGlow, braking, gas, brake;
    int gear;
    float rpm, clearedAtSetup1760;
    CarTriple wallOffset;
    int slip[4];           /* read as the wheels' slip ratios (float) in RidgeCarBase.cpp, but its
                               copy does not hold back the float at +1792 */
    float boostShare;
    int jumpEvent, jumpIndex, startGrade;
    float clearedAtSetup1808, clearedAtSetup1812;
    int meterGear;
    float meterRpm, clearedAtReset1824;
    int wrongWay;
    float boostPressure;
    CarTriple boostGauge;   /* 1836 */
    CarVec wallPush;
    CarVec contactPush;
    int hitKind, clearedAtSetup1892;
    CarAngle wallHitAngle;
    float wallHitDamage;
    CarVec wallDirection;
    CarVec pushSum;
    CarVec push;
    int carHit, clearedAtSetup1956;
    CarAngle hitTurn;       /* 1960 */
    float hitStrength;
    int clearedAtReset1968, clearedAtReset1972, clearedAtReset1976;
    CarAngle clearedAtReset1980;
    float clearedAtReset1984;
    CarVec prevWheelPos[4];
    float wheelSlip[4];     /* 2064 */
    float wheelTravel[4];   /* 2080 */
    float rearBottomed, groundClearance;
    int skidState, boostState, lamp;
    float wheelTurn;
    int shiftState, effectFlags;
    CarCourse course;       /* 2128 */
    void *hit;              /* 2752 */
    CarHit hitState;        /* 2756 */
    void *mdl, *clut, *dyn; /* 3020 */
    CarModel model;         /* 3040 */
    int colour;             /* 5776 */
    int light;
    CarDyn dynamics;        /* 5792 */
};

/* The race car (10116 bytes of data). */
struct CRidgeCar : CCarBufferPSP {
    virtual ~CRidgeCar();
    int body[2] A16;
    int spec, input;
    char dims[80];
    char nitro[40];
    char follower[180];
    CarLimits limits;       /* 7996 */
    CarWheels wheels;       /* 8064 */
    int copied9568;
    float startDist, startSide;
    int startIndex, jumpPointCount, jumpPoint;
    int zoneCourse[4];      /* 9592: the zones that change the grip: course position, */
    int zoneSide[4];        /* 9608: lateral position */
    float zoneValue[4];     /* 9624: and the value */
    int steerPointCount;
    int steerStart[2];
    int steerEnd[2];
    int steerRatio[2];
    float steerScale;
    int headLightPointCount;
    int headLightStart[2];
    int headLightEnd[2];
    int lampDelay, driftType, grade, nitroFreq, nitroTrigger;
    float boostTime, boostFactor;
    int paceOn;
    float corneringLossRatio;
    CarVec bodyOffset;      /* 9728 */
    CarPair axleHeight;     /* 9744 */
    float wheelHeight[4];   /* 9752 */
    float wheelSpin, keptRpm;
    int keptGear;
    char setAtRaceSetup9792[48] A16;
    char setAtRaceSetup9840[48];
    float invMass, steerRate, groundDrop, gripFactor;
    int setByCall9904, wrongWayFrames, replayState, lastReplayState;
    float timeScaleBase, speedFactor, timeScale, timeScaleInv, stepTime, stepRate, stepTimeInv, rubberBandEase;
    CarVec frameVel;        /* 9952 */
    CarVec frameAccel;      /* 9968 */
    CarVec frameAngVel;     /* 9984 */
    CarVec frameAngAccel;   /* 10000 */
    float wheelbase, frontRadius;
    float rearRadius, frontTrack, rearTrack, boostLevel, nitroFactor;
    int nitroState;
    float boostCharge;
    int boostSlot;
    float boostHold, boostHoldStep, boostFallStep, boostFallScale;
    int clearedAtRaceSetup10072;
    float boostRiseStep, gripSpeedGain, boostFallGain;
    int nitroSupply;
    float slipRatio, brakeHeat, clearedAtRaceSetup10100, jumpScore, airTime, peakHitSpeed;
};

}

/* The player's car class, which copies the race car as its base (its own copy is made in
   CarJobCtrl.cpp); it is here only so the compiler emits the race car's copy constructor. */
struct CarCopyUser : Car::CRidgeCar {
    virtual ~CarCopyUser();
    int inputProxy;
};

void CarCopyUse(CarCopyUser *d, const CarCopyUser &s)
{
    new ((void *)d) CarCopyUser(s);
}

/* @implements 0x03cf94 us _ZN3Car9CRidgeCarC2ERKS0_
   WHAT IT DOES: Copies a race car: copies the base object (below), sets the race car's vtable
   pointer, then copies every race car member from +7680 to +10112. */

/* @implements 0x03d528 us _ZN3Car13CCarBufferPSPC2ERKS0_
   WHAT IT DOES: Copies the race car's base object: sets its vtable pointer and copies every
   member from +4 to +7668. */
