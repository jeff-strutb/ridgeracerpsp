/* The sequence base object file (retail 0x038bd0 to 0x0397b4). CSequenceBase is the common
   part of the race sequences: it finds the course record, resets the race information and
   builds the race's working objects (the race state, the two views and the camera), and
   takes them down again. Also here: the sequence factory. */

namespace DB {
class CDataBase {
public:
    char *Get(const char *col, const char *row, int colAdd, int rowAdd);
    char *Lookup(const char *key, int add, int *names, unsigned int n);
};
}

extern "C" {
void *memcpy(void *, const void *, unsigned int);
void RequestShadeRefresh(void *);
void ResetRaceCounter(void);
int _ZN8CEnviron5StartEv(void *);
int _ZN8CEnviron4StopEv(void *);
float TanRational(float);
void CCarJobCtrlPSPC1E(void *);
void CCarJobCtrlPSPD1E(void *);
void CarPhysDestruct(void *);

extern "C" void _ZN7RacePSP26CSequenceRaceNormalCircuitC1Ev(void *);
extern "C" void _ZN7RacePSP19CSequenceTimeAttackC1Ev(void *);
extern "C" void _ZN7RacePSP16CSequenceRaceNetC1Ev(void *);
}

/* A table of the game database: records found by index or by name. */
struct CTable;
extern "C" char *_ZN2DB9CDataBase6LookupEPKciPij(CTable *t, char *name, int i, int *index, int count);
struct CTable {
    int m0;
    int m4;
    int count;
    int m12[3];
    int *index;
    int m28[2];
    char *base;
};
extern CTable g_raceDataBase;
extern unsigned char g_cellCopy[];
extern const int s_cellSize[];
extern char g_djEvent[];
extern char g_envBank[];
extern char g_mapManager[];

extern "C" void _ZN7RacePSP9CInfoBase9ResetInfoEv();
extern "C" void _ZN7RacePSP9CInfoBase11ClearResultEv();

/* The race information record as the sequences read it. */
struct SeqInfo {
    char m0[76];
    int ghostTime;
    int newGhost;
};
extern SeqInfo *g_raceInfoOwner;

namespace CamCtrl {
class CCamProto {
public:
    virtual ~CCamProto() {}
    virtual void Set() __asm__("_ZN7CamCtrl9CCamProto3SetEPKNS_8CamParamE");
};
}

/* Camera parts, all made from the camera prototype. */
struct CamPart28 : CamCtrl::CCamProto {
    char m4[24];
};
struct CamPart56 : CamCtrl::CCamProto {
    char m4[52];
};
struct CamPart64 : CamCtrl::CCamProto {
    char m4[60];
};
struct CamPart256 : CamCtrl::CCamProto {
    char m4[252];
};
struct CamPart272 : CamCtrl::CCamProto {
    char m4[268];
};
struct CamPart784 : CamCtrl::CCamProto {
    char m4[780];
};
struct CamPart496 : CamCtrl::CCamProto {
    char m4[492];
};

/* The eye's motion state (made and destroyed elsewhere). */
struct CamMotion {
    char m0[1088] __attribute__((aligned(16)));
    ~CamMotion() { CarPhysDestruct(this); }
};

namespace CamCtrl {
/* The third person eye. */
class CCamEye3 : public CCamProto {
public:
    virtual ~CCamEye3() {}
    virtual void Set() __asm__("_ZN7CamCtrl8CCamEye33SetEPKNS_8CamParamE");
    char m4[28];
    CamMotion m32;
    CamPart28 m1120;
    CamPart28 m1148;
    CamPart56 m1176;
    CamPart256 m1232;
    CamPart272 m1488;
    CamPart784 m1760;
    CamPart496 m2544;
};
}

struct Camera;

/* Which of its modes the camera is in. */
struct CamMode {
    int mode;
    CamMode() { mode = 0; }
};

/* A camera effect: its kind and whether it runs. */
struct CamEffect {
    int kind;
    unsigned char on;
    CamEffect() { on = 0; }
};

/* The camera's tail: its state and flags. */
struct CamTail {
    CamMode mode;
    int m4;
    int m8;
    int m12[2];
    int m20;
    int m24;
    bool m28;
    char m29[167];
    CamEffect effect;
    char rest[40];
    Camera *m244;
    int m248[6];
    CamTail()
    {
        m8 = 0;
        m20 = 0;
        m28 = 0;
        m244 = 0;
    }
};

/* The race camera's two eyes. Only their constructor's address is known (0x08206c). */
struct ReplayCameraSet {
    ReplayCameraSet();
    CamPart64 m0;
    CamCtrl::CCamEye3 m64;
};

/* The race camera (3376 bytes): the eyes and the camera's state. */
struct Camera {
    ReplayCameraSet eyes;
    CamTail m3104;
};

/* One view of the race (752 bytes). */
struct View {
    float x, y, z;
    char m12[468];
    float fov;
    float aspect;
    float zNear;
    float zFar;
    float cot;
    int count;
    int width;
    int height;
    int m512;
    int m516;
    float cx;
    float cy;
    float m528;
    float m532;
    char m536[72];
    float rx, ry, rz; /* 608 */
    char m620[36];
    int m656;
    char m660[92];

    /* Sets the lens from the full angle. */
    void SetFov(float angle)
    {
        float half = angle * 0.5f;
        fov = half;
        cot = 1.0f / TanRational(half);
    }
    void SetRange(float nearest, float farthest)
    {
        zNear = nearest;
        zFar = farthest;
    }
    /* Sets the picture: its shape, range and size, centred on the screen's 4096 by 4096. */
    void SetScreen(float shape, float nearest, float farthest, int w, int h)
    {
        float halfW = w * 0.5f;
        float halfH = h * 0.5f;
        zNear = nearest;
        zFar = farthest;
        m528 = 1400.0f;
        m532 = 1400.0f;
        aspect = shape;
        m512 = 2048;
        m516 = 2048;
        width = count * w;
        height = h;
        cx = halfW;
        cy = halfH;
    }
    View()
    {
        count = 1;
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        SetFov(60.0f * 3.14159f / 180.0f);
        SetScreen(480.0f / 272.0f, 300.0f, 2000000.0f, 480, 272);
        SetScreen(480.0f / 272.0f, 300.0f, 2000000.0f, 480, 272);
        SetFov(60.0f * 3.14159f / 180.0f);
        SetRange(300.0f, 3000000.0f);
        SetFov(60.0f * 3.14159f / 180.0f);
        rx = 0.0f;
        ry = 0.0f;
        rz = 0.0f;
        m656 = 0;
    }
};

/* The race state (52 bytes; made and destroyed elsewhere). */
struct RaceState {
    RaceState() { CCarJobCtrlPSPC1E(this); }
    ~RaceState() { CCarJobCtrlPSPD1E(this); }
    char m0[52];
};

/* The race's job (made by the sequence that uses it). */
class RaceJob {
public:
    virtual ~RaceJob();
    char m4[24];
    int finishFrame;
};

/* The arguments of a sequence's start. */
struct SeqArgs {
    char *course;
    int m4;
    int seed;
    int m12[3];
    int mode;
};

namespace RacePSP {
class CSequenceBase {
public:
    CSequenceBase();
    virtual ~CSequenceBase();
    virtual void Start();
    virtual int Step();
    virtual void End();
    void Initialize(SeqArgs *a);
    void AttachDjEvent();
    void CreateCarCtrl();
    void CreateViews();
    void CreateCamera();
    int GetResult();
    int IsFinished();
    void StartEnvironSound();
    void StopEnvironSound();
    void StopEnvironSoundAgain();
    int Sent(int bit) { return sent & bit; }
    static CSequenceBase *CreateSequence(unsigned int kind);

    char *sequenceRow;
    int m8;
    int sequenceNumber;
    int seed;
    int mode;
    int finished;
    int sent;
    RaceState *carCtrl;
    View *views;
    RaceJob *info;
    int m44;
    char *djEvent;
    Camera *camera;
    int m56;
    int valueKeptAtEnd;
    int finishFrame;
    int result;
    int ghostTime;
    int newGhost;
};
}

using namespace RacePSP;

/* @implements 0x038bd0 us _ZN7RacePSP13CSequenceBaseC2Ev
   WHAT IT DOES: Makes the sequence base with none of its working objects. */
CSequenceBase::CSequenceBase()
{
    seed = 0;
    carCtrl = 0;
    views = 0;
    info = 0;
    camera = 0;
    valueKeptAtEnd = 0;
    result = 0;
    djEvent = 0;
}

/* @implements 0x038c00 us _ZN7RacePSP13CSequenceBaseC1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x038c30 us _ZN7RacePSP13CSequenceBaseD2Ev
   WHAT IT DOES: Takes down the sequence's working objects: the camera, the race job, the
   views and the race state. */
CSequenceBase::~CSequenceBase()
{
    delete[] camera;
    delete info;
    if (views)
        delete[] views;
    delete carCtrl;
}

/* @implements 0x038d64 us _ZN7RacePSP13CSequenceBaseD1Ev
   WHAT IT DOES: The same, as the complete object. */

/* @implements 0x038e98 us _ZN7RacePSP13CSequenceBaseD0Ev
   WHAT IT DOES: The same, then frees the sequence. */

/* @implements 0x038fd4 us _ZN7RacePSP13CSequenceBase5StartEv
   WHAT IT DOES: Default sequence hook: nothing. */
void CSequenceBase::Start()
{
}

/* @implements 0x038fdc us _ZN7RacePSP13CSequenceBase4StepEv
   WHAT IT DOES: Default sequence hook: done. */
int CSequenceBase::Step()
{
    return 1;
}

/* @implements 0x038fe4 us _ZN7RacePSP13CSequenceBase3EndEv
   WHAT IT DOES: Ends the sequence: keeps the race job's result and two of the race
   information's values, then takes down the working objects. */
void CSequenceBase::End()
{
    finishFrame = info->finishFrame;
    ghostTime = g_raceInfoOwner->ghostTime;
    newGhost = g_raceInfoOwner->newGhost;
    delete[] camera;
    delete info;
    if (views)
        delete[] views;
    delete carCtrl;
    carCtrl = 0;
    views = 0;
    info = 0;
    camera = 0;
}

/* @implements 0x03913c us _ZN7RacePSP13CSequenceBase10InitializeEP7SeqArgs
   WHAT IT DOES: Starts the sequence: finds the course record by name and its sequence number,
   takes the random seed and the mode, resets the race information (and the result when the
   mode is 0), builds the race state, the views and the camera, and resets the map. */
void CSequenceBase::Initialize(SeqArgs *a)
{
    char *name = a->course;
    if (name)
        sequenceRow = _ZN2DB9CDataBase6LookupEPKciPij(&g_raceDataBase, name, 0, g_raceDataBase.index, g_raceDataBase.count);
    else
        sequenceRow = 0;
    char *f = ((DB::CDataBase *)&g_raceDataBase)->Get("SequenceNumber", sequenceRow, 0, 0);
    memcpy(g_cellCopy, f, s_cellSize[1]);
    sequenceNumber = g_cellCopy[0];
    seed = a->seed;
    mode = a->mode;
    _ZN7RacePSP9CInfoBase9ResetInfoEv();
    if (mode == 0)
        _ZN7RacePSP9CInfoBase11ClearResultEv();
    CreateCarCtrl();
    CreateViews();
    CreateCamera();
    AttachDjEvent();
    finished = 0;
    sent = 0;
    ResetRaceCounter();
    RequestShadeRefresh(g_mapManager);
}

/* @implements 0x03924c us _ZN7RacePSP13CSequenceBase13AttachDjEventEv
   WHAT IT DOES: Points the sequence at the race's settings block. */
void CSequenceBase::AttachDjEvent()
{
    djEvent = g_djEvent;
}

/* @implements 0x03925c us _ZN7RacePSP13CSequenceBase13CreateCarCtrlEv
   WHAT IT DOES: Builds the race state. */
void CSequenceBase::CreateCarCtrl()
{
    carCtrl = new RaceState;
}

/* @implements 0x0392b0 us _ZN7RacePSP13CSequenceBase11CreateViewsEv
   WHAT IT DOES: Builds the two views: each full screen (480 by 272, centred), 30 degrees of
   field of view, with its depth range.
   HOW: the view's constructor sets the screen twice, as it does the lens and the range. The first
   set's stores are dropped, but they make the array's loop too large for its end value -1 to
   be moved out of it. The half sizes are worked out before the stores. */
void CSequenceBase::CreateViews()
{
    views = new View[2];
}

/* @implements 0x039480 us _ZN7RacePSP13CSequenceBase12CreateCameraEv
   WHAT IT DOES: Builds the race camera and clears its state.
   HOW: the state's address (block + 3120) is formed in front of the eyes' constructor call: the
   array loop steps it with the element, which pays only when a part of the state is reached
   through an address of its own (the effect's flag, not at the start of its part). The camera's
   store waits for the state's pointer and byte flag, so it stands between the clearing stores. */
void CSequenceBase::CreateCamera()
{
    camera = new Camera[1];
}

/* @implements 0x039588 us _ZN7RacePSP13CSequenceBase9GetResultEv
   WHAT IT DOES: Returns the sequence's result, 1 when none was set. */
int CSequenceBase::GetResult()
{
    int r = result;
    if (r == 0)
        r = 1;
    return r;
}

/* @implements 0x03959c us _ZN7RacePSP13CSequenceBase10IsFinishedEv
   WHAT IT DOES: Tells whether the sequence's flag is set. */
int CSequenceBase::IsFinished()
{
    int r = 0;
    if (finished)
        r = 1;
    return r;
}

/* @implements 0x0395b4 us _ZN7RacePSP13CSequenceBase17StartEnvironSoundEv
   WHAT IT DOES: In mode 0, sends the first race message once. */
void CSequenceBase::StartEnvironSound()
{
    if (mode == 0 && !Sent(1)) {
        _ZN8CEnviron5StartEv(g_envBank);
        sent |= 1;
    }
}

/* @implements 0x039608 us _ZN7RacePSP13CSequenceBase16StopEnvironSoundEv
   WHAT IT DOES: In mode 0, sends the second race message once. */
void CSequenceBase::StopEnvironSound()
{
    if (mode == 0 && !Sent(2)) {
        _ZN8CEnviron4StopEv(g_envBank);
        sent |= 2;
    }
}

/* @implements 0x03965c us _ZN7RacePSP13CSequenceBase21StopEnvironSoundAgainEv
   WHAT IT DOES: In mode 0, sends the second race message once more (its own flag). */
void CSequenceBase::StopEnvironSoundAgain()
{
    if (mode == 0 && !Sent(4)) {
        _ZN8CEnviron4StopEv(g_envBank);
        sent |= 4;
    }
}

/* Sequences made elsewhere: plain blocks whose constructors call theirs. */
struct SeqCircuit {
    SeqCircuit() { _ZN7RacePSP26CSequenceRaceNormalCircuitC1Ev(this); }
    char m[80];
};
struct SeqKind2 {
    SeqKind2() { _ZN7RacePSP19CSequenceTimeAttackC1Ev(this); }
    char m[80];
};
struct SeqKind3 {
    SeqKind3() { _ZN7RacePSP16CSequenceRaceNetC1Ev(this); }
    char m[80];
};

/* @implements 0x0396b0 us _ZN7RacePSP13CSequenceBase14CreateSequenceEj
   WHAT IT DOES: Makes the sequence of the given kind: 1, 4 and 5 are the normal circuit
   race, 2 and 3 two other kinds; 0 and anything else make none. */
CSequenceBase *CSequenceBase::CreateSequence(unsigned int kind)
{
    CSequenceBase *s;

    switch (kind) {
    case 1:
        s = (CSequenceBase *)new SeqCircuit;
        break;
    default:
        s = 0;
        break;
    case 2:
        s = (CSequenceBase *)new SeqKind2;
        break;
    case 3:
        s = (CSequenceBase *)new SeqKind3;
        break;
    case 4:
        s = (CSequenceBase *)new SeqCircuit;
        break;
    case 5:
        s = (CSequenceBase *)new SeqCircuit;
        break;
    }
    return s;
}
