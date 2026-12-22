/* The DJ: his script tables, the queue of what he is to say, and the one mouth he has to say it with. */
#include <stdlib.h>

#include "sound/RadioPlayer.h"

CRadioPlayer *g_radioPlayer;

/* @from 0x0f6c14 0x0f6cc8
   Creates the stream select channel, the speech queue and the script tables. */
void CRadioPlayer_Init(CRadioPlayer *self)
{
    self->stopped = 0;
    self->select[0] = malloc(sizeof *self->select[0]);
    CRadioState_Init(self->select[0]);
    self->que = malloc(sizeof *self->que);
    CRadioQue_Init(self->que);
    self->data = malloc(sizeof *self->data);
    CRadioData_Init(self->data);
}

/* @from 0x0f6d7c 0x0f6e10
   Deletes the script tables, the select channel and the queue. */
void CRadioPlayer_Fini(CRadioPlayer *self)
{
    if (self->data) {
        CRadioData_Fini(self->data);
        free(self->data);
        self->data = 0;
    }
    if (self->select[0]) {
        CRadioState_Fini(self->select[0]);
        free(self->select[0]);
        self->select[0] = 0;
    }
    if (self->que) {
        CRadioQue_Fini(self->que);
        free(self->que);
        self->que = 0;
    }
}

/* @from 0x0f6ea4
   Loads the script tables from the stream data, resets the select channel, sets
   the queue's speaker and length limits from the tables, clears everything and starts the
   tables' timer. Returns -1 if the tables would not load, else 0. */
int CRadioPlayer_Initialize(CRadioPlayer *self, const void *tableData)
{
    if (CRadioData_SetData(self->data, tableData))
        return -1;
    CRadioState_Initialize(self->select[0], 0, -1);
    int v = CRadioData_GetLogMax(self->data);
    if (v >= 0)
        CRadioData_SetLogMax(self->data, v);
    v = CRadioData_GetQueMax(self->data);
    if (v >= 0)
        CRadioQue_SetMaxNodes(self->que, v);
    CRadioPlayer_Reset(self);
    CheckPlayCh();
    return 0;
}

/* @from 0x0f6f2c
   Clears everything and releases the script tables; -1 if that failed. */
int CRadioPlayer_Terminate(CRadioPlayer *self)
{
    CRadioPlayer_Reset(self);
    return CRadioData_ResetData(self->data) ? -1 : 0;
}

/* @from 0x0f6f60
   Clears everything. */
void CRadioPlayer_ResetPlayback(CRadioPlayer *self)
{
    CRadioPlayer_Reset(self);
}

/* @from 0x0f6f7c
   Marks the manager running and clears the tables' state, the queue and the
   select channel. */
void CRadioPlayer_Reset(CRadioPlayer *self)
{
    self->stopped = 0;
    CRadioData_ClearPlayHistory(self->data);
    CRadioQue_Reset(self->que);
    CRadioState_Stop(self->select[0]);
}

/* @from 0x0f6fb8
   Clears the speech queue. */
void CRadioPlayer_ClearQueue(CRadioPlayer *self)
{
    CRadioQue_Reset(self->que);
}

/* @from 0x0f6fd4
   Stops the select channel. */
void CRadioPlayer_StopSelect(CRadioPlayer *self)
{
    CRadioState_Stop(self->select[0]);
}

/* @from 0x0f6ff0
   Marks the manager stopped and pauses the select channel. */
int CRadioPlayer_Pause(CRadioPlayer *self)
{
    self->stopped = 1;
    CRadioState_PauseOn(self->select[0]);
    return 0;
}

/* @from 0x0f7018
   Marks the manager running and resumes the select channel. */
int CRadioPlayer_Resume(CRadioPlayer *self)
{
    self->stopped = 0;
    CRadioState_PauseOff(self->select[0]);
    return 0;
}

/* @from 0x0f703c
   The per frame step. Updates the queue; while running, takes the queue's head
   node, finds the stream channel for its speaker, and if a channel is free (or the node may
   interrupt the one playing) hands the node and its scripts to the select channel, marks the
   scripts used and drops the node from the queue. Then updates the select channel and the
   tables. Returns -1 while stopped, else 0. */
int CRadioPlayer_Update(CRadioPlayer *self)
{
    CRadioQue_Update(self->que, self->stopped);
    if (self->stopped != 0)
        return -1;
    RadioNode *n = CRadioQue_GetSelected(self->que);
    if (n) {
        int spk = n->e[0].ent->speaker;
        int ch = GetPlayCh(spk);
        const RadioCond *tab = n->e[0].tab;
        if (ch < 0) {
            CRadioQue_RemoveSelected(self->que);
        } else {
            int sel = CRadioPlayer_FindFreeSelect(self, ch);
            if (tab->flags & RADIO_COND_CUTS_IN) {
                int k = CRadioPlayer_FindSelectOnStream(self, ch);
                if (k >= 0) {
                    if (CRadioState_CanBeCut(self->select[k]) == 1) {
                        sel = k;
                        CRadioState_Stop(self->select[k]);
                    }
                }
                k = CRadioPlayer_FindBusySelect(self, ch);
                if (k >= 0)
                    CRadioState_ReserveStop(self->select[k]);
            }
            if (sel >= 0) {
                int num = CRadioQue_GetScriptCount(self->que);
                CRadioState_TakeNode(self->select[sel], n, num, ch);
                for (int i = 0; i < num; i++) {
                    const RadioEnt *a = CRadioQue_GetScript(self->que, i);
                    if (a) {
                        CRadioData_AddPlayCount(self->data, a->id);
                        CRadioData_LogPlayedScript(self->data, a);
                    }
                }
                CRadioQue_RemoveSelected(self->que);
            }
        }
    }
    CRadioState_Update(self->select[0]);
    CRadioData_Update(self->data);
    return 0;
}

/* @from 0x0f7208
   Asks for a voice's condition with the given speaker options (all -1 when none
   are given): the tables pick a script condition, and that condition is queued. Returns the
   picked condition, negative if none fits. */
int CRadioPlayer_PickAndQueue(CRadioPlayer *self, uint16_t voice, int16_t cond, const RadioOpt *opt, int b)
{
    RadioOpt o;
    if (opt) {
        o = *opt;
    } else {
        for (int i = 0; i < 6; i++)
            o.v[i] = -1;
    }
    int r = CRadioData_SelectScript(self->data, voice, cond, &o);
    if (r >= 0)
        CRadioPlayer_QueueChain(self, voice, r, &o, b);
    return r;
}

/* @from 0x0f72d8
   Queues a fixed list of a voice's conditions (ended early by a negative one):
   looks up each condition's script entry and play record, then the table of the first entry,
   and sets them into the queue. Returns -1 on any failure, else 0. */
int CRadioPlayer_QueueConditions(CRadioPlayer *self, uint16_t voice, const int16_t *conds, uint16_t n)
{
    RadioRec recs[8];
    const RadioEnt *ents[8];
    const RadioEnt *e;
    int i;

    for (i = 0; i < n; i++) {
        int16_t c = conds[i];
        if (c < 0)
            break;
        c = CRadioData_GetSubIndex(self->data, voice, c);
        if (c < 0)
            break;
        e = CRadioData_GetScriptEntry(self->data, voice, c);
        if (!e)
            return -1;
        CRadioData_GetFileNumbers(self->data, e, recs[i].file);
        ents[i] = e;
    }
    /* the original queues what it has not looked up, too */
    n = (uint16_t)i;
    if (n == 0)
        return -1;
    e = ents[0];
    const RadioCond *t = CRadioData_GetTableCondition(self->data, voice, e->cond);
    if (!t)
        return -1;
    return CRadioQue_StageRun(self->que, ents, recs, n, t, -1) < 0 ? -1 : 0;
}

/* @from 0x0f7404
   Tells whether any queued node holds a script with the given id. */
int CRadioPlayer_IsScriptQueued(CRadioPlayer *self, uint16_t id)
{
    int nodes = self->que->queued;
    for (int i = 0; i < nodes; i++) {
        int k = CRadioQue_GetNodeScriptCount(self->que, i);
        for (int j = 0; j < k; j++) {
            const RadioEnt *a = CRadioQue_GetNodeScript(self->que, i, j);
            if (a && a->id == id)
                return 1;
        }
    }
    return 0;
}

/* @from 0x0f74c0
   Tells whether the given script entry is already in the queue (as the tables
   compare them). */
int CRadioPlayer_IsEntryQueued(CRadioPlayer *self, const RadioEnt *p)
{
    int nodes = self->que->queued;
    if (p == 0)
        return 0;
    for (int i = 0; i < nodes; i++) {
        int k = CRadioQue_GetNodeScriptCount(self->que, i);
        for (int j = 0; j < k; j++) {
            const RadioEnt *a = CRadioQue_GetNodeScript(self->que, i, j);
            if (a) {
                if (CRadioData_IsEqualFileNo(self->data, p, a) == 1)
                    return 1;
            }
        }
    }
    return 0;
}

/* @from 0x0f75b0
   Tells whether the select channel is playing the script with the given id. */
int CRadioPlayer_IsScriptPlaying(CRadioPlayer *self, uint16_t id)
{
    return CRadioState_IsPlayingScript(self->select[0], id) == 1;
}

/* @from 0x0f75d8
   Passes on select channel i's GetScriptId. */
int CRadioPlayer_GetPlayingScriptId(CRadioPlayer *self, int i)
{
    return CRadioState_GetScriptId(self->select[i]);
}

/* @from 0x0f75fc
   Passes on select channel i's GetCondition. */
int CRadioPlayer_GetPlayingCondition(CRadioPlayer *self, int i)
{
    return CRadioState_GetCondition(self->select[i]);
}

/* @from 0x0f7620
   Tells whether the DJ has fallen silent: the select channel is idle, the queue
   is empty and no queue entry is selected. */
int CRadioPlayer_IsSilent(CRadioPlayer *self)
{
    for (int i = 0; i < 1; i++) {
        if (!CRadioState_IsEmpty(self->select[i]))
            return 0;
    }
    if (self->que->queued > 0 || CRadioQue_HasStaged(self->que) == 1)
        return 0;
    return 1;
}

/* @from 0x0f7684
   Tells whether the select channel is idle. */
int CRadioPlayer_IsSelectIdle(CRadioPlayer *self)
{
    return CRadioState_IsEmpty(self->select[0]) != 0;
}

/* @from 0x0f76a4
   Queues a given script condition directly with the given speaker options (all
   -1 when none are given). */
int CRadioPlayer_QueueCondition(CRadioPlayer *self, uint16_t voice, int16_t cond, const RadioOpt *opt)
{
    RadioOpt o;
    if (opt) {
        o = *opt;
    } else {
        for (int i = 0; i < 6; i++)
            o.v[i] = -1;
    }
    return CRadioPlayer_QueueChain(self, voice, cond, &o, -1);
}

/* @from 0x0f7724
   Whether select channel i is busy. */
int CRadioPlayer_GetPlayState(CRadioPlayer *self, int i)
{
    return self->select[i]->playing;
}

/* @from 0x0f7738
   The step it is at. */
int CRadioPlayer_GetPlayStep(CRadioPlayer *self, int i)
{
    return self->select[i]->step;
}

/* @from 0x0f774c
   Select channel i's GetCurrentFile, as a int16_t. */
int16_t CRadioPlayer_GetPlayFile(CRadioPlayer *self, int i)
{
    return CRadioState_GetCurrentFile(self->select[i]);
}

/* @from 0x0f7774
   The silence it still waits out. */
int CRadioPlayer_GetBlankTime(CRadioPlayer *self, int i)
{
    return self->select[i]->blankLeft;
}

/* @from 0x0f7788
   The place in its run of the script it says. */
int CRadioPlayer_GetScriptIndex(CRadioPlayer *self, int i)
{
    return self->select[i]->scriptIndex;
}

/* @from 0x0f779c
   The number of queued nodes. */
int CRadioPlayer_QueuedCount(CRadioPlayer *self)
{
    return self->que->queued;
}

/* @from 0x0f77a8
   Passes on the tables' GetTableNum. */
int CRadioPlayer_GetTableNum(CRadioPlayer *self)
{
    return CRadioData_GetTableNum(self->data);
}

/* @from 0x0f77c4
   Passes on the tables' GetStreamNum. */
int CRadioPlayer_GetStreamNum(CRadioPlayer *self)
{
    return CRadioData_GetStreamNum(self->data);
}

/* @from 0x0f77e0
   Passes on the tables' RadioDataGetScriptNum for an id. */
int CRadioPlayer_GetScriptNum(CRadioPlayer *self, uint16_t id)
{
    return CRadioData_GetScriptNum(self->data, id);
}

/* @from 0x0f7800
   The condition number of a voice's script entry, or -1 if there is none. */
int CRadioPlayer_GetCondition(CRadioPlayer *self, uint16_t voice, int16_t cond)
{
    const RadioEnt *e = CRadioData_GetScriptEntry(self->data, voice, cond);
    if (!e)
        return -1;
    return e->key;
}

/* @from 0x0f7834
   Passes on the tables' RadioDataGetTableNo for a set. */
int CRadioPlayer_GetTableNo(CRadioPlayer *self, int set)
{
    return CRadioData_GetTableNo(self->data, set);
}

/* @from 0x0f7850
   Returns -1. */
int CRadioPlayer_ReturnMinusOne(CRadioPlayer *self)
{
    return -1;
}

/* @from 0x0f7858
   Returns 0. */
int CRadioPlayer_ReturnZero(CRadioPlayer *self)
{
    return 0;
}

/* @from 0x0f7860
   Queues a script condition and the chain of conditions it leads to (up to 8):
   each entry names its next condition, or a table from which the tables pick one with the
   speaker options. The entries, their play records and the first entry's table go into the
   queue. Returns -1 if the select channel cannot take more or a lookup fails, else 0. */
int CRadioPlayer_QueueChain(CRadioPlayer *self, uint16_t voice, int16_t cond, const RadioOpt *opt, int b)
{
    RadioRec recs[8];
    const RadioEnt *ents[8];
    uint16_t n = 0;

    if (CRadioState_CanQueue(self->select[0])) {
        const RadioEnt *e = CRadioData_GetScriptEntry(self->data, voice, cond);
        if (!e)
            return -1;
        const RadioCond *t = CRadioData_GetTableCondition(self->data, voice, e->cond);
        if (!t)
            return -1;
        for (int i = 0; i < 8; i++) {
            CRadioData_GetFileNumbers(self->data, e, recs[i].file);
            int16_t next = e->next;
            ents[i] = e;
            n++;
            if (next >= 0) {
                cond = CRadioData_GetSubIndex(self->data, e->table, next);
            } else {
                int16_t tab = e->tabCond;
                if (tab < 0)
                    break;
                int r = CRadioData_SelectScript(self->data, voice, RadioConditionNumber(0, tab), opt);
                if (r < 0)
                    break;
                cond = r;
            }
            e = CRadioData_GetScriptEntry(self->data, voice, cond);
            if (!e)             /* a script that is not there: the original goes on with it */
                break;
        }
        if (CRadioQue_StageRun(self->que, ents, recs, n, t, b) < 0)
            return -1;
    } else {
        return -1;
    }
    return 0;
}

/* @from 0x0f7a1c
   The select channel playing on stream channel ch: 0, or -1 if none. */
int CRadioPlayer_FindSelectOnStream(CRadioPlayer *self, int ch)
{
    for (int i = 0; i < 1; i++) {
        if (ch == self->select[i]->channel)
            return i;
    }
    return -1;
}

/* @from 0x0f7a34
   The select channel that is busy: 0, or -1 if none. */
int CRadioPlayer_FindBusySelect(CRadioPlayer *self, int ch)
{
    for (int i = 0; i < 1; i++) {
        if (CRadioState_WillUseChannel(self->select[i], ch) == 1)
            return i;
    }
    return -1;
}

/* @from 0x0f7a5c
   A free select channel for stream channel ch: -1 if a channel already plays
   on ch or is busy, else the last idle channel (-1 if none). */
int CRadioPlayer_FindFreeSelect(CRadioPlayer *self, int ch)
{
    int r = -1;
    for (int i = 0; i < 1; i++) {
        if (ch == self->select[i]->channel || CRadioState_WillUseChannel(self->select[i], ch) == 1)
            return -1;
        if (CRadioState_IsIdle(self->select[i]) == 1)
            r = i;
    }
    return r;
}
