/* StreamState.h: whether streams may be started (src/sound/StreamState.cpp). */
#ifndef RR_SOUND_STREAMSTATE_H
#define RR_SOUND_STREAMSTATE_H

#include "rr/rr_types.h"

typedef struct StreamConfig {
    int32_t bufferSize;
    int32_t unusedSize;
    int32_t bufferFlag;
} StreamConfig;
RR_SIZE32(StreamConfig, 0xc);

typedef struct CStreamState {
    int32_t ready;
    uint8_t work[264];
} CStreamState;
RR_SIZE32(CStreamState, 0x10c);

extern const StreamConfig g_streamConfig;
extern CStreamState *g_streamState;             /* the stream manager's */

void CStreamState_Init(CStreamState *self);
int CStreamState_Start(CStreamState *self);

#endif
