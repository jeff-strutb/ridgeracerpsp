/* SeBank.h: the eleven effects of the Rally-X game (src/sound/SeBank.cpp). */
#ifndef RR_SOUND_SEBANK_H
#define RR_SOUND_SEBANK_H

#include "sound/SePlayer.h"

typedef struct CSeBank {
    int32_t bank;
    CSePlayer *player;
    uint8_t enabled[11];
    float   masterVolume;
} CSeBank;
RR_SIZE32(CSeBank, 0x18);

extern CSeBank g_seBank;

void CSeBank_InitObject(CSeBank *self);         /* the constructor */
void CSeBank_Fini(CSeBank *self);
CSeBank *CSeBank_GetInstance(void);
void CSeBank_Shutdown(void);
void CSeBank_Init(CSeBank *self);
void CSeBank_Reset(CSeBank *self);
int CSeBank_Play(CSeBank *self, int se);        /* 0 to 10; returns the player's channel or -1 */
/* i: a channel CSeBank_Play returned. The original's declarations leave it out. */
int CSeBank_StopChannel(CSeBank *self, int i);
int CSeBank_StopAll(CSeBank *self);
int CSeBank_SetChannelVolume(CSeBank *self, int i, float volume);
int CSeBank_IsChannelFree(CSeBank *self, int i);
void CSeBank_EnableEffect(CSeBank *self, int se);
void CSeBank_DisableEffect(CSeBank *self, int se);
void CSeBank_EnableAll(CSeBank *self);
void CSeBank_DisableAll(CSeBank *self);
void CSeBank_SetVolume(CSeBank *self, float volume);
float CSeBank_GetVolume(CSeBank *self);
int CSeBank_GetVoiceForEffect(CSeBank *self, int se);

#endif
