/* What plays one of the DJ's sound files: a tone of the voice bank in use, on two voices at once. */
#include <stdlib.h>

#include "sound/RadioInterface.h"
#include "sound/RadioStream.h"

/* @from 0x0f970c 0x0f9778
   Creates the two voice channels. */
void CRadioStream_Init(CRadioStream *self)
{
    self->primary = malloc(sizeof *self->primary);
    CVoice_Init(self->primary);
    self->secondary = malloc(sizeof *self->secondary);
    CVoice_Init(self->secondary);
}

/* @from 0x0f97e4 0x0f9844
   Deletes the two voice channels. */
void CRadioStream_Fini(CRadioStream *self)
{
    free(self->primary);
    self->primary = 0;
    free(self->secondary);
    self->secondary = 0;
}

/* @from 0x0f98a4
   Starts a sound file, a tone of the bank that holds the table's voice, on both voices. */
int CRadioStream_LoadFile(CRadioStream *self, int table, int file)
{
    uint16_t bank = (uint16_t)CRadioInterface_GetVoiceBank(&g_radioInterface, table);
    CVoice_KeyOnHandle(self->secondary, bank, file);
    return CVoice_KeyOnHandle(self->primary, bank, file);
}

/* @from 0x0f990c
   Starting the stream: nothing to do, returns 0. */
int CRadioStream_Start(CRadioStream *self)
{
    return 0;
}

/* @from 0x0f9914
   Stops both voice channels. */
void CRadioStream_Stop(CRadioStream *self)
{
    CVoice_KeyOff(self->secondary);
    CVoice_KeyOff(self->primary);
}

/* @from 0x0f9944
   Pauses the voice output. */
int CRadioStream_Pause(CRadioStream *self)
{
    return CVoiceMgr_SetPauseOn();
}

/* @from 0x0f9960
   Resumes the voice output. */
int CRadioStream_Resume(CRadioStream *self)
{
    return CVoiceMgr_SetPauseOff();
}

/* @from 0x0f997c
   Setting up a stream channel: nothing to do, returns 0. */
int CRadioStream_SetupChannel(CRadioStream *self, int ch, int b)
{
    return 0;
}

/* @from 0x0f9984
   Choosing a stream channel: nothing to do, returns 0. */
int CRadioStream_SelectChannel(CRadioStream *self, int ch)
{
    return 0;
}

/* @from 0x0f998c
   Tells whether the first voice channel has finished. */
int CRadioStream_IsFinished(CRadioStream *self)
{
    return CVoice_IsFinished(self->primary);
}

/* @from 0x0f99a8
   Tells whether the stream is ready: always 1. */
int CRadioStream_IsReady(CRadioStream *self)
{
    return 1;
}

/* @from 0x0f99b0
   Taking a preloaded file: nothing to do, returns 0. */
int CRadioStream_TakePreload(CRadioStream *self, int file, int r)
{
    return 0;
}

/* @from 0x0f99b8
   Tells whether files are preloaded: always 0. */
int CRadioStream_HasPreload(CRadioStream *self)
{
    return 0;
}

/* @from 0x0f99c0
   The preloaded copy of a file: always 0 (none). */
int CRadioStream_GetPreload(CRadioStream *self, int file)
{
    return 0;
}
