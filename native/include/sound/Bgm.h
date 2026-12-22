/* Bgm.h: Stream::CBgm, the music of races, replays and the music player (src/sound/Bgm.cpp). */
#ifndef RR_SOUND_BGM_H
#define RR_SOUND_BGM_H

#include "sound/StreamBase.h"
#include "system/DataBase.h"

/* A menu number names the music: 1 to 30 a tune, 31 to 35 one at random of a group of six, 255 one
   at random of all, 0 none, -1 the course's own. A track is a tune from 0. */
typedef struct CBgm {
    CStreamBase base;
    int32_t menuNo;
    int32_t trackNo;            /* -1 none */
    int32_t courseMenuNo;
    int32_t retryResume;        /* resuming failed and is to be tried again */
    int32_t savedCursor;        /* where it was paused */
    uint8_t discOut;
    uint8_t paused;
} CBgm;
RR_SIZE32(CBgm, 0x13c);
RR_OFF32(CBgm, menuNo, 0x124);
RR_OFF32(CBgm, discOut, 0x138);

extern CBgm g_bgm;
extern const CStreamBaseVtbl CBgm_vtbl;

void CBgm_InitObject(CBgm *self);               /* the constructor */
void CBgm_Fini(CBgm *self);
void CBgm_Delete(CBgm *self);
void CBgm_Init(CBgm *self);                     /* the game's own Init: channel 0, pack 0 */
void CBgm_SetupCourse(CBgm *self, DbRow course);
void CBgm_StopAndClear(CBgm *self);
int CBgm_StartGame(CBgm *self, int menu);
int CBgm_StartAvPlayer(CBgm *self, int menu);
int CBgm_StartReplay(CBgm *self);
int CBgm_FadeOutGame(CBgm *self);
int CBgm_FadeOutReplay(CBgm *self);
int CBgm_GetTrackGroup(CBgm *self);
int CBgm_GetTrackPlaceInGroup(CBgm *self);
int CBgm_MenuNumberToGroup(CBgm *self, int n);          /* 1 to 5; 6 any, 7 none, -1 */
int CBgm_MenuNumberToPlaceInGroup(CBgm *self, int n);   /* 0 to 5, 6 for a random pick, -1 */
int CBgm_IsPackman(CBgm *self);
int CBgm_PauseMusic(CBgm *self);
int CBgm_ResumeMusic(CBgm *self);
int CBgm_RetryPauseOff(CBgm *self);
int CBgm_CheckDisc(CBgm *self);
int CBgm_SaveCursorAndStop(CBgm *self);
int CBgm_ResumeFromCursor(CBgm *self);
int CBgm_SelectNo(CBgm *self, int menu);
void CBgm_ClearTrack(CBgm *self);

#endif
