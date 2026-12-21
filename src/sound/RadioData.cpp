/* The radio DJ script tables object file (retail 0x10ac24 to 0x10bd14, Radio::CData; its
   debug prints say "RadioData"). It holds the script table data handed over from the stream
   data: a header, one sub header per table (id, script count, offset of its 48 byte script
   entries) and a condition table after the sub headers. Per script it keeps the frame of the
   last play and a play count, and it keeps a ring log of the last scripts played (up to
   LogMax of 100) so a script is not repeated too soon. Script selection weighs the matching
   scripts by their probability byte. A one byte condition helper (its own object file) maps
   file numbers of 30000 and above and tests the per-speaker options. */

int SoundDebugPrint(const char *fmt, ...);

extern "C" {
int SoundRandom(void);
}

namespace Radio {

/* A table's sub header. */
struct Sub {
    unsigned short id;
    unsigned short count;
    int off;                /* its script entries, from the start of the table data */
};

/* The table data's header; the sub headers follow it, then the condition table. */
struct Header {
    char p0[4];
    unsigned short num;     /* tables */
    unsigned short total;   /* scripts in all tables */
    short streams;
    char pa[12];
    short conds;
    short logMax;
    short queMax;
    char p1c[4];
    Sub sub[1];
};

/* A script entry (48 bytes). */
struct Ent {
    unsigned short table;   /* the table it belongs to (its id) */
    short key;              /* the script number, sorted within its table */
    unsigned short id;      /* index into the per-script arrays */
    short cond;
    char p8[2];
    unsigned char nfile;
    unsigned char flag;     /* logged when played */
    char pc[5];
    signed char speaker;    /* the speaker of the script (a stream channel is chosen from it) */
    signed char prob;
    unsigned char max;      /* play count limit, 0 for none */
    char p14[12];
    unsigned short again;   /* replay gap */
    signed char spk[6];
    short file[4];
};

/* Six per-speaker options passed along with a condition. */
struct Opt {
    signed char v[6];
};

/* The condition helper (its own object file). */
class CCond {
public:
    CCond() { Init(); }
    ~CCond() { Term(); }
    void Init();
    void Term();
    short RemapFileNumber(short v);
    int SpeakerMatches(signed char v, int i, Ent *e);
    char unused;
};

class CPlayer {
public:
    int IsScriptQueued(unsigned short id);
    int IsEntryQueued(Ent *p);
    int IsScriptPlaying(unsigned short id);
    int GetPlayingScriptId(int i);
};

class CData {
public:
    CData();
    ~CData();
    int SetData(void *data);
    int ResetData();
    Ent *GetScriptEntry(unsigned short table, short sub);
    short *GetTableCondition(unsigned short table, short cond);
    short GetSubIndex(unsigned short table, short key);
    int SelectScript(unsigned short table, short cond, Opt *opt);
    int GetFileNumbers(Ent *e, short *out);
    int GetTableNum();
    int GetLogMax();
    int GetQueMax();
    int GetStreamNum();
    int GetScriptNum(unsigned short table);
    int GetTotalScriptNum();
    int GetConditionNum();
    int ClearPlayHistory();
    void AddPlayCount(unsigned short id);
    int SetLogMax(short v);
    int LogPlayedScript(Ent *e);
    int IsEqualFileNo(Ent *a, Ent *b);
    int GetTableNo(int i);
    /* Follows the select channel's stream: stamps the previous script when it changes. */
    void StepPlaying()
    {
        if (playingId != g_radioPlayer->GetPlayingScriptId(0)) {
            if (playingId >= 0)
                lastPlayFrame[playingId] = frame;
            playingId = g_radioPlayer->GetPlayingScriptId(0);
        }
    }
    void Update();
    int SetTableData(void *data);
    int ResetTableData();
    Sub *GetTableSubHeader(unsigned short table);
    int GetTableIndex(unsigned short table);
    int MatchesSpeakerOptions(Opt *opt, Ent *e);
    Ent *GetScriptEntryOverall(unsigned short i);
    int IsAgainTimeOk(unsigned short id, unsigned short again);
    void ClearLog();
    int AddToLog(Ent *e);
    int IsRecentlyPlayed(Ent *e);

    int logCount;                 /* log: entries */
    int logHead;                 /* log: oldest */
    int logTail;                 /* log: next free */
    Ent *log[100];
    short logMax;             /* LogMax */
    unsigned int *lastPlayFrame;     /* per script: frame of its last play */
    int *playCount;              /* per script: play count */
    Header *tables;
    unsigned int frame;      /* frame counter */
    int playingId;               /* the select channel's current stream */
    CCond *helper;
};

}

extern Radio::CPlayer *g_radioPlayer;

namespace Radio {

/* @implements 0x10ac24 us _ZN5Radio5CDataC2Ev
   WHAT IT DOES: Creates the condition helper (base object constructor). */
/* @implements 0x10ac78 us _ZN5Radio5CDataC1Ev
   WHAT IT DOES: The same, complete object constructor. */
CData::CData()
{
    helper = new CCond;
}

/* @implements 0x10accc us _ZN5Radio5CDataD2Ev
   WHAT IT DOES: Deletes the condition helper (base object destructor). */
/* @implements 0x10ad18 us _ZN5Radio5CDataD1Ev
   WHAT IT DOES: The same, complete object destructor. */
CData::~CData()
{
    if (helper) {
        delete helper;
        helper = 0;
    }
}

/* @implements 0x10ad64 us _ZN5Radio5CData7SetDataEPv
   WHAT IT DOES: Sets the table data, allocates the per-script play frame and count arrays,
   clears them and the log and sets LogMax to 100. Returns -1 for no data, else 0. */
int CData::SetData(void *data)
{
    if (SetTableData(data))
        return -1;
    Header *h = tables;
    unsigned short n = h->total;
    lastPlayFrame = new unsigned int[n];
    playCount = new int[n];
    ClearPlayHistory();
    ClearLog();
    logMax = 100;
    SoundDebugPrint("RadioData: Set Data: TableNum:%d ScriptNum:%d\n", h->num, n);
    return 0;
}

/* @implements 0x10ae00 us _ZN5Radio5CData9ResetDataEv
   WHAT IT DOES: Drops the table data and frees the per-script arrays. Returns -1 when no
   data was set, else 0. */
int CData::ResetData()
{
    if (ResetTableData())
        return -1;
    if (lastPlayFrame) {
        delete[] lastPlayFrame;
        lastPlayFrame = 0;
    }
    if (playCount) {
        delete[] playCount;
        playCount = 0;
    }
    return 0;
}

/* @implements 0x10ae6c us _ZN5Radio5CData14GetScriptEntryEts
   WHAT IT DOES: Returns script entry sub of the given table, or 0 for an unknown table or an
   index out of range. */
Ent *CData::GetScriptEntry(unsigned short table, short sub)
{
    Sub *s = GetTableSubHeader(table);
    if (!s) {
        SoundDebugPrint("RadioData: Error: GetTableAttr Failed! Invaild TableNo[%d]\n", table);
        return 0;
    }
    if (sub >= s->count || sub < 0) {
        SoundDebugPrint("RadioData: Error: Get TableAttr Failed! Invalid SubIndex[%d] ScriptNum[%d]\n", sub, s->count);
        return 0;
    }
    return (Ent *)((char *)tables + s->off) + sub;
}

/* @implements 0x10af20 us _ZN5Radio5CData17GetTableConditionEts
   WHAT IT DOES: Returns the condition table cell of the given table and condition (the
   table follows the sub headers, one row per table), or 0 for an unknown table.
   HOW: the condition arm writes `r = 0` into one result variable (so the print arm carries no
   `return 0`, which would be predicted unlikely and moved out of line behind the epilogue); the
   print function is declared int, so its call sets v0 and the `move v0,zero` after it stays
   out of the jal delay slot (retail's `jal; nop; move v0,zero`). */
short *CData::GetTableCondition(unsigned short table, short cond)
{
    short idx = GetTableIndex(table);
    if (idx < 0) {
        SoundDebugPrint("RadioData: GetTableCondition Failed! Invaild TableNo[%d]\n", table);
        return 0;
    }
    int n = GetConditionNum();
    if (n < 0)
        return 0;
    short *r;
    if ((cond < 0) & (cond >= n)) {
        SoundDebugPrint("RadioData: GetTableCondition Failed! Invaild Condition[%d]\n", cond);
        r = 0;
    } else {
        short k = cond + idx * n;
        r = (short *)&tables->sub[GetTableNum()] + k;
    }
    return r;
}

/* @implements 0x10aff0 us _ZN5Radio5CData11GetSubIndexEts
   WHAT IT DOES: Binary searches the given table's entries for the key; returns its index or
   -1. */
short CData::GetSubIndex(unsigned short table, short key)
{
    Sub *t = GetTableSubHeader(table);
    Ent *e, *q;
    short lo, hi, mid;
    if (!t) {
        SoundDebugPrint("RadioData: Error: GetSubIndex Failed! Invaild TableNo[%d]\n", table);
        return -1;
    }
    e = (Ent *)((char *)tables + t->off);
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
    SoundDebugPrint("RadioData: Error: GetSubIndex Failed! Not Found TableNo[%d] ScriptNo[%d]\n", table, key);
    return -1;
}

/* @draft 0x10b0f8 us _ZN5Radio5CData12SelectScriptEtsPNS_3OptE
   WHAT IT DOES: Picks a script of the given table for the condition. Candidates are the
   entries with that condition whose replay gap has passed, under their play limit, whose
   speaker options fit and (if logged) not in the log; one is drawn by probability (or
   uniformly when every probability is negative). Returns its index in the table, or
   0x80000001 for an unknown table, 0x80000002 for no candidate, 0x80000003 when the draw
   fails.
   DRAFT: two registers: retail gives the probability total s6 and the IsAgainTimeOk result s5
   (swapped here), and builds the result in v0 where this builds it in v1 and copies it. */
int CData::SelectScript(unsigned short table, short cond, Opt *opt)
{
    short list[256];
    signed char prob[256];
    int sel = -1;
    int num = 0;
    int r;
    int total = 0;
    int i;
    Sub *s = GetTableSubHeader(table);
    if (!s)
        return 0x80000001;
    Ent *e = (Ent *)((char *)tables + s->off);
    int n = s->count;
    short *lp = list;
    for (i = 0; i < n; i++, e++) {
        if (e->cond != cond)
            continue;
        r = IsAgainTimeOk(e->id, e->again);
        if (r != 1)
            continue;
        if (e->max != 0 && playCount[e->id] >= e->max)
            continue;
        if (MatchesSpeakerOptions(opt, e) != 1)
            continue;
        if (e->flag != 0 && IsRecentlyPlayed(e) != 0)
            continue;
        *lp++ = i;
        prob[num++] = e->prob;
        if (num >= 256) {
            SoundDebugPrint("RadioData: SelectList Over! Num[%d]\n", num);
            break;
        }
    }
    if (num == 0)
        return 0x80000002;
    for (i = 0; i < num; i++)
        total += prob[i];
    if (total > 0) {
        unsigned char r = SoundRandom() % 100;
        unsigned char acc = 0;
        for (i = 0; i < num; i++) {
            if (prob[i] > 0) {
                acc += prob[i];
                if (r < acc) {
                    sel = i;
                    break;
                }
            }
        }
    } else if (total == 0) {
        SoundDebugPrint("RadioData: Probability Total is Zero.\n");
    } else {
        sel = SoundRandom() % num;
    }
    if (sel >= 0)
        return list[sel];
    return 0x80000003;
}

/* @implements 0x10b3a4 us _ZN5Radio5CData14GetFileNumbersEPNS_3EntEPs
   WHAT IT DOES: Copies the entry's four file numbers, mapping those of 30000 and above
   through the condition helper. */
int CData::GetFileNumbers(Ent *e, short *out)
{
    unsigned short *p = (unsigned short *)e->file;
    for (int i = 0; i < 4; i++) {
        unsigned short v = *p;
        if ((short)v < 30000)
            *out = v;
        else
            *out = helper->RemapFileNumber(v - 30000);
        p++;
        out++;
    }
    return 0;
}

/* @implements 0x10b428 us _ZN5Radio5CData11GetTableNumEv
   WHAT IT DOES: Returns the number of tables, or -1 when no data is set. */
int CData::GetTableNum()
{
    if (tables)
        return tables->num;
    SoundDebugPrint("RadioData: Error: Get TableNum Failed! Table Data has been Not Set yet\n");
    return -1;
}

/* @implements 0x10b460 us _ZN5Radio5CData9GetLogMaxEv
   WHAT IT DOES: Returns the tables' LogMax, or -1 when no data is set. */
int CData::GetLogMax()
{
    if (tables)
        return tables->logMax;
    SoundDebugPrint("RadioData: Error: Get LogMax Failed! Table Data has been Not Set yet\n");
    return -1;
}

/* @implements 0x10b498 us _ZN5Radio5CData9GetQueMaxEv
   WHAT IT DOES: Returns the tables' QueMax, or -1 when no data is set. */
int CData::GetQueMax()
{
    if (tables)
        return tables->queMax;
    SoundDebugPrint("RadioData: Error: Get QueMax Failed! Table Data has been Not Set yet\n");
    return -1;
}

/* @implements 0x10b4d0 us _ZN5Radio5CData12GetStreamNumEv
   WHAT IT DOES: Returns the number of streams, or -1 when no data is set. */
int CData::GetStreamNum()
{
    if (tables)
        return tables->streams;
    SoundDebugPrint("RadioData: Error: Get StreamNum Failed! Table Data has been Not Set yet\n");
    return -1;
}

/* @implements 0x10b508 us _ZN5Radio5CData12GetScriptNumEt
   WHAT IT DOES: Returns the given table's script count, or -1 for an unknown table. */
int CData::GetScriptNum(unsigned short table)
{
    Sub *s = GetTableSubHeader(table);
    if (s)
        return s->count;
    SoundDebugPrint("RadioData: Error: Get ScriptNum Failed! TableNo[%d]\n", table);
    return -1;
}

/* @implements 0x10b554 us _ZN5Radio5CData17GetTotalScriptNumEv
   WHAT IT DOES: Returns the scripts in all tables, or -1 when no data is set. */
int CData::GetTotalScriptNum()
{
    if (tables)
        return tables->total;
    SoundDebugPrint("RadioData: Error: Get Table Script TotalNum! Table Data has been Not Set yet\n");
    return -1;
}

/* @implements 0x10b58c us _ZN5Radio5CData15GetConditionNumEv
   WHAT IT DOES: Returns the number of conditions, or -1 when no data is set. */
int CData::GetConditionNum()
{
    if (tables)
        return tables->conds;
    SoundDebugPrint("RadioData: GetConditionNum Failed ! Table Data has been Not Set yet\n");
    return -1;
}

/* @implements 0x10b5c4 us _ZN5Radio5CData16ClearPlayHistoryEv
   WHAT IT DOES: Clears every script's play frame and count, the log, the frame counter and
   the current stream. Returns -1 when no data is set, else 0. */
int CData::ClearPlayHistory()
{
    int n = GetTotalScriptNum();
    if (n < 0)
        return -1;
    for (int i = 0; i < n; i++) {
        lastPlayFrame[i] = 0;
        playCount[i] = 0;
    }
    ClearLog();
    frame = 0;
    playingId = -1;
    return 0;
}

/* @implements 0x10b63c us _ZN5Radio5CData12AddPlayCountEt
   WHAT IT DOES: Counts one play of the script. */
void CData::AddPlayCount(unsigned short id)
{
    playCount[id]++;
}

/* @implements 0x10b65c us _ZN5Radio5CData9SetLogMaxEs
   WHAT IT DOES: Sets LogMax (0 to 100). Returns -1 for a value out of range, else 0.
   HOW: the failure arm returns -1 inside the else; the success arm falls to a shared 'return 0',
   so the zero result sits in its own block and stays after the LogMax store (sched1 cannot
   hoist it over the store, which is slow to issue behind the print call). The failure print
   passes no argument: it reads the a1 left from the test, as retail's single 'move a1,s0'.
   WAITS: no
   entry: a0 this, a1 v (short); exit: LogMax written when in range */
int CData::SetLogMax(short v)
{
    if ((unsigned short)v <= 100) {
        SoundDebugPrint("RadioData: Set LogMax[%d]\n", v);
        logMax = v;
    } else {
        SoundDebugPrint("RadioData: Set LogMax Failed! Invalid LogMax[%d]\n");
        return -1;
    }
    return 0;
}

/* @implements 0x10b6c4 us _ZN5Radio5CData15LogPlayedScriptEPNS_3EntE
   WHAT IT DOES: Logs the entry if it is a logged one. Returns -1 if it is not, else 0. */
int CData::LogPlayedScript(Ent *e)
{
    if (!e->flag)
        return -1;
    AddToLog(e);
    return 0;
}

/* @draft 0x10b6f0 us _ZN5Radio5CData13IsEqualFileNoEPNS_3EntES2_
   WHAT IT DOES: Tells whether two entries are the same script or play the same files.
   DRAFT: retail sets up the two file pointers after the loop's guard and keeps the count in
   t2 and the index in t1; here they are set up before it with the index in a3.
   Tried (2026-11-16): indexing a->file[i] / b->file[i] instead of the two pointers gives
   retail's guard, index and count order (beqz; i = 0; count in t2) but loop.c does not
   strength-reduce the addresses (sll/addu per iteration, 34/39 words): retail's pointers are
   reduced or written after the guard. Reverted. */
int CData::IsEqualFileNo(Ent *a, Ent *b)
{
    if (a == 0 || b == 0) {
        SoundDebugPrint("RadioData: IsEqualledFileNo Failed! Invalid Addr 0x%x 0x%x\n", a, b);
        return 0;
    }
    if (a->id == b->id)
        return 1;
    if (a->nfile == 0)
        return 0;
    int i = 0;
    if (i < a->nfile) {
        short *p = a->file;
        short *q = b->file;
        do {
            if (*p != *q)
                return 0;
            i++;
            p++;
            q++;
        } while (i < a->nfile);
    }
    return 1;
}

/* @implements 0x10b788 us _ZN5Radio5CData10GetTableNoEi
   WHAT IT DOES: Returns the id of table i, or -1. */
int CData::GetTableNo(int i)
{
    Header *h = tables;
    if (!h) {
        SoundDebugPrint("RadioData: GetTableNo Failed! Table Data has been Not Set yet\n");
        return -1;
    }
    if (i < 0 || i >= h->num) {
        SoundDebugPrint("RadioData: GetTableNo Failed! Invalid Table Index:%d\n", i);
        return -1;
    }
    Sub *s = &h->sub[i];
    return s->id;
}

/* @draft 0x10b7f0 us _ZN5Radio5CData6UpdateEv
   WHAT IT DOES: The per-frame step: when the select channel's stream changes, stamps the
   previous stream's script with the frame and takes the new one; counts the frame.
   DRAFT: retail keeps a second copy of this (s1) for the final store of the new stream, and
   the player pointer's high half in s2; the source shape that keeps that copy is not found. */
void CData::Update()
{
    StepPlaying();
    frame++;
}

/* @implements 0x10b874 us _ZN5Radio5CData12SetTableDataEPv
   WHAT IT DOES: Sets the table data. Returns -1 for none, else 0. */
int CData::SetTableData(void *data)
{
    if (!data) {
        SoundDebugPrint("RadioData: Error: Set Table Data Failed! Data Addr is NULL\n");
        return -1;
    }
    tables = (Header *)data;
    return 0;
}

/* @implements 0x10b8b0 us _ZN5Radio5CData14ResetTableDataEv
   WHAT IT DOES: Drops the table data. Returns -1 when none was set, else 0. */
int CData::ResetTableData()
{
    int r = 0;
    if (tables)
        tables = 0;
    else {
        SoundDebugPrint("RadioData: Error: Reset Table Data Failed! Table Data has been Not Set yet\n");
        r = -1;
    }
    return r;
}

/* @implements 0x10b8f4 us _ZN5Radio5CData17GetTableSubHeaderEt
   WHAT IT DOES: Returns the sub header of the table with the given id, or 0.
   HOW: the table loop comes first in the source, the missing-data error arm last: the result
   pseudo's first set is then the loop's `r = s`, not the invariant `return 0`, which would
   double its live length (allocpri: 1804 -> 902, below the count's 1190, so the count took a3).
   WAITS: no. entry: this, table id; exit: sub header pointer or 0. */
Sub *CData::GetTableSubHeader(unsigned short table)
{
    Header *h = tables;
    if (h) {
        Sub *s = h->sub;
        int n = h->num;
        for (int i = 0; i < n; i++, s++) {
            Sub *r = s;
            if (r->id == table)
                return r;
        }
        SoundDebugPrint("RadioData: GetTableSubHeader Failed! Not Found Table[%d]\n", table);
        return 0;
    }
    SoundDebugPrint("RadioData: Error: Get Table SubHeader Failed! Table Data has been Not Set yet\n");
    return 0;
}

/* @implements 0x10b96c us _ZN5Radio5CData13GetTableIndexEt
   WHAT IT DOES: Returns the index of the table with the given id, or -1. */
int CData::GetTableIndex(unsigned short table)
{
    Header *h = tables;
    if (!h) {
        SoundDebugPrint("RadioData: GetTableIndex Failed! Table Data has been Not Set yet\n");
        return -1;
    }
    int n = h->num;
    Sub *s = h->sub;
    for (int i = 0; i < n; i++, s++)
        if (s->id == table)
            return i;
    SoundDebugPrint("RadioData: GetTableIndex Failed! Not Found Table[%d]\n", table);
    return -1;
}

/* @implements 0x10b9e4 us _ZN5Radio5CData21MatchesSpeakerOptionsEPNS_3OptEPNS_3EntE
   WHAT IT DOES: Tells whether the entry fits the per-speaker options: each speaker set in
   both must pass the condition helper's test. */
int CData::MatchesSpeakerOptions(Opt *opt, Ent *e)
{
    for (int i = 0; i < 6; i++) {
        if (opt->v[i] >= 0 && e->spk[i] >= 0) {
            if (!helper->SpeakerMatches(opt->v[i], i, e))
                return 0;
        }
    }
    return 1;
}

/* @implements 0x10ba78 us _ZN5Radio5CData21GetScriptEntryOverallEt
   WHAT IT DOES: Returns script entry i counted over all tables, or 0. */
Ent *CData::GetScriptEntryOverall(unsigned short i)
{
    int n = GetTotalScriptNum();
    if (i >= n) {
        SoundDebugPrint("RadioData: GetTableAttr2 Failed! Invalid Index[%d] ScrTotal[%d]\n", i, n);
        return 0;
    }
    Header *h = tables;
    if (!h) {
        SoundDebugPrint("RadioData: GetTableAttr2 Failed! Table Data has been Not Set yet\n");
        return 0;
    }
    return (Ent *)((char *)h + h->sub[0].off) + i;
}

/* @implements 0x10bb08 us _ZN5Radio5CData13IsAgainTimeOkEtt
   WHAT IT DOES: Tells whether the script's replay gap has passed since its last play (always
   when never played). With a gap, also asks the player whether it is queued or playing; the
   answer is not used. */
int CData::IsAgainTimeOk(unsigned short id, unsigned short again)
{
    if (again != 0) {
        if (g_radioPlayer->IsScriptQueued(id) == 1 || g_radioPlayer->IsScriptPlaying(id) == 1) {
        }
    }
    unsigned int t = lastPlayFrame[id];
    if (t == 0)
        return 1;
    if (t < frame)
        return again * 100 < (frame - t) * 16;
    SoundDebugPrint("RadioData: IsAgainTimeOk Failed! Invalid AaginCnt[%d][%d] FrameCnt\n", id, t, frame);
    return 0;
}

/* @implements 0x10bbdc us _ZN5Radio5CData8ClearLogEv
   WHAT IT DOES: Empties the log. */
void CData::ClearLog()
{
    logTail = logHead = logCount = 0;
}

/* @implements 0x10bbec us _ZN5Radio5CData8AddToLogEPNS_3EntE
   WHAT IT DOES: Adds the entry to the log, dropping the oldest when it holds LogMax. */
int CData::AddToLog(Ent *e)
{
    int count = logCount;
    int tail = logTail;
    int head = logHead;
    if (count >= logMax) {
        if (++head >= logMax)
            head = 0;
    } else
        count++;
    logCount = count;
    logHead = head;
    log[tail] = e;
    tail++;
    if (tail >= logMax)
        tail = 0;
    logTail = tail;
    return 0;
}

/* @implements 0x10bc58 us _ZN5Radio5CData16IsRecentlyPlayedEPNS_3EntE
   WHAT IT DOES: Tells whether the entry (as IsEqualFileNo compares) is in the log or the
   player's queue.
   HOW: the queue test is written `if (IsEntryQueued(e) == 1) return 1; return 0;`; if-conversion
   then makes the flag in a temporary and copies it to the result register (the `move v1,v0`
   retail has); `return IsEntryQueued(e) == 1` stores the flag into the result directly. */
int CData::IsRecentlyPlayed(Ent *e)
{
    int pos = logHead;
    for (int i = 0; i < logCount; i++) {
        if (IsEqualFileNo(e, log[pos]) == 1)
            return 1;
        pos++;
        if (pos >= logMax)
            pos = 0;
    }
    if (g_radioPlayer->IsEntryQueued(e) == 1)
        return 1;
    return 0;
}

}
