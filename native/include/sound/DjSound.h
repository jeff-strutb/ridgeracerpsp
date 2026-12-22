/* DjSound.h: the title and speech banks of the menus (src/sound/DjSound.cpp). */
#ifndef RR_SOUND_DJSOUND_H
#define RR_SOUND_DJSOUND_H

#include "rr/rr_types.h"

typedef struct CDjSound {
    int16_t slot[3];            /* bank slots: the title, the voice, the music; -1 none */
} CDjSound;
RR_SIZE32(CDjSound, 6);

extern CDjSound g_menuDj;

void CDjSound_Init(CDjSound *self);
/* Asks for the package with the banks' samples in the player's language, "MenuDj_En_Free" ... */
void CDjSound_ReleaseLanguageData(CDjSound *self);
void CDjSound_Load(CDjSound *self);
void CDjSound_Free(CDjSound *self);
void CDjSound_OpenBanks(CDjSound *self);
void CDjSound_CloseBanks(CDjSound *self);

#endif
