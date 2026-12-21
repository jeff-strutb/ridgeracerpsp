/* The stream manager object files (retail 0x095c1c to 0x095cb8 and 0x095f84 to 0x0961e0): the
   stream library's state (Stream::CStreamState), started with the stream loop callback, and
   the manager that creates and deletes the state and the stream data (one global object).
   The manager also prints the background music's disc and track for debugging. */

void SoundDebugPrint(const char *fmt, ...);
void OnStreamLoop(int ch);
void ResetStreamLoops();

extern "C" {
int f_110e54(int);
void f_1114f0(int, int, int, int);
void f_111554(void);
void f_111b04(void *work, int n);
int f_1112a8(void (*callback)(int), int);
void DebugPrint(void *screen, int x, int y, int z, int color, const char *fmt, ...);
}

/* The stream library's set up values. */
struct StreamConfig {
    int bufferSize;
    int m4;
    int m8;
};
extern const StreamConfig g_streamConfig = { 0x20000, 0, 1 };

extern char g_debugText[];

namespace Stream {

/* The background music player (Bgm.cpp). */
class CBgm {
public:
    int GetTrackGroup();
    int GetTrackPlaceInGroup();
    int CheckDisc();
    int RetryPauseOff();
};

class CStreamState {
public:
    CStreamState();
    int Start();
    void f_095cb0();

    int ready;
    char work[264];
};

/* The stream data (StreamData.cpp). */
class CStreamData {
public:
    CStreamData();
    ~CStreamData();
    void *packs[2];
};

/* @implements 0x095c1c us _ZN6Stream12CStreamStateC2Ev
   WHAT IT DOES: Makes the state, marked ready (base object constructor). */
/* @implements 0x095c28 us _ZN6Stream12CStreamStateC1Ev
   WHAT IT DOES: The same (complete object constructor). */
CStreamState::CStreamState()
{
    ready = 1;
}

/* @implements 0x095c34 us _ZN6Stream12CStreamState5StartEv
   WHAT IT DOES: Starts the sound library's streaming: its set up values, its work area,
   cleared loop counters and the loop callback. Returns 0. */
int CStreamState::Start()
{
    f_110e54(1);
    f_1114f0(0, g_streamConfig.bufferSize, g_streamConfig.m4, g_streamConfig.m8);
    f_111554();
    f_111b04(work, 1);
    ResetStreamLoops();
    f_1112a8(OnStreamLoop, 0);
    ready = 1;
    return 0;
}

/* @implements 0x095cb0 us f_095cb0
   WHAT IT DOES: Nothing. */
void CStreamState::f_095cb0()
{
}

}

extern Stream::CBgm g_bgm;

using Stream::CStreamState;
using Stream::CStreamData;

CStreamData *g_streamData;
CStreamState *g_streamState;

class CStreamManager {
public:
    CStreamManager();
    ~CStreamManager() {}
    int Create();
    void UpdateBgm();
    void Delete();

    CStreamState *state;
    CStreamData *data;
};

/* @implements 0x095f84 us _ZN14CStreamManagerC2Ev
   WHAT IT DOES: Makes the manager with nothing created (base object constructor). */
/* @implements 0x095f90 us _ZN14CStreamManagerC1Ev
   WHAT IT DOES: The same (complete object constructor). */
CStreamManager::CStreamManager()
{
    data = 0;
    state = 0;
}

/* @draft 0x095f9c us _ZN14CStreamManager6CreateEv
   WHAT IT DOES: Creates the stream state and the stream data and marks the state ready.
   Returns 1.
   Remaining difference: retail keeps each global's full address in s1 (built before the new)
   and both new results in s0, and shares one li 1 for the store and the result; here the
   first global is stored through its %lo, the objects use other saved registers and the 1
   is loaded twice. Pointer locals for the two globals (`T **ps = &D; *ps = new T;`) change
   nothing: cse folds them back to constants. */
int CStreamManager::Create()
{
    g_streamState = new CStreamState;
    g_streamData = new CStreamData;
    state = g_streamState;
    data = g_streamData;
    return state->ready = 1;
}

/* @implements 0x096048 us _ZN14CStreamManager9UpdateBgmEv
   WHAT IT DOES: Prints the background music's disc and track, then updates the player. */
void CStreamManager::UpdateBgm()
{
    int disc = g_bgm.GetTrackGroup();
    int track = g_bgm.GetTrackPlaceInGroup();
    DebugPrint(g_debugText, 8192, 2, 20, 0xffffff, "BGM: DISC[%d] TRACK[%d]", disc, track + 1);
    g_bgm.CheckDisc();
    g_bgm.RetryPauseOff();
}

/* @implements 0x0960cc us _ZN14CStreamManager6DeleteEv
   WHAT IT DOES: Deletes the stream data and the stream state and clears the manager. */
void CStreamManager::Delete()
{
    delete g_streamData;
    if (g_streamState)
        delete g_streamState;
    g_streamState = 0;
    g_streamData = 0;
    state = 0;
    data = 0;
}

/* The stream manager the game uses. */
CStreamManager g_streamManager;

/* @implements 0x09615c us __static_initialization_and_destruction_0
   WHAT IT DOES: Constructs the global stream manager at startup (its destructor does
   nothing). */
/* @implements 0x0961a0 us _GLOBAL__I_
   WHAT IT DOES: Startup entry of the object file's static data. */
/* @implements 0x0961c0 us _GLOBAL__D_
   WHAT IT DOES: Shutdown entry of the object file's static data. */
