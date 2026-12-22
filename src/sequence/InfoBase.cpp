/* The race information object file (retail 0x038780 to 0x038bd0, "CInfoBase::CreateInfo").
   It owns the one race information record shared by the sequences: creating it (with its
   large work block), clearing it between races, and taking it down. Also here: the race
   result record's clear, the information base class and the copy of the player car's state
   into the record. */

extern "C" {
void Printf(void *log, int level, const char *fmt, ...);
}
extern char g_logBuffer[];

/* Two words of which only the first is set when made (the other keeps whatever was there).
   The two record fields of this shape have distinct types: retail resets them through two
   separate stack temporaries. */
struct InfoPair {
    int a;
    int b;
    InfoPair() : a(0) {}
};
struct InfoPair2 {
    int a;
    int b;
    InfoPair2() : a(0) {}
};

/* The player car as the record reads it. */
struct InfoCar {
    char m0[192];
    float speed;
    char m196[1612];
    float clearedOnReset1808;
    float clearedOnReset1812;
    int meterGear;
    float meterRpm;
    int m1824;
    int wrongWay;
    float boostPressure;
    float boostGauge0;
    float boostGauge1;
    float boostGauge2;
    char m1848[296];
    float courseDistance;
    float courseSide;
};

/* The player car's state as recorded. */
struct InfoCarState {
    int m0[11];
    float speed;
    float courseDistance;
    float courseSide;
    float rpm;
    int m60[2];
    int gear;
    float copyOf1808;
    float copyOf1812;
    float boostPressure;
    float boostGauge0;
    float boostGauge1;
    float boostGauge2;
    int wrongWay;
    InfoCar *car;
};

/* The race information record (224 bytes). */
struct RaceInfo {
    InfoPair seq;
    InfoPair2 course;
    float sequenceNumber;
    int replay;
    int recordTime;
    int recordLapTime;
    int timeLeft;
    int laps;
    int m40;
    float coursePos;
    int clock;
    int clockBase;
    int phase;
    int cars;
    int m64[8];
    InfoCarState carState;
    int *lapBlock;
    int sortedCars;
    int allCars;
    int standing;
    int carCount;
    int cameraShot;
};

/* The race result record (240 bytes). Its base has a constructor that does nothing, so the
   compiler supplies the record's own, which the startup code calls. */
struct RaceResultInit {
    RaceResultInit() {}
};
struct RaceResult : RaceResultInit {
    int m[60];
};

extern RaceInfo *g_raceInfoOwner;
extern RaceInfo *g_raceInfo;
extern int g_lapOffset;

namespace RacePSP {
class CInfoBase {
public:
    CInfoBase();
    virtual ~CInfoBase();
    virtual int Step();
    virtual void Update();
    virtual void Finish();
    void ClearLapOffset();
    virtual void StepInputProxy();
    int RandomTime();
    static void CreateInfo();
    static void DeleteInfo();
    static void ClearInfo();
    static void ClearLapBlock();
    static void ClearResult();
    static void CopyCarState();
    static void ResetInfo();

    int m4[4];
    unsigned int seed;
};
}

using namespace RacePSP;

/* @implements 0x038780 us _ZN7RacePSP9CInfoBase10CreateInfoEv
   WHAT IT DOES: Creates the race information record and its work block, both cleared. If one
   already exists it is taken down first and a warning is logged.
   HOW: allocates the 224 byte record and the 18044 byte lap block with operator new, stores the record in both pointers, clears both
   WAITS: no
   entry: none (reads the record pointer); exit: sets the record pointers and the lap block pointer */
void RacePSP::CInfoBase::CreateInfo()
{
    if (g_raceInfoOwner == 0) {
        g_raceInfo = g_raceInfoOwner = (RaceInfo *)operator new(224);
    } else {
        CInfoBase::DeleteInfo();
        g_raceInfo = g_raceInfoOwner = (RaceInfo *)operator new(224);
        Printf(g_logBuffer, 16, "Warning(%s): %s\n", "CInfoBase::CreateInfo", "already create,now re-create");
    }
    CInfoBase::ClearInfo();
    g_raceInfoOwner->lapBlock = (int *)operator new(18044);
    CInfoBase::ClearLapBlock();
}

/* @implements 0x038828 us _ZN7RacePSP9CInfoBase10DeleteInfoEv
   WHAT IT DOES: Takes down the race information record and its work block; logs a warning
   when there is none.
   HOW: frees the lap block then the record and nulls both pointers
   WAITS: no
   entry: none; exit: record pointers cleared */
void RacePSP::CInfoBase::DeleteInfo()
{
    if (g_raceInfoOwner == 0) {
        Printf(g_logBuffer, 16, "Warning(%s): %s\n", "CInfoBase::DeleteInfo", "no exist");
        return;
    }
    if (g_raceInfoOwner->lapBlock)
        operator delete(g_raceInfoOwner->lapBlock);
    operator delete(g_raceInfoOwner);
    g_raceInfoOwner = 0;
    g_raceInfo = 0;
}

/* @implements 0x0388b4 us _ZN7RacePSP9CInfoBase9ClearInfoEv
   WHAT IT DOES: Clears the whole race information record.
   HOW: stores 56 zero words over the record
   WAITS: no
   entry: none; exit: record zeroed */
void RacePSP::CInfoBase::ClearInfo()
{
    int *p = (int *)g_raceInfoOwner;
    int i;

    for (i = 0; i < 56; i++)
        *p++ = 0;
}

/* @implements 0x0388d8 us _ZN7RacePSP9CInfoBase13ClearLapBlockEv
   WHAT IT DOES: Clears the record's work block.
   HOW: stores 4511 zero words over the lap block
   WAITS: no
   entry: none; exit: lap block zeroed */
void RacePSP::CInfoBase::ClearLapBlock()
{
    int *p = g_raceInfoOwner->lapBlock;
    int i;

    for (i = 0; i < 4511; i++)
        *p++ = 0;
}

/* @implements 0x038900 us _ZN7RacePSP9CInfoBase9ResetInfoEv
   WHAT IT DOES: Resets the race information record for a new race: the counters and flags,
   the player car's recorded state and the work block. */
void RacePSP::CInfoBase::ResetInfo()
{
    int i;

    if (g_raceInfoOwner == 0)
        return;
    g_raceInfoOwner->seq = InfoPair();
    g_raceInfoOwner->course = InfoPair2();
    g_raceInfoOwner->sequenceNumber = 0.0f;
    g_raceInfoOwner->replay = 0;
    g_raceInfoOwner->recordTime = 0;
    g_raceInfoOwner->recordLapTime = 0;
    g_raceInfoOwner->timeLeft = 0;
    g_raceInfoOwner->laps = 0;
    g_raceInfoOwner->coursePos = 0.0f;
    g_raceInfoOwner->clock = 0;
    g_raceInfoOwner->clockBase = 0;
    g_raceInfoOwner->phase = 0;
    g_raceInfoOwner->cars = 0;
    {
        int *q = (int *)&g_raceInfoOwner->carState;
        for (i = 0; i < 26; i++)
            *q++ = 0;
    }
    if (g_raceInfoOwner->lapBlock)
        CInfoBase::ClearLapBlock();
    g_raceInfoOwner->sortedCars = 0;
    g_raceInfoOwner->allCars = 0;
    g_raceInfoOwner->standing = 0;
    g_raceInfoOwner->carCount = 0;
    g_raceInfoOwner->cameraShot = 0;
}

RaceResult g_raceResult;

/* @implements 0x0389c0 us _ZN7RacePSP9CInfoBase11ClearResultEv
   WHAT IT DOES: Clears the race result record.
   HOW: stores 60 zero words over the race result
   WAITS: no
   entry: none; exit: g_raceResult zeroed */
void RacePSP::CInfoBase::ClearResult()
{
    int *p = g_raceResult.m;
    int i;

    for (i = 0; i < 60; i++)
        *p++ = 0;
}

/* @implements 0x0389e4 us _ZN7RacePSP9CInfoBaseC2Ev
   WHAT IT DOES: Makes the information base: no random seed yet. */
RacePSP::CInfoBase::CInfoBase()
{
    seed = 0;
}

/* @implements 0x0389f8 us _ZN7RacePSP9CInfoBaseC1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x038a0c us _ZN7RacePSP9CInfoBaseD2Ev
   WHAT IT DOES: Takes down the information base (nothing to free). */
RacePSP::CInfoBase::~CInfoBase()
{
}

/* @implements 0x038a1c us _ZN7RacePSP9CInfoBaseD1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x038a2c us _ZN7RacePSP9CInfoBaseD0Ev
   WHAT IT DOES: The same, then frees the object. */

/* @implements 0x038a54 us _ZN7RacePSP9CInfoBase4StepEv
   WHAT IT DOES: Default answer of the information hook: yes.
   HOW: returns 1
   WAITS: no
   entry: this; exit: 1 */
int RacePSP::CInfoBase::Step()
{
    return 1;
}

/* @implements 0x038a5c us _ZN7RacePSP9CInfoBase6UpdateEv
   WHAT IT DOES: Default information hook: nothing.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void RacePSP::CInfoBase::Update()
{
}

/* @implements 0x038a64 us _ZN7RacePSP9CInfoBase6FinishEv
   WHAT IT DOES: Default information hook: nothing.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void RacePSP::CInfoBase::Finish()
{
}

/* @implements 0x038a6c us _ZN7RacePSP9CInfoBase14ClearLapOffsetEv
   WHAT IT DOES: Clears a race flag.
   HOW: stores 0
   WAITS: no
   entry: none; exit: g_lapOffset = 0 */
void RacePSP::CInfoBase::ClearLapOffset()
{
    g_lapOffset = 0;
}

/* @implements 0x038a78 us _ZN7RacePSP9CInfoBase14StepInputProxyEv
   WHAT IT DOES: Default information hook: nothing.
   HOW: empty
   WAITS: no
   entry: this; exit: none */
void RacePSP::CInfoBase::StepInputProxy()
{
}

/* @implements 0x038a80 us _ZN7RacePSP9CInfoBase12CopyCarStateEv
   WHAT IT DOES: Copies the player car's position, speed and orientation into the record. */
void RacePSP::CInfoBase::CopyCarState()
{
    InfoCarState *s = &g_raceInfoOwner->carState;
    InfoCar *c = s->car;

    s->speed = c->speed;
    s->gear = c->meterGear;
    s->courseDistance = c->courseDistance;
    s->courseSide = c->courseSide;
    s->wrongWay = c->wrongWay;
    s->rpm = c->meterRpm;
    s->copyOf1808 = c->clearedOnReset1808;
    s->copyOf1812 = c->clearedOnReset1812;
    s->boostPressure = c->boostPressure;
    s->boostGauge0 = c->boostGauge0;
    s->boostGauge1 = c->boostGauge1;
    s->boostGauge2 = c->boostGauge2;
}

/* @implements 0x038af4 us _ZN7RacePSP9CInfoBase10RandomTimeEv
   WHAT IT DOES: Steps the random seed and returns a random time from 9000 to 15000 in
   steps of 300.
   HOW: linear congruential step of the seed (x * 0x19660d + 0x3c6ef35f), then the high bits mod 21 times 300 plus 9000
   WAITS: no
   entry: this (seed); exit: random time 9000..15000 in steps of 300, seed updated */
int RacePSP::CInfoBase::RandomTime()
{
    seed = seed * 0x19660d + 0x3c6ef35f;
    return (seed >> 4) % 21 * 300 + 9000;
}

/* @implements 0x038b64 us __static_initialization_and_destruction_0
   WHAT IT DOES: At startup, builds the race result record. */

/* @implements 0x038ba8 us _GLOBAL__I_
   WHAT IT DOES: The startup entry for this file's static data. */

/* @implements 0x038bc8 us _ZN10RaceResultC1Ev
   (the compiler emits it outside .text, in a link once section)
   WHAT IT DOES: The race result record's constructor as the startup code calls it. */
