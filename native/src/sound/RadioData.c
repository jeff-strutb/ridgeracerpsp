/* What the DJ can say: the script tables of the file DjTbl. A table is a voice's; its scripts answer
   conditions, name their sound files and what follows them, and tell how often and how soon they may
   be said again. This keeps when and how often each was said and the last ones said, and picks a
   script for a condition. */
#include <stdlib.h>

#include "sound/RadioData.h"
#include "sound/RadioPlayer.h"
#include "sound/SoundMath.h"

/* Script entry sub of a table. */
static const RadioEnt *Scripts(CRadioData *self, const DiscRadioSub *s)
{
    return (const RadioEnt *)(const void *)((const uint8_t *)self->tables + s->off);
}

/* @from 0x10ac24 0x10ac78
   Makes it with no tables. */
void CRadioData_Init(CRadioData *self)
{
    self->logCount = 0;
    self->logHead = 0;
    self->logTail = 0;
    self->logMax = 0;
    self->lastPlayFrame = NULL;
    self->playCount = NULL;
    self->tables = NULL;
    self->frame = 0;
    self->playingId[0] = -1;
    self->helper = NULL;
    RadioCondInit();
}

/* @from 0x10accc 0x10ad18
   Nothing to release: ResetData frees the records. */
void CRadioData_Fini(CRadioData *self)
{
    RadioCondTerm();
}

/* @from 0x10ad64
   Sets the table data, allocates the per-script play frame and count arrays,
   clears them and the log and sets LogMax to 100. Returns -1 for no data, else 0. */
int CRadioData_SetData(CRadioData *self, const void *data)
{
    int n;

    if (CRadioData_SetTableData(self, data))
        return -1;
    n = self->tables->total;
    self->lastPlayFrame = malloc(n * sizeof *self->lastPlayFrame);
    self->playCount = malloc(n * sizeof *self->playCount);
    CRadioData_ClearPlayHistory(self);
    CRadioData_ClearLog(self);
    self->logMax = 100;
    return 0;
}

/* @from 0x10ae00
   Drops the table data and frees the per-script arrays. Returns -1 when no
   data was set, else 0. */
int CRadioData_ResetData(CRadioData *self)
{
    if (CRadioData_ResetTableData(self))
        return -1;
    free(self->lastPlayFrame);
    self->lastPlayFrame = NULL;
    free(self->playCount);
    self->playCount = NULL;
    return 0;
}

/* @from 0x10ae6c
   Returns script entry sub of the given table, or 0 for an unknown table or an
   index out of range. */
const RadioEnt *CRadioData_GetScriptEntry(CRadioData *self, uint16_t table, int16_t sub)
{
    const DiscRadioSub *s = CRadioData_GetTableSubHeader(self, table);
    if (!s)
        return 0;
    if (sub >= s->count || sub < 0)
        return 0;
    return Scripts(self, s) + sub;
}

/* @from 0x10af20
   Returns the condition table cell of the given table and condition (the
   table follows the sub headers, one row per table), or 0 for an unknown table. */
const RadioCond *CRadioData_GetTableCondition(CRadioData *self, uint16_t table, int16_t cond)
{
    int16_t idx = CRadioData_GetTableIndex(self, table);
    int16_t k;
    int n;

    if (idx < 0)
        return 0;
    n = CRadioData_GetConditionNum(self);
    if (n < 0)
        return 0;
    /* the original's test for a bad condition: never true */
    if (cond < 0 && cond >= n)
        return 0;
    k = (int16_t)(cond + idx * n);
    return (const RadioCond *)(const void *)&self->tables->sub[CRadioData_GetTableNum(self)] + k;
}

/* @from 0x10aff0
   Binary searches the given table's entries for the key; returns its index or
   -1. */
int16_t CRadioData_GetSubIndex(CRadioData *self, uint16_t table, int16_t key)
{
    const DiscRadioSub *t = CRadioData_GetTableSubHeader(self, table);
    const RadioEnt *e, *q;
    int16_t lo, hi, mid;
    if (!t)
        return -1;
    e = Scripts(self, t);
    hi = t->count - 1;
    lo = 0;
    while (lo < hi) {
        mid = (lo + hi) / 2;
        q = &e[mid];
        if (q->key == key)
            return mid;
        if (q->key < key)
            lo = mid + 1;
        else
            hi = mid;
    }
    if (lo == hi) {
        q = &e[lo];
        if (q->key == key)
            return lo;
    }
    return -1;
}

/* @from 0x10b0f8
   Picks a script of the given table for the condition. Candidates are the
   entries with that condition whose replay gap has passed, under their play limit, whose
   speaker options fit and (if logged) not in the log; one is drawn by probability (or
   uniformly when every probability is negative). Returns its index in the table, or
   RADIO_NO_TABLE, RADIO_NO_SCRIPT when none may be said, RADIO_NOT_DRAWN when the draw
   fails. */
int CRadioData_SelectScript(CRadioData *self, uint16_t table, int16_t cond, const RadioOpt *opt)
{
    int16_t list[256];
    int8_t prob[256];
    int total = 0;
    int sel = -1;
    int num = 0;
    int i;
    const DiscRadioSub *s = CRadioData_GetTableSubHeader(self, table);
    if (!s)
        return RADIO_NO_TABLE;
    int n = s->count;
    const RadioEnt *e = Scripts(self, s);
    for (i = 0; i < n; i++, e++) {
        if (e->cond == cond && CRadioData_IsAgainTimeOk(self, e->id, e->again) == 1
            && (e->max == 0 || self->playCount[e->id] < e->max) && CRadioData_MatchesSpeakerOptions(self, opt, e) == 1
            && (e->flag == 0 || CRadioData_IsRecentlyPlayed(self, e) == 0)) {
            list[num] = i;
            prob[num] = e->prob;
            num++;
            if (num >= 256)
                break;
        }
    }
    if (num == 0)
        return RADIO_NO_SCRIPT;
    for (i = 0; i < num; i++)
        total += prob[i];
    if (total > 0) {
        uint8_t r = SoundRandom() % 100;
        uint8_t acc = 0;
        for (i = 0; i < num; i++) {
            if (prob[i] > 0) {
                acc += prob[i];
                if (r < acc) {
                    sel = i;
                    break;
                }
            }
        }
    } else if (total < 0) {
        sel = SoundRandom() % num;
    }
    if (sel >= 0)
        return list[sel];
    return RADIO_NOT_DRAWN;
}

/* @from 0x10b3a4
   Copies the entry's four file numbers, mapping those of 30000 and above
   through the condition helper. */
int CRadioData_GetFileNumbers(CRadioData *self, const RadioEnt *e, int16_t *out)
{
    int i;

    for (i = 0; i < 4; i++)
        out[i] = e->file[i] < 30000 ? e->file[i] : (int16_t)RadioCondRemapFileNumber();
    return 0;
}

/* @from 0x10b428
   Returns the number of tables, or -1 when no data is set. */
int CRadioData_GetTableNum(CRadioData *self)
{
    if (self->tables)
        return self->tables->num;
    return -1;
}

/* @from 0x10b460
   Returns the tables' LogMax, or -1 when no data is set. */
int CRadioData_GetLogMax(CRadioData *self)
{
    if (self->tables)
        return self->tables->logMax;
    return -1;
}

/* @from 0x10b498
   Returns the tables' QueMax, or -1 when no data is set. */
int CRadioData_GetQueMax(CRadioData *self)
{
    if (self->tables)
        return self->tables->queMax;
    return -1;
}

/* @from 0x10b4d0
   Returns the number of streams, or -1 when no data is set. */
int CRadioData_GetStreamNum(CRadioData *self)
{
    if (self->tables)
        return self->tables->streams;
    return -1;
}

/* @from 0x10b508
   Returns the given table's script count, or -1 for an unknown table. */
int CRadioData_GetScriptNum(CRadioData *self, uint16_t table)
{
    const DiscRadioSub *s = CRadioData_GetTableSubHeader(self, table);
    if (s)
        return s->count;
    return -1;
}

/* @from 0x10b554
   Returns the scripts in all tables, or -1 when no data is set. */
int CRadioData_GetTotalScriptNum(CRadioData *self)
{
    if (self->tables)
        return self->tables->total;
    return -1;
}

/* @from 0x10b58c
   Returns the number of conditions, or -1 when no data is set. */
int CRadioData_GetConditionNum(CRadioData *self)
{
    if (self->tables)
        return self->tables->conds;
    return -1;
}

/* @from 0x10b5c4
   Clears every script's play frame and count, the log, the frame counter and
   the current stream. Returns -1 when no data is set, else 0. */
int CRadioData_ClearPlayHistory(CRadioData *self)
{
    int n = CRadioData_GetTotalScriptNum(self);
    if (n < 0)
        return -1;
    for (int i = 0; i < n; i++) {
        self->lastPlayFrame[i] = 0;
        self->playCount[i] = 0;
    }
    CRadioData_ClearLog(self);
    self->frame = 0;
    self->playingId[0] = -1;
    return 0;
}

/* @from 0x10b63c
   Counts one play of the script. */
void CRadioData_AddPlayCount(CRadioData *self, uint16_t id)
{
    self->playCount[id]++;
}

/* @from 0x10b65c
   Sets LogMax (0 to 100). Returns -1 for a value out of range, else 0. */
int CRadioData_SetLogMax(CRadioData *self, int16_t v)
{
    if ((uint16_t)v <= 100) {
        self->logMax = v;
    } else {
        return -1;
    }
    return 0;
}

/* @from 0x10b6c4
   Logs the entry if it is a logged one. Returns -1 if it is not, else 0. */
int CRadioData_LogPlayedScript(CRadioData *self, const RadioEnt *e)
{
    if (!e->flag)
        return -1;
    CRadioData_AddToLog(self, e);
    return 0;
}

/* @from 0x10b6f0
   Tells whether two entries are the same script or play the same files. */
int CRadioData_IsEqualFileNo(CRadioData *self, const RadioEnt *a, const RadioEnt *b)
{
    if (a == 0 || b == 0)
        return 0;
    if (a->id == b->id)
        return 1;
    if (a->nfile == 0)
        return 0;
    for (int i = 0; i < a->nfile; i++) {
        if (a->file[i] != b->file[i])
            return 0;
    }
    return 1;
}

/* @from 0x10b788
   Returns the id of table i, or -1. */
int CRadioData_GetTableNo(CRadioData *self, int i)
{
    const DiscRadioTable *h = self->tables;
    if (!h)
        return -1;
    if (i < 0 || i >= h->num)
        return -1;
    return h->sub[i].id;
}

/* @from 0x10b7f0
   The per-frame step: when the select channel's stream changes, stamps the
   previous stream's script with the frame and takes the new one; counts the frame. */
void CRadioData_Update(CRadioData *self)
{
    for (int i = 0; i < 1; i++) {
        if (self->playingId[i] != CRadioPlayer_GetPlayingScriptId(g_radioPlayer, i)) {
            if (self->playingId[i] >= 0)
                self->lastPlayFrame[self->playingId[i]] = self->frame;
            self->playingId[i] = CRadioPlayer_GetPlayingScriptId(g_radioPlayer, i);
        }
    }
    self->frame++;
}

/* @from 0x10b874
   Sets the table data. Returns -1 for none, else 0. */
int CRadioData_SetTableData(CRadioData *self, const void *data)
{
    if (!data)
        return -1;
    self->tables = data;
    return 0;
}

/* @from 0x10b8b0
   Drops the table data. Returns -1 when none was set, else 0. */
int CRadioData_ResetTableData(CRadioData *self)
{
    int r = 0;
    if (self->tables)
        self->tables = 0;
    else
        r = -1;
    return r;
}

/* @from 0x10b8f4
   Returns the sub header of the table with the given id, or 0. */
const DiscRadioSub *CRadioData_GetTableSubHeader(CRadioData *self, uint16_t table)
{
    const DiscRadioTable *h = self->tables;
    if (h) {
        const DiscRadioSub *s = h->sub;
        int n = h->num;
        for (int i = 0; i < n; i++, s++) {
            if (s->id == table)
                return s;
        }
        return 0;
    }
    return 0;
}

/* @from 0x10b96c
   Returns the index of the table with the given id, or -1. */
int CRadioData_GetTableIndex(CRadioData *self, uint16_t table)
{
    const DiscRadioTable *h = self->tables;
    if (!h)
        return -1;
    int n = h->num;
    const DiscRadioSub *s = h->sub;
    for (int i = 0; i < n; i++, s++)
        if (s->id == table)
            return i;
    return -1;
}

/* @from 0x10b9e4
   Tells whether the entry fits the per-speaker options: each speaker set in
   both must pass the condition helper's test. */
int CRadioData_MatchesSpeakerOptions(CRadioData *self, const RadioOpt *opt, const RadioEnt *e)
{
    for (int i = 0; i < 6; i++) {
        if (opt->v[i] >= 0 && e->spk[i] >= 0) {
            if (!RadioSpeakerMatches(opt->v[i], i, e))
                return 0;
        }
    }
    return 1;
}

/* @from 0x10ba78
   Returns script entry i counted over all tables, or 0. */
const RadioEnt *CRadioData_GetScriptEntryOverall(CRadioData *self, uint16_t i)
{
    int n = CRadioData_GetTotalScriptNum(self);
    if (i >= n)
        return 0;
    const DiscRadioTable *h = self->tables;
    if (!h)
        return 0;
    return Scripts(self, &h->sub[0]) + i;
}

/* @from 0x10bb08
   Tells whether the script's replay gap has passed since its last play (always
   when never played). */
int CRadioData_IsAgainTimeOk(CRadioData *self, uint16_t id, uint16_t again)
{
    uint32_t t = self->lastPlayFrame[id];
    if (t == 0)
        return 1;
    if (t < self->frame)
        return (uint32_t)again * 100 < (self->frame - t) * 16;
    return 0;
}

/* @from 0x10bbdc
   Empties the log. */
void CRadioData_ClearLog(CRadioData *self)
{
    self->logTail = self->logHead = self->logCount = 0;
}

/* @from 0x10bbec
   Adds the entry to the log, dropping the oldest when it holds LogMax. */
int CRadioData_AddToLog(CRadioData *self, const RadioEnt *e)
{
    int count = self->logCount;
    int tail = self->logTail;
    int head = self->logHead;
    if (count >= self->logMax) {
        if (++head >= self->logMax)
            head = 0;
    } else
        count++;
    self->logCount = count;
    self->logHead = head;
    self->log[tail] = e;
    tail++;
    if (tail >= self->logMax)
        tail = 0;
    self->logTail = tail;
    return 0;
}

/* @from 0x10bc58
   Tells whether the entry (as IsEqualFileNo compares) is in the log or the
   player's queue. */
int CRadioData_IsRecentlyPlayed(CRadioData *self, const RadioEnt *e)
{
    int pos = self->logHead;
    for (int i = 0; i < self->logCount; i++) {
        if (CRadioData_IsEqualFileNo(self, e, self->log[pos]) == 1)
            return 1;
        pos++;
        if (pos >= self->logMax)
            pos = 0;
    }
    if (CRadioPlayer_IsEntryQueued(g_radioPlayer, e) == 1)
        return 1;
    return 0;
}
