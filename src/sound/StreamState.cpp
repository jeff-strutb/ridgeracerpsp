/* The stream state object file (retail 0x095c1c to 0x095cb8): the stream library's state
   (Stream::CStreamState), started with the stream loop callback. */

void OnStreamLoop(int ch);
void ResetStreamLoops();

extern "C" {
int InitDiscStreams(int);
void SetStreamBuffers(int, int, int, int);
void AllocStreamBuffers(void);
void StreamSetWorkAreaStub(void *work, int n);
int SetStreamLoopCallback(void (*callback)(int), int);
}

/* The stream library's set up values. */
struct StreamConfig {
    int bufferSize;
    int unusedSize;
    int bufferFlag;
};
extern const StreamConfig g_streamConfig = { 0x20000, 0, 1 };

namespace Stream {

class CStreamState {
public:
    CStreamState();
    int Start();
    void StreamStateEmptyHook();

    int ready;
    char work[264];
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
    InitDiscStreams(1);
    SetStreamBuffers(0, g_streamConfig.bufferSize, g_streamConfig.unusedSize, g_streamConfig.bufferFlag);
    AllocStreamBuffers();
    StreamSetWorkAreaStub(work, 1);
    ResetStreamLoops();
    SetStreamLoopCallback(OnStreamLoop, 0);
    ready = 1;
    return 0;
}

/* @implements 0x095cb0 us StreamStateEmptyHook
   WHAT IT DOES: Nothing. */
void CStreamState::StreamStateEmptyHook()
{
}

}
