/* The replay controller object file (retail 0x07df70 to 0x07f564). During a replay it reads
   the recorded race's length from the "Replay" package entry, advances the replay clock,
   handles the pad (skip, camera change), switches between the replay cameras and drives the
   replay's mode handlers, which the race sequence calls through a table of member pointers. */

struct CSequence;
void * FindNamedData(CSequence *, const char *);

extern char g_sequence[];

namespace Controller {
struct CCustomController {
    int PressedCircleOrCross();
    int ActionPressed(int i);
};
}
extern Controller::CCustomController g_pad[1];

/* A camera event: from its time on, the replay uses this view and camera parameter; a
   negative time ends the list. */
struct ReplayEvent {
    float time;
    int mode;
    int sub;
};

/* The replay's recorded header: lengths, the recorded length at +16 (frames) and offsets
   of the opening's event list, the camera spots and zones, and seven pairs of camera event
   and camera track lists. */
struct ReplayInfo {
    int length0;        /* the opening's length for replay kind 0 */
    int opening;
    int raceEnd;        /* for kind 1: the opening's length and the clock at which the race ends */
    int events2;        /* a second event list */
    int length;
    int spots;
    int zones;
    struct {
        int ev;
        int track;
    } pair[7];
    ReplayEvent *Opening() { return (ReplayEvent *)(opening + (int)this); }
    ReplayEvent *Events2() { return (ReplayEvent *)(events2 + (int)this); }
    ReplayEvent *List(int k) { return (ReplayEvent *)(pair[k].ev + (int)this); }
};

/* The course collision areas of the map manager. */
struct CourseAreas {
    int FindNearestPoint(float x, float z);
    float WrapDistance(float d);
    float GetRingDistance(float a, float b);
};
struct MapMgr {
    CourseAreas *Areas() { return &areas; }
    char p0[12240];
    CourseAreas areas;
};
extern MapMgr g_mapManager;

struct ReplayView;
struct ReplayCar;

/* The replay cameras (their classes are in the Cam*.cpp files). */
namespace CamCtrl {

/* A camera's parameter block: the view it drives, the second view, the followed car and
   the cars, their count and the replay's kind; the replay's own fields from +3104 have this layout. */
struct CamParam {
    ReplayView *view;
    ReplayView *view2;
    ReplayCar *car;
    int cars;           /* the address of the cars' list; the replay only passes it on */
    int carCount;
    int kind;
};

class CCamProto {
public:
    virtual ~CCamProto();
    virtual void Set(const CamParam *p);
    virtual void Reset();
    virtual void Start(int *arg);
    virtual void ApplyToView();
    virtual void Step();
    virtual void Stop();

    CamParam param;
};

/* The TV style camera (src/race/CamTV.cpp). */
class CCamTV : public CCamProto {
public:
    virtual ~CCamTV();
    virtual void Set(const CamParam *p);

    char p28[712];
    int timedMode;
    char p744[8];
    int fixedMode;
};

}
using CamCtrl::CCamProto;
using CamCtrl::CCamTV;

/* The camera shake (src/race/CamShake.cpp), 48 bytes. */
class CCamShake {
public:
    void Init(struct ShakeCar *c);
    void Reset();
    void Update();
    char m0[48];
};

/* The player's car as the replay sees it: its distance along the course at +2144 and its
   laps done at +2212. */
struct ReplayCar {
    char p0[2144];
    float courseDistance;
    char p2148[64];
    int lapsDone;
};

/* The fixed point camera's test (src/race/CamBurial.cpp). */
int IsFollowedCarInView(CCamProto *cam) __asm__("_ZN7CamCtrl10CCamBurial19IsFollowedCarInViewEv");

/* The overlay in use, as the replay writes it. */
struct ReplayOverlay {
    char p0[24];
    int mode;
};
extern ReplayOverlay *g_currentOverlay;

/* The replay's display choice (src/race/CamTarget.cpp constructs it as 0, -1, 0). */
struct ReplayDisplay {
    int m0;
    int flags;          /* 0x8000: the first view is on, 0x10000: the same for the other set */
    int startView;      /* 1: start in view 0, 2: start in view 1 */
};
extern ReplayDisplay g_replayDisplay;
extern float g_tvClock;
extern int g_tvLap;

struct ReplayView {
    float x;
    float y;
    float z;
    char p12[560];
    int lapsDone;
    char p576[32];
    float angleX;
    float angleY;
    float angleZ;
    char p620[40];
    int cameraMode;
    int cameraCut;      /* set to cameraCut it after a camera switch */
    char p668[20];
    int m688;
    int m692;
    int m696;
    char p700[4];
    int m704;
    float fov;
    char p712[12];
    int m724;
    char p728[12];
    int m740;
};

/* The second view: the course position that is copied to its follow distance. */
struct ReplayView2 {
    char p0[704];
    float coursePos;
    char p708[36];
    float followDistance;
};

struct Matrix;
void PushTransform(void);
void PopTransform(void);
void StoreTransform(Matrix *m);
extern "C" {
void SetIdentityTransform(void);
void RotateX(float a);
void RotateY(float a);
void RotateZ(float a);
void SetTranslation(float x, float y, float z);
void InvertTransform(void);
void WrapAngle(float *a);
}
void SetView(ReplayView *v, Matrix *m) __asm__("_ZN5CView7SetView");

struct MainLoopJobView {
    char p0[11];
    unsigned char pauseMenuOpen;
    unsigned char paused;
};
extern MainLoopJobView *g_mainLoopJob;

extern "C" void Printf(void *log, int level, const char *fmt, ...);
extern char g_logBuffer[];

/* Sets up the camera transform from a view's rotation (each angle normalised first) and
   position and hands the resulting matrix to the view. */
static inline void SetCamera(ReplayView *v)
{
    char m[64];
    float a, b, c;

    PushTransform();
    SetIdentityTransform();
    a = v->angleY;
    WrapAngle(&a);
    RotateY(a);
    b = v->angleX;
    WrapAngle(&b);
    RotateX(b);
    c = v->angleZ;
    WrapAngle(&c);
    RotateZ(c);
    SetTranslation(v->x, v->y, v->z);
    InvertTransform();
    StoreTransform((Matrix *)m);
    PopTransform();
    SetView(v, (Matrix *)m);
}

/* A fixed camera spot (60 bytes): its position and its distance along the course, computed
   on first use (negative until then). */
struct ReplaySpot {
    float x;
    float y;
    float z;
    char p12[44];
    float dist;
};

/* A camera zone (152 bytes): two positions and their distances along the course. */
struct ReplayZone {
    float x0;
    float y0;
    float z0;
    float x1;
    float y1;
    float z1;
    char p24[112];
    float d0;
    float d1;
    char p144[8];
};

/* A camera track of the recording: how its start and end are placed on the course and
   their distances along it. */
struct ReplayTrack {
    char p0[8];
    int startKind;
    float x0;
    float y0;
    float z0;
    char p24[100];
    int endKind;
    char p128[12];
    int endKind2;
    float x1;
    float y1;
    float z1;
    char p156[132];
    float d0;
    float d1;
};

/* An entry of a track list: a negative time ends it. */
struct ReplayTrackRef {
    float time;
    int off;
};

struct Replay;
/* The replay's mode handlers: one row per replay kind, one column per state. */
struct ReplayModes {
    CCamTV *tvCam;
    CCamProto *chaseCam;
    void (Replay::*handler[2][3])();
};

struct Replay {
    void PlayFrameState0();
    void PlayFrame();
    void PlayEventFrame();
    void PlayFinishedFrame();

    char p0[3060];
    CCamProto *cam[11];
    CamCtrl::CamParam param;    /* what the cameras are given */
    ReplayInfo *info;
    char p3132[4];
    CCamShake *shakePtr;
    int mode;
    int curMode;
    int kind;                   /* 0: a race in progress, 1: a finished race */
    CCamProto *curCam;
    int curSub;
    int sub;
    int viewChoice;
    int cameraChanged;
    int list;
    int clock;
    float bestDistance;
    int bestLap;
    int state;
    ReplayEvent *ev;
    int openingClock;
    int openingLength;
    int otherDisplaySet;
    int cameraPlaced;
    int viewSettled;
    int caughtUp;
    int m3220;
    int pointCamDone;
    int fellBehind;
    int m3232;
    int m3236;
    int m3240;
    int m3244;
    ReplayModes modes;
    CCamShake shake;
    ReplayView *drawView;
    ReplayView2 *drawView2;
    int m3360;
};

extern "C" void AdvanceReplayClock(Replay *r);
extern "C" void PlaceEventCameras(Replay *r, ReplayEvent *ev, struct ReplaySpot *spot, struct ReplayZone *zone);
extern "C" void PlaceCameraTracks(Replay *r, struct ReplayTrackRef *list);
extern "C" void ToggleReplayView(Replay *r);
extern "C" void StepReplayOverlay(Replay *r);
extern "C" void SwitchReplayCamera(Replay *r);

/* @implements 0x07df70 us FindRecordedReplay
   WHAT IT DOES: Finds the recorded replay ("Replay" in the race package), keeps its header
   and returns its length in units of five frames. */
extern "C" int FindRecordedReplay(Replay *r)
{
    ReplayInfo *info = (ReplayInfo *)FindNamedData((CSequence *)g_sequence, "Replay");
    r->info = info;
    return info->length / 5;
}

/* @implements 0x07dfcc us GetOpeningFrame
   WHAT IT DOES: Returns the value at +3196 in units of five frames. */
extern "C" int GetOpeningFrame(Replay *r)
{
    return r->openingClock / 5;
}

/* @draft 0x07dff0 us InitReplay
   WHAT IT DOES: Sets the replay controller up for a race: the camera shake, the mode handlers,
   the views, car and display settings, the starting view from the display choice, the recorded
   replay (found in the race package unless given), the cameras' parameters, the opening's length,
   the TV camera (when camera 4 is one) and the chase camera, and places every camera spot, zone
   and track of the recording on the course.
   HOW: the shake's address is taken once and used for its Init and for shakePtr (retail keeps it
   in s2 over the two calls). The starting view is three separate arms; the last two end in the
   same stores.
   REMAINING DIFFERENCE: 40 words: the shake and the cars swap s2 and s3, the four handler copies
   and the 1.0 store are ordered differently, and the state is loaded into v0 (retail v1).
   WAITS: no
   entry: r: raw, its eleven camera pointers set; info: the recording, or 0 to look it up;
   exit: r ready for StepOpeningScenery and PlayReplay, the recording's cameras placed */
extern "C" void InitReplay(Replay *r, ReplayView *view, ReplayView *view2, ReplayCar *car, ReplayCar **cars, int carCount,
                           int kind, int a7, int state, int otherSet, ReplayInfo *info)
{
    CCamShake *shake = &r->shake;
    ReplaySpot *spots;
    ReplayZone *zones;
    ReplayEvent *ev;
    struct { int x, y, z; float w; } unused;

    Printf(g_logBuffer, 0x40000, "Initalize CCamCtrl %x\n", r);
    shake->Init((struct ShakeCar *)car);
    r->modes.handler[0][0] = &Replay::PlayFrameState0;
    r->modes.handler[0][1] = &Replay::PlayFrame;
    r->modes.handler[1][0] = &Replay::PlayEventFrame;
    r->modes.handler[1][1] = &Replay::PlayFinishedFrame;
    r->param.carCount = carCount;
    r->param.kind = kind;
    r->kind = kind;
    r->param.cars = (int)cars;
    r->state = state;
    r->curMode = 6;
    r->otherDisplaySet = otherSet;
    r->sub = 0;
    r->curSub = 0;
    r->clock = 0;
    r->viewSettled = 0;
    r->shakePtr = shake;
    r->curCam = r->cam[6];
    r->param.view = view;
    r->param.view2 = view2;
    r->param.car = car;
    if (g_replayDisplay.startView & 1) {
        r->viewChoice = 0;
        r->mode = 0;
    } else if (g_replayDisplay.startView & 2) {
        r->viewChoice = 1;
        r->mode = 1;
    } else {
        r->viewChoice = 4;
        r->mode = 4;
    }
    r->drawView2 = (ReplayView2 *)view2;
    r->caughtUp = 0;
    r->m3220 = 0;
    r->pointCamDone = 0;
    r->fellBehind = 0;
    r->m3232 = 0;
    r->m3236 = 0;
    r->m3240 = 0;
    r->m3244 = 0;
    r->drawView = view;
    r->m3360 = 0;
    if (info == 0)
        r->info = (ReplayInfo *)FindNamedData((CSequence *)g_sequence, "Replay");
    else
        r->info = info;
    view->lapsDone = 0;
    view->m740 = 0;
    r->cameraChanged = 0;
    r->list = 0;
    g_tvLap = 0;
    view->cameraMode = r->curMode;
    r->bestLap = car->lapsDone - 1;
    view->fov = 0.785375f;
    r->cameraPlaced = 0;
    view->m704 = 0;
    view->m688 = 0;
    view->m692 = 0;
    view->m696 = 0;
    unused.x = 0;
    unused.y = 0;
    unused.z = 0;
    unused.w = 1.0f;
    r->bestDistance = 0;
    view->m724 = 0;
    for (int i = 0; i < 9; i++) {
        if (r->cam[i])
            r->cam[i]->Set(&r->param);
    }
    r->openingClock = 0;
    if (r->kind) {
        g_tvClock = 0;
        r->openingLength = r->info->raceEnd;
        g_tvLap = 8;
    } else {
        g_tvClock = 0;
        r->openingLength = r->info->length0;
        g_tvLap = 7;
    }
    r->modes.tvCam = dynamic_cast<CCamTV *>(r->cam[4]);
    r->modes.chaseCam = r->cam[1];
    zones = (ReplayZone *)(r->info->zones + (int)r->info);
    spots = (ReplaySpot *)(r->info->spots + (int)r->info);
    ev = r->info->Opening();
    PlaceEventCameras(r, ev, spots, zones);
    ev = r->info->Events2();
    PlaceEventCameras(r, ev, spots, zones);
    for (int i = 0; i < 7; i++) {
        ev = r->info->List(i);
        PlaceEventCameras(r, ev, spots, zones);
    }
    for (int i = 0; i < 7; i++)
        PlaceCameraTracks(r, (ReplayTrackRef *)(r->info->pair[i].track + (int)r->info));
}

/* @implements 0x07e6d0 us ResetReplay
   WHAT IT DOES: Resets the replay: clears the object at +3304 and resets every one of the nine
   cameras that exists. */
extern "C" void ResetReplay(Replay *r)
{
    int i;

    r->shake.Reset();
    for (i = 0; i < 9; i++) {
        if (r->cam[i])
            r->cam[i]->Reset();
    }
}

/* @draft 0x07e73c us StepOpeningScenery
   WHAT IT DOES: One frame of the opening scenery (the attract camera run before the race).
   Unless paused: follows the opening's camera event list up to the clock, switches the
   camera when the view or parameter changed and steps it, advances the clock by 5 and sets
   up the camera transform. From frame 3 on, once the clock passes the opening's length or a
   button is pressed, logs the end and leaves the opening (to view 4 when the race has a
   second replay kind, else view 0).
   HOW: the loop reads each event's time once, which keeps its test short enough for the compiler
   to copy it ahead of the loop, as in retail; the event reached is indexed again after it.
   The camera transform is SetCamera, as in PlayReplay: its matrix is the first stack
   object, then the camera parameter and the three angles.
   REMAINING DIFFERENCE: 804 against 808 bytes: the result is in a0 here and in v1 in retail, so
   the copy of r to s1 and the zeroing for the first return are placed differently.
   WAITS: no
   entry: r set up by InitReplay, called once a frame; exit: 0 while running, 1 at the end of the
   opening, 2 when it was skipped */
extern "C" int StepOpeningScenery(Replay *r)
{
    int i;
    float time;

    if (g_mainLoopJob->pauseMenuOpen)
        return 0;
    if (g_mainLoopJob->paused)
        return 0;
    if (r->openingClock == 0)
        r->modes.tvCam->timedMode = 1;
    r->ev = r->info->Opening();
    i = 0;
    while ((time = r->ev[i + 1].time) >= 0.0f && time < (float)r->openingClock)
        i++;
    g_currentOverlay->mode = i + 1;
    r->ev = &r->ev[i];
    r->mode = r->ev->mode;
    r->sub = r->ev->sub;
    if (r->mode == r->curMode && r->sub == r->curSub) {
        r->cameraChanged = 0;
    } else {
        int arg;

        r->cameraChanged = 1;
        if (r->curCam)
            r->curCam->Stop();
        r->curMode = r->mode;
        r->curSub = r->sub;
        r->curCam = r->cam[r->mode & 0xffff];
        arg = 0;
        if (r->mode >> 16)
            arg = (r->mode >> 16) - 1;
        else
            arg = r->ev->sub;
        if (r->curCam)
            r->curCam->Start(&arg);
    }
    r->curCam->ApplyToView();
    r->openingClock += 5;
    SetCamera(r->drawView);
    r->cameraPlaced = 1;
    if (r->cameraChanged)
        r->drawView->cameraCut = 1;
    if (r->openingClock < 3)
        return 0;
    if (r->openingLength >= r->openingClock && !g_pad[0].PressedCircleOrCross())
        return 0;
    Printf(g_logBuffer, 8, "end opening secenery %d/%d\n", r->openingClock, r->openingLength);
    r->curMode = 6;
    if (r->kind)
        r->mode = 4;
    else
        r->mode = 0;
    if (r->openingLength >= r->openingClock && g_pad[0].PressedCircleOrCross())
        return 2;
    return 1;
}

/* @implements 0x07ebc4 us f_07ebc4
   WHAT IT DOES: Nothing. */
extern "C" void f_07ebc4(Replay *r)
{
}

/* @implements 0x07ebcc us f_07ebcc
   WHAT IT DOES: Nothing. */
extern "C" void f_07ebcc(Replay *r)
{
}

/* @implements 0x07ebd4 us f_07ebd4
   WHAT IT DOES: Nothing. */
extern "C" void f_07ebd4(Replay *r)
{
}

/* @implements 0x07ebdc us ToggleReplayView
   WHAT IT DOES: On the camera button (pad trigger 5) toggles between the two replay views:
   from view 0 it asks for view 1 and clears the display flag that matches the screen mode,
   from view 1 it asks for view 0 and sets it again. */
extern "C" void ToggleReplayView(Replay *r)
{
    if (!g_pad[0].ActionPressed(5))
        return;
    if (r->curMode == 0) {
        r->mode = 1;
        if (r->otherDisplaySet)
            g_replayDisplay.flags &= ~0x10000;
        else
            g_replayDisplay.flags &= ~0x8000;
    } else if (r->curMode == 1) {
        r->mode = 0;
        if (r->otherDisplaySet)
            g_replayDisplay.flags |= 0x10000;
        else
            g_replayDisplay.flags |= 0x8000;
    }
}

/* Defined at the end of the file: these callers must not see that it is empty (retail
   reloads fields after calling it). */
extern "C" void ReplayListChosen(Replay *r);

/* @implements 0x07ecb0 us f_07ecb0
   WHAT IT DOES: Nothing. */
extern "C" void f_07ecb0(Replay *r)
{
}

/* @implements 0x07ecb8 us StepReplayOverlay
   WHAT IT DOES: Advances the replay clock. While the recording lasts it shows the overlay,
   publishes the clock as a float and selects view 4, then steps the overlay (state 16). At
   the end (or at once for an empty recording) it settles the view once from the display
   flags, hides the overlay and steps the second part instead (state 17). */
extern "C" void StepReplayOverlay(Replay *r)
{
    AdvanceReplayClock(r);
    if (r->clock < r->info->length) {
        r->modes.tvCam->timedMode = 1;
        r->list = 0;
        g_tvClock = r->clock;
        g_tvLap = 0;
        r->mode = 4;
        r->modes.tvCam->Step();
        g_currentOverlay->mode = 16;
        return;
    }
    if (r->clock == r->info->length || (r->info->length == 0 && r->viewSettled == 0)) {
        r->viewSettled = 1;
        if (r->otherDisplaySet == 0) {
            if (g_replayDisplay.flags & 0x8000)
                r->mode = 0;
            else
                r->mode = 1;
        } else {
            if (g_replayDisplay.flags & 0x10000)
                r->mode = 0;
            else
                r->mode = 1;
        }
        r->modes.tvCam->timedMode = 0;
    }
    r->modes.chaseCam->Step();
    g_currentOverlay->mode = 17;
}

/* @implements 0x07edd4 us SwitchReplayCamera
   WHAT IT DOES: Switches the replay camera when the requested view changed: marks the view
   for a cameraCut, stops the current camera, takes the camera for the new view and starts it. */
extern "C" void SwitchReplayCamera(Replay *r)
{
    if (r->mode == r->curMode)
        return;
    r->param.view->cameraCut = 1;
    if (r->curCam)
        r->curCam->Stop();
    r->curMode = r->mode;
    r->curCam = r->cam[r->mode];
    r->curCam->Start(0);
}

/* @implements 0x07ee5c us AdvanceReplayClock
   WHAT IT DOES: Advances the replay clock by 5, up to the limit of 1260000. */
extern "C" void AdvanceReplayClock(Replay *r)
{
    if (r->clock < 1260000)
        r->clock += 5;
}

/* @implements 0x07ee80 us _ZN6Replay15PlayFrameState0Ev
   WHAT IT DOES: One replay frame for the first replay kind (its state 0 handler): pad
   handling, the clock and overlays, the camera switch and the current camera's step. Its
   body is the same as PlayFrame's. */
void Replay::PlayFrameState0()
{
    Replay *r = this;

    ToggleReplayView(r);
    StepReplayOverlay(r);
    SwitchReplayCamera(r);
    r->curCam->ApplyToView();
}

/* @implements 0x07eec8 us _ZN6Replay9PlayFrameEv
   WHAT IT DOES: One replay frame: pad handling, the clock and overlays, the camera switch and
   the current camera's step. */
void Replay::PlayFrame()
{
    Replay *r = this;

    ToggleReplayView(r);
    StepReplayOverlay(r);
    SwitchReplayCamera(r);
    r->curCam->ApplyToView();
}

#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* @implements 0x07ef10 us TrackReplayProgress
   WHAT IT DOES: Tracks the player's progress for the replay after the recording ends: keeps
   the best lap and time reached, notes when the car comes within 40 of that time on the
   course, and once it has caught up again shows the finish overlay. Picks the camera event
   list from the lap (lap + 2, at most 2); list 0 while the recording still lasts. */
extern "C" void TrackReplayProgress(Replay *r)
{
    ReplayInfo *info = r->info;
    ReplayCar *car = r->param.car;
    int lap = car->lapsDone;
    float t = car->courseDistance;
    int n;

    if (r->clock < info->length) {
        r->list = 0;
        return;
    }
    if (r->bestLap < lap) {
        r->bestDistance = t;
        r->bestLap = lap;
    } else if (r->bestLap == lap && r->bestDistance < t) {
        r->bestDistance = t;
    }
    if (r->fellBehind == 0) {
        if (g_mapManager.Areas()->GetRingDistance(t, r->bestDistance) < -40.0f)
            r->fellBehind = 1;
    }
    if (r->fellBehind) {
        if (lap >= r->bestLap && r->bestDistance <= t) {
            r->caughtUp = 1;
            r->fellBehind = 0;
            r->modes.tvCam->fixedMode = 0;
        }
    }
    n = r->bestLap + 2;
    r->list = n;
    if (n > 2)
        r->list = 2;
}

/* @implements 0x07f04c us UpdatePointCamera
   WHAT IT DOES: In view 2, once the camera parameter has been applied, asks the view 2 camera
   whether it has finished and then moves to view 4; in any other case clears the finished
   flag. */
extern "C" void UpdatePointCamera(Replay *r)
{
    if (r->mode == 2 && r->sub == r->curSub) {
        if (IsFollowedCarInView(r->cam[2]))
            r->pointCamDone = 1;
        if (r->pointCamDone)
            r->mode = 4;
        return;
    }
    r->pointCamDone = 0;
}

/* @implements 0x07f0bc us SwitchEventCamera
   WHAT IT DOES: Switches the replay camera when the requested view (low half of the mode) or
   the camera parameter changed: stops the current camera, takes the new one and starts it
   with the parameter, which comes from the mode's high half (less one) or the current
   camera event. Flags the change at +3168. */
extern "C" void SwitchEventCamera(Replay *r)
{
    int arg;

    if (r->mode == r->curMode && r->sub == r->curSub) {
        r->cameraChanged = 0;
        return;
    }
    r->cameraChanged = 1;
    if (r->curCam)
        r->curCam->Stop();
    r->curMode = r->mode;
    r->curSub = r->sub;
    r->curCam = r->cam[r->mode & 0xffff];
    arg = 0;
    if (r->list) {
        if (r->mode >> 16)
            arg = (r->mode >> 16) - 1;
        else
            arg = r->ev->sub;
    }
    if (r->curCam)
        r->curCam->Start(&arg);
}

/* @implements 0x07f194 us EndReplayFrame
   WHAT IT DOES: The common end of a replay frame: draws both overlays, settles the view 2
   finish, forces camera 3 with parameter 1 in state 4 once the car has caught up, switches
   the camera, steps it and marks the view for a cameraCut after a switch. */
extern "C" void EndReplayFrame(Replay *r)
{
    r->modes.tvCam->Step();
    r->modes.chaseCam->Step();
    r->cameraChanged = 0;
    UpdatePointCamera(r);
    if (r->viewChoice == 4 && r->fellBehind)
        r->mode = 0x10003;
    SwitchEventCamera(r);
    r->curCam->ApplyToView();
    if (r->cameraChanged)
        r->param.view->cameraCut = 1;
}

/* @implements 0x07f240 us _ZN6Replay14PlayEventFrameEv
   WHAT IT DOES: Replay mode handler: advances the clock and the progress tracking; while the
   recording lasts uses view 4 with the overlay shown (state 16), afterwards follows the
   chosen camera event list with the overlay hidden (state 17). In state 4 steps through the
   events up to the best time and takes the event's view and parameter. Publishes the time
   and the list number (0 to 9, else 6) and ends the frame. */
void Replay::PlayEventFrame()
{
    Replay *r = this;
    int n;

    AdvanceReplayClock(r);
    TrackReplayProgress(r);
    if (r->list == 0) {
        r->mode = 4;
        r->modes.tvCam->timedMode = 1;
        r->ev = 0;
        g_currentOverlay->mode = 16;
    } else {
        r->ev = r->info->List(r->list);
        r->modes.tvCam->timedMode = 0;
        g_currentOverlay->mode = 17;
    }
    ReplayListChosen(r);
    if (r->viewChoice == 4 && r->list) {
        while (r->ev[1].time >= 0.0f && r->ev[1].time < r->bestDistance)
            r->ev++;
        r->mode = r->ev->mode;
        r->sub = r->ev->sub;
    }
    if (r->list == 0)
        g_tvClock = r->clock;
    else
        g_tvClock = r->bestDistance;
    n = MAX(r->list, 0);
    if (n >= 10)
        n = 6;
    g_tvLap = n;
    EndReplayFrame(r);
}

/* @implements 0x07f3b4 us _ZN6Replay17PlayFinishedFrameEv
   WHAT IT DOES: Replay mode handler for the finished race: advances the clock and the
   progress tracking, follows the chosen camera event list with the overlay hidden, in state
   4 steps through the events up to the replay clock (until the length at +8, unless the
   flag at +3188 is 1) or else up to the best time, publishes the best time and the list
   number and ends the frame. */
void Replay::PlayFinishedFrame()
{
    Replay *r = this;
    ReplayInfo *info;
    ReplayEvent *ev;
    int n;

    AdvanceReplayClock(r);
    TrackReplayProgress(r);
    info = r->info;
    ev = info->List(r->list);
    r->modes.tvCam->timedMode = 0;
    r->ev = ev;
    ReplayListChosen(r);
    if (r->viewChoice == 4) {
        if (r->clock < info->raceEnd && r->state != 1) {
            while (ev[1].time >= 0.0f && ev[1].time < r->clock) {
                r->ev++;
                ev = r->ev;
            }
        } else {
            while (r->ev[1].time >= 0.0f && r->ev[1].time < r->bestDistance)
                r->ev++;
        }
        r->mode = r->ev->mode;
        r->sub = r->ev->sub;
    }
    g_tvClock = r->bestDistance;
    n = r->list;
    n = MAX(n, 0);
    if (n >= 10)
        n = 6;
    g_tvLap = n;
    EndReplayFrame(r);
}

/* @implements 0x07eca8 us ReplayListChosen
   WHAT IT DOES: Nothing. */
extern "C" void ReplayListChosen(Replay *r)
{
}

/* @implements 0x07e3a8 us PlaceEventCameras
   WHAT IT DOES: Places the camera spots and zones that an event list uses on the course: for
   each event in view 2 the spot's distance along the course, for each event in view 5 the
   zone's start and end distances, computed from their positions the first time and
   normalised to the lap afterwards. */
extern "C" void PlaceEventCameras(Replay *r, ReplayEvent *ev, ReplaySpot *spot, ReplayZone *zone)
{
    CourseAreas *ar = g_mapManager.Areas();
    int i;

    for (i = 0; ev[i].time >= 0.0f; i++) {
        if (ev[i].mode == 2) {
            ReplaySpot *p = (ReplaySpot *)(ev[i].sub * (int)sizeof(ReplaySpot) + (int)spot);
            float d;
            if (p->dist < 0.0f) {
                d = ar->FindNearestPoint(p->x, p->z);
                spot[ev[i].sub].dist = d;
            } else {
                d = ar->WrapDistance(p->dist);
                p->dist = d;
            }
        } else if (ev[i].mode == 5) {
            ReplayZone *p = (ReplayZone *)(ev[i].sub * (int)sizeof(ReplayZone) + (int)zone);
            if (p->d0 < 0.0f) {
                float d = ar->FindNearestPoint(p->x0, p->z0);
                zone[ev[i].sub].d0 = d;
                d = ar->FindNearestPoint(zone[ev[i].sub].x1, zone[ev[i].sub].z1);
                zone[ev[i].sub].d1 = d;
            } else if (p->d1 < 0.0f) {
                p->d0 = ar->WrapDistance(p->d0);
                zone[ev[i].sub].d1 = zone[ev[i].sub].d0;
            }
        }
    }
}

/* @implements 0x07e568 us PlaceCameraTracks
   WHAT IT DOES: Places the recording's camera tracks on the course: a track's start distance
   comes from its start position (kind 0) or its z (kind 1), and its end distance copies the
   start (no end) or comes from the end position (kind 0) or its z (kind 1). */
extern "C" void PlaceCameraTracks(Replay *r, ReplayTrackRef *list)
{
    CourseAreas *ar = g_mapManager.Areas();
    int i;

    for (i = 0; list[i].time >= 0.0f; i++) {
        ReplayTrack *t = (ReplayTrack *)(list[i].off + (int)r->info);
        if (t->d0 < 0.0f) {
            float d;
            if (t->startKind == 0) {
                d = ar->FindNearestPoint(t->x0, t->z0);
                t->d0 = d;
            } else if (t->startKind == 1) {
                d = t->z0;
                t->d0 = d;
            }
            if (t->d1 < 0.0f) {
                if (t->endKind != 0) {
                    if (t->endKind2 == 0) {
                        d = ar->FindNearestPoint(t->x1, t->z1);
                        t->d1 = d;
                    } else if (t->endKind2 == 1) {
                        d = t->z1;
                        t->d1 = d;
                    }
                } else {
                    t->d1 = t->d0;
                }
            }
        } else if (t->d1 < 0.0f) {
            t->d1 = t->d0;
        }
    }
}

/* @draft 0x07ea64 us PlayReplay
   WHAT IT DOES: The replay's frame: unless the game is paused, steps the object at +3304,
   runs the handler for the current replay kind and state, and copies the car display's
   value at +704 to +744. Then sets up the camera transform from the view's rotation (each
   angle normalised first) and position, and hands the resulting matrix to the view.
   REMAINING DIFFERENCE: 4 words in the handler call. Retail forms the entry address as (index *
   8 + this) + 3248 at the call and reloads the delta this-relative; this build keeps this + 3248
   in a3 from before the index arithmetic. A direct member access folds the 3248 away, an inline
   method on the sub-object differs more. w81: retail's shape is get_inner_reference's split,
   (this + idx*8) + 3248 with the small remainder in the load (Learned 1 of the w81 handover),
   un-folded in the vbit/pfn block where three loads share it and folded (3260) in the single-use
   delta load before the call. The direct form (checked again) folds all three, so something
   keeps combine off the first block's address in retail; not identified. */
extern "C" void PlayReplay(Replay *r)
{
    if (!g_mainLoopJob->pauseMenuOpen && !g_mainLoopJob->paused) {
        r->shake.Update();
        ReplayModes *md = &r->modes;
        (r->*md->handler[r->kind][r->state])();
        if (r->drawView2)
            r->drawView2->followDistance = r->drawView2->coursePos;
    }
    SetCamera(r->param.view);
}
