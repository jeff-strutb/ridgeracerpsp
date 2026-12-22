/* RaceVoice.h: the voice of the race events and the result screens (src/sound/RaceVoice.cpp). */
#ifndef RR_SOUND_RACEVOICE_H
#define RR_SOUND_RACEVOICE_H

#include "sound/SePlayer.h"

typedef struct CRaceVoice {
    int32_t set;                /* the bank's number */
    int32_t last;               /* the last event, 81 none */
    int32_t voice[2];           /* channels of the effect player, -1 none */
    int32_t frame;              /* of the last event */
} CRaceVoice;
RR_SIZE32(CRaceVoice, 0x14);

extern CRaceVoice g_raceVoice;
extern CSePlayer *g_raceVoiceSePlayer;

void CRaceVoice_Init(CRaceVoice *self);
CRaceVoice *CRaceVoice_Get(void);
void CRaceVoice_Reset(CRaceVoice *self);
void CRaceVoice_PlayEvent(CRaceVoice *self, int ev);
void CRaceVoice_StopVoices(CRaceVoice *self);
void CRaceVoice_StopAllSounds(CRaceVoice *self);
void CRaceVoice_ForgetLastEvent(CRaceVoice *self);
int CRaceVoice_PickSound(CRaceVoice *self, int ev);

#endif
