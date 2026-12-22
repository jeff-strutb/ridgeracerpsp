/* RadioStream.h: what plays one of the DJ's sound files (src/sound/RadioStream.cpp, Radio::CStream).
   It was made for speech streamed from the disc; the game has all of it in sound banks, so most of
   its calls have nothing to do. Every line is played on two voices, for more volume. */
#ifndef RR_SOUND_RADIOSTREAM_H
#define RR_SOUND_RADIOSTREAM_H

#include "sound/Voice.h"

typedef struct CRadioStream {
    CVoice *primary;            /* its end is the end of the line */
    CVoice *secondary;
} CRadioStream;
RR_SIZE32(CRadioStream, 8);

void CRadioStream_Init(CRadioStream *self);
void CRadioStream_Fini(CRadioStream *self);
int CRadioStream_LoadFile(CRadioStream *self, int table, int file);
int CRadioStream_Start(CRadioStream *self);
void CRadioStream_Stop(CRadioStream *self);
int CRadioStream_Pause(CRadioStream *self);
int CRadioStream_Resume(CRadioStream *self);
int CRadioStream_SetupChannel(CRadioStream *self, int ch, int b);
int CRadioStream_SelectChannel(CRadioStream *self, int ch);
int CRadioStream_IsFinished(CRadioStream *self);
int CRadioStream_IsReady(CRadioStream *self);
int CRadioStream_TakePreload(CRadioStream *self, int file, int r);
int CRadioStream_HasPreload(CRadioStream *self);
int CRadioStream_GetPreload(CRadioStream *self, int file);

#endif
