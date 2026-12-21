/* The radio DJ manager object file (retail 0x0f6c14 to 0x0f7acc, Radio::CPlayer; its debug
   prints say "RadioManager"). The 16 byte object kept in g_radioPlayer owns the DJ's speech queue
   (RadioQue.cpp), one stream select channel and the script data tables. It looks up the
   scripts that fit a spoken condition, queues them, and each frame hands the queue's head to
   the stream channel when the channel is free. */

namespace Radio { struct Ent; struct Rec; struct Tab; }

extern "C" int GetSpeakerChannel(int);
extern "C" int CheckSpeakerChannels();

void SoundDebugPrint(const char *fmt, ...);

extern "C" {
/* The speech queue (its own object file). */
void RadioQueCtor(void *q) __asm__("_ZN5Radio4CQueC1Ev");
void RadioQueDtor(void *q) __asm__("_ZN5Radio4CQueD1Ev");
int RadioQueSetMaxNodes(void *q, int max) __asm__("_ZN5Radio4CQue11SetMaxNodesEs");

/* The stream select channel (its own object file). */
void RadioStateCtor(void *s) __asm__("_ZN5Radio6CStateC1Ev");
void RadioStateDtor(void *s) __asm__("_ZN5Radio6CStateD1Ev");
void RadioStateInitialize(void *s, int a, int b) __asm__("_ZN5Radio6CState10InitializeEii");
int RadioStateGetCurrentFile(void *s) __asm__("_ZN5Radio6CState14GetCurrentFileEv");
int RadioStateGetScriptId(void *s) __asm__("_ZN5Radio6CState11GetScriptIdEv");
int RadioStateGetCondition(void *s) __asm__("_ZN5Radio6CState12GetConditionEv");
int RadioStateIsPlayingScript(void *s, unsigned short id) __asm__("_ZN5Radio6CState15IsPlayingScriptEt");
int RadioStateWillUseChannel(void *s) __asm__("_ZN5Radio6CState14WillUseChannelEi");
int RadioStateCanQueue(void *s) __asm__("_ZN5Radio6CState8CanQueueEv");
int RadioStateCanBeCut(void *s) __asm__("_ZN5Radio6CState8CanBeCutEv");
int RadioStateIsIdle(void *s) __asm__("_ZN5Radio6CState6IsIdleEv");
int RadioStateIsEmpty(void *s) __asm__("_ZN5Radio6CState7IsEmptyEv");
void RadioStateTakeNode(void *s, void *node, unsigned short n, int ch) __asm__("_ZN5Radio6CState8TakeNodeEPNS_4NodeEti");
void RadioStateStop(void *s) __asm__("_ZN5Radio6CState4StopEv");
void RadioStateReserveStop(void *s) __asm__("_ZN5Radio6CState11ReserveStopEv");
int RadioStatePauseOn(void *s) __asm__("_ZN5Radio6CState7PauseOnEv");
int RadioStatePauseOff(void *s) __asm__("_ZN5Radio6CState8PauseOffEv");
void RadioStateUpdate(void *s) __asm__("_ZN5Radio6CState6UpdateEv");

/* The script data tables (their own object file). */
void RadioDataCtor(void *d) __asm__("_ZN5Radio5CDataC1Ev");
void RadioDataDtor(void *d) __asm__("_ZN5Radio5CDataD1Ev");
int RadioDataSetData(void *d, void *data) __asm__("_ZN5Radio5CData7SetDataEPv");
int RadioDataResetData(void *d) __asm__("_ZN5Radio5CData9ResetDataEv");
void *RadioDataGetScriptEntry(void *d, unsigned short voice, short cond) __asm__("_ZN5Radio5CData14GetScriptEntryEts");
void *RadioDataGetTableCondition(void *d, unsigned short voice, short table) __asm__("_ZN5Radio5CData17GetTableConditionEts");
short RadioDataGetSubIndex(void *d, unsigned short voice, short cond) __asm__("_ZN5Radio5CData11GetSubIndexEts");
int RadioDataSelectScript(void *d, unsigned short voice, short cond, void *opt) __asm__("_ZN5Radio5CData12SelectScriptEtsPNS_3OptE");
int RadioDataGetFileNumbers(void *d, void *ent, void *rec) __asm__("_ZN5Radio5CData14GetFileNumbersEPNS_3EntEPs");
int RadioDataGetTableNum(void *d) __asm__("_ZN5Radio5CData11GetTableNumEv");
int RadioDataGetLogMax(void *d) __asm__("_ZN5Radio5CData9GetLogMaxEv");
int RadioDataGetQueMax(void *d) __asm__("_ZN5Radio5CData9GetQueMaxEv");
int RadioDataGetStreamNum(void *d) __asm__("_ZN5Radio5CData12GetStreamNumEv");
int RadioDataGetScriptNum(void *d, unsigned short id) __asm__("_ZN5Radio5CData12GetScriptNumEt");
void RadioDataClearPlayHistory(void *d) __asm__("_ZN5Radio5CData16ClearPlayHistoryEv");
void RadioDataAddPlayCount(void *d, unsigned short id) __asm__("_ZN5Radio5CData12AddPlayCountEt");
void RadioDataSetLogMax(void *d, int v) __asm__("_ZN5Radio5CData9SetLogMaxEs");
void RadioDataLogPlayedScript(void *d, void *x) __asm__("_ZN5Radio5CData15LogPlayedScriptEPNS_3EntE");
int RadioDataIsEqualFileNo(void *d, void *p, void *x) __asm__("_ZN5Radio5CData13IsEqualFileNoEPNS_3EntES2_");
int RadioDataGetTableNo(void *d, int set) __asm__("_ZN5Radio5CData10GetTableNoEi");
void RadioDataUpdate(void *d) __asm__("_ZN5Radio5CData6UpdateEv");
short RadioConditionNumber(void *t, short v);
}

namespace Radio {

/* The speech queue: its node count at +4. */
struct CQue {
    void Update(int);
    void * GetSelected();
    void * GetScript(int);
    int GetScriptCount();
    void * GetNodeScript(int, int);
    int GetNodeScriptCount(int);
    int StageRun(Radio::Ent * *, Radio::Rec *, unsigned short, Radio::Tab *, int);
    int RemoveSelected();
    void Reset();
    int HasStaged();
    CQue() { RadioQueCtor(this); }
    ~CQue() { RadioQueDtor(this); }
    short maxNodes;
    int queued;     /* nodes queued */
    char nodes[6084];
};

/* The stream select channel. */
struct CSel {
    CSel() { RadioStateCtor(this); }
    ~CSel() { RadioStateDtor(this); }
    int firstCh;
    int secondCh;
    int channel;     /* the stream channel it plays on */
    int streamState[6];   /* the streams and their indices */
    int playing;
    int step;
    int savedStep;
    int fileIndex;
    int scriptIndex;
    int scriptCount;
    int blankLeft;
    int items[44];
};

/* The script data tables. */
struct CData {
    CData() { RadioDataCtor(this); }
    ~CData() { RadioDataDtor(this); }
    char data[436];
    void *helper;
};

/* A script entry of the tables. */
struct Ent {
    unsigned short table;
    short key;
    unsigned short id;
    short cond;
    char p8[4];
    short next;       /* the next script's number, negative for none */
    short tabCond;    /* the condition table reference when there is no next script */
    char p16[1];
    signed char speaker;
};

/* A script table's attributes. */
struct Tab {
    signed char pri;
    unsigned char flags;   /* bit 0: it cuts off the playing node */
};

/* A script's play record. */
struct Rec {
    int v[2];
};

/* Six per-speaker options passed along with a condition. */
struct Opt {
    signed char v[6];
};

/* A queue node: its play data. */
struct Node {
    int rec[2];
    Ent *ent;
    Tab *tab;
};

/* A queue node's table attribute. */
struct Attr {
    int p0;
    unsigned short id;
};

class CPlayer {
public:
    CPlayer();
    ~CPlayer();
    int Initialize(void *tableData);
    int Terminate();
    void ResetPlayback();
    void Reset();
    void ClearQueue();
    void StopSelect();
    int Pause();
    int Resume();
    int Update();
    int PickAndQueue(unsigned short voice, short cond, const Opt *opt, int b);
    int QueueConditions(unsigned short voice, const short *conds, unsigned short n);
    int IsScriptQueued(unsigned short id);
    int IsEntryQueued(Ent *p);
    int IsScriptPlaying(unsigned short id);
    int GetPlayingScriptId(int i);
    int GetPlayingCondition(int i);
    int IsSilent();
    int IsSelectIdle();
    int QueueCondition(unsigned short voice, short cond, const Opt *opt);
    int GetPlayState(int i);
    int GetPlayStep(int i);
    short GetPlayFile(int i);
    int GetBlankTime(int i);
    int GetScriptIndex(int i);
    int QueuedCount();
    int GetTableNum();
    int GetStreamNum();
    int GetScriptNum(unsigned short id);
    int GetCondition(unsigned short voice, short cond);
    int GetTableNo(int set);
    int f_0f7850();
    int f_0f7858();
    int QueueChain(unsigned short voice, short cond, Opt *opt, int b);
    int FindSelectOnStream(int ch);
    int FindBusySelect(int ch);
    int FindFreeSelect(int ch);

    int stopped;
    CQue *que;
    CSel *select[1];   /* the select channels */
    CData *data;
};

/* @implements 0x0f6c14 us _ZN5Radio7CPlayerC2Ev
   WHAT IT DOES: Creates the stream select channel, the speech queue and the script tables
   (base object constructor). */
/* @implements 0x0f6cc8 us _ZN5Radio7CPlayerC1Ev
   WHAT IT DOES: The same, complete object constructor. */
CPlayer::CPlayer()
{
    for (int i = 0; i < 1; i++)
        select[i] = new CSel;
    que = new CQue;
    data = new CData;
}

/* @implements 0x0f6d7c us _ZN5Radio7CPlayerD2Ev
   WHAT IT DOES: Deletes the script tables, the select channel and the queue (base object
   destructor). */
/* @implements 0x0f6e10 us _ZN5Radio7CPlayerD1Ev
   WHAT IT DOES: The same, complete object destructor. */
CPlayer::~CPlayer()
{
    if (data) {
        delete data;
        data = 0;
    }
    if (select[0]) {
        delete select[0];
        select[0] = 0;
    }
    if (que) {
        delete que;
        que = 0;
    }
}

/* @implements 0x0f6ea4 us _ZN5Radio7CPlayer10InitializeEPv
   WHAT IT DOES: Loads the script tables from the stream data, resets the select channel, sets
   the queue's speaker and length limits from the tables, clears everything and starts the
   tables' timer. Returns -1 if the tables would not load, else 0. */
int CPlayer::Initialize(void *tableData)
{
    if (RadioDataSetData(data, tableData))
        return -1;
    RadioStateInitialize(select[0], 0, -1);
    int v = RadioDataGetLogMax(data);
    if (v >= 0)
        RadioDataSetLogMax(data, v);
    v = RadioDataGetQueMax(data);
    if (v >= 0)
        RadioQueSetMaxNodes(que, v);
    Reset();
    CheckSpeakerChannels();
    return 0;
}

/* @implements 0x0f6f2c us _ZN5Radio7CPlayer9TerminateEv
   WHAT IT DOES: Clears everything and releases the script tables; -1 if that failed. */
int CPlayer::Terminate()
{
    Reset();
    return RadioDataResetData(data) ? -1 : 0;
}

/* @implements 0x0f6f60 us _ZN5Radio7CPlayer13ResetPlaybackEv
   WHAT IT DOES: Clears everything. */
void CPlayer::ResetPlayback()
{
    Reset();
}

/* @implements 0x0f6f7c us _ZN5Radio7CPlayer5ResetEv
   WHAT IT DOES: Marks the manager running and clears the tables' state, the queue and the
   select channel. */
void CPlayer::Reset()
{
    stopped = 0;
    RadioDataClearPlayHistory(data);
    ((Radio::CQue *)que)->Reset();
    RadioStateStop(select[0]);
}

/* @implements 0x0f6fb8 us _ZN5Radio7CPlayer10ClearQueueEv
   WHAT IT DOES: Clears the speech queue. */
void CPlayer::ClearQueue()
{
    ((Radio::CQue *)que)->Reset();
}

/* @implements 0x0f6fd4 us _ZN5Radio7CPlayer10StopSelectEv
   WHAT IT DOES: Stops the select channel. */
void CPlayer::StopSelect()
{
    RadioStateStop(select[0]);
}

/* @implements 0x0f6ff0 us _ZN5Radio7CPlayer5PauseEv
   WHAT IT DOES: Marks the manager stopped and pauses the select channel. */
int CPlayer::Pause()
{
    stopped = 1;
    RadioStatePauseOn(select[0]);
    return 0;
}

/* @implements 0x0f7018 us _ZN5Radio7CPlayer6ResumeEv
   WHAT IT DOES: Marks the manager running and resumes the select channel. */
int CPlayer::Resume()
{
    stopped = 0;
    RadioStatePauseOff(select[0]);
    return 0;
}

/* @implements 0x0f703c us _ZN5Radio7CPlayer6UpdateEv
   WHAT IT DOES: The per frame step. Updates the queue; while running, takes the queue's head
   node, finds the stream channel for its speaker, and if a channel is free (or the node may
   interrupt the one playing) hands the node and its scripts to the select channel, marks the
   scripts used and drops the node from the queue. Then updates the select channel and the
   tables. Returns -1 while stopped, else 0. */
int CPlayer::Update()
{
    ((Radio::CQue *)que)->Update(stopped);
    if (stopped != 0)
        return -1;
    Node *n = (Node *)((Radio::CQue *)que)->GetSelected();
    if (n) {
        int spk = n->ent->speaker;
        int ch = GetSpeakerChannel(spk);
        Tab *tab = n->tab;
        if (ch < 0) {
            SoundDebugPrint("RadioManager: Invalid Stream Ch:%d Speaker:%d\n", ch, spk);
            ((Radio::CQue *)que)->RemoveSelected();
        } else {
            int sel = FindFreeSelect(ch);
            if (tab->flags & 1) {
                int k = FindSelectOnStream(ch);
                if (k >= 0) {
                    if (RadioStateCanBeCut(select[k]) == 1) {
                        sel = k;
                        RadioStateStop(select[k]);
                    }
                }
                k = FindBusySelect(ch);
                if (k >= 0)
                    RadioStateReserveStop(select[k]);
            }
            if (sel >= 0) {
                int num = ((Radio::CQue *)que)->GetScriptCount();
                RadioStateTakeNode(select[sel], n, num, ch);
                for (int i = 0; i < num; i++) {
                    Attr *a = (Attr *)((Radio::CQue *)que)->GetScript(i);
                    if (a) {
                        RadioDataAddPlayCount(data, a->id);
                        RadioDataLogPlayedScript(data, a);
                    }
                }
                ((Radio::CQue *)que)->RemoveSelected();
            }
        }
    }
    RadioStateUpdate(select[0]);
    RadioDataUpdate(data);
    return 0;
}

/* @implements 0x0f7208 us _ZN5Radio7CPlayer12PickAndQueueEtsPKNS_3OptEi
   WHAT IT DOES: Asks for a voice's condition with the given speaker options (all -1 when none
   are given): the tables pick a script condition, and that condition is queued. Returns the
   picked condition, negative if none fits. */
int CPlayer::PickAndQueue(unsigned short voice, short cond, const Opt *opt, int b)
{
    Opt o;
    if (opt) {
        o = *opt;
    } else {
        for (int i = 0; i < 6; i++)
            o.v[i] = -1;
    }
    int r = RadioDataSelectScript(data, voice, cond, &o);
    if (r >= 0)
        QueueChain(voice, r, &o, b);
    return r;
}

/* @implements 0x0f72d8 us _ZN5Radio7CPlayer15QueueConditionsEtPKst
   WHAT IT DOES: Queues a fixed list of a voice's conditions (ended early by a negative one):
   looks up each condition's script entry and play record, then the table of the first entry,
   and sets them into the queue. Returns -1 on any failure, else 0. */
int CPlayer::QueueConditions(unsigned short voice, const short *conds, unsigned short n)
{
    Rec recs[8];
    Ent *ents[8];
    Ent *e;

    for (int i = 0; i < n; i++) {
        short c = conds[i];
        if (c < 0)
            break;
        c = RadioDataGetSubIndex(data, voice, c);
        if (c < 0)
            break;
        e = (Ent *)RadioDataGetScriptEntry(data, voice, c);
        if (!e)
            return -1;
        RadioDataGetFileNumbers(data, e, &recs[i]);
        ents[i] = e;
    }
    e = ents[0];
    void *t = RadioDataGetTableCondition(data, voice, e->cond);
    if (!t) {
        SoundDebugPrint("RadioManager: SetScriptArray Failed! GetTabelCondition Failed \n");
        return -1;
    }
    return ((Radio::CQue *)que)->StageRun((Radio::Ent * *)ents, (Radio::Rec *)recs, n, (Radio::Tab *)t, -1) < 0 ? -1 : 0;
}

/* @implements 0x0f7404 us _ZN5Radio7CPlayer14IsScriptQueuedEt
   WHAT IT DOES: Tells whether any queued node holds a script with the given id. */
int CPlayer::IsScriptQueued(unsigned short id)
{
    int nodes = que->queued;
    for (int i = 0; i < nodes; i++) {
        int k = ((Radio::CQue *)que)->GetNodeScriptCount(i);
        for (int j = 0; j < k; j++) {
            Attr *a = (Attr *)((Radio::CQue *)que)->GetNodeScript(i, j);
            if (a && a->id == id)
                return 1;
        }
    }
    return 0;
}

/* @implements 0x0f74c0 us _ZN5Radio7CPlayer13IsEntryQueuedEPNS_3EntE
   WHAT IT DOES: Tells whether the given script entry is already in the queue (as the tables
   compare them), printing its condition when it is. */
int CPlayer::IsEntryQueued(Ent *p)
{
    int nodes = que->queued;
    if (p == 0)
        return 0;
    for (int i = 0; i < nodes; i++) {
        int k = ((Radio::CQue *)que)->GetNodeScriptCount(i);
        for (int j = 0; j < k; j++) {
            void *a = ((Radio::CQue *)que)->GetNodeScript(i, j);
            if (a) {
                if (RadioDataIsEqualFileNo(data, p, a) == 1) {
                    SoundDebugPrint("RadioManager: Addr IN QUE no: %d\n", p->key);
                    return 1;
                }
            }
        }
    }
    return 0;
}

/* @implements 0x0f75b0 us _ZN5Radio7CPlayer15IsScriptPlayingEt
   WHAT IT DOES: Tells whether the select channel is playing the script with the given id. */
int CPlayer::IsScriptPlaying(unsigned short id)
{
    return RadioStateIsPlayingScript(select[0], id) == 1;
}

/* @implements 0x0f75d8 us _ZN5Radio7CPlayer18GetPlayingScriptIdEi
   WHAT IT DOES: Passes on select channel i's RadioStateGetScriptId. */
int CPlayer::GetPlayingScriptId(int i)
{
    return RadioStateGetScriptId(select[i]);
}

/* @implements 0x0f75fc us _ZN5Radio7CPlayer19GetPlayingConditionEi
   WHAT IT DOES: Passes on select channel i's RadioStateGetCondition. */
int CPlayer::GetPlayingCondition(int i)
{
    return RadioStateGetCondition(select[i]);
}

/* @implements 0x0f7620 us _ZN5Radio7CPlayer8IsSilentEv
   WHAT IT DOES: Tells whether the DJ has fallen silent: the select channel is idle, the queue
   is empty and no queue entry is selected. */
int CPlayer::IsSilent()
{
    for (int i = 0; i < 1; i++) {
        if (!RadioStateIsEmpty(select[i]))
            return 0;
    }
    if (que->queued > 0 || ((Radio::CQue *)que)->HasStaged() == 1)
        return 0;
    return 1;
}

/* @implements 0x0f7684 us _ZN5Radio7CPlayer12IsSelectIdleEv
   WHAT IT DOES: Tells whether the select channel is idle. */
int CPlayer::IsSelectIdle()
{
    return RadioStateIsEmpty(select[0]) != 0;
}

/* @implements 0x0f76a4 us _ZN5Radio7CPlayer14QueueConditionEtsPKNS_3OptE
   WHAT IT DOES: Queues a given script condition directly with the given speaker options (all
   -1 when none are given). */
int CPlayer::QueueCondition(unsigned short voice, short cond, const Opt *opt)
{
    Opt o;
    if (opt) {
        o = *opt;
    } else {
        for (int i = 0; i < 6; i++)
            o.v[i] = -1;
    }
    return QueueChain(voice, cond, &o, -1);
}

/* @implements 0x0f7724 us _ZN5Radio7CPlayer12GetPlayStateEi
   WHAT IT DOES: Select channel i's word at +36. */
int CPlayer::GetPlayState(int i)
{
    return select[i]->playing;
}

/* @implements 0x0f7738 us _ZN5Radio7CPlayer11GetPlayStepEi
   WHAT IT DOES: Select channel i's word at +40. */
int CPlayer::GetPlayStep(int i)
{
    return select[i]->step;
}

/* @implements 0x0f774c us _ZN5Radio7CPlayer11GetPlayFileEi
   WHAT IT DOES: Select channel i's RadioStateGetCurrentFile, as a short. */
short CPlayer::GetPlayFile(int i)
{
    return RadioStateGetCurrentFile(select[i]);
}

/* @implements 0x0f7774 us _ZN5Radio7CPlayer12GetBlankTimeEi
   WHAT IT DOES: Select channel i's word at +60. */
int CPlayer::GetBlankTime(int i)
{
    return select[i]->blankLeft;
}

/* @implements 0x0f7788 us _ZN5Radio7CPlayer14GetScriptIndexEi
   WHAT IT DOES: Select channel i's word at +52. */
int CPlayer::GetScriptIndex(int i)
{
    return select[i]->scriptIndex;
}

/* @implements 0x0f779c us _ZN5Radio7CPlayer11QueuedCountEv
   WHAT IT DOES: The number of queued nodes. */
int CPlayer::QueuedCount()
{
    return que->queued;
}

/* @implements 0x0f77a8 us _ZN5Radio7CPlayer11GetTableNumEv
   WHAT IT DOES: Passes on the tables' RadioDataGetTableNum. */
int CPlayer::GetTableNum()
{
    return RadioDataGetTableNum(data);
}

/* @implements 0x0f77c4 us _ZN5Radio7CPlayer12GetStreamNumEv
   WHAT IT DOES: Passes on the tables' RadioDataGetStreamNum. */
int CPlayer::GetStreamNum()
{
    return RadioDataGetStreamNum(data);
}

/* @implements 0x0f77e0 us _ZN5Radio7CPlayer12GetScriptNumEt
   WHAT IT DOES: Passes on the tables' RadioDataGetScriptNum for an id. */
int CPlayer::GetScriptNum(unsigned short id)
{
    return RadioDataGetScriptNum(data, id);
}

/* @implements 0x0f7800 us _ZN5Radio7CPlayer12GetConditionEts
   WHAT IT DOES: The condition number of a voice's script entry, or -1 if there is none. */
int CPlayer::GetCondition(unsigned short voice, short cond)
{
    Ent *e = (Ent *)RadioDataGetScriptEntry(data, voice, cond);
    if (!e)
        return -1;
    return e->key;
}

/* @implements 0x0f7834 us _ZN5Radio7CPlayer10GetTableNoEi
   WHAT IT DOES: Passes on the tables' RadioDataGetTableNo for a set. */
int CPlayer::GetTableNo(int set)
{
    return RadioDataGetTableNo(data, set);
}

/* @implements 0x0f7850 us f_0f7850
   WHAT IT DOES: Returns -1. */
int CPlayer::f_0f7850()
{
    return -1;
}

/* @implements 0x0f7858 us f_0f7858
   WHAT IT DOES: Returns 0. */
int CPlayer::f_0f7858()
{
    return 0;
}

/* @draft 0x0f7860 us _ZN5Radio7CPlayer10QueueChainEtsPNS_3OptEi
   REMAINING DIFFERENCE: in retail the loop counter and the two record pointers are stepped in
   the loop's last block, after the next entry's lookup; here sched1's interblock pass hoists
   those increments into the loop's first block (seen in the -da sched dump), and the
   table-pick branch's continue/break layout is inverted.
   WHAT IT DOES: Queues a script condition and the chain of conditions it leads to (up to 8):
   each entry names its next condition, or a table from which the tables pick one with the
   speaker options. The entries, their play records and the first entry's table go into the
   queue. Returns -1 if the select channel cannot take more or a lookup fails, else 0. */
int CPlayer::QueueChain(unsigned short voice, short cond, Opt *opt, int b)
{
    short conds[8];
    Rec recs[8];
    Ent *ents[8];
    unsigned short n = 0;

    if (RadioStateCanQueue(select[0])) {
        Ent *e = (Ent *)RadioDataGetScriptEntry(data, voice, cond);
        if (!e)
            return -1;
        void *t = RadioDataGetTableCondition(data, voice, e->cond);
        if (t) {
            conds[0] = cond;
            for (int i = 0; i < 8; i++) {
                RadioDataGetFileNumbers(data, e, &recs[i]);
                short next = e->next;
                ents[i] = e;
                n++;
                if (next >= 0) {
                    cond = RadioDataGetSubIndex(data, e->table, next);
                } else {
                    short tab = e->tabCond;
                    if (tab < 0)
                        break;
                    int r = RadioDataSelectScript(data, voice, RadioConditionNumber(data->helper, tab), opt);
                    if (r < 0)
                        break;
                    cond = r;
                }
                e = (Ent *)RadioDataGetScriptEntry(data, voice, cond);
                conds[n] = cond;
            }
            if (((Radio::CQue *)que)->StageRun((Radio::Ent * *)ents, (Radio::Rec *)recs, n, (Radio::Tab *)t, b) >= 0)
                return 0;
        } else {
            SoundDebugPrint("RadioManager: Add Que Failed! GetTabelCondition Failed \n");
        }
    } else {
        SoundDebugPrint("RadioManager: AddQue Failed! Now Cannot AddQue\n");
    }
    return -1;
}

/* @implements 0x0f7a1c us _ZN5Radio7CPlayer18FindSelectOnStreamEi
   WHAT IT DOES: The select channel playing on stream channel ch: 0, or -1 if none. */
int CPlayer::FindSelectOnStream(int ch)
{
    for (int i = 0; i < 1; i++) {
        if (ch == select[i]->channel)
            return i;
    }
    return -1;
}

/* @implements 0x0f7a34 us _ZN5Radio7CPlayer14FindBusySelectEi
   WHAT IT DOES: The select channel that is busy: 0, or -1 if none. */
int CPlayer::FindBusySelect(int ch)
{
    for (int i = 0; i < 1; i++) {
        if (RadioStateWillUseChannel(select[i]) == 1)
            return i;
    }
    return -1;
}

/* @implements 0x0f7a5c us _ZN5Radio7CPlayer14FindFreeSelectEi
   WHAT IT DOES: A free select channel for stream channel ch: -1 if a channel already plays
   on ch or is busy, else the last idle channel (-1 if none). */
int CPlayer::FindFreeSelect(int ch)
{
    int r = -1;
    for (int i = 0; i < 1; i++) {
        if (ch == select[i]->channel || RadioStateWillUseChannel(select[i]) == 1)
            return -1;
        if (RadioStateIsIdle(select[i]) == 1)
            r = i;
    }
    return r;
}

}
