/* SequenceAVPlayer.h: the sequence that plays a movie. */
#ifndef SEQUENCE_SEQUENCEAVPLAYER_H
#define SEQUENCE_SEQUENCEAVPLAYER_H

#include "sequence/SequenceStandard.h"

typedef struct CSequenceAVPlayer {
    CSequenceStandard base;
    int32_t fade;               /* from -9000, 50 a frame; 0 is the end of the fade out */
} CSequenceAVPlayer;
RR_SIZE32(CSequenceAVPlayer, 0x54);

extern const CSequenceBaseVtbl g_CSequenceAVPlayerVtbl;
/* By state: GetResult, StatePlay. */
extern const CSequenceHandler g_avPlayerStates[2] RR_DATA(0x1d1c94);

void CSequenceAVPlayer_Init(CSequenceAVPlayer *self);
void CSequenceAVPlayer_Fini(CSequenceAVPlayer *self);
void CSequenceAVPlayer_Delete(CSequenceAVPlayer *self);
/* Shows the movie's overlay and fades it in. */
int  CSequenceAVPlayer_StartMovie(CSequenceAVPlayer *self);
int  CSequenceAVPlayer_Step(CSequenceAVPlayer *self);
void CSequenceAVPlayer_End(CSequenceAVPlayer *self);
/* A handler, so it takes the base: self is a CSequenceAVPlayer. */
int  CSequenceAVPlayer_StatePlay(CSequenceBase *self);

#endif
