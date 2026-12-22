/* AvPlayerManager.h: the music player of the menus (src/sound/AvPlayerManager.cpp). */
#ifndef RR_SOUND_AVPLAYERMANAGER_H
#define RR_SOUND_AVPLAYERMANAGER_H

#include "sound/Voice.h"

/* CAvPlayerManager.state */
enum {
    AV_IDLE, AV_START_DJ, AV_WAIT_START_DJ, AV_NEXT_DJ, AV_WAIT_NEXT_DJ, AV_WAIT_NEXT_DJ_DELAY,
    AV_WAIT_FADE_IN, AV_WAIT_COMMAND, AV_START_TRACK, AV_PLAYING, AV_WAIT_END
};
/* CAvPlayerManager_RunCommand */
enum {
    AV_PREVIOUS_TRACK, AV_NEXT_TRACK, AV_RESTART_TRACK, AV_PREVIOUS_DISC, AV_NEXT_DISC, AV_SHUFFLE,
    AV_REPEAT
};

typedef struct CAvPlayerManager {
    uint8_t shuffle;
    uint8_t repeat;
    uint8_t djDisc;             /* disc 6 plays: every tune, in the DJ's order */
    int32_t curDisc;            /* 1 to 6 */
    int32_t curTrack;           /* 0 to 5, -1 on the DJ's disc */
    int32_t trackNumber;        /* the tune, 1 to 30 */
    int32_t startRequested;
    int32_t command;
    int32_t commandWait;        /* these three in milliseconds, 16 a frame */
    int32_t playTime;
    int32_t stateWait;
    int32_t order;              /* the place in the two lists */
    int32_t shuffleOrder[6];
    int32_t djOrder[30];
    CVoice  djVoice;
    CVoice  djVoiceSecond;
    int32_t state;              /* AV_... */
} CAvPlayerManager;
RR_SIZE32(CAvPlayerManager, 0x104);
RR_OFF32(CAvPlayerManager, shuffleOrder, 0x28);
RR_OFF32(CAvPlayerManager, djVoice, 0xb8);
RR_OFF32(CAvPlayerManager, state, 0x100);

extern CAvPlayerManager g_avPlayer;

void CAvPlayerManager_Init(CAvPlayerManager *self);
int CAvPlayerManager_StartDisc(CAvPlayerManager *self, int disc);
void CAvPlayerManager_Stop(CAvPlayerManager *self);
void CAvPlayerManager_Step(CAvPlayerManager *self);     /* once a frame */
void CAvPlayerManager_RequestStart(CAvPlayerManager *self);
void CAvPlayerManager_StateIdle(CAvPlayerManager *self);
void CAvPlayerManager_StateStartDj(CAvPlayerManager *self);
void CAvPlayerManager_StateWaitStartDj(CAvPlayerManager *self);
void CAvPlayerManager_StateNextDj(CAvPlayerManager *self);
void CAvPlayerManager_StateWaitNextDj(CAvPlayerManager *self);
void CAvPlayerManager_StateWaitFadeIn(CAvPlayerManager *self);
void CAvPlayerManager_StateWaitNextDjDelay(CAvPlayerManager *self);
void CAvPlayerManager_StateWaitCommand(CAvPlayerManager *self);
void CAvPlayerManager_StateStartTrack(CAvPlayerManager *self);
void CAvPlayerManager_StatePlaying(CAvPlayerManager *self);
void CAvPlayerManager_StateWaitEnd(CAvPlayerManager *self);
void CAvPlayerManager_HandlePad(CAvPlayerManager *self);
int CAvPlayerManager_RunCommand(CAvPlayerManager *self, int cmd);
void CAvPlayerManager_PreviousTrack(CAvPlayerManager *self);
void CAvPlayerManager_NextTrack(CAvPlayerManager *self);
void CAvPlayerManager_RestartTrack(CAvPlayerManager *self);
void CAvPlayerManager_NextDisc(CAvPlayerManager *self);
void CAvPlayerManager_PreviousDisc(CAvPlayerManager *self);
void CAvPlayerManager_ToggleShuffle(CAvPlayerManager *self);
void CAvPlayerManager_ToggleRepeat(CAvPlayerManager *self);
int CAvPlayerManager_StartTrack(CAvPlayerManager *self);
void CAvPlayerManager_StopMusic(CAvPlayerManager *self);
int CAvPlayerManager_FadeOutMusic(CAvPlayerManager *self);
int CAvPlayerManager_KeyOnStartDj(CAvPlayerManager *self);
int CAvPlayerManager_KeyOnNextDj(CAvPlayerManager *self);
int CAvPlayerManager_KeyOffVoices(CAvPlayerManager *self);
int CAvPlayerManager_LookupTrack(CAvPlayerManager *self);
int CAvPlayerManager_ShuffleDisc(CAvPlayerManager *self);
void CAvPlayerManager_ShuffleDjList(CAvPlayerManager *self);
int CAvPlayerManager_CheckDisc(CAvPlayerManager *self, int disc);
void CAvPlayerManager_Reset(CAvPlayerManager *self);
int CAvPlayerManager_GetDjBank(CAvPlayerManager *self);

#endif
