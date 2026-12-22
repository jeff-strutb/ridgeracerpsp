/* The queue of what the DJ is to say: runs of scripts, sorted by importance and age, each waiting for
   its start delay and dropped when it has waited too long. A frame's request is staged first and
   joins the queue at the next update. */
#include "sound/RadioQue.h"
#include "sound/SoundMath.h"

/* @from 0x0f7acc 0x0f7b14
   Makes an empty queue of 32 nodes. */
void CRadioQue_Init(CRadioQue *self)
{
    self->maxNodes = 32;
    self->queued = 0;
    self->serial = 0;
    for (int i = 0; i < 32; i++) {
        self->nodes[i].prev = 0;
        self->nodes[i].next = 0;
        self->nodes[i].serial = 0;
    }
    self->listHead = &self->nodes[0];
    self->selected = 0;
    self->staged.n = 0;
}

/* @from 0x0f7b5c 0x0f7b64
   Nothing. */
void CRadioQue_Fini(CRadioQue *self)
{
}

/* @from 0x0f7b6c
   The per frame update: drops the selection, adds the staged run, counts the
   wait times down unless stopped, re-sorts the list and selects the next node to play. */
void CRadioQue_Update(CRadioQue *self, int stop)
{
    self->selected = 0;
    CRadioQue_AddStaged(self);
    CRadioQue_ClearStaged(self);
    if (!stop)
        CRadioQue_CountDown(self);
    CRadioQue_SortNodes(self);
    CRadioQue_SelectReady(self);
}

/* @from 0x0f7bd0
   The selected node, or 0. */
RadioNode *CRadioQue_GetSelected(CRadioQue *self)
{
    RadioNode *p = self->selected;
    if (!p)
        return 0;
    return p;
}

/* @from 0x0f7be8
   Script i's entry of the selected node; 0 if i is out of range. */
const RadioEnt *CRadioQue_GetScript(CRadioQue *self, int i)
{
    RadioNode *p = self->selected;
    if (!p)
        return 0;
    if (i < 0 || i >= p->n)
        return 0;
    return p->e[i].ent;
}

/* @from 0x0f7c44
   The number of scripts of the selected node, or -1. */
int CRadioQue_GetScriptCount(CRadioQue *self)
{
    RadioNode *p = self->selected;
    if (!p)
        return -1;
    return p->n;
}

/* @from 0x0f7c5c
   The node at a position of the list; 0 when the queue is empty or the position
   is out of range. */
RadioNode *CRadioQue_GetNode(CRadioQue *self, int node)
{
    RadioNode *r;
    RadioNode *p = self->listHead;
    if (self->queued > 0) {
        if (node < 0 || node >= self->maxNodes) {
            r = 0;
        } else {
            for (int k = 0; k < node; k++)
                p = p->next;
            r = p;
        }
    } else {
        r = 0;
    }
    return r;
}

/* @from 0x0f7cc4
   Script i's entry of the node at a position of the list, or 0. */
const RadioEnt *CRadioQue_GetNodeScript(CRadioQue *self, int node, int i)
{
    const RadioEnt *r;
    RadioNode *p = self->listHead;
    if (self->queued > 0) {
        if (node < 0 || node >= self->maxNodes) {
            r = 0;
        } else {
            for (int k = 0; k < node; k++)
                p = p->next;
            r = p->e[i].ent;
        }
    } else {
        r = 0;
    }
    return r;
}

/* @from 0x0f7d40
   The number of scripts of the node at a position of the list, or -1. */
int CRadioQue_GetNodeScriptCount(CRadioQue *self, int node)
{
    int r;
    RadioNode *p = self->listHead;
    if (self->queued > 0) {
        if (node < 0 || node >= self->maxNodes) {
            r = -1;
        } else {
            for (int k = 0; k < node; k++)
                p = p->next;
            r = p->n;
        }
    } else {
        r = -1;
    }
    return r;
}

/* @from 0x0f7da8
   Stages a run of n scripts. A run already staged this frame is kept if it is
   more important, or on a coin toss if it is equally important. A run whose table says so
   first drops the queued runs of lower priority. Returns -1 if the run was not staged. */
int CRadioQue_StageRun(CRadioQue *self, const RadioEnt **ents, const RadioRec *recs, uint16_t n, const RadioCond *t, int b)
{
    int8_t pri = t->pri;
    if (n == 0)
        return -1;
    if (self->staged.n != 0) {
        int8_t cur = self->staged.e[0].tab->pri;
        if (cur < pri)
            return -1;
        if (pri == cur && (SoundRandom() & 1))
            return -1;
    }
    if (t->flags & RADIO_COND_CLEARS)
        CRadioQue_DropBelow(self, t->pri);
    self->staged.n = n;
    self->staged.wait = ents[0]->waitTime;
    self->staged.delay = ents[0]->startDelay;
    for (int i = 0; i < n; i++) {
        RadioItem *d = &self->staged.e[i];
        d->ent = ents[i];
        for (int k = 0; k < 4; k++)
            d->rec.file[k] = recs[i].file[k];
        d->tab = t;
        d->b = b;
    }
    return 0;
}

/* @from 0x0f7f00
   Removes the selected node from the queue (it has been handed to the player). */
int CRadioQue_RemoveSelected(CRadioQue *self)
{
    RadioNode *p = self->selected;
    if (!p)
        return -1;
    CRadioQue_Unlink(self, p);
    self->selected = 0;
    return 0;
}

/* @from 0x0f7f50
   Empties the queue and the staged run. */
void CRadioQue_Reset(CRadioQue *self)
{
    self->queued = 0;
    self->serial = 0;
    for (int i = 0; i < 32; i++) {
        self->nodes[i].prev = 0;
        self->nodes[i].next = 0;
        self->nodes[i].serial = 0;
    }
    self->listHead = 0;
    self->selected = 0;
    self->staged.n = 0;
}

/* @from 0x0f7f8c
   Sets the queue length limit (at most 32). Returns -1 for a larger value, else 0. */
int CRadioQue_SetMaxNodes(CRadioQue *self, int16_t max)
{
    if ((uint16_t)max <= 32) {
        self->maxNodes = max;
    } else {
        return -1;
    }
    return 0;
}

/* @from 0x0f7ff4
   Tells whether a run is staged. */
int CRadioQue_HasStaged(CRadioQue *self)
{
    return self->staged.n != 0;
}

/* @from 0x0f8000
   Counts every queued node's wait time and start delay down by 16, and drops a
   node whose wait time has run out if its first script has one. */
int CRadioQue_CountDown(CRadioQue *self)
{
    if (self->queued <= 0)
        return -1;
    RadioNode *p = self->listHead;
    int n = self->queued;
    for (int i = 1; i <= n; i++) {
        int w = p->wait;
        const RadioEnt *e = p->e[0].ent;
        RadioNode *next = p->next;
        if (w > 0) {
            p->wait = w - 16;
            w = p->wait;
        }
        int d = p->delay;
        if (d > 0)
            p->delay = d - 16;
        if (w <= 0 && e->waitTime != 0)
            CRadioQue_Unlink(self, p);
        p = next;
    }
    return 0;
}

/* @from 0x0f80c8
   Re-sorts the queue: orders the node slots by priority, then by age (free slots
   last), and relinks the used ones into the circular list in that order, the most important
   first. */
int CRadioQue_SortNodes(CRadioQue *self)
{
    struct {
        int idx[32];
        int pri[32];
        uint32_t ser[32];
    } s;
    int n = self->queued;
    int i, j;
    RadioNode *p;

    if (n <= 0)
        return -1;
    for (i = 0; i < self->maxNodes; i++) {
        p = &self->nodes[i];
        if (p->prev) {
            s.pri[i] = p->e[0].tab->pri;
            s.ser[i] = p->serial;
        } else {
            s.pri[i] = -1;
            s.ser[i] = 0;
        }
        s.idx[i] = i;
    }
    for (i = 0; i < self->maxNodes - 1; i++) {
        for (j = self->maxNodes - 1; j > i; j--) {
            if (s.pri[j - 1] > s.pri[j] || (s.pri[j - 1] == s.pri[j] && s.ser[j - 1] > s.ser[j])) {
                int t = s.pri[j];
                s.pri[j] = s.pri[j - 1];
                s.pri[j - 1] = t;
                uint32_t age = s.ser[j];
                s.ser[j] = s.ser[j - 1];
                s.ser[j - 1] = age;
                int k = s.idx[j];
                s.idx[j] = s.idx[j - 1];
                s.idx[j - 1] = k;
            }
        }
    }
    int first = self->maxNodes - n;
    self->listHead = &self->nodes[s.idx[first]];
    for (i = first; i < self->maxNodes; i++) {
        int cur = s.idx[i];
        int nx, pv;
        if (i + 1 < self->maxNodes)
            nx = s.idx[i + 1];
        else
            nx = s.idx[first];
        if (i == first)
            pv = s.idx[self->maxNodes - 1];
        else
            pv = s.idx[i - 1];
        p = &self->nodes[cur];
        p->next = &self->nodes[nx];
        p->prev = &self->nodes[pv];
    }
    return 0;
}

/* @from 0x0f82c0
   Selects the first node of the list whose start delay has passed; -1 if none. */
int CRadioQue_SelectReady(CRadioQue *self)
{
    if (self->queued <= 0)
        return -1;
    RadioNode *head = self->listHead;
    RadioNode *p = head;
    for (int i = 1; i <= self->queued; i++) {
        if (p->delay <= 0) {
            self->selected = p;
            return 0;
        }
        if (p->next == head)
            break;
        p = p->next;
    }
    return -1;
}

/* @from 0x0f8318
   Unlinks a node from the list and frees it. */
int CRadioQue_Unlink(CRadioQue *self, RadioNode *p)
{
    if (!p)
        return -1;
    if (!p->prev)
        return -1;
    self->queued--;
    if (p == self->listHead) {
        if (self->queued == 0)
            self->listHead = 0;
        else
            self->listHead = p->next;
    }
    RadioNode *prev = p->prev;
    RadioNode *next = p->next;
    prev->next = next;
    next->prev = prev;
    p->next = 0;
    p->prev = 0;
    return 0;
}

/* @from 0x0f83a8
   Adds the staged run to the queue: into a free slot linked in at the list's
   end, or, when the queue is full, over the least important node if the run is more
   important. Returns -1 if nothing was staged or there was no room. */
int CRadioQue_AddStaged(CRadioQue *self)
{
    int best = -1;
    if (self->staged.n == 0)
        return -1;
    int n = self->queued;
    int8_t pri = self->staged.e[0].tab->pri;
    if (n >= self->maxNodes) {
        for (int i = 0; i < self->maxNodes; i++) {
            if (pri < self->nodes[i].e[0].tab->pri) {
                pri = self->nodes[i].e[0].tab->pri;
                best = i;
            }
        }
        if (best < 0)
            return -1;
    } else {
        if (n == 0) {
            self->listHead = &self->nodes[0];
            best = 0;
            self->listHead->prev = self->listHead;
            self->listHead->next = self->listHead;
        } else {
            RadioNode *tail = self->listHead->prev;
            int i;
            for (i = 0; i < self->maxNodes; i++) {
                if (self->nodes[i].prev == 0) {
                    best = i;
                    break;
                }
            }
            if (best < 0)
                return -1;
            tail->next = &self->nodes[best];
            self->listHead->prev = &self->nodes[best];
            self->nodes[best].prev = tail;
            self->nodes[best].next = self->listHead;
        }
        self->queued = n + 1;
    }
    self->staged.serial = ++self->serial;
    self->staged.prev = self->nodes[best].prev;
    self->staged.next = self->nodes[best].next;
    self->nodes[best] = self->staged;
    return 0;
}

/* @from 0x0f8560
   Clears the staged run. */
void CRadioQue_ClearStaged(CRadioQue *self)
{
    self->staged.n = 0;
}

/* @from 0x0f8568
   Drops every queued node whose run is not more important than pri. */
int CRadioQue_DropBelow(CRadioQue *self, int8_t pri)
{
    if (self->queued <= 0)
        return -1;
    for (int i = 0; i < self->maxNodes; i++) {
        RadioNode *p = &self->nodes[i];
        if (p->prev && !(p->e[0].tab->pri < pri))
            CRadioQue_Unlink(self, p);
    }
    return 0;
}
