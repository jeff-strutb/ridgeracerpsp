/* The standard sequence states object file (retail 0x039de0 to 0x03a2fc). The race states the
   standard sequences share through their state tables: the race itself, the countdown and the
   replay. Each frame they update the race information, the cars, the race sound, the music and
   the cameras, skip what a paused game must not run, and move to the next state when the
   information says so. */

extern "C" {
void ResetRaceCounterDup(void);
void StepReplay(void *);
int StepOpening(void *);
void StepViews(int a, void *v0, void *v1, int n);
void StopRadioSpeech(void *) __asm__("_ZN5Radio10CInterface10StopSpeechEv");
void UpdateRadio(void *) __asm__("_ZN5Radio10CInterface6UpdateEv");
void StopRadioBeforeStart(void *) __asm__("_ZN5Radio10CInterface15StopBeforeStartEv");
void UpdateStreamManager(void *);
void StepDjEventTimed(void *);
void StepDjEvent(void *);
void StepCars(void *);
int CarJobCtrlPSPGetMyCar(void *ctrl, int i) __asm__("_ZN14CCarJobCtrlPSP8GetMyCarEi");
void DrawRaceView(int a, void *v0, void *v1, void *ctrl, int car) __asm__("_Z12DrawRaceViewiP4ViewS0_P11CCarJobCtrlP7RaceCar");
void DrawRaceOverlay(void) __asm__("_Z15DrawRaceOverlayv");
}
extern char g_radioInterface[];
extern char g_streamManager[];

/* The main loop's pause flags. */
struct MainLoopJobView {
    char m0[11];
    bool pauseMenuOpen;
    bool paused;
    unsigned char m13;
    bool catchUp;
    bool Paused() { return pauseMenuOpen || paused; }
};
extern MainLoopJobView *g_mainLoopJob;

/* The race sound. */
struct CRaceSound {
    char m0[548];
    float fade;     /* the race volume, faded out once the race has ended */
    void Update(int n);
};
extern CRaceSound g_raceSound;

namespace Fj {
/* The race 2D overlay in use (src/race/Race2DBase.cpp). */
class CRace2DBase {
public:
    virtual ~CRace2DBase();
    virtual int Begin(int a, int b);
    virtual int End(int a);
    virtual int Step();
    virtual void Draw();
    void StartFadeIn(int frames);
    void StartFadeOut(int frames);
};
}
extern Fj::CRace2DBase *g_currentOverlay;

/* The race information. */
class CInfo {
public:
    virtual ~CInfo();
    virtual int Step();
    virtual void Update();
    virtual void Finish();
    virtual void StepInputProxy();
    char m4[44];
    int fadeOut;
    char m52[20];
    int resultPulse;
    int started;
};

/* One view of the race. */
struct View {
    char m0[664];
    int cameraCut;     /* set when the camera jumps: the race sound then gives the listener no speed */
    char m668[84];
};

namespace RacePSP {
class CSequenceBase {
public:
    virtual ~CSequenceBase();
    void SendFirstRaceMessage();
    void SendSecondRaceMessage();
    char *sequenceRow;
    int m8;
    int sequenceNumber;
    int seed;
    int mode;
    int m24;
    int sent;
    void *carCtrl;
    View *views;
    CInfo *info;
    int m44;
    void *djEvent;
    void *cameraControl;
    int state;
    int valueKeptAtEnd;
    int m64;
    int result;
    int m72;
    int m76;
};

class CSequenceStandard : public CSequenceBase {
public:
    virtual ~CSequenceStandard() {}
    int RaceState();
    int CountdownState();
    int ReplayState();
    void Cameras()
    {
        if (!g_mainLoopJob->catchUp && state) {
            DrawRaceView(0, views, &views[1], carCtrl, CarJobCtrlPSPGetMyCar(carCtrl, 0));
            DrawRaceOverlay();
        }
    }
};
}

using namespace RacePSP;

/* @implements 0x039de0 us _ZN7RacePSP17CSequenceStandard9RaceStateEv
   WHAT IT DOES: The race state: sends the second race message (outside replays), updates the
   race information, the cars and the cameras unless paused, takes the race information's
   result, fades the sound once at the race's end, updates the music, the race sound and the
   cars, and goes idle with the result when there is one; then updates the race cameras. */
int CSequenceStandard::RaceState()
{
    int r = 0;

    if (mode != 2)
        SendSecondRaceMessage();
    info->started = 0;
    views[0].cameraCut = 0;
    views[1].cameraCut = 0;
    if (!g_mainLoopJob->Paused() && info->resultPulse == 0)
        info->StepInputProxy();
    if (!g_mainLoopJob->Paused() && info->resultPulse == 0)
        StepCars(carCtrl);
    if (!g_mainLoopJob->Paused())
        r = info->Step();
    ResetRaceCounterDup();
    if (info->resultPulse < 2)
        StepReplay(cameraControl);
    if (!g_mainLoopJob->Paused())
        StepViews(0, views, &views[1], info->resultPulse);
    {
        int end = info->fadeOut;
        info->fadeOut = 0;
        if (end) {
            g_currentOverlay->StartFadeOut(3000);
            g_raceSound.fade = 0.99f;
        }
    }
    if (g_mainLoopJob->Paused())
        StopRadioSpeech(g_radioInterface);
    else
        UpdateRadio(g_radioInterface);
    UpdateStreamManager(g_streamManager);
    g_raceSound.Update(info->resultPulse);
    if (!g_mainLoopJob->Paused())
        info->Update();
    StepDjEventTimed(djEvent);
    if (r) {
        result = r;
        state = 0;
    }
    Cameras();
    return 0;
}

/* @implements 0x03a06c us _ZN7RacePSP17CSequenceStandard14CountdownStateEv
   WHAT IT DOES: The countdown state: sends the first race message, updates the cars and the
   countdown, the views' cameras, the music and the start lights, and steps to the next state
   when the countdown says so (starting the race music when it is over); then updates the race
   cameras. */
int CSequenceStandard::CountdownState()
{
    SendFirstRaceMessage();
    views[0].cameraCut = 0;
    views[1].cameraCut = 0;
    ResetRaceCounterDup();
    int step = StepOpening(cameraControl);
    StepViews(0, views, &views[1], 0);
    if (g_mainLoopJob->Paused())
        StopRadioSpeech(g_radioInterface);
    else
        UpdateRadio(g_radioInterface);
    UpdateStreamManager(g_streamManager);
    StepDjEvent(djEvent);
    if (step) {
        state++;
        if (step == 2)
            StopRadioBeforeStart(g_radioInterface);
    }
    Cameras();
    return 0;
}

/* @implements 0x03a19c us _ZN7RacePSP17CSequenceStandard11ReplayStateEv
   WHAT IT DOES: The replay state: updates the race information (whose answer ends the replay),
   the cars, the replay, the cameras, the music and the race sound, and the information's view
   unless paused; at the end goes idle, otherwise clears the result and steps on; then updates
   the race cameras. */
int CSequenceStandard::ReplayState()
{
    views[0].cameraCut = 0;
    views[1].cameraCut = 0;
    int done = info->Step();
    ResetRaceCounterDup();
    StepReplay(cameraControl);
    StepViews(0, views, &views[1], 0);
    if (g_mainLoopJob->Paused())
        StopRadioSpeech(g_radioInterface);
    else
        UpdateRadio(g_radioInterface);
    UpdateStreamManager(g_streamManager);
    g_raceSound.Update(0);
    if (!g_mainLoopJob->Paused())
        info->Update();
    if (done)
        state = 0;
    else {
        result = 0;
        state++;
    }
    Cameras();
    return 0;
}
