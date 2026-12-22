/* The race effects object file (retail 0x031b98 to 0x032070). One global object gathers the
   race's visual effect systems: the exhaust and spark particles (0x032070 on), the car effects
   (sparks, backfire flashes and nitro flames, +44), the blown leaves (+72) and the skid marks
   (+92). This
   file starts, resets, steps, draws and stops them together, loads their textures from the
   race pack, and holds the global object with its startup entry and inline constructor. */

struct CSequence;
void *FindNamedData(CSequence *, const char *);

unsigned int *NextCallListStart();
void CloseCallList(unsigned int *p);
extern "C" {
unsigned int *WriteDitherAlternating(unsigned int *p);
unsigned int *WriteDither(unsigned int *p);
void *LoadTexturesIntoArea(int area, void *file, int id);
void WriteRotationTranspose(void *m, void *out);
unsigned int *PutView(void *view, unsigned int *p) __asm__("_ZN5CView3Put");
}

extern char g_sequence[];

struct Vec4 {
    float x, y, z, w;
};

/* The exhaust and spark particles (their own object file, 0x032070 on). */
template <class T> struct Ring {
    Ring() : size(0), head(0), tail(0), buf(0) {}
    int size;
    int head;
    int tail;
    T *buf;
};

struct Particle;

struct Buckets {
    Buckets() : list(0) {}
    int count;
    Particle **list;
};

class CParticles {
public:
    int step;
    Ring<Particle> fire;
    Ring<Particle> smoke;
    Buckets depth;
};

extern "C" {
int ParticlesStart(CParticles *p, int n) __asm__("_ZN10CParticles5StartEi");
void *ParticlesEmitExhaust(CParticles *p, int type, const Vec4 *pos, const Vec4 *vel) __asm__("_ZN10CParticles11EmitExhaustEiPK4Vec4S2_");
void ParticlesEnableStep(CParticles *p) __asm__("_ZN10CParticles10EnableStepEv");
unsigned int *ParticlesDrawView(CParticles *p, void *view, unsigned int *list) __asm__("_ZN10CParticles8DrawViewEP4ViewPj");
void ParticlesStop(CParticles *p) __asm__("_ZN10CParticles4StopEv");
}

/* The car effects: sparks, backfire flashes and nitro flames (src/race/CarEffects.cpp, 0x032e14
   on). */
struct CCarEffects {
    CCarEffects() : sparkCount(0), reserved4(0), reserved8(0), sparks(0) {}
    int sparkCount;
    int reserved4;
    int reserved8;
    void *sparks;   /* the spark buffer (CarEffects.cpp CarFxMgr::sparks) */
    int fields16[3];
};
extern "C" {
void CarEffectsStart(CCarEffects *s, int cars, int sparkCount);
void CarEffectsStop(CCarEffects *s);
void CarEffectsEnableStep(CCarEffects *s);
unsigned int *CarEffectsDraw(CCarEffects *s, void *view, unsigned int *p);
}

/* The blown leaves (src/race/Leaves.cpp, 0x035ef0 on). */
struct Leaf;
struct CLeaves {
    CLeaves() : fields0(0), fields4(0), fields8(0), fields12(0) {}
    int fields0;
    int fields4;
    int fields8;
    Leaf *fields12;   /* the leaf buffer (Leaves.cpp CLeaves::buf) */
    int fields16;
};
extern "C" {
void LeavesStart(CLeaves *l, int n);
void LeavesFree(CLeaves *l);
void LeavesStep(CLeaves *l);
unsigned int *LeavesDraw(CLeaves *l, unsigned int *p);
void LeavesThrow(CLeaves *l, const Vec4 *pos, int a, int b, float y);
}

/* One tyre track of the skid marks. */
struct Track {
    char data[144];
};

/* The four tyre tracks of a car. */
struct CarTracks {
    Track t[4];
};

/* The skid marks (src/race/SkidMarks.cpp, 0x0350cc on): the settings, the strip pool and the
   tracks of every car. */
struct CSkidMarks {
    CSkidMarks() { buf = 0; cars = 0; }
    int settings[6];
    char pool[20];
    CarTracks *cars;
    void *buf;   /* the skid pool buffer (SkidMarks.cpp SkidMarks::buf) */
};
extern "C" {
int SkidTrackFeed(Track *f, void *pool, const void *pos, const void *ofs, float mark, float alpha);
void SkidTrackEnd(Track *f, void *pool);
void SkidMarksInit(CSkidMarks *s, int cars, int strips, int vertices, int keep);
void SkidMarksFree(CSkidMarks *s);
unsigned int *SkidMarksDraw(float lo, float hi, float y, CSkidMarks *s, void *view, unsigned int *p);
}

struct View {
    char pad0[288];
    float viewMatrix[16];
    char pad352[352];
    float cameraHeight;
};

class CRaceEffects {
public:
    void Start(int cars);
    void StepFrame();
    void DrawSkidMarks(View *view);
    void DrawView(View *view);
    void Stop();
    void EmitExhaust(int type, const Vec4 *pos, const Vec4 *vel);
    int FeedSkidTrack(int i, int j, const void *pos, const void *ofs, float mark, float alpha);
    void EndSkidTrack(int i, int j);
    void RaceEffectsNothing();
    void BlowLeaves(int a, const Vec4 *pos, int b);
    void LoadTextures();

    CParticles particles;
    CCarEffects carEffects;
    CLeaves leaves;
    CSkidMarks skidMarks;
    char viewOverlay[64];
};

/* @implements 0x031b98 us _ZN12CRaceEffects5StartEi
   WHAT IT DOES: Starts the race effects for a number of cars: 50 particles, the car effects
   with 255 sparks, 30 leaves and the skid marks (64 strips of 64 vertices, 40 kept). */
void CRaceEffects::Start(int cars)
{
    ParticlesStart(&particles, 50);
    CarEffectsStart(&carEffects, cars, 255);
    LeavesStart(&leaves, 30);
    SkidMarksInit(&skidMarks, cars, 64, 64, 40);
}

/* @implements 0x031c04 us _ZN12CRaceEffects9StepFrameEv
   WHAT IT DOES: Marks one frame of effect animation: car effects and particles advance on their
   next update, and the leaves move. */
void CRaceEffects::StepFrame()
{
    CarEffectsEnableStep(&carEffects);
    ParticlesEnableStep(&particles);
    LeavesStep(&leaves);
}

/* @implements 0x031c40 us _ZN12CRaceEffects13DrawSkidMarksEP4View
   WHAT IT DOES: Draws the skid marks within 200 units above or below the camera height.
   Compiler choice (handbook rule 1): SkidMarksDraw is declared with its three floats first, so the
   call's argument moves are emitted f12, f13, f14, a0, a1, a2 and sched2 issues them
   f14, f13, f12, a1, a0 (a2 in the delay slot), retail's order. The registers are the same
   whichever order the declaration gives. */
void CRaceEffects::DrawSkidMarks(View *view)
{
    float lo = view->cameraHeight - 200.0f;
    float hi = view->cameraHeight + 200.0f;
    CloseCallList(SkidMarksDraw(lo, hi, view->cameraHeight, &skidMarks, view, NextCallListStart()));
}

/* @implements 0x031cbc us _ZN12CRaceEffects8DrawViewEP4View
   WHAT IT DOES: Draws the effects of one view: leaves, car effects and particles, then the view's
   own overlay and the dither matrix. */
void CRaceEffects::DrawView(View *view)
{
    char *out = viewOverlay;
    WriteRotationTranspose(view->viewMatrix, out);
    unsigned int *p = NextCallListStart();
    p = WriteDitherAlternating(p);
    p = LeavesDraw(&leaves, p);
    p = CarEffectsDraw(&carEffects, view, p);
    p = ParticlesDrawView(&particles, view, p);
    p = PutView(view, p);
    p = WriteDither(p);
    CloseCallList(p);
}

/* @implements 0x031d4c us _ZN12CRaceEffects4StopEv
   WHAT IT DOES: Stops the race effects and frees their buffers. */
void CRaceEffects::Stop()
{
    LeavesFree(&leaves);
    ParticlesStop(&particles);
    CarEffectsStop(&carEffects);
    SkidMarksFree(&skidMarks);
}

/* @implements 0x031d90 us _ZN12CRaceEffects11EmitExhaustEiPK4Vec4S2_
   WHAT IT DOES: Emits one exhaust or spark particle at a position with a velocity. */
void CRaceEffects::EmitExhaust(int type, const Vec4 *pos, const Vec4 *vel)
{
    ParticlesEmitExhaust(&particles, type, pos, vel);
}

/* @implements 0x031dac us _ZN12CRaceEffects13FeedSkidTrackEiiPKvS1_ff
   WHAT IT DOES: Lays a skid mark segment on track j of car i's group: passes the position,
   direction and the two floats through to SkidTrackFeed and returns its result. */
int CRaceEffects::FeedSkidTrack(int i, int j, const void *pos, const void *ofs, float mark, float alpha)
{
    CarTracks *g = skidMarks.cars + i;
    return SkidTrackFeed(&g->t[j], skidMarks.pool, pos, ofs, mark, alpha);
}

/* @implements 0x031dfc us _ZN12CRaceEffects12EndSkidTrackEii
   WHAT IT DOES: Ends skid track j of car i. */
void CRaceEffects::EndSkidTrack(int i, int j)
{
    CarTracks *g = skidMarks.cars + i;
    SkidTrackEnd(&g->t[j], skidMarks.pool);
}

/* @implements 0x031e44 us RaceEffectsNothing
   WHAT IT DOES: Nothing. */
void CRaceEffects::RaceEffectsNothing()
{
}

/* @implements 0x031e4c us _ZN12CRaceEffects10BlowLeavesEiPK4Vec4i
   WHAT IT DOES: Blows leaves up at a position, starting 50000 units below it. */
void CRaceEffects::BlowLeaves(int a, const Vec4 *pos, int b)
{
    LeavesThrow(&leaves, pos, b, a, pos->y - 50000.0f);
}

/* @implements 0x031e8c us _ZN12CRaceEffects12LoadTexturesEv
   WHAT IT DOES: Loads the effect textures from the race pack into texture area 1: spark, back
   fire, nitro, black (skid) mark, smoke, leaf and sunshine. */
void CRaceEffects::LoadTextures()
{
    char *seq = g_sequence;
    LoadTexturesIntoArea(1, FindNamedData((CSequence *)seq, "Spark"), 0xa000001);
    LoadTexturesIntoArea(1, FindNamedData((CSequence *)seq, "BackFireTex"), 0xa000002);
    LoadTexturesIntoArea(1, FindNamedData((CSequence *)seq, "NitroTex"), 0xa000007);
    LoadTexturesIntoArea(1, FindNamedData((CSequence *)seq, "Blackmark"), 0xa000004);
    LoadTexturesIntoArea(1, FindNamedData((CSequence *)seq, "Smoke"), 0xa000000);
    LoadTexturesIntoArea(1, FindNamedData((CSequence *)seq, "Leaf"), 0xa000003);
    LoadTexturesIntoArea(1, FindNamedData((CSequence *)seq, "Sunshine"), 0xa000005);
}

CRaceEffects g_raceEffects;

/* @implements 0x031fa8 us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the global race effects object at startup. */
/* @implements 0x031fec us _GLOBAL__I
   WHAT IT DOES: The startup entry for this file's static data. */
/* @implements 0x03200c us _ZN12CRaceEffectsC1Ev
   WHAT IT DOES: The race effects' constructor: every system starts empty, nothing allocated.
   HOW: the members' inline constructors zero their size, link and buffer fields; the field types
   are the real ones (pointer fields in their own alias sets), which fixes sched2's store order.
   WAITS: no. entry: this in a0; exit: nothing. */
