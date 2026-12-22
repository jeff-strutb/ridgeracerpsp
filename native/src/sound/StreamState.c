/* The state of the streams: whether they may be started. */
#include "sound/StreamChannels.h"
#include "sound/StreamState.h"

/* The library's set up values. */
const StreamConfig g_streamConfig = {0x20000, 0, 1};

/* @from 0x095c1c 0x095c28
   Makes the state, marked ready. */
void CStreamState_Init(CStreamState *self)
{
    self->ready = 1;
}

/* @from 0x095c34
   Starts the library's streams with cleared loop counts and the loop callback. Returns 0. */
int CStreamState_Start(CStreamState *self)
{
    InitDiscStreams(1);
    SetStreamBuffers(0, g_streamConfig.bufferSize, g_streamConfig.unusedSize, g_streamConfig.bufferFlag);
    ResetStreamLoops();
    SetStreamLoopCallback(OnStreamLoop, 0);
    self->ready = 1;
    return 0;
}
