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
    int m84[107];
    CarVec wheelNormal[4];
    CarVec probe;
    float saved[6];
    bool savedCheckHeight;
    CarCourse();
};

/* The hit state (264 bytes). */
struct CarHit {
    int m0[66];
    CarHit();
};

/* The car model (2729 bytes). */
struct CarModel {
    int m0[682];
    bool m2728;
    CarModel();
} __attribute__((aligned(16)));

/* The physics record (1880 bytes). */
struct CarDyn {
    CarVec pos;
    CarEuler rot;
    float m32[230];
    CarVec m960;
    int m976[226];
    CarDyn();
};

/* The state at +7996 (56 bytes). */
struct CarLimits {
    float m0[14];
    CarLimits();
};

/* One wheel (368 bytes) and the wheel block (1500 bytes). Its whole numbers are long, as the axis
   order of the angles is: the car's int arrays at +9592 and +9608 are read before the block's
   last words are stored. */
struct CarWheel {
    CarVec pos;
    CarVec mount;
    float m32[20];
    CarVec load;
    long contact;
    long surface;
    float radius;
    long m140[5];
    CarEuler tilt;
    float m176[48];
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
    int m4[4];
    int m20;
    int m24[4];
    unsigned char m40;
    float m44;
    unsigned char m48;
    float m52;
    unsigned char m56, m57;
    short m58[2];
    short m62[4];
    float m72;
    int active;             /* 76 */
    int carType;
    int m84;
    CarRandom randomValue;
    CarName name;           /* 92 */
    int linkId;
    CarColours colours;     /* 104 */
    char playerName[14];    /* 110 */
    int m124, m128;
    CarVec pos;             /* 144 */
    CarVec vel;             /* 160 */
    CarVec accel;           /* 176 */
    float speed;            /* 192 */
    CarQuat rot;            /* 208 */
    CarVec angAccel;        /* 224 */
    CarVec angVel;          /* 240 */
    CarVec m256[4];
    CarVec m320[4];
    CarEuler m384[4];
    CarVec m448[4];
    CarEuler m512[4];
    char m576[576];
    CarMtx m1152[9];
    int m1728[2];
    float m1736, m1740, m1744, m1748;
    int m1752;
    float m1756, m1760;
    CarTriple m1764;
    int m1776[4];           /* read as the wheels' slip ratios (float) in RidgeCarBase.cpp, but its
                               copy does not hold back the float at +1792 */
    float m1792;
    int m1796, m1800, m1804;
    float m1808, m1812;
    int m1816;
    float m1820, m1824;
    int m1828;
    float m1832;
    CarTriple boostGauge;   /* 1836 */
    CarVec m1856;
    CarVec m1872;
    int m1888, m1892;
    CarAngle m1896;
    float m1900;
    CarVec m1904;
    CarVec m1920;
    CarVec m1936;
    int m1952, m1956;
    CarAngle hitTurn;       /* 1960 */
    float hitStrength;
    int m1968, m1972, m1976;
    CarAngle m1980;
    float m1984;
    CarVec m2000[4];
    float wheelSlip[4];     /* 2064 */
    float wheelTravel[4];   /* 2080 */
    float m2096, m2100;
    int m2104, m2108, m2112;
    float m2116;
    int m2120, m2124;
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
    int m7680[2] A16;
    int m7688, m7692;
    char m7696[80];
    char m7776[40];
    char m7816[180];
    CarLimits limits;       /* 7996 */
    CarWheels wheels;       /* 8064 */
    int m9568;
    float m9572, m9576;
    int m9580, m9584, m9588;
    int zoneCourse[4];      /* 9592: the zones that change the grip: course position, */
    int zoneSide[4];        /* 9608: lateral position */
    float zoneValue[4];     /* 9624: and the value */
    int m9640;
    int m9644[2];
    int m9652[2];
    int m9660[2];
    float m9668;
    int m9672;
    int m9676[2];
    int m9684[2];
    int m9692, m9696, m9700, m9704, m9708;
    float m9712, m9716;
    int m9720;
    float m9724;
    CarVec bodyOffset;      /* 9728 */
    CarPair axleHeight;     /* 9744 */
    float wheelHeight[4];   /* 9752 */
    float m9768, m9772;
    int m9776;
    char m9792[48] A16;
    char m9840[48];
    float m9888, m9892, m9896, m9900;
    int m9904, m9908, m9912, m9916;
    float m9920, m9924, m9928, m9932, m9936, m9940, m9944, m9948;
    CarVec frameVel;        /* 9952 */
    CarVec frameAccel;      /* 9968 */
    CarVec frameAngVel;     /* 9984 */
    CarVec frameAngAccel;   /* 10000 */
    float m10016, m10020;
    float m10024, m10028, m10032, m10036, m10040;
    int m10044;
    float m10048;
    int m10052;
    float m10056, m10060, m10064, m10068;
    int m10072;
    float m10076, m10080, m10084;
    int m10088;
    float m10092, m10096, m10100, m10104, m10108, m10112;
};

}

/* The player's car class, which copies the race car as its base (its own copy is made in
   CarJobCtrl.cpp); it is here only so the compiler emits the race car's copy constructor. */
struct CarCopyUser : Car::CRidgeCar {
    virtual ~CarCopyUser();
    int m10116;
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
