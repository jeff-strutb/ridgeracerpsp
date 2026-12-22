/* Saying one run of scripts: a small state machine that asks for a script's sound file, waits for it
   to end, waits out the script's silence and goes on to the next file and the next script. It was
   made for two streams, one playing while the other prepares; the game uses one. */
#include <stdlib.h>
#include <string.h>

#include "sound/RadioState.h"

/* Frames the last file took to be ready. */
int32_t g_radioReadyWait;

/* @from 0x0f8610 0x0f8694
   Creates the two stream players and makes the first one current. */
void CRadioState_Init(CRadioState *self)
{
    self->streams[0] = malloc(sizeof *self->streams[0]);
    CRadioStream_Init(self->streams[0]);
    self->streams[1] = malloc(sizeof *self->streams[1]);
    CRadioStream_Init(self->streams[1]);
    self->otherIndex = 1;
    self->cur = self->streams[0];
    self->curIndex = 0;
    self->next = 0;
}

/* @from 0x0f8718 0x0f8790
   Deletes the two stream players. */
void CRadioState_Fini(CRadioState *self)
{
    if (self->streams[0]) {
        CRadioStream_Fini(self->streams[0]);
        free(self->streams[0]);
        self->streams[0] = 0;
    }
    if (self->streams[1]) {
        CRadioStream_Fini(self->streams[1]);
        free(self->streams[1]);
        self->streams[1] = 0;
    }
    self->cur = 0;
    self->next = 0;
}

/* @from 0x0f8808
   Clears the state and sets the two players' stream channels (the first must be
   channel 0, the second channel 0 or none). Returns -1 for an invalid channel. */
int CRadioState_Initialize(CRadioState *self, int ch, int ch2)
{
    CRadioState_Clear(self);
    if (ch < 0 || ch >= 1)
        return -1;
    CRadioStream_SetupChannel(self->streams[0], ch, 0);
    self->channel = -1;
    self->firstCh = ch;
    if (ch2 >= 1)
        return -1;
    if (ch2 >= 0)
        CRadioStream_SetupChannel(self->streams[1], ch2, 0);
    self->secondCh = ch2;
    self->next = 0;
    return 0;
}

/* @from 0x0f88b0
   The current script's current sound file, or -1. */
int16_t CRadioState_GetCurrentFile(CRadioState *self)
{
    int16_t r = -1;
    if (self->items[self->scriptIndex].ent)
        r = self->items[self->scriptIndex].rec.file[self->fileIndex];
    return r;
}

/* @from 0x0f88f4
   The current script's table, or -1. */
int CRadioState_GetCurrentTable(CRadioState *self)
{
    int r = -1;
    const RadioEnt *e = self->items[self->scriptIndex].ent;
    if (e)
        r = e->table;
    return r;
}

/* @from 0x0f8920
   The current script's number, or -1. */
int CRadioState_GetCurrentScript(CRadioState *self)
{
    int r = -1;
    const RadioEnt *e = self->items[self->scriptIndex].ent;
    if (e)
        r = e->key;
    return r;
}

/* @from 0x0f894c
   The first script's id, or -1. */
int CRadioState_GetScriptId(CRadioState *self)
{
    const RadioEnt *e = self->items[0].ent;
    if (!e)
        return -1;
    return e->id;
}

/* @from 0x0f8964
   The condition the first script answers, or -1. */
int CRadioState_GetCondition(CRadioState *self)
{
    const RadioEnt *e = self->items[0].ent;
    if (!e)
        return -1;
    return e->cond;
}

/* @from 0x0f897c
   Tells whether the node being played holds the script with the given id. */
int CRadioState_IsPlayingScript(CRadioState *self, uint16_t id)
{
    int r = 0;
    if (self->items[0].ent) {
        for (int i = 0; i < self->scriptCount; i++) {
            if (self->items[i].ent->id == id)
                return 1;
        }
    }
    return r;
}

/* @from 0x0f89d0
   Tells whether a later script of the node being played is on stream channel
   ch. */
int CRadioState_WillUseChannel(CRadioState *self, int ch)
{
    if (self->channel < 0)
        return 0;
    for (int i = self->scriptIndex + 1; i < self->scriptCount; i++) {
        if (ch == GetPlayCh(self->items[i].ent->speaker))
            return 1;
    }
    return 0;
}

/* @from 0x0f8a74
   Tells whether a new node may be queued: nothing is playing, or the node being
   played may be interrupted. */
int CRadioState_CanQueue(CRadioState *self)
{
    int r = 1;
    if (self->items[0].ent) {
        int f = self->items[0].tab->flags & RADIO_COND_ALONE;
        r = f == 0;
    }
    return r;
}

/* @from 0x0f8a98
   Tells whether what is being said may be cut off (or nothing is). */
int CRadioState_CanBeCut(CRadioState *self)
{
    int r = 1;
    if (self->items[0].ent) {
        int f = self->items[0].tab->flags & RADIO_COND_FINISHES;
        r = f == 0;
    }
    return r;
}

/* @from 0x0f8abc
   Tells whether the state machine is idle. */
int CRadioState_IsIdle(CRadioState *self)
{
    return self->playing == 0;
}

/* @from 0x0f8ac8
   Tells whether the state machine is idle with no node. */
int CRadioState_IsEmpty(CRadioState *self)
{
    if (self->playing == 0 && self->items[0].ent == 0)
        return 1;
    return 0;
}

/* @from 0x0f8aec
   Takes a node to play: copies its scripts and sets the stream channel (the
   first player's when none is given). */
void CRadioState_TakeNode(CRadioState *self, const RadioNode *n, uint16_t num, int ch)
{
    memcpy(self->items, n->e, sizeof self->items);
    self->scriptCount = num;
    if (ch < 0)
        self->channel = self->firstCh;
    else
        self->channel = ch;
}

/* @from 0x0f8b48
   Stops the player in use and clears the state. */
void CRadioState_Stop(CRadioState *self)
{
    CRadioStream_Stop(self->cur);
    CRadioState_Clear(self);
}

/* @from 0x0f8b78
   Asks for a stop after the script playing. */
void CRadioState_ReserveStop(CRadioState *self)
{
    if (self->channel >= 0)
        self->stopAfter = 1;
}

/* @from 0x0f8b90
   Pauses the stream while playing. Returns -1 if it was not paused. */
int CRadioState_PauseOn(CRadioState *self)
{
    if (self->playing != 1 || self->step == RADIO_STEP_PAUSED)
        return -1;
    if (CRadioStream_Pause(self->cur) < 0)
        return -1;
    self->savedStep = self->step;
    self->step = RADIO_STEP_PAUSED;
    return 0;
}

/* @from 0x0f8c0c
   Resumes a paused stream. Returns -1 if it was not resumed. */
int CRadioState_PauseOff(CRadioState *self)
{
    if (self->step == RADIO_STEP_PAUSED) {
        if (CRadioStream_Resume(self->cur) < 0)
            return -1;
        self->step = self->savedStep;
        return 0;
    }
    return -1;
}

/* @from 0x0f8c6c
   The per frame step: starts when idle with a node, else runs the playing step. */
void CRadioState_Update(CRadioState *self)
{
    switch (self->playing) {
    case 0:
        CRadioState_StepIdle(self);
        break;
    case 1:
        switch (self->step) {
        case RADIO_STEP_BEGIN:
            CRadioState_StepBegin(self);
            break;
        case RADIO_STEP_CHANNEL:
            CRadioState_StepSetChannel(self);
            break;
        case RADIO_STEP_NEXT_CHANNEL:
            CRadioState_StepSetNextChannel(self);
            break;
        case RADIO_STEP_PREPARE:
            CRadioState_StepPrepareFile(self);
            break;
        case RADIO_STEP_NEXT_FILE:
            CRadioState_StepNextFile(self);
            break;
        case RADIO_STEP_WAIT_READY:
            CRadioState_StepWaitReady(self);
            break;
        case RADIO_STEP_START:
            CRadioState_StepStart(self);
            break;
        case RADIO_STEP_PREPARE_NEXT:
            CRadioState_StepPrepareNext(self);
            break;
        case RADIO_STEP_WAIT_END:
            CRadioState_StepWaitEnd(self);
            break;
        case RADIO_STEP_WAIT_BLANK:
            CRadioState_StepWaitBlank(self);
            break;
        case RADIO_STEP_ADVANCE:
            CRadioState_StepAdvance(self);
            break;
        case RADIO_STEP_NEXT_SCRIPT:
            CRadioState_StepNextScript(self);
            break;
        case RADIO_STEP_PAUSED:
            CRadioState_StepPaused(self);
            break;
        case RADIO_STEP_ERROR:
            CRadioState_StepError(self);
            break;
        default:
            CRadioState_StepError(self);
            break;
        }
        break;
    }
}

/* @from 0x0f8db0
   Starts playing once a node has been taken. */
void CRadioState_StepIdle(CRadioState *self)
{
    if (self->items[0].ent)
        self->playing = 1;
}

/* @from 0x0f8dc8
   Makes the first player current and clears the counters. */
void CRadioState_StepBegin(CRadioState *self)
{
    self->cur = self->streams[0];
    self->next = 0;
    self->step = RADIO_STEP_CHANNEL;
    self->retries = 0;
    self->readyWait = 0;
    self->endWait = 0;
    self->curIndex = 0;
    self->otherIndex = 1;
}

/* @from 0x0f8df4
   Finds the stream channel of the script's speaker and sets it on the
   player, then its file is prepared. */
void CRadioState_StepSetChannel(CRadioState *self)
{
    int spk = self->items[self->scriptIndex].ent->speaker;
    int ch = GetPlayCh(spk);
    if (ch < 0)
        self->step = RADIO_STEP_ERROR;
    if (CRadioStream_SelectChannel(self->cur, ch) < 0)
        self->step = RADIO_STEP_ERROR;
    self->channel = ch;
    self->step = RADIO_STEP_PREPARE;
}

/* @from 0x0f8eac
   The same for a later script, unless the next file is already being
   prepared. */
void CRadioState_StepSetNextChannel(CRadioState *self)
{
    int spk = self->items[self->scriptIndex].ent->speaker;
    int ch = GetPlayCh(spk);
    if (ch < 0)
        self->step = RADIO_STEP_ERROR;
    if (self->next == 0) {
        if (CRadioStream_SelectChannel(self->cur, ch) < 0)
            self->step = RADIO_STEP_ERROR;
    }
    self->channel = ch;
    self->step = RADIO_STEP_NEXT_FILE;
}

/* @from 0x0f8f6c
   Asks the player for the script's current sound file, retrying up to 6 times; a script without files waits out its
   blank time or ends. */
void CRadioState_StepPrepareFile(CRadioState *self)
{
    int num = CRadioState_GetFileCount(self);
    self->blankLeft = self->items[self->scriptIndex].ent->blank;
    if (num > 0) {
        int tbl = CRadioState_GetCurrentTable(self);
        int scr = CRadioState_GetCurrentFile(self);
        if (tbl >= 0 && scr >= 0) {
            int r;
            if (CRadioStream_HasPreload(self->cur) == 1 && (r = CRadioStream_GetPreload(self->cur, scr)) != 0) {
                if (CRadioStream_TakePreload(self->cur, scr, r) >= 0) {
                    self->step = RADIO_STEP_PREPARE_NEXT;
                    self->retries = 0;
                    goto done;
                }
            } else if (CRadioStream_LoadFile(self->cur, tbl, scr) >= 0) {
                self->step = RADIO_STEP_WAIT_READY;
                self->retries = 0;
                goto done;
            }
            if (++self->retries >= 6) {
                self->step = RADIO_STEP_ADVANCE;
                self->blankLeft = 0;
            }
        } else {
            self->step = RADIO_STEP_ADVANCE;
        }
    } else if (num == 0) {
        if (self->blankLeft > 0) {
            self->step = RADIO_STEP_WAIT_BLANK;
        } else {
            self->step = RADIO_STEP_ADVANCE;
        }
    } else {
        self->step = RADIO_STEP_ERROR;
    }
done:
    g_radioReadyWait = 0;
}

/* @from 0x0f90d4
   The next file, on the other player when there is a second channel. */
void CRadioState_StepNextFile(CRadioState *self)
{
    if (self->secondCh >= 0)
        CRadioState_StepSwapStreams(self);
    else
        CRadioState_StepPrepareFile(self);
}

/* @from 0x0f910c
   Swaps to the other player (which has prepared the file) and checks the
   script's file, then waits for it; a script without files waits out its blank time
   or ends. */
void CRadioState_StepSwapStreams(CRadioState *self)
{
    int num = CRadioState_GetFileCount(self);
    if (self->secondCh >= 0) {
        int k = 1 - self->curIndex;
        self->otherIndex = self->curIndex;
        self->cur = self->streams[k];
        self->curIndex = k;
    }
    self->blankLeft = self->items[self->scriptIndex].ent->blank;
    if (num > 0) {
        int tbl = CRadioState_GetCurrentTable(self);
        int scr = CRadioState_GetCurrentFile(self);
        if (tbl >= 0 && scr >= 0) {
            self->step = RADIO_STEP_WAIT_READY;
        } else {
            self->step = RADIO_STEP_ADVANCE;
        }
    } else if (num == 0) {
        if (self->blankLeft > 0) {
            self->step = RADIO_STEP_WAIT_BLANK;
        } else {
            self->step = RADIO_STEP_ADVANCE;
        }
    } else {
        self->step = RADIO_STEP_ERROR;
    }
    g_radioReadyWait = 0;
}

/* @from 0x0f9210
   Waits for the stream to be ready, giving up after a
   while. */
void CRadioState_StepWaitReady(CRadioState *self)
{
    g_radioReadyWait++;
    if (CRadioStream_IsReady(self->cur) == 1) {
        self->step = RADIO_STEP_START;
        return;
    }
    self->readyWait += 16;
    if (self->readyWait >= 10000)
        self->step = RADIO_STEP_ERROR;
}

/* @from 0x0f9288
   Starts the stream. */
void CRadioState_StepStart(CRadioState *self)
{
    CRadioStream_Start(self->cur);
    self->step = RADIO_STEP_PREPARE_NEXT;
}

/* @from 0x0f92b8
   With a second channel, has the other player prepare the next file
   while this one plays. */
void CRadioState_StepPrepareNext(CRadioState *self)
{
    if (self->secondCh < 0) {
        self->step = RADIO_STEP_WAIT_END;
        return;
    }
    int tbl = CRadioState_GetCurrentTable(self);
    int16_t scr = CRadioState_GetNextFile(self);
    int ch = CRadioState_GetNextChannel(self);
    if (scr >= 0 && ch >= 0) {
        self->next = self->streams[self->otherIndex];
        if (self->curIndex == 0)
            ch = self->secondCh;
        CRadioStream_SelectChannel(self->next, ch);
        if (CRadioStream_LoadFile(self->next, tbl, scr) >= 0) {
            self->step = RADIO_STEP_WAIT_END;
            self->retries = 0;
        } else if (++self->retries >= 6) {
            self->step = RADIO_STEP_ADVANCE;
            self->blankLeft = 0;
        }
    } else {
        self->step = RADIO_STEP_WAIT_END;
    }
}

/* @from 0x0f93b8
   Waits for the stream to end, giving up after a while. */
void CRadioState_StepWaitEnd(CRadioState *self)
{
    if (CRadioStream_IsFinished(self->cur) == 1) {
        self->step = RADIO_STEP_ADVANCE;
        return;
    }
    self->endWait += 16;
    if (self->endWait >= 20000)
        self->step = RADIO_STEP_ERROR;
}

/* @from 0x0f9420
   Waits out the blank time. */
void CRadioState_StepWaitBlank(CRadioState *self)
{
    self->blankLeft -= 16;
    if (self->blankLeft <= 0)
        self->step = RADIO_STEP_ADVANCE;
}

/* @from 0x0f9444
   Goes on to the script's next file, stops when asked, waits
   out the blank time, goes on to the next script, or ends the node. */
void CRadioState_StepAdvance(CRadioState *self)
{
    const RadioEnt *e = self->items[self->scriptIndex].ent;
    int16_t k = self->fileIndex;
    k = k + 1;
    int16_t j = self->scriptIndex;
    if (k < e->nfile) {
        self->step = RADIO_STEP_NEXT_FILE;
        self->fileIndex = k;
        self->retries = 0;
        self->readyWait = 0;
        self->endWait = 0;
        return;
    }
    if (self->stopAfter) {
        CRadioState_Clear(self);
        return;
    }
    if (self->blankLeft > 0) {
        self->step = RADIO_STEP_WAIT_BLANK;
        return;
    }
    j = j + 1;
    if (j >= self->scriptCount) {
        CRadioState_Clear(self);
        return;
    }
    self->step = RADIO_STEP_NEXT_SCRIPT;
    self->scriptIndex = j;
    self->retries = 0;
    self->readyWait = 0;
    self->endWait = 0;
}

/* @from 0x0f9520
   Starts the next script at its first file. */
void CRadioState_StepNextScript(CRadioState *self)
{
    self->step = RADIO_STEP_NEXT_CHANNEL;
    self->fileIndex = 0;
}

/* @from 0x0f9530
   nothing. */
void CRadioState_StepPaused(CRadioState *self)
{
}

/* @from 0x0f9538
   Clears the state. */
void CRadioState_StepError(CRadioState *self)
{
    CRadioState_Clear(self);
}

/* @from 0x0f9560
   Clears the state: no channel, no node, idle. */
void CRadioState_Clear(CRadioState *self)
{
    self->stopAfter = 0;
    self->items[0].ent = 0;
    self->fileIndex = 0;
    self->scriptIndex = 0;
    self->scriptCount = 0;
    self->blankLeft = 0;
    self->playing = 0;
    self->step = RADIO_STEP_BEGIN;
    self->savedStep = 0;
    self->retries = 0;
    self->readyWait = 0;
    self->endWait = 0;
    self->channel = -1;
}

/* @from 0x0f959c
   The number of sound files of the current script, or -1. */
int CRadioState_GetFileCount(CRadioState *self)
{
    int r = -1;
    const RadioEnt *e = self->items[self->scriptIndex].ent;
    if (e)
        r = e->nfile;
    return r;
}

/* @from 0x0f95c8
   The sound file after the current one: the script's next file, else the next
   script's first file; -1 if none. */
int16_t CRadioState_GetNextFile(CRadioState *self)
{
    int16_t r;
    const RadioEnt *e = self->items[self->scriptIndex].ent;
    if (e) {
        int16_t j = self->scriptIndex;
        int16_t k = self->fileIndex;
        k = k + 1;
        if (k < e->nfile) {
            r = self->items[j].rec.file[k];
        } else {
            j = j + 1;
            if (j < self->scriptCount) {
                if (self->items[j].ent->nfile)
                    r = self->items[j].rec.file[0];
                else
                    r = -1;
            } else {
                r = -1;
            }
        }
    } else {
        r = -1;
    }
    return r;
}

/* @from 0x0f966c
   The stream channel of the sound file after the current one; -1 if none. */
int CRadioState_GetNextChannel(CRadioState *self)
{
    int r;
    const RadioEnt *e = self->items[self->scriptIndex].ent;
    if (e) {
        int16_t j = self->scriptIndex;
        int16_t k = self->fileIndex;
        k = k + 1;
        if (k < e->nfile) {
            r = self->channel;
        } else {
            j = j + 1;
            if (j < self->scriptCount) {
                if (self->items[j].ent->nfile)
                    r = GetPlayCh(self->items[j].ent->speaker);
                else
                    r = -1;
            } else {
                r = -1;
            }
        }
    } else {
        r = -1;
    }
    return r;
}
