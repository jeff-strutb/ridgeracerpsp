/* Sound.h: CSound, the sound system the rest of the game sees (src/sound/Sound.cpp): its start, the
   banks in it, its step and the volumes of the options. */
#ifndef RR_SOUND_SOUND_H
#define RR_SOUND_SOUND_H

#include "sound/NuSound.h"
#include "sound/SoundBank.h"

typedef struct CSound {
    int32_t count;              /* the last bank pushed; -10 once all of them are ready */
    int32_t top;                /* the last bank of the stack, -1 none */
    int32_t state[64];          /* 0 free, 1 pushed, 4 ready */
    BankHeader *hd[64];
    const BankData *bd[64];
    float   volume[8];          /* the mixer's own, which the options scale */
} CSound;
RR_SIZE32(CSound, 0x328);
RR_OFF32(CSound, hd, 0x108);
RR_OFF32(CSound, volume, 0x308);

/* CSound_SetVolumePercent */
enum { VOLUME_MUSIC, VOLUME_EFFECTS, VOLUME_VOICE, VOLUME_MASTER, VOLUME_BUS_10, VOLUME_BUS_11, VOLUME_BUS_14, VOLUME_BUS_15 };

extern CSound g_sound;
extern int32_t g_soundUpdateTick;
extern int32_t g_soundExtraMs;                  /* added to the next step's time */

/* Makes the sound area's global objects (the original's static constructors): the music and stream
   managers, the voices, the DJ, the menu music. Call it once, before anything else of sound/. */
void Sound_InitStatics(void);

/* config: the mixer's configuration, a text ("SndCnfg" of SoundCommonHD); NULL reads it from the
   disc's folder. */
void CSound_Start(CSound *self, const char *config);
/* hd and bd: a bank's converted header and samples, which must stay. out may be NULL. */
int CSound_PushBank(CSound *self, BankHeader *hd, const BankData *bd, int is3d, uint16_t *out);
void CSound_PopBank(CSound *self);
void CSound_PopAllBanks(CSound *self);
void CSound_ClearBankInfo(CSound *self, SoundReq *info);
void CSound_Update(CSound *self);               /* once a frame */
void CSound_SetVolumePercent(CSound *self, int which, int percent);
float CSound_GetVolume(CSound *self, int which);        /* VOLUME_MUSIC to VOLUME_VOICE */
void *CSound_ReadFile(CSound *self, const char *name);  /* malloc'd */
int CSound_LoadBank(CSound *self, const char *name, int is3d, uint16_t *out);

#endif
