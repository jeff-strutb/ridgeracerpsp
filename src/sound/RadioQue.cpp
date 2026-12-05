/* The radio DJ speech queue object file (retail 0x0f7acc to 0x0f8610; its debug prints say
   "RadioQue"). The queue holds up to 32 nodes, each a run of up to 8 scripts to be spoken
   together, in a circular doubly linked list ordered by priority and age. A new run is first
   staged, then added on the next update, replacing the least important node when the queue
   is full. Each update also counts down the nodes' wait times, drops nodes whose time ran out,
   re-sorts the list and selects the first node whose start delay has passed. */

int SoundDebugPrint(const char *fmt, ...);

extern "C" {
int f_0f6b90(void);
}

namespace Radio {

/* A script entry of the DJ's script tables. */
struct Ent {
    unsigned short table;
    short script;
    int m4[5];
    int waitTime;
    int startDelay;
};

/* A script table's attributes. */
struct Tab {
    signed char pri;       /* priority: the smaller, the more important */
    unsigned char flags;   /* bit 1: drops queued runs of lower priority */
};

/* A script's play record. */
struct Rec {
    unsigned short v[4];
};

/* One script of a node. */
struct Item {
    Rec rec;
    Ent *ent;
    Tab *tab;
    int b;
};

/* A queue node. */
struct Node {
    Item e[8];
    int wait;              /* +160: frames (x16) left before the run is dropped */
    int delay;             /* +164: frames (x16) left before the run may start */
    unsigned short n;      /* +168: number of scripts */
    unsigned int serial;   /* +172: order of addition */
    Node *prev;            /* +176 (0 while the node is free) */
    Node *next;            /* +180 */
};

class CQue {
public:
    CQue();
    ~CQue();
    void Update(int stop);
    Node *GetSelected();
    Ent *GetScript(int i);
    int GetScriptCount();
    Node *GetNode(int node);
    Ent *GetNodeScript(int node, int i);
    int GetNodeScriptCount(int node);
    int StageRun(Ent **ents, Rec *recs, unsigned short n, Tab *t, int b);
    int RemoveSelected();
    void Reset();
    int SetMaxNodes(short max);
    int HasStaged();
    int CountDown();
    int SortNodes();
    int SelectReady();
    int Unlink(Node *p);
    int AddStaged();
    void ClearStaged();
    int DropBelow(signed char pri);

    short maxNodes;          /* queue length limit */
    int queued;            /* nodes queued */
    unsigned int serial;   /* serial counter */
    Node nodes[32];
    Node staged;        /* the staged run */
    Node *listHead;       /* the list's head */
    Node *selected;       /* the selected node */
};

/* @implements 0x0f7acc us _ZN5Radio4CQueC2Ev
   WHAT IT DOES: Makes an empty queue of 32 nodes (base object constructor). */
/* @implements 0x0f7b14 us _ZN5Radio4CQueC1Ev
   WHAT IT DOES: The same, complete object constructor. */
CQue::CQue()
{
    maxNodes = 32;
    queued = 0;
    serial = 0;
    for (int i = 0; i < 32; i++) {
        nodes[i].prev = 0;
        nodes[i].next = 0;
        nodes[i].serial = 0;
    }
    listHead = &nodes[0];
    selected = 0;
    staged.n = 0;
}

/* @implements 0x0f7b5c us _ZN5Radio4CQueD2Ev
   WHAT IT DOES: Nothing (base object destructor). */
/* @implements 0x0f7b64 us _ZN5Radio4CQueD1Ev
   WHAT IT DOES: Nothing (complete object destructor). */
CQue::~CQue()
{
}

/* @implements 0x0f7b6c us _ZN5Radio4CQue6UpdateEi
   WHAT IT DOES: The per frame update: drops the selection, adds the staged run, counts the
   wait times down unless stopped, re-sorts the list and selects the next node to play. */
void CQue::Update(int stop)
{
    selected = 0;
    AddStaged();
    ClearStaged();
    if (!stop)
        CountDown();
    SortNodes();
    SelectReady();
}

/* @implements 0x0f7bd0 us _ZN5Radio4CQue11GetSelectedEv
   WHAT IT DOES: The selected node, or 0. */
Node *CQue::GetSelected()
{
    Node *p = selected;
    if (!p)
        return 0;
    return p;
}

/* @implements 0x0f7be8 us _ZN5Radio4CQue9GetScriptEi
   WHAT IT DOES: Script i's entry of the selected node; 0 with a message if i is out of range. */
Ent *CQue::GetScript(int i)
{
    Node *p = selected;
    if (!p)
        return 0;
    if (i < 0 || i >= p->n) {
        SoundDebugPrint("RadioQue: GetSelectTableAttr Failed! Invalid NodeNo:%d\n", i);
        return 0;
    }
    return p->e[i].ent;
}

/* @implements 0x0f7c44 us _ZN5Radio4CQue14GetScriptCountEv
   WHAT IT DOES: The number of scripts of the selected node, or -1. */
int CQue::GetScriptCount()
{
    Node *p = selected;
    if (!p)
        return -1;
    return p->n;
}

/* @draft 0x0f7c5c us _ZN5Radio4CQue7GetNodeEi
   REMAINING DIFFERENCE: retail keeps the result in a3 apart from the walked pointer (v1),
   restoring the zero after the print call; here the two share one register. The result
   variable's lifetime across the print call is not yet matched.
   Tried 'Node *r = 0;' at the top (no else), keeping 'r = 0;' after the print: 15 -> 22 words.
   The top zero and the in-loop 'move rX,v1' then match retail's shape, but the after-print
   'r = 0' is dropped as redundant, so r crosses the call in s0. Retail kept that re-set; what
   stops the redundancy removal is the open question. Restored.
   WHAT IT DOES: The node at a position of the list; 0 when the queue is empty or the position
   is out of range. */
Node *CQue::GetNode(int node)
{
    Node *r;
    if (queued > 0) {
        Node *p = listHead;
        if (node < 0 || node >= maxNodes) {
            SoundDebugPrint("RadioQue: GetPlayParam Failed! Invalid NodeNo:%d\n", node);
            r = 0;
        } else {
            for (int i = 0; i < node; i++)
                p = p->next;
            r = p;
        }
    } else {
        r = 0;
    }
    return r;
}

/* @draft 0x0f7cc4 us _ZN5Radio4CQue13GetNodeScriptEii
   REMAINING DIFFERENCE: the same result register difference as GetNode.
   Diagnosis (2026-11-16): retail's 'move a3,zero' comes before the queued load in block 0, so r
   is born at entry and conflicts with the incoming i (a2): r takes a3 and i is copied to t0.
   Here r is born after the tests and shares a2 with p. Same open question as GetNode (an
   up-front 'r = 0' loses the after-print re-set); not retried here.
   WHAT IT DOES: Script i's entry of the node at a position of the list, or 0. */
Ent *CQue::GetNodeScript(int node, int i)
{
    Ent *r;
    if (queued > 0) {
        Node *p = listHead;
        if (node < 0 || node >= maxNodes) {
            SoundDebugPrint("RadioQue: GetTableAttr Failed! Invalid NodeNo:%d\n", node);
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

/* @draft 0x0f7d40 us _ZN5Radio4CQue18GetNodeScriptCountEi
   REMAINING DIFFERENCE: the same result register difference as GetNode.
   Retail sets the -1 into a3 first thing (before the queued load), so r is initialised up front
   and lives in a3 (not v1, which holds the walked pointer). Tried 'int r = -1;' at the top
   with 'return -1;' after the print: 13 -> 19 words (the failure path gets its own epilogue
   and r still shares v1); restored.
   WHAT IT DOES: The number of scripts of the node at a position of the list, or -1. */
int CQue::GetNodeScriptCount(int node)
{
    int r;
    if (queued > 0) {
        Node *p = listHead;
        if (node < 0 || node >= maxNodes) {
            SoundDebugPrint("RadioQue: GetScriptNum Failed! Invalid NodeNo:%d\n", node);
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

/* @draft 0x0f7da8 us _ZN5Radio4CQue8StageRunEPPNS_3EntEPNS_3RecEtPNS_3TabEi
   REMAINING DIFFERENCE: retail indexes ents[i] and recs[i] afresh in each pass (offset register
   first) and assigns the saved registers in another order; here the entry pointer is strength
   reduced.
   Diagnosis (2026-11-16): loop.c strength-reduces the ents[i] and recs[i] address givs here;
   retail keeps only the destination item pointer (+20) reduced and rebuilds the other two
   from i (sll a3,2 / sll a3,3). Retail also binds n to s1, t to s2, ents to s3, b to s4 and
   recs to s5 (here s2, s1, s5, s3, s4). No source lever identified; no change.
   WHAT IT DOES: Stages a run of n scripts. A run already staged this frame is kept if it is
   more important, or on a coin toss if it is equally important. A run whose table says so
   first drops the queued runs of lower priority. Returns -1 if the run was not staged. */
int CQue::StageRun(Ent **ents, Rec *recs, unsigned short n, Tab *t, int b)
{
    if (n == 0) {
        SoundDebugPrint("RadioQue: Set Que Failed! ScriptNum is Zero \n");
        return -1;
    }
    signed char pri = t->pri;
    if (staged.n != 0) {
        signed char cur = staged.e[0].tab->pri;
        if (cur < pri)
            return -1;
        if (pri == cur && (f_0f6b90() & 1))
            return -1;
    }
    if (t->flags & 2)
        DropBelow(t->pri);
    staged.n = n;
    staged.wait = ents[0]->waitTime;
    staged.delay = ents[0]->startDelay;
    for (int i = 0; i < n; i++) {
        Item *d = &staged.e[i];
        d->ent = ents[i];
        unsigned short *dp = d->rec.v;
        const unsigned short *sp = recs[i].v;
        for (int k = 0; k < 4; k++)
            *dp++ = *sp++;
        d->tab = t;
        d->b = b;
    }
    return 0;
}

/* @implements 0x0f7f00 us _ZN5Radio4CQue14RemoveSelectedEv
   WHAT IT DOES: Removes the selected node from the queue (it has been handed to the player). */
int CQue::RemoveSelected()
{
    Node *p = selected;
    if (!p) {
        SoundDebugPrint("RadioQue: Error: Shift Que Failed! No Select Que\n");
        return -1;
    }
    Unlink(p);
    selected = 0;
    return 0;
}

/* @implements 0x0f7f50 us _ZN5Radio4CQue5ResetEv
   WHAT IT DOES: Empties the queue and the staged run. */
void CQue::Reset()
{
    queued = 0;
    serial = 0;
    for (int i = 0; i < 32; i++) {
        nodes[i].prev = 0;
        nodes[i].next = 0;
        nodes[i].serial = 0;
    }
    listHead = 0;
    selected = 0;
    staged.n = 0;
}

/* @draft 0x0f7f8c us _ZN5Radio4CQue11SetMaxNodesEs
   REMAINING DIFFERENCE: retail keeps the limit store before the zero result after the first
   print (its call slot stays a nop); here sched2 puts the result first and it lands in the call
   slot.
   The failure print passes no argument in retail (its jal has no a1 setup; the %d reads the
   a1 left from the test): 7 -> 2 words. The remaining 2 are the order above (sched1 already
   has the zero result ahead of the store in .24.greg).
   Second pass 2026-11-16 (no edit): in .22.sched block 1 the zero set (insn 34, anti dep only
   on the call) is ready at clock 1 while the maxNodes store (insn 30) is not ready until clock 10
   (it waits on the call 26), so it is not a luid tie: sched1 hoists the zero. Both orders keep
   the jal slot a nop. Matching needs the zero set not ready before the store (e.g. depending
   on the call or the store); no source shape for that identified.
   WHAT IT DOES: Sets the queue length limit (at most 32). */
int CQue::SetMaxNodes(short max)
{
    if ((unsigned short)max <= 32) {
        SoundDebugPrint("RadioQue: Set QueMax[%d]\n", max);
        maxNodes = max;
        return 0;
    }
    SoundDebugPrint("RadioQue: Set QueMax Failed! Invalid QueMax[%d]\n");
    return -1;
}

/* @implements 0x0f7ff4 us _ZN5Radio4CQue9HasStagedEv
   WHAT IT DOES: Tells whether a run is staged. */
int CQue::HasStaged()
{
    return staged.n != 0;
}

/* @implements 0x0f8000 us _ZN5Radio4CQue9CountDownEv
   WHAT IT DOES: Counts every queued node's wait time and start delay down by 16, and drops a
   node whose wait time has run out if its first script has one. */
int CQue::CountDown()
{
    if (queued <= 0)
        return -1;
    Node *p = listHead;
    int n = queued;
    for (int i = 1; i <= n; i++) {
        int w = p->wait;
        Ent *e = p->e[0].ent;
        Node *next = p->next;
        if (w > 0) {
            p->wait = w - 16;
            w = p->wait;
        }
        int d = p->delay;
        if (d > 0)
            p->delay = d - 16;
        if (w <= 0 && e->waitTime != 0) {
            SoundDebugPrint("RadioQue: Wait Time up! Table[%d] Scr[%d]\n", e->table, e->script);
            Unlink(p);
        }
        p = next;
    }
    return 0;
}

/* @draft 0x0f80c8 us _ZN5Radio4CQue9SortNodesEv
   REMAINING DIFFERENCE: in the slot scan retail stores the priority before loading the serial
   (they may alias there) and keeps the array base in a3; here the serial load is hoisted above
   the store.
   Diagnosis (2026-11-16): retail forms sp + i*4 once in a3 and stores pri and ser through it
   (128(a3), 256(a3)), so sched1 sees a non-frame base it cannot tell apart from p->serial;
   here each store gets a fresh 'addu vX,a2,sp' (frame base, known not to alias) and the load
   is hoisted. Untried: a source shape that gives pri/ser one shared i-indexed base pointer.
   WHAT IT DOES: Re-sorts the queue: orders the node slots by priority, then by age (free slots
   last), and relinks the used ones into the circular list in that order, the most important
   first. */
int CQue::SortNodes()
{
    int idx[32];
    int pri[32];
    unsigned int ser[32];
    int n = queued;
    int i, j;

    if (n <= 0)
        return -1;
    for (i = 0; i < maxNodes; i++) {
        Node *p = &nodes[i];
        if (p->prev) {
            pri[i] = p->e[0].tab->pri;
            ser[i] = p->serial;
        } else {
            pri[i] = -1;
            ser[i] = 0;
        }
        idx[i] = i;
    }
    for (i = 0; i < maxNodes - 1; i++) {
        for (j = maxNodes - 1; j > i; j--) {
            if (pri[j - 1] > pri[j] || (pri[j - 1] == pri[j] && ser[j - 1] > ser[j])) {
                int t = pri[j];
                pri[j] = pri[j - 1];
                pri[j - 1] = t;
                unsigned int s = ser[j];
                ser[j] = ser[j - 1];
                ser[j - 1] = s;
                int k = idx[j];
                idx[j] = idx[j - 1];
                idx[j - 1] = k;
            }
        }
    }
    int first = maxNodes - n;
    listHead = &nodes[idx[first]];
    for (i = first; i < maxNodes; i++) {
        int cur = idx[i];
        int nx, pv;
        if (i + 1 < maxNodes)
            nx = idx[i + 1];
        else
            nx = idx[first];
        if (i == first)
            pv = idx[maxNodes - 1];
        else
            pv = idx[i - 1];
        Node *q = &nodes[cur];
        q->next = &nodes[nx];
        q->prev = &nodes[pv];
    }
    return 0;
}

/* @implements 0x0f82c0 us _ZN5Radio4CQue11SelectReadyEv
   WHAT IT DOES: Selects the first node of the list whose start delay has passed; -1 if none. */
int CQue::SelectReady()
{
    if (queued <= 0)
        return -1;
    Node *head = listHead;
    Node *p = head;
    for (int i = 1; i <= queued; i++) {
        if (p->delay <= 0) {
            selected = p;
            return 0;
        }
        if (p->next == head)
            break;
        p = p->next;
    }
    return -1;
}

/* @implements 0x0f8318 us _ZN5Radio4CQue6UnlinkEPNS_4NodeE
   WHAT IT DOES: Unlinks a node from the list and frees it. */
int CQue::Unlink(Node *p)
{
    if (!p) {
        SoundDebugPrint("RadioQue: Error: Delete Que Failed! QueNode Addr is NULL\n");
        return -1;
    }
    if (!p->prev) {
        SoundDebugPrint("RadioQue: Error: Delete Que Failed! The Que is not registered \n");
        return -1;
    }
    queued--;
    if (p == listHead) {
        if (queued == 0)
            listHead = 0;
        else
            listHead = p->next;
    }
    Node *prev = p->prev;
    Node *next = p->next;
    prev->next = next;
    next->prev = prev;
    p->next = 0;
    p->prev = 0;
    return 0;
}

/* @implements 0x0f83a8 us _ZN5Radio4CQue9AddStagedEv
   WHAT IT DOES: Adds the staged run to the queue: into a free slot linked in at the list's
   end, or, when the queue is full, over the least important node if the run is more
   important. Returns -1 if nothing was staged or there was no room. */
int CQue::AddStaged()
{
    int best = -1;
    if (staged.n == 0)
        return -1;
    int n = queued;
    signed char pri = staged.e[0].tab->pri;
    if (n >= maxNodes) {
        for (int i = 0; i < maxNodes; i++) {
            if (pri < nodes[i].e[0].tab->pri) {
                pri = nodes[i].e[0].tab->pri;
                best = i;
            }
        }
        if (best < 0) {
            SoundDebugPrint("RadioQue: Add Que Failed! Que Max[%d %d]. Prior[%d]\n", queued, maxNodes, pri);
            return -1;
        }
    } else {
        if (n == 0) {
            listHead = &nodes[0];
            best = 0;
            listHead->prev = listHead;
            listHead->next = listHead;
        } else {
            Node *tail = listHead->prev;
            int i;
            for (i = 0; i < maxNodes; i++) {
                if (nodes[i].prev == 0) {
                    best = i;
                    break;
                }
            }
            if (best < 0)
                return -1;
            tail->next = &nodes[best];
            listHead->prev = &nodes[best];
            nodes[best].prev = tail;
            nodes[best].next = listHead;
        }
        queued = n + 1;
    }
    staged.serial = ++serial;
    staged.prev = nodes[best].prev;
    staged.next = nodes[best].next;
    nodes[best] = staged;
    return 0;
}

/* @implements 0x0f8560 us _ZN5Radio4CQue11ClearStagedEv
   WHAT IT DOES: Clears the staged run. */
void CQue::ClearStaged()
{
    staged.n = 0;
}

/* @implements 0x0f8568 us _ZN5Radio4CQue9DropBelowEa
   WHAT IT DOES: Drops every queued node whose run is not more important than pri. */
int CQue::DropBelow(signed char pri)
{
    if (queued <= 0)
        return -1;
    for (int i = 0; i < maxNodes; i++) {
        Node *p = &nodes[i];
        if (p->prev && !(p->e[0].tab->pri < pri))
            Unlink(p);
    }
    return 0;
}

}
