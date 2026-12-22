/* The stream manager object file (retail 0x095f84 to 0x0961e0): the manager that creates and
   deletes the stream library's state (StreamState.cpp) and the stream data (one global object).
   It also prints the background music's disc and track for debugging. */

void SoundDebugPrint(const char *fmt, ...);

extern "C" {
void DebugPrint(void *screen, int x, int y, int z, int color, const char *fmt, ...);
}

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

/* The stream library's state (StreamState.cpp). */
class CStreamState {
public:
    CStreamState();
    int Start();
    void StreamStateEmptyHook();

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
    void Create();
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

/* @implements 0x095f9c us _ZN14CStreamManager6CreateEv
   WHAT IT DOES: Creates the stream state and the stream data and marks the state ready. */
void CStreamManager::Create()
{
    g_streamState = new CStreamState;
    g_streamData = new CStreamData;
    state = g_streamState;
    data = g_streamData;
    state->ready = 1;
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
