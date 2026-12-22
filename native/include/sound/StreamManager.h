/* StreamManager.h: the owner of the stream state and the music pack (src/sound/StreamManager.cpp). */
#ifndef RR_SOUND_STREAMMANAGER_H
#define RR_SOUND_STREAMMANAGER_H

#include "sound/StreamData.h"
#include "sound/StreamState.h"

typedef struct CStreamManager {
    CStreamState *state;
    CStreamData  *data;         /* CStreamData_SetPackHeader gives it the file "BgmHeader" */
} CStreamManager;
RR_SIZE32(CStreamManager, 8);

extern CStreamManager g_streamManager;

void CStreamManager_Init(CStreamManager *self);
void CStreamManager_Create(CStreamManager *self);
/* Once a frame: the race music's own step. */
void CStreamManager_UpdateBgm(CStreamManager *self);
void CStreamManager_Delete(CStreamManager *self);

#endif
