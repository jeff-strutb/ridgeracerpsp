/* RadioPlayer.h: the DJ himself (src/sound/RadioPlayer.cpp, Radio::CPlayer): picks scripts for what
   happens in the race, queues them and has them said. */
#ifndef RR_SOUND_RADIOPLAYER_H
#define RR_SOUND_RADIOPLAYER_H

#include "sound/RadioState.h"

typedef struct CRadioPlayer {
    int32_t stopped;            /* 1 while paused */
    CRadioQue *que;
    CRadioState *select[1];
    CRadioData *data;
} CRadioPlayer;
RR_SIZE32(CRadioPlayer, 16);

extern CRadioPlayer *g_radioPlayer;

void CRadioPlayer_Init(CRadioPlayer *self);
void CRadioPlayer_Fini(CRadioPlayer *self);
int CRadioPlayer_Initialize(CRadioPlayer *self, const void *tableData);
int CRadioPlayer_Terminate(CRadioPlayer *self);
void CRadioPlayer_ResetPlayback(CRadioPlayer *self);
void CRadioPlayer_Reset(CRadioPlayer *self);
void CRadioPlayer_ClearQueue(CRadioPlayer *self);
void CRadioPlayer_StopSelect(CRadioPlayer *self);
int CRadioPlayer_Pause(CRadioPlayer *self);
int CRadioPlayer_Resume(CRadioPlayer *self);
int CRadioPlayer_Update(CRadioPlayer *self);
int CRadioPlayer_PickAndQueue(CRadioPlayer *self, uint16_t voice, int16_t cond, const RadioOpt *opt, int b);
int CRadioPlayer_QueueConditions(CRadioPlayer *self, uint16_t voice, const int16_t *conds, uint16_t n);
int CRadioPlayer_IsScriptQueued(CRadioPlayer *self, uint16_t id);
int CRadioPlayer_IsEntryQueued(CRadioPlayer *self, const RadioEnt *p);
int CRadioPlayer_IsScriptPlaying(CRadioPlayer *self, uint16_t id);
int CRadioPlayer_GetPlayingScriptId(CRadioPlayer *self, int i);
int CRadioPlayer_GetPlayingCondition(CRadioPlayer *self, int i);
int CRadioPlayer_IsSilent(CRadioPlayer *self);
int CRadioPlayer_IsSelectIdle(CRadioPlayer *self);
int CRadioPlayer_QueueCondition(CRadioPlayer *self, uint16_t voice, int16_t cond, const RadioOpt *opt);
int CRadioPlayer_GetPlayState(CRadioPlayer *self, int i);
int CRadioPlayer_GetPlayStep(CRadioPlayer *self, int i);
int16_t CRadioPlayer_GetPlayFile(CRadioPlayer *self, int i);
int CRadioPlayer_GetBlankTime(CRadioPlayer *self, int i);
int CRadioPlayer_GetScriptIndex(CRadioPlayer *self, int i);
int CRadioPlayer_QueuedCount(CRadioPlayer *self);
int CRadioPlayer_GetTableNum(CRadioPlayer *self);
int CRadioPlayer_GetStreamNum(CRadioPlayer *self);
int CRadioPlayer_GetScriptNum(CRadioPlayer *self, uint16_t id);
int CRadioPlayer_GetCondition(CRadioPlayer *self, uint16_t voice, int16_t cond);
int CRadioPlayer_GetTableNo(CRadioPlayer *self, int set);
int CRadioPlayer_ReturnMinusOne(CRadioPlayer *self);
int CRadioPlayer_ReturnZero(CRadioPlayer *self);
int CRadioPlayer_QueueChain(CRadioPlayer *self, uint16_t voice, int16_t cond, const RadioOpt *opt, int b);
int CRadioPlayer_FindSelectOnStream(CRadioPlayer *self, int ch);
int CRadioPlayer_FindBusySelect(CRadioPlayer *self, int ch);
int CRadioPlayer_FindFreeSelect(CRadioPlayer *self, int ch);

#endif
