/* The car's drive step (retail 0x0fd6f8 to 0x0fe990, C++ with exceptions): the per frame
   update of one race car's physics. The car block holds the physics record at +5792 (its
   fields are read here by offset), the driving record at +7092, the tyre and drive sub-blocks
   at +7816 and +8064, and a pointer at +8048 to the car's spec. The steps run in order: the
   speed and the lateral offsets are integrated, the drive state is set, the wheel and ground
   forces are summed into the body, and the sub-blocks are updated from the drive bits. */

#define WR(p, o) (*(int *)((char *)(p) + (o)))
#define FR(p, o) (*(float *)((char *)(p) + (o)))
#define HR(p, o) (*(short *)((char *)(p) + (o)))

/* The drive bits at +7692 (read as bit fields by the step). */
struct DriveBits {
    signed steer : 8;       /* the stick, -127 to 127 */
    unsigned gas : 3;
    unsigned brake : 3;
    unsigned b14 : 1;
    unsigned b15 : 1;
    unsigned b16 : 1;
    unsigned rest : 15;
};

extern "C" {
float AngleDifference(float a, float b);
float CarAngleToRoadAhead(void *car, int k);
void CarWheelSpinStep(void *car);
void CarSteerStep(void *car, void *bits);
void CarBrakeStep(void *car, void *bits);
void CarGasStep(void *car, void *bits);
void CarEngineStep(void *sub, int a, float x, float y);
void CarEngineStepGear(void *sub, int a, int b, int c);
void CarEngineStepTurboPressure(void *sub, int v);
void CarGripDriveStep(void *car);
void CarSlideDriveStep(void *car, void *bits);
float CourseAreas8f_0e26dc(void *obj, float x);
void CourseAreas8f_0e2d10(void *obj, float *a, float *b, float *c, float x, float y);
void Vec3ScaleSelf(void *v, float len);
void Vec3SubInl(void *out, void *v, void *phys);
void Vec3TransformBankE100(void *out, void *m, void *v);
void Vec3TransformM100(void *out, void *m, void *v);
float Atan2Poly(float x, float z);
}

extern char g_mapManager[];

/* @implements 0x0fe1b8 us CarGasStep
   WHAT IT DOES: Sets the sub-block's ratio (+32) from the 3 bit drive field (gas / 7), then
   runs its two timers: when the field is non-zero the timer at +36 is raised toward the
   ratio, otherwise it is cleared or follows a rate; the level at +28 takes the timer and is
   squared at the end. */
extern "C" void CarGasStep(void *car, void *bp)
{
    DriveBits *bits = (DriveBits *)bp;
    char *s = (char *)car + 7816;
    float f = (float)bits->gas / 7.0f;
    FR(s, 32) = f;
    if (bits->gas != 0) {
        float t = FR(s, 36) + 0.0833333358f;
        FR(s, 36) = t;
        if (f < t)
            FR(s, 36) = f;
        FR(s, 28) = FR(s, 36);
        if (WR(s, 8) == 1)
            WR(s, 28) = 0;
    } else {
        if (WR(s, 8) == 2) {
            float t = FR(s, 28) + 0.0833333358f;
            FR(s, 28) = t;
            if (!(t < 1.0f))
                t = 1.0f;
            FR(s, 28) = t;
        } else {
            WR(s, 28) = 0;
            WR(s, 36) = 0;
        }
    }
    FR(s, 28) = FR(s, 28) * FR(s, 28);
}

/* @implements 0x0fddf8 us CarSetTurnCorrection
   WHAT IT DOES: Sets the car's per frame value at +916 from the result of the ground test
   (CarAngleToRoadAhead with k 2) run through the angle helper AngleDifference, scaled by 0.15 when the flag at
   +1020 is set, and zero otherwise. */
extern "C" void CarSetTurnCorrection(void *car)
{
    char *ph = (char *)car + 5792;
    float r = AngleDifference(CarAngleToRoadAhead(car, 2), FR(ph, 964));
    if (WR(ph, 1020) != 0)
        FR(ph, 916) = r * 0.15000000596f;
    else
        WR(ph, 916) = 0;
}

/* @implements 0x0fde50 us CarCalcSideShare
   WHAT IT DOES: Computes the car's steering-like value at +1088: the lateral term from the
   car's two gains and the input at +6040 over the speed at +8088, limited to a bound that is
   scaled from +1060 and the spec at +8048, with the sign of that term kept. */
extern "C" void CarCalcSideShare(void *car)
{
    char *ph = (char *)car + 5792;
    char *q = *(char **)((char *)car + 8048);
    float n = -FR(car, 6040) * FR(ph, 1060) * FR(car, 8084) / FR(car, 8088);
    float bnd = FR(ph, 1060) * 0.5f * 9.8000001907f * FR(q, 20);
    float a = n;
    if (n < 0.0f)
        a = -n;
    float c = a < bnd ? a : bnd;
    float s = c;
    if (n < 0.0f)
        s = -c;
    FR(ph, 1088) = s / bnd;
}

/* @implements 0x0fd6f8 us CarGripDriveStep
   WHAT IT DOES: Runs the car's per frame physics block: when the flag at +968 is set the
   speed term at +912 is advanced by the angle helper result (scaled by the spec's gain when
   the spec's value is above 1/60 s), the slip at +10092 is cleared, the term at +916 is
   scaled by 1/60 and 10, and the drive record's two flags (+4 and +36) are updated from the
   spec's threshold (27.78) and the flag at +470. */
extern "C" void CarGripDriveStep(void *car)
{
    char *ph = (char *)car + 5792;
    char *d = (char *)car + 7092;
    char *q = *(char **)((char *)car + 8048);
    if (HR(ph, 968) != 0) {
        float r = AngleDifference(FR(ph, 1108), FR(ph, 912));
        if (0.0166666675f < FR(q, 16))
            FR(ph, 912) = FR(ph, 912) + (r * 0.0166666675f) * FR(car, 9892);
        else
            FR(ph, 912) = FR(ph, 912) + r;
    }
    FR(car, 10092) = 0.0f;
    float turn = FR(ph, 916);
    turn = turn * 0.0166666675f;
    turn = turn * 10.0f;
    FR(ph, 916) = turn;
    if (WR(ph, 1140) != 0) {
        if (WR(d, 36) == 0) {
            if (27.7800007f < FR(ph, 1096))
                WR(d, 4) = 1;
        }
    } else {
        WR(d, 36) = 0;
    }
    if (HR(ph, 470) != 0)
        WR(d, 36) = 1;
}

extern "C" float sqrtf(float);

struct cds01_Vec4 {
    float x, y, z, w;
};

/* The car's physics record (+5792). */
struct cds01_Body {
    cds01_Vec4 pos;
    char p16[176];
    cds01_Vec4 worldVel;      /* 192 */
    char p208[16];
    cds01_Vec4 localVel;      /* 224: z is forward */
    char p240[228];
    short reversed;           /* 468: the car faces against the course */
    char p470[106];
    float toLocal[16];        /* 576 */
    char p640[128];
    float toWorld[16];        /* 768 */
    char p832[24];
    float spin;               /* 856 */
    char p860[52];
    float yawCorrection;      /* 912 */
    float turnCorrection;     /* 916 */
    char p920[44];
    float turnAngle;          /* 964 */
    short correcting;         /* 968 */
    char p970[50];
    int driveState;           /* 1020 */
    char p1024[64];
    float sideShare;          /* 1088: the side force as a share of its limit, -1 to 1 */
    char p1092[4];
    float speed;              /* 1096 */
    char p1100[8];
    float travelAngle;        /* 1108 */
    char p1112[24];
    float pushAngle;          /* 1136: between the car's nose and its travel */
    int turning;              /* 1140 */
    char p1144[156];
};

/* The slide's tuning. */
struct cds01_SlideTuning {
    char p0[8];
    float fullAngle;          /* 8: degrees */
    char p12[4];
    float turnRate;           /* 16 */
    float turnShare;          /* 20: the part of the turn that depends on the angle */
    float counterRate;        /* 24 */
    char p28[8];
    float pullBack;           /* 36 */
};

/* The slide state (+7092). */
struct cds01_Slide {
    int mode;
    int sliding;              /* 4: 0 gripping, 1 sliding */
    char p8[40];
    cds01_SlideTuning *tuning; /* 48 */
};

/* The engine's tuning. */
struct cds01_Engine {
    char p0[144];
    float topRevs;            /* 144 */
    char p148[28];
    float brakeG;             /* 176 */
};

/* The tyre and drive block (+7816). */
struct cds01_Drive {
    cds01_Engine *engine;
    char p4[12];
    int gear;                 /* 16 */
    char p20[4];
    float grip;               /* 24 */
    char p28[8];
    float pedal;              /* 36 */
    float revs;               /* 40 */
    char p44[36];
    float wheelSpeed;         /* 80 */
    char p84[16];
    float spinTime;           /* 100 */
    float spinLeft;           /* 104 */
    float slip;
    char p112[8];
    float brakeInput;         /* 120 */
    float brake;              /* 124 */
    float brakeForce;         /* 128 */
    char p132[48];
};

struct cds01_SteerTuning {
    char p0[16];
    float responseTime;       /* 16 */
};

/* The steering block (+7996): one value for each side. */
struct cds01_Steer {
    char p0[8];
    float leftGain;           /* 8 */
    float rightGain;          /* 12 */
    float leftLimit;          /* 16 */
    float rightLimit;         /* 20 */
    float straightAngle;      /* 24 */
    char p28[4];
    float leftStep;           /* 32 */
    float rightStep;          /* 36 */
    char p40[4];
    float used;               /* 44: the travel angle as a share of the limit */
    char p48[4];
    cds01_SteerTuning *tuning; /* 52 */
};

struct cds01_Car {
    char p0[1728];
    float brakeDiscGlow;
    float brakeDiscGlowLow;
    float brakeGlow;          /* 1736 */
    float braking;            /* 1740 */
    char p1744[60];
    int wheelSpin;            /* 1804: 0 none, 1 some, 2 full */
    char p1808[336];
    float courseDistance;     /* 2144 */
    float courseSide;         /* 2148 */
    char p2152[3640];
    cds01_Body body;          /* 5792 */
    cds01_Slide slide;        /* 7092 */
    char p7144[656];
    float boostGain;          /* 7800 */
    float boostFullSpeed;     /* 7804 */
    float boostLowSpeed;      /* 7808 */
    float boostLowShare;      /* 7812 */
    cds01_Drive drive;        /* 7816 */
    cds01_Steer steer;        /* 7996 */
    char p8052[1840];
    float steerRate;          /* 9892: 1 / the steer tuning's response time */
    char p9896[16];
    int replayState;          /* 9912 */
    int lastReplayState;      /* 9916 */
    char p9920[124];
    int boostState;           /* 10044 */
    float boostCharge;        /* 10048 */
    char p10052[28];
    float boostSpeedScale;    /* 10080 */
    char p10084[4];
    int boostFull;            /* 10088 */
    float slip;               /* 10092 */
    float brakeHeat;          /* 10096 */
};

/* The layout above, checked. */
#define CDS01_AT(m) ((unsigned)&((cds01_Car *)0)->m)
typedef char cds01_layout[CDS01_AT(brakeGlow) == 1736 && CDS01_AT(wheelSpin) == 1804 &&
    CDS01_AT(courseSide) == 2148 && CDS01_AT(body.worldVel) == 5792 + 192 &&
    CDS01_AT(body.localVel) == 5792 + 224 && CDS01_AT(body.reversed) == 5792 + 468 &&
    CDS01_AT(body.toLocal) == 5792 + 576 && CDS01_AT(body.toWorld) == 5792 + 768 &&
    CDS01_AT(body.spin) == 5792 + 856 && CDS01_AT(body.yawCorrection) == 5792 + 912 &&
    CDS01_AT(body.turnAngle) == 5792 + 964 && CDS01_AT(body.correcting) == 5792 + 968 &&
    CDS01_AT(body.driveState) == 5792 + 1020 && CDS01_AT(body.sideShare) == 5792 + 1088 &&
    CDS01_AT(body.speed) == 5792 + 1096 && CDS01_AT(body.travelAngle) == 5792 + 1108 &&
    CDS01_AT(body.turning) == 5792 + 1140 && CDS01_AT(slide) == 7092 &&
    CDS01_AT(slide.tuning) == 7092 + 48 && CDS01_AT(boostGain) == 7800 && CDS01_AT(drive) == 7816 &&
    CDS01_AT(drive.gear) == 7816 + 16 && CDS01_AT(drive.grip) == 7816 + 24 &&
    CDS01_AT(drive.revs) == 7816 + 40 && CDS01_AT(drive.wheelSpeed) == 7816 + 80 &&
    CDS01_AT(drive.slip) == 7816 + 108 && CDS01_AT(drive.brakeForce) == 7816 + 128 &&
    CDS01_AT(steer) == 7996 && CDS01_AT(steer.straightAngle) == 7996 + 24 &&
    CDS01_AT(steer.rightStep) == 7996 + 36 && CDS01_AT(steer.used) == 7996 + 44 &&
    CDS01_AT(steer.tuning) == 7996 + 52 && CDS01_AT(steerRate) == 9892 &&
    CDS01_AT(lastReplayState) == 9916 && CDS01_AT(boostCharge) == 10048 &&
    CDS01_AT(boostSpeedScale) == 10080 && CDS01_AT(brakeHeat) == 10096 &&
    (unsigned)&((cds01_SlideTuning *)0)->counterRate == 24 && (unsigned)&((cds01_SlideTuning *)0)->pullBack == 36 &&
    (unsigned)&((cds01_Engine *)0)->brakeG == 176 ? 1 : -1];

/* The length of a vector. */
static inline float cds01_Length(const cds01_Vec4 &v)
{
    return sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
}

/* @draft 0x0fd80c us CarSlideDriveStep
   WHAT IT DOES: The drive step of a sliding car: turns the yaw correction toward the travel
   angle, sets the turn correction and the grip, ends the slide when the car is slow, straight
   or not steered, and works out the slip and the boost it earns.
   HOW: the yaw correction moves by the travel angle, at a rate that depends on whether the
   push and travel angles have opposite signs, is pulled back while the car is nearly straight
   and is kept within 3 degrees. The turn correction is the angle to the road 2 units ahead,
   scaled by the blend of the tuning's turn share with the push angle's part of 90 degrees (or
   with the side force's share). The pull back and the turn are one variable, the yaw correction
   is read from the car each time, and the speed is read again into its variable for the boost.
   The slip is the push angle over the tuning's full angle, faded in between 50 and 100 km/h.
   The boost charge rises with the speed, up to 300.
   WAITS: no
   entry: the car and its drive bits; exit: nothing
   Remaining difference (40 of 379 words, registers only; instructions, their order and the
   constants are retail's): in the first arm of the turn's share retail has the limited push and
   1 / 60 in f0, the push and 1.5708 in f1, the turn's share in f2; here push and 1.5708 are in f0,
   the others in f1 and f3. The limit, the zero and the turn follow from that.
   Cause: the arm's last block is served in order of uses over life. 0.2 lives one instruction and
   takes f0 ahead of the product that starts with 1 / 60, which is one instruction too long to go
   first. A model of that pass, checked against our own registers, never gives retail's while all
   values are local to the block. It does once the turn's share, alone or with 1.5708, is a value of
   the whole function: a block boundary after the division that is gone after the allocation.
   A source that does this: the first arm written out for each sign of the push (push < 0: push = -push,
   then the limit, the share, the turn and the grip; else the same without the sign change), with the
   variables declared ahead of both. The copies merge after the allocation, at retail's size, and what
   is named in both is a value of the whole function: with nothing or the turn's share and rate named
   40 words, with 1.5708 named as well 39 (the limited push in f0 and 1.5708 in f1 as in retail, but
   the push in f0 and the limit in f1, so one branch tests the other way). Still open: which values
   are named, and an order in which the product from 1 / 60 lives one instruction less.
   The turn's share is not one variable of both arms: retail has it in f2 in the first and in f1 in the
   other (set in each arm: 46 words with a two step limit, else 4 to 8 bytes longer; read above them:
   4 bytes shorter). The quarter turn in a local: 8 to 16 bytes longer.
   Tried: the angles and the turn's share as objects of a one float class, passed to and returned from
   inline helpers for the size, the limit, the blend and the turn (40, the same words); the turn's share and
   the grip's steps in one variable (44, 45); one variable for the share and the blend (40 words; grip
   stored first 47); the turn's share
   and the grip in one variable, 1.5708 in the push's (41, 42); one variable for the limits, here or
   in the whole function (41 to 57); the product in the limit's variable (4 bytes longer); a ratio
   helper with a test for a zero divisor, a division in each arm of the limit, the whole tail in both
   arms (all longer). The tail after the division written alike in both arms of a second test on the
   drive state gives a boundary there that flow2 removes, at retail's size, but 63 words differ, with
   the turn's share read ahead of the test or not; with only the grip in both arms 52. So a boundary
   alone is not enough. The tail written out for each arm of the limit is 72 bytes longer, for each sign
   of the turn 4 bytes longer. The turn's share in the variable of the later push, speed or yaw
   correction gets its f2, but 40 other words differ; in the low boost share's 49. No record can be behind it: retail's frame holds saved registers only.
   The allocation model gives retail's registers in that block exactly when the quarter turn, the turn's share
   and the turn's rate are function-wide and 1 - share is worked out before 1 / 60 is loaded in the first
   schedule. The arm written out for each sign, tried with that in mind: twelve statement orders (38 to 40
   words; the order alone changes nothing) and every sensible set of named values (38 to 45). Best, 38: those
   three and the turn's step for the frame named, the blend after them.
   Nearest probe, 33 words, not kept because its test means nothing: after the limit (written in two steps)
   1.5708, the turn's share, the turn's rate and 1 are read into locals, then the rest of the arm stands alike
   in both arms of a test on the turn's sign, with share * turnShare worked out ahead of 1 - turnShare and
   the share and the blend in one variable. flow2 removes that test without a word. The limit, 1.5708, the
   share, 1 - share, the product from 1 / 60, 0.5 and 0.2 then have retail's registers. In the arm only
   share * turnShare is wrong at the root (f1, retail f4): retail has it alive at the same time as 0.2. The
   rate, the blend and the turn (f5, f6, f7) sit one too low because of it. The push and the zero before
   the limit are wrong too: the turn's sign test keeps the zero alive too long.
   Why the order turns: 1 - share is worked out before the turn's product once the turn's share dies there,
   so the other product with it has to come first in the source.
   Uses that combine removes do not explain it: in the model, more weight for the product from 1 / 60, 1.5708
   or the share gives retail's registers only with a function-wide share, never with all values local. A
   second boundary between the grip and the turn: 46 words or more. */
extern "C" void CarSlideDriveStep(void *cp, void *bits)
{
    cds01_Car *car = (cds01_Car *)cp;
    cds01_Body *body = &car->body;
    cds01_Slide *slide = &car->slide;
    cds01_Drive *drive = &car->drive;
    cds01_Steer *steer = &car->steer;
    cds01_SteerTuning *response = steer->tuning;
    cds01_SlideTuning *tuning = slide->tuning;

    if (body->correcting != 0) {
        if (body->pushAngle < 0.0f ? 0.0f < body->travelAngle : body->travelAngle < 0.0f) {
            if (0.0166666675f < response->responseTime)
                body->yawCorrection = body->yawCorrection + body->travelAngle * 0.0166666675f * car->steerRate * 0.1f;
            else
                body->yawCorrection = body->yawCorrection + body->travelAngle * 0.1f;
        } else {
            body->yawCorrection =
                body->yawCorrection + body->travelAngle * tuning->counterRate * 0.0166666675f * car->steerRate;
        }
    }

    float turn;
    if (body->driveState > 1) {
        turn = body->yawCorrection * 0.0166666675f * tuning->pullBack;
        turn = turn * drive->pedal;
        float push = body->pushAngle;
        if (body->pushAngle < 0.0f)
            push = -body->pushAngle;
        if (push < 0.785398185f) {
            if (body->yawCorrection < 0.0f) {
                if (0.0f < body->pushAngle)
                    body->yawCorrection = body->yawCorrection + turn;
            } else if (body->pushAngle < 0.0f) {
                body->yawCorrection = body->yawCorrection + turn;
            }
        }
    }
    body->yawCorrection = body->yawCorrection < 0.0523598827f ? body->yawCorrection : 0.0523598827f;
    body->yawCorrection = -0.0523598827f < body->yawCorrection ? body->yawCorrection : -0.0523598827f;

    turn = AngleDifference(CarAngleToRoadAhead(car, 2), body->turnAngle);
    if (body->driveState != 0) {
        float share, blend;
        if (0.0f < tuning->pullBack) {
            float push = body->pushAngle;
            if (push < 0.0f)
                push = -push;
            float bent = push < 0.785398185f ? push : 0.785398185f;
            share = bent / 1.57079637f;
            blend = (1.0f - tuning->turnShare) + share * tuning->turnShare;
            body->turnCorrection = turn * 0.0166666675f * tuning->turnRate * blend;
            drive->grip = (0.5f - share) + 0.2f;
        } else {
            share = body->sideShare + 1.0f;
            share = share * 0.5f;
            blend = (1.0f - tuning->turnShare) + share * tuning->turnShare;
            body->turnCorrection = turn * 0.0166666675f * tuning->turnRate * blend;
            drive->grip = 1.0f;
        }
    } else {
        WR(&body->turnCorrection, 0) = 0;
    }

    if (body->turning == 0) {
        float bend = body->yawCorrection;
        if (bend < 0.0f)
            bend = -bend;
        if (bend < steer->straightAngle * 0.1f) {
            if (1.38889003f < body->speed) {
                slide->sliding = 0;
                drive->grip = 1.0f;
            }
        }
        float stick = (float)*(signed char *)bits;
        if (stick < 0.0f)
            stick = -stick;
        if (stick <= 100.0f) {
            float push = body->pushAngle;
            if (push < 0.0f)
                push = -push;
            if (push < steer->straightAngle) {
                slide->sliding = 0;
                drive->grip = 1.0f;
            }
        }
        if (body->speed < 27.7800007f) {
            slide->sliding = 0;
            drive->grip = 1.0f;
        }
    }
    if (body->speed < 2.77778006f) {
        slide->sliding = 0;
        drive->grip = 1.0f;
    }

    float over = body->pushAngle;
    if (over < 0.0f)
        over = -over;
    if (1.57079637f <= over)
        over = 3.14159274f - over;
    float full = tuning->fullAngle * 3.14159274f / 180.0f;
    over = over - full;
    car->slip = over / full + 0.4f;
    float fade;
    float speed = body->speed;
    if (27.7777996f < speed)
        fade = 1.0f;
    else if (speed < 13.8888998f)
        fade = 0.0f;
    else
        fade = speed * 0.8f * 0.0359999985f + 0.2f;
    car->slip = car->slip * fade;
    car->slip = 0.0f < car->slip ? car->slip : 0.0f;
    car->slip = car->slip < 1.0f ? car->slip : 1.0f;

    int state = car->boostState;
    if (state == 0 || state == 3) {
        float share;
        speed = body->speed;
        if (speed < car->boostLowSpeed) {
            share = car->boostLowShare;
        } else if (car->boostFullSpeed < speed) {
            share = 1.0f;
        } else {
            share = speed - car->boostLowSpeed;
            if (!(0.0f < share))
                share = 0.0f;
            float low = car->boostLowShare;
            float room = 1.0f - low;
            share = share * car->boostSpeedScale;
            share = low + room * share;
        }
        car->boostCharge = car->boostCharge + car->boostGain * share;
        car->boostCharge = car->boostCharge < 300.0f ? car->boostCharge : 300.0f;
    }
}

/* @implements 0x0fe8a4 us CarDriveStep
   WHAT IT DOES: The car's drive step: clears the drive bits when the timer at +9912 is
   negative, runs the sub-step CarWheelSpinStep, updates the tyre sub-block with the bits, runs the
   two drive helpers and the level helper, adds the level to the car's accumulator at +6648
   when the flag at +972 is set, then runs the two force steps CarCalcSideShare and CarSteerStep. */
extern "C" void CarDriveStep(void *car)
{
    char *ph = (char *)car + 5792;
    char *s = (char *)car + 7816;
    DriveBits *bits = (DriveBits *)((char *)car + 7692);
    if (WR(car, 9912) < 0)
        WR(car, 7692) = 0;
    CarWheelSpinStep(car);
    CarEngineStep(s, WR(ph, 972), FR(ph, 1136), FR(ph, 1096));
    CarEngineStepGear(s, bits->b14, bits->b15, WR(ph, 1020));
    CarGasStep(car, bits);
    CarBrakeStep(car, bits);
    CarEngineStepTurboPressure(s, bits->gas);
    if (WR(ph, 972) != 0)
        FR(car, 6648) = FR(car, 6648) + FR(s, 76);
    CarCalcSideShare(car);
    CarSteerStep(car, bits);
}

/* @implements 0x0fdee0 us CarSteerStep
   WHAT IT DOES: Steers the car: moves the travel angle by the stick, then runs the drive step
   of a gripping or a sliding car.
   HOW: the stick's size over 127 scales the limit of each side. The travel angle takes one step
   to the stick's side and stops at that side's limit (each side clamps the stored angle on its
   own), or falls to a fifth when the stick is centred. The share of the left limit in use is
   kept, up to 1. The boost charge is held at 300 while the boost is full.
   WAITS: no
   entry: the car and its drive bits; exit: nothing */
extern "C" void CarSteerStep(void *cp, void *bp)
{
    cds01_Car *car = (cds01_Car *)cp;
    DriveBits *bits = (DriveBits *)bp;
    cds01_Body *body = &car->body;
    cds01_Slide *slide = &car->slide;
    cds01_Steer *steer = &car->steer;

    float stick = (float)bits->steer;
    if (stick < 0.0f)
        stick = -stick;
    steer->leftLimit = steer->leftGain * stick / 127.0f;
    steer->rightLimit = steer->rightGain * stick / 127.0f;

    if (bits->steer != 0) {
        if (bits->steer < 0) {
            body->travelAngle = body->travelAngle + steer->leftStep;
            body->travelAngle = body->travelAngle < steer->leftLimit ? body->travelAngle : steer->leftLimit;
        } else {
            body->travelAngle = body->travelAngle + steer->rightStep;
            body->travelAngle = steer->rightLimit < body->travelAngle ? body->travelAngle : steer->rightLimit;
        }
    } else {
        body->travelAngle = body->travelAngle * 0.200000018f;
    }

    if (steer->leftLimit != 0.0f) {
        steer->used = body->travelAngle / steer->leftLimit;
        steer->used = steer->used < 0.0f ? -steer->used : steer->used;
        steer->used = steer->used < 1.0f ? steer->used : 1.0f;
    } else {
        steer->used = 0.0f;
    }

    switch (slide->sliding) {
    case 0:
        CarGripDriveStep(car);
        break;
    case 1:
        CarSlideDriveStep(car, bits);
        break;
    }
    if (car->boostFull == 1)
        car->boostCharge = 300.0f;
}

/* @implements 0x0fe064 us CarAngleToRoadAhead
   WHAT IT DOES: Returns a float: the car's value from the input k (negated when the halfword
   at +468 is set), offset by the float at +2144, passed through the helper CourseAreas8f_0e26dc into the
   global block at g_mapManager; the three outputs of CourseAreas8f_0e2d10 (y and z negated) form a vector
   that is normalised by Vec3ScaleSelf, transformed by Vec3SubInl and Vec3TransformM100 against the matrix at
   +576, and its x and z components are passed to Atan2Poly.
   HOW: the distance ahead and the wrapped distance are one variable, so the sum stands in the
   result's register and is copied to the argument. Stack slots: v at 0, w at 16, tmp at
   32 (used again for the final copy), o at 48. */
struct Vec4Out {
    float x, y, z, w;
};

extern "C" float CarAngleToRoadAhead(void *car, int k)
{
    char *ph = (char *)car + 5792;
    char *base = (char *)&g_mapManager;
    char *g = base + 12240;
    short h = HR(ph, 468);
    float r = FR(car, 2144) + (float)(h != 0 ? -k : k);
    r = CourseAreas8f_0e26dc(g, r);
    Vec4Out v, w, tmp, o;
    Vec4Out *po = &o;
    CourseAreas8f_0e2d10(g, &v.x, &v.y, &v.z, FR(car, 2148), r);
    v.y = -v.y;
    v.z = -v.z;
    v.w = 1.0f;
    Vec3ScaleSelf(&v, 0.001f);
    w = v;
    Vec3SubInl(po, &w, ph);
    tmp = *po;
    Vec3TransformM100(po, ph + 576, &tmp);
    tmp = *po;
    float x = tmp.x;
    float z = tmp.z;
    return Atan2Poly(z, x);
}

/* @implements 0x0fe674 us CarWheelSpinStep
   WHAT IT DOES: The car's wheel spin at the start: when the drive is let go (the last replay
   state 2, the state 0) with high revs, the wheels spin and the grip is lost for a while; the
   grip then comes back over that time.
   HOW: revs within 1000 of the top give the spin its length, 3 ms for each rev. In gear 0, revs
   within 2000 of the top also launch the car: at a half to all of 0.32 of the wheel speed, with
   the spin shortened by the same share. One variable holds the three limits in turn: the 1000 of
   the spin, the 2000 of the launch and the 1 of the launch's share.
   WAITS: no
   entry: the car; exit: nothing */
extern "C" void CarWheelSpinStep(void *cp)
{
    cds01_Car *car = (cds01_Car *)cp;
    cds01_Body *body = &car->body;
    cds01_Drive *drive = &car->drive;

    if (car->lastReplayState == 2 && car->replayState == 0) {
        cds01_Engine *engine = drive->engine;
        float revs = drive->revs;
        float limit = 1000.0f;
        float mark = engine->topRevs - limit;
        if (mark < revs) {
            float over = revs - mark;
            if (!(over < limit))
                over = limit;
            float time = over * 0.0010000000475f;
            time = time * 3.0f;
            drive->spinTime = time;
            drive->spinLeft = time;
        }

        float share = 0.0f;
        limit = 2000.0f;
        float launch = revs - (drive->engine->topRevs - limit);
        if (drive->gear == 0) {
            if (0.0f <= launch && launch <= limit) {
                share = launch / 1000.0f;
                limit = 1.0f;
                if (share < limit)
                    limit = share;
                share = limit * 0.5f + 0.5f;
                body->localVel.z = body->speed = drive->wheelSpeed * 0.3199999928f * share;
                cds01_Vec4 world;
                Vec3TransformBankE100(&world, body->toWorld, &body->localVel);
                body->worldVel = world;
                drive->spinLeft = drive->spinLeft * (1.0f - share);
            }
        }
        if (share <= 0.0f)
            car->wheelSpin = 0;
        else
            car->wheelSpin = 1.0f <= share ? 2 : 1;
    }

    if (0.0f < drive->spinLeft) {
        float left = drive->spinLeft;
        float part = left / drive->spinTime;
        float next = left - 0.0166666675f;
        drive->spinLeft = next;
        drive->grip = 1.0f - part;
        if (next < 0.0f) {
            drive->spinLeft = 0.0f;
            drive->grip = 1.0f;
        }
        if (0.0f < drive->slip) {
            drive->spinLeft = 0.0f;
            drive->grip = 1.0f;
        }
    }
}

/* @implements 0x0fe2a8 us CarBrakeStep
   WHAT IT DOES: The car's brake step: follows the brake input, slows the car, and heats and
   lights the brakes.
   HOW: the input's seven steps give the target, which the brake reaches by a twelfth a frame;
   a released brake is off at once. The force is the engine's brake G times the brake, against
   the car's direction and faded out below 1 m/s. The heat rises with the brake and the speed
   (as a share from 1.67 m/s up), and falls by terms of its own share above 20 and of the
   speed's share and its square; the variable of the heat's share then holds the loss and the glow's raw level. The glow values follow the heat above 50, and the brake light
   fades in while the brake is on and out when it is off.
   WAITS: no
   entry: the car and its drive bits; exit: nothing */
extern "C" void CarBrakeStep(void *cp, void *bp)
{
    cds01_Car *car = (cds01_Car *)cp;
    DriveBits *bits = (DriveBits *)bp;
    cds01_Body *body = &car->body;
    cds01_Drive *drive = &car->drive;
    cds01_Engine *engine = drive->engine;

    float input = (float)bits->brake / 7.0f;
    drive->brakeInput = input;
    float pressed;
    if (bits->brake != 0) {
        float next = drive->brake + 0.0833333358f;
        drive->brake = next;
        float brake = next < input ? next : input;
        drive->brake = brake;
        pressed = brake / drive->brakeInput;
    } else {
        WR(&drive->brake, 0) = 0;
        pressed = drive->brake;
    }

    float level;
    if (body->driveState != 0) {
        level = body->speed;
        if (level < 0.0f)
            level = -level;
        float low = level < 1.0f ? level : 1.0f;
        float fade = 0.0f < low ? low : 0.0f;
        float force = engine->brakeG * 9.8000001907f * fade * drive->brake;
        drive->brakeForce = force;
        if (0.0f < body->localVel.z)
            drive->brakeForce = -force;
        body->spin = body->spin + drive->brakeForce;
    }

    float rush = cds01_Length(body->localVel);
    if (rush < 2.77778006f) {
        rush = 0.0f;
    } else {
        rush = rush - 1.66666794f;
        if (55.5555992f < rush)
            rush = 1.0f;
        else
            rush = rush * 0.0240000002f;
    }
    float rush2 = rush * rush;
    if (0.0f < pressed)
        car->brakeHeat = car->brakeHeat + pressed * 5.0f * rush;

    float hot = car->brakeHeat;
    float heat = hot;
    if (hot < 20.0f) {
        hot = 0.0f;
    } else {
        hot = hot - 20.0f;
        if (80.0f < hot)
            hot = 1.0f;
        else
            hot = hot * 0.0125000002f;
    }
    hot = hot * 2.0f + hot * rush + hot * 1.5f * rush2;
    if (30.0f < heat)
        hot = hot + 0.2f;
    car->brakeHeat = heat - hot;

    hot = (car->brakeHeat - 50.0f) * 0.02f;
    level = hot < 0.0f ? 0.0f : hot;
    float glow = 1.0f < level ? 1.0f : level;
    car->brakeDiscGlow = glow * 0.8999999762f;
    car->brakeDiscGlowLow = glow * 0.3499999940f;

    if (drive->brake == 0.0f) {
        car->braking = 0.0f;
        car->brakeGlow = car->brakeGlow - (car->brakeGlow * 0.1299999952f + 0.0599999987f);
        car->brakeGlow = 0.0f < car->brakeGlow ? car->brakeGlow : 0.0f;
    } else {
        car->braking = 1.0f;
        car->brakeGlow = car->brakeGlow + 0.2099999934f;
        car->brakeGlow = car->brakeGlow < 1.0f ? car->brakeGlow : 1.0f;
    }
}
