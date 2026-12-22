/* DjEvent.h: from what happens in the race to what the DJ is asked to say (src/sound/DjEvent.cpp). */
#ifndef RR_SOUND_DJEVENT_H
#define RR_SOUND_DJEVENT_H

#include "sound/DjCheck.h"
#include "sound/DjDetect.h"

typedef struct CDjQueue {
    int32_t e[8];
    int32_t count;
} CDjQueue;
RR_SIZE32(CDjQueue, 0x24);

/* The events of the last frame, and the messages of a debug screen. */
typedef struct CDjLog {
    int32_t timer;
    int32_t flag[DJ_EVENTS];
} CDjLog;
RR_SIZE32(CDjLog, 0x14c);

typedef struct CDjEvent {
    int32_t    reserved;
    int32_t    delay;
    CDjQueue   queue;
    CDjLog    *log;
    CDjDetect *detect;
    CDjCheck  *check;
} CDjEvent;
RR_SIZE32(CDjEvent, 0x38);

extern CDjEvent g_djEvent;
extern char g_djMessages[8][64];                /* "NULL" when free */

void CDjEvent_Init(CDjEvent *self);
void CDjEvent_Fini(CDjEvent *self);
int CDjEvent_Step(CDjEvent *self);              /* once a frame */
int CDjEvent_StepBeforeRace(CDjEvent *self);    /* the same while the course is shown */
void CDjEvent_CreateParts(CDjEvent *self);      /* needs the race's information and the DJ's drive */
void CDjEvent_DestroyParts(CDjEvent *self);
int CDjEvent_EventToVoice(CDjEvent *self, int e);       /* the radio's condition */
void CDjEvent_RequestEvent78(CDjEvent *self);

void CDjQueue_Init(CDjQueue *self);
void CDjQueue_Fini(CDjQueue *self);
void CDjQueue_Push(CDjQueue *self, int v);
int CDjQueue_Pop(CDjQueue *self);

void CDjLog_Init(CDjLog *self);
void CDjLog_Step(CDjLog *self);
void CDjLog_ShowMessage(CDjLog *self);
void CDjLog_AddMessage(CDjLog *self, const char *s);
void CDjLog_AddInt(CDjLog *self, const char *fmt, int v);
void CDjLog_AddFloat(CDjLog *self, const char *fmt, float v);
void CDjLog_ClearFlags(CDjLog *self);

#endif
