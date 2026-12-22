/* The Swg overlay (retail 0x017968 to 0x017bd4): the scene object that shows the "Swg" scene
   with its "SwgTex" textures over the race, started and stopped with the race effects, and
   polled each frame for the message it produces. Also the empty setup of the race setup's car
   slots and the accessor of the overlay object. */

extern "C" {
void _ZN6Select10CPauseMenuC1Ev(void *);
void _ZN6Select10CPauseMenuD1Ev(void *);
void _ZN6Select14CPauseMenuDataC1Ev(void *);
void _ZN6Select14CPauseMenuDataD1Ev(void *);
void MenuVoiceCloseStub(void);
}

/* The two players' cars of the race setup. */
struct Slot {
    int a;
    int b;
};
struct Cars {
    Slot e[2];
    void PlayerCarsSetupStub();
};

/* A message read from the overlay (made and destroyed by the message code). */
struct SwgMessage {
    int m0;
    int m4;
    int value;
    char m12[20];
    SwgMessage() { _ZN6Select14CPauseMenuDataC1Ev(this); }
    ~SwgMessage() { _ZN6Select14CPauseMenuDataD1Ev(this); }
    void Init();
};

/* The overlay scene object (made and destroyed by the scene code). */
class CSwg {
public:
    char m0[0x3f0];
    CSwg() { _ZN6Select10CPauseMenuC1Ev(this); }
    ~CSwg() { _ZN6Select10CPauseMenuD1Ev(this); }
    int Step();
    void RestartMovie();
    void SetMessageText(int a, int b);
    void GetSettings(SwgMessage *m, int a);
    void Setup(int scene, int tex);
    void Close();
};

/* The part of the sequence manager used here: it finds a scene by name. */
class CSequence {
public:
    int FindNamedData(const char *name);
};

/* The part of the screen object used here. */
struct Screen {
    int m0[2];
    int text;     /* the message text file (ScreenMgr::text) */
    int textTex;  /* its textures (ScreenMgr::textTex) */
};

extern CSequence g_sequence;
extern Screen g_screenManager;
extern bool g_swgOverlayRunning;
extern unsigned char g_swgMessageTaken;

CSwg g_swgOverlay;

/* @implements 0x017968 us PlayerCarsSetupStub
   WHAT IT DOES: Sets up the race setup's car slots: nothing to do. */
void Cars::PlayerCarsSetupStub()
{
}

/* @implements 0x017970 us _Z13GetSwgOverlayv
   WHAT IT DOES: Returns the overlay object. */
CSwg *GetSwgOverlay()
{
    return &g_swgOverlay;
}

/* @implements 0x01797c us _Z15StartSwgOverlayv
   WHAT IT DOES: Starts the overlay once: finds the "Swg" scene and its "SwgTex" textures in
   the sequence manager, loads them into the overlay and places it on the screen. */
void StartSwgOverlay()
{
    if (g_swgOverlayRunning)
        return;
    g_swgOverlayRunning = 1;
    g_swgMessageTaken = 0;
    int scene = g_sequence.FindNamedData("Swg");
    int tex = g_sequence.FindNamedData("SwgTex");
    g_swgOverlay.Setup(scene, tex);
    g_swgOverlay.SetMessageText(g_screenManager.text, g_screenManager.textTex);
}

/* @implements 0x017a20 us _Z14StepSwgOverlayv
   WHAT IT DOES: One frame of the overlay: after a message was taken last frame it lets the
   overlay go on; then, when the overlay has a message ready, reads it and returns its value
   (0 when there is none). */
int StepSwgOverlay()
{
    int r;

    if (g_swgMessageTaken) {
        g_swgMessageTaken = 0;
        g_swgOverlay.RestartMovie();
    }
    if (!g_swgOverlay.Step())
        return 0;
    SwgMessage m;
    m.Init();
    g_swgOverlay.GetSettings(&m, 0);
    r = m.value;
    g_swgMessageTaken = 1;
    return r;
}

/* @implements 0x017ad8 us _Z14StopSwgOverlayv
   WHAT IT DOES: Stops the overlay when it is running and frees its scene. */
void StopSwgOverlay()
{
    if (!g_swgOverlayRunning)
        return;
    g_swgOverlayRunning = 0;
    g_swgOverlay.Close();
    MenuVoiceCloseStub();
}

/* @implements 0x017b18 us __static_initialization_and_destruction_0
   WHAT IT DOES: Builds the overlay object at program start and tears it down at exit. */

/* @implements 0x017b94 us _GLOBAL__I_
   WHAT IT DOES: The program-start hook that builds the overlay object. */

/* @implements 0x017bb4 us _GLOBAL__D_
   WHAT IT DOES: The program-exit hook that tears it down. */
