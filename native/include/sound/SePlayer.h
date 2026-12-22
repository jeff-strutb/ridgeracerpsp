/* SePlayer.h: the sound effect player: sixteen channels, taken in turn (src/sound/SePlayer.cpp). */
#ifndef RR_SOUND_SEPLAYER_H
#define RR_SOUND_SEPLAYER_H

#include "sound/NuSound.h"

typedef struct CSePlayer {
    int32_t  loads;             /* banks loaded, less one */
    int32_t  word4;             /* set by SetPlayerWord4 and 8, read by nobody */
    int32_t  word8;
    float    setToOne12;
    int32_t  cleared16;
    int32_t  cleared20;
    SoundReq ch[16];
    int32_t  last;              /* the channel used last */
} CSePlayer;
RR_SIZE32(CSePlayer, 0x25c);
RR_OFF32(CSePlayer, ch, 0x18);

extern CSePlayer g_sePlayer;

CSePlayer *GetSePlayer(void);
void CSePlayer_InitObject(CSePlayer *self);     /* the constructor */
void CSePlayer_Fini(CSePlayer *self);
int CSePlayer_Init(CSePlayer *self);
int CSePlayer_Reset(CSePlayer *self);
uint16_t CSePlayer_LoadBank(CSePlayer *self, const char *name);
void CSePlayer_ReleaseBank(CSePlayer *self);
int CSePlayer_SetPlayerWord4(CSePlayer *self, int v);
int CSePlayer_SetPlayerWord8(CSePlayer *self, int v);
/* Both return the channel, or -1 when all are busy. */
int CSePlayer_PlayByHandle(CSePlayer *self, int bank, int snd, float vol);
int CSePlayer_PlayByName(CSePlayer *self, int bank, int snd, float vol);
int CSePlayer_StopChannel(CSePlayer *self, int i);
int CSePlayer_StopAll(CSePlayer *self);
int CSePlayer_SetChannelVolume(CSePlayer *self, int i, float vol);
void CSePlayer_SetAllVolume(CSePlayer *self, float vol);
int CSePlayer_IsChannelFree(CSePlayer *self, int i);
int CSePlayer_FindFreeChannel(CSePlayer *self);
int CSePlayer_CountPlaying(CSePlayer *self);
/* The first bank slot with no bank loaded. */
int FindUnreadySoundBank(void);

#endif
