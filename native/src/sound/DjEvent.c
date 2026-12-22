/* From what happens in the race to what the DJ is asked to say. Each frame the detector raises flags
   for the events it sees, the raised ones are queued, and the oldest of the queue goes to the radio as
   a condition to talk about. The race's single sounds are checked in the same step. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sequence/InfoBase.h"
#include "sound/DjEvent.h"
#include "sound/RadioInterface.h"

/* The message lines, "NULL" when free. */
char g_djMessages[8][64] = {"NULL", "NULL", "NULL", "NULL", "NULL", "NULL", "NULL", "NULL"};

CDjEvent g_djEvent;             /* CDjEvent_Init by Sound_InitStatics */

/* @from 0x08d394 0x08d3c8
   Makes the monitor without its parts. */
void CDjEvent_Init(CDjEvent *self)
{
    CDjQueue_Init(&self->queue);
    self->log = NULL;
    self->detect = NULL;
    self->check = NULL;
    self->reserved = 0;
    self->delay = 60;
}

/* @from 0x08d3fc 0x08d440 */
void CDjEvent_Fini(CDjEvent *self)
{
    CDjEvent_DestroyParts(self);
    CDjQueue_Fini(&self->queue);
}

/* Queues the events the detector has raised and hands the oldest one to the radio. */
static void PassOn(CDjEvent *self)
{
    const int32_t *flags = CDjDetect_GetFlags(self->detect);
    int i, e;

    for (i = 0; i < DJ_EVENTS; i++)
        self->log->flag[i] = flags[i];
    for (i = 0; i < DJ_EVENTS; i++)
        if (flags[i] == 1)
            CDjQueue_Push(&self->queue, i);
    CDjDetect_ClearFlags(self->detect);
    e = CDjQueue_Pop(&self->queue);
    if (e >= 0)
        CRadioInterface_SetCondition(&g_radioInterface, CDjEvent_EventToVoice(self, e));
}

/* @from 0x08d484
   The step of a frame of the race or its replay. */
int CDjEvent_Step(CDjEvent *self)
{
    if (g_raceInfo->replay == 0)
        CDjDetect_Step(self->detect);
    else if (g_raceInfo->replay == 1)
        CDjDetect_StepReplay(self->detect);
    PassOn(self);
    DjCheckStep(self->check);
    CDjLog_Step(self->log);
    return 0;
}

/* @from 0x08d644
   The step of a frame before the race, for a replay of the second kind nothing. */
int CDjEvent_StepBeforeRace(CDjEvent *self)
{
    if (g_raceInfo->replay == 2)
        return 0;
    CDjDetect_StepBeforeRace(self->detect);
    PassOn(self);
    CDjLog_Step(self->log);
    return 0;
}

/* @from 0x08d764 */
void CDjEvent_CreateParts(CDjEvent *self)
{
    self->log = malloc(sizeof *self->log);
    CDjLog_Init(self->log);
    self->detect = malloc(sizeof *self->detect);
    CDjDetect_InitObject(self->detect);
    self->check = malloc(sizeof *self->check);
    CDjCheck_Init(self->check);
}

/* @from 0x08d7f0 */
void CDjEvent_DestroyParts(CDjEvent *self)
{
    free(self->log);
    if (self->detect)
        CDjDetect_Fini(self->detect);
    free(self->detect);
    free(self->check);
    self->log = NULL;
    self->detect = NULL;
    self->check = NULL;
}

/* @from 0x08d890
   The radio's condition for an event; 0, the greeting before the race, for those without one. */
int CDjEvent_EventToVoice(CDjEvent *self, int e)
{
    static const uint8_t voice[DJ_EVENTS] = {
        [5] = 1, 2, 3, 4,                       /* the countdown and the start, */
        5, 6, 7, 8, 9,                          /* and how it went */
        65,                                     /* the best lap */
        10, 17, 18,                             /* 15 is never raised; two and three laps to go */
        10, 11, 12, 13, 14, 15, 16,             /* the last lap, by the place */
        25, 26, 27, 28, 29,
        30, 31, 32, 33, 34, 35, 36,
        37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
        48, 49,
        50, 51, 52, 53, 54, 55, 56, 57,
        59, 60, 61, 62, 63, 64,
        66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
        80, 81, 82, 83
    };

    return e >= 0 && e < DJ_EVENTS ? voice[e] : 0;
}

/* @from 0x08db24 */
void CDjEvent_RequestEvent78(CDjEvent *self)
{
    CDjDetect_RequestEvent78(self->detect);
}

/* @from 0x08db40 0x08db60 */
void CDjQueue_Init(CDjQueue *self)
{
    memset(self, 0, sizeof *self);
}

/* @from 0x08db80 0x08dba0 */
void CDjQueue_Fini(CDjQueue *self)
{
    memset(self, 0, sizeof *self);
}

/* @from 0x08dbc0
   Appends an event; one too many is dropped. */
void CDjQueue_Push(CDjQueue *self, int v)
{
    if (self->count < 8) {
        self->e[self->count] = v;
        self->count++;
    }
}

/* @from 0x08dbe8
   Takes the oldest event, -1 when there is none. */
int CDjQueue_Pop(CDjQueue *self)
{
    int r, i;

    if (self->count <= 0)
        return -1;
    r = self->e[0];
    for (i = 0; i < self->count - 1; i++)
        self->e[i] = self->e[i + 1];
    self->count--;
    return r;
}

/* @from 0x08dcc4 0x08dce8 */
void CDjLog_Init(CDjLog *self)
{
    self->timer = 60;
    CDjLog_ClearFlags(self);
}

/* @from 0x08dd1c */
void CDjLog_Step(CDjLog *self)
{
    CDjLog_ClearFlags(self);
    CDjLog_ShowMessage(self);
}

/* @from 0x08dd5c
   Keeps the first message line for 60 frames, then moves the lines up. */
void CDjLog_ShowMessage(CDjLog *self)
{
    if (strcmp(g_djMessages[0], "NULL") == 0)
        return;
    if (self->timer < 0) {
        memmove(g_djMessages[0], g_djMessages[1], 7 * sizeof g_djMessages[0]);
        strcpy(g_djMessages[7], "NULL");
        self->timer = 60;
    } else {
        self->timer--;
    }
}

/* @from 0x08de54
   Puts a message into the first free line, if there is one. */
void CDjLog_AddMessage(CDjLog *self, const char *s)
{
    int i;

    for (i = 0; i < 8; i++) {
        if (strcmp(g_djMessages[i], "NULL") == 0) {
            snprintf(g_djMessages[i], sizeof g_djMessages[i], "%s", s);
            return;
        }
    }
}

/* @from 0x08df0c
   A message with a number in it. */
void CDjLog_AddInt(CDjLog *self, const char *fmt, int v)
{
    char buf[64];

    snprintf(buf, sizeof buf, fmt, v);
    CDjLog_AddMessage(self, buf);
}

/* @from 0x08df40 */
void CDjLog_AddFloat(CDjLog *self, const char *fmt, float v)
{
    char buf[64];

    snprintf(buf, sizeof buf, fmt, v);
    CDjLog_AddMessage(self, buf);
}

/* @from 0x08df90 */
void CDjLog_ClearFlags(CDjLog *self)
{
    memset(self->flag, 0, sizeof self->flag);
}
