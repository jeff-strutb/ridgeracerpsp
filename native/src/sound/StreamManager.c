/* The manager that makes and deletes the streams' state and the music pack's data, and steps the
   music's own checks. */
#include <stdlib.h>

#include "sound/Bgm.h"
#include "sound/StreamManager.h"

CStreamManager g_streamManager;
CStreamData *g_streamData;
CStreamState *g_streamState;

/* @from 0x095f84 0x095f90
   Makes the manager with nothing created. */
void CStreamManager_Init(CStreamManager *self)
{
    self->data = 0;
    self->state = 0;
}

/* @from 0x095f9c
   Creates the stream state and the stream data and marks the state ready. */
void CStreamManager_Create(CStreamManager *self)
{
    g_streamState = malloc(sizeof *g_streamState);
    CStreamState_Init(g_streamState);
    g_streamData = malloc(sizeof *g_streamData);
    CStreamData_Init(g_streamData);
    self->state = g_streamState;
    self->data = g_streamData;
    self->state->ready = 1;
}

/* @from 0x096048
   The music's checks of a frame: the drive, and a pause that could not be ended yet. */
void CStreamManager_UpdateBgm(CStreamManager *self)
{
    CBgm_CheckDisc(&g_bgm);
    CBgm_RetryPauseOff(&g_bgm);
}

/* @from 0x0960cc
   Deletes the stream data and the stream state and clears the manager. */
void CStreamManager_Delete(CStreamManager *self)
{
    if (g_streamData) {
        CStreamData_Fini(g_streamData);
        free(g_streamData);
    }
    free(g_streamState);
    g_streamState = 0;
    g_streamData = 0;
    self->state = 0;
    self->data = 0;
}

