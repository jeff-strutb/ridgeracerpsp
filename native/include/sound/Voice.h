/* Voice.h: a sound somebody holds on to (src/sound/Voice.cpp): the library's voice calls with their
   errors turned into -1. */
#ifndef RR_SOUND_VOICE_H
#define RR_SOUND_VOICE_H

#include "sound/NuSound.h"

typedef struct CVoice {
    SoundReq base;
} CVoice;
RR_SIZE32(CVoice, 36);

void CVoice_Init(CVoice *self);
/* key: the bank's number and the tone in one word. */
int CVoice_KeyOn(CVoice *self, uint32_t key);
int CVoice_KeyOnID(CVoice *self, uint16_t bank, uint16_t tone);
int CVoice_KeyOnHandle(CVoice *self, uint16_t bank, uint16_t tone);
int CVoice_KeyOnIDVol(CVoice *self, uint16_t bank, uint16_t tone, float vol);
int CVoice_KeyOff(CVoice *self);
int CVoice_SetVol(CVoice *self, float vol);
int CVoice_SetPan(CVoice *self, int16_t pan);
int CVoice_SetPitch(CVoice *self, int16_t pitch);
int CVoice_SetVolPanPitch(CVoice *self, int16_t pan, int16_t pitch, float vol);
/* Moves the volume to vol over time ms. */
int CVoice_Fade(CVoice *self, int time, float vol);
int CVoice_FadeKeyOff(CVoice *self, int time);
int CVoice_FadeKeyOnID(CVoice *self, uint16_t bank, uint16_t tone, int time, float vol);
int CVoice_IsFinished(CVoice *self);

/* Every voice at once. */
int CVoiceMgr_SetPauseOn(void);
int CVoiceMgr_SetPauseOff(void);
int CVoiceMgr_KeyOffAll(void);

#endif
