/* Race2DAvPlayer.h: CRace2DAvPlayer, the 2D picture while a movie plays. */
#ifndef RACE_RACE2DAVPLAYER_H
#define RACE_RACE2DAVPLAYER_H

#include "race/Race2DBase.h"
#include "rr/rr_types.h"

typedef struct CRace2DAvPlayer {
    CRace2DBase base;
    int32_t unread63c;
} CRace2DAvPlayer;
RR_SIZE32(CRace2DAvPlayer, 0x640);

extern const CRace2DBaseVtbl CRace2DAvPlayer_vtbl;
extern CRace2DAvPlayer g_race2DAvPlayer;

void CRace2DAvPlayer_Init(CRace2DAvPlayer *self);
void CRace2DAvPlayer_Fini(CRace2DBase *self);
void CRace2DAvPlayer_Delete(CRace2DBase *self);
int32_t CRace2DAvPlayer_Begin(CRace2DBase *self, int32_t a, int32_t b);
int32_t CRace2DAvPlayer_End(CRace2DBase *self);
int32_t CRace2DAvPlayer_Step(CRace2DBase *self);
void CRace2DAvPlayer_Draw(CRace2DBase *self);

#endif
