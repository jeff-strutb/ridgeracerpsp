/* MenuVoice.h: the voice of the menus (src/sound/MenuVoice.cpp). */
#ifndef RR_SOUND_MENUVOICE_H
#define RR_SOUND_MENUVOICE_H

#include "sound/SePlayer.h"

typedef struct CMenuVoice {
    int32_t clearedOnPlay;
    int32_t set;                /* the bank's number */
} CMenuVoice;
RR_SIZE32(CMenuVoice, 8);

extern CMenuVoice g_menuVoice;
extern CSePlayer *g_menuVoiceSePlayer;

CMenuVoice *CMenuVoice_Get(void);
/* ev 0 to 34. Returns the player's channel, or -1. */
int CMenuVoice_PlayEvent(CMenuVoice *self, int ev);
void CMenuVoice_StopVoices(CMenuVoice *self);   /* nobody calls it */
int CMenuVoice_PickSound(CMenuVoice *self, int ev);

#endif
