/* The radio DJ's playback state machine object file (retail 0x0f8610 to 0x0f970c; its debug
   prints say "RadioState" and "StateManager"). The 240 byte object owns two stream players
   (RadioStream.cpp) and plays one queue node: for each script of the node it picks the
   stream channel of the script's speaker, asks the stream for the script's sound files one
   after another, waits for each to be ready and to end, and waits out the blank time
   between scripts. When the next script is on the other channel the two players are swapped
   so the next file can be prepared while the current one plays. */

void SoundDebugPrint(const char *fmt, ...);

extern "C" {
int GetSpeakerChannel(signed char speaker);

/* The stream player (its own object file). */
void RadioStreamCtor(void *s) __asm__("_ZN5Radio7CStreamC1Ev");
void RadioStreamDtor(void *s) __asm__("_ZN5Radio7CStreamD1Ev");
int RadioStreamLoadFile(void *s, int table, int script) __asm__("_ZN5Radio7CStream8LoadFileEii");
int RadioStreamStart(void *s) __asm__("_ZN5Radio7CStream5StartEv");
void RadioStreamStop(void *s) __asm__("_ZN5Radio7CStream4StopEv");
int RadioStreamPause(void *s) __asm__("_ZN5Radio7CStream5PauseEv");
int RadioStreamResume(void *s) __asm__("_ZN5Radio7CStream6ResumeEv");
int RadioStreamSetupChannel(void *s, int ch, int b) __asm__("_ZN5Radio7CStream12SetupChannelEii");
int RadioStreamSelectChannel(void *s, int ch) __asm__("_ZN5Radio7CStream13SelectChannelEi");
int RadioStreamIsFinished(void *s) __asm__("_ZN5Radio7CStream10IsFinishedEv");
int RadioStreamIsReady(void *s) __asm__("_ZN5Radio7CStream7IsReadyEv");
int RadioStreamTakePreload(void *s, int script, int r) __asm__("_ZN5Radio7CStream11TakePreloadEii");
int RadioStreamHasPreload(void *s) __asm__("_ZN5Radio7CStream10HasPreloadEv");
int RadioStreamGetPreload(void *s, int script) __asm__("_ZN5Radio7CStream10GetPreloadEi");
}

int g_radioReadyWait;   /* frames spent waiting for a stream to get ready */

namespace Radio {

/* A script entry of the DJ's script tables. */
struct Ent {
    unsigned short table;
    short script;        /* the script number in its table */
    unsigned short id;
    short cond;          /* the condition it answers */
    char p8[2];
    unsigned char nfile; /* number of sound files */
    char p11[6];
    signed char speaker;
    char p18[2];
    int blank;           /* blank time after the script */
};

/* A script table's attributes. */
struct Tab {
    signed char pri;
    unsigned char flags;   /* 0x8: nothing may be queued while it plays, 0x10: it cannot be cut off */
};

/* One script of a queue node. */
struct Item {
    short rec[4];   /* the script's sound files */
    Ent *ent;
    Tab *tab;
    int b;
};

struct Items {
    Item e[8];
};

/* A queue node (RadioQue.cpp). */
struct Node {
    Items items;
};

/* The stream player. */
struct CStream {
    CStream() { RadioStreamCtor(this); }
    ~CStream() { RadioStreamDtor(this); }
    void *primary;
    void *secondary;
};

class CState {
public:
    CState();
    ~CState();
    int Initialize(int ch, int ch2);
    short GetCurrentFile();
    int GetCurrentTable();
    int GetCurrentScript();
    int GetScriptId();
    int GetCondition();
    int IsPlayingScript(unsigned short id);
    int Has(unsigned short id)
    {
        for (int i = 0; i < scriptCount; i++) {
            if (items.e[i].ent->id == id)
                return 1;
        }
        return 0;
    }
    int WillUseChannel(int ch);
    int CanQueue();
    int CanBeCut();
    int IsIdle();
    int IsEmpty();
    void TakeNode(Node *n, unsigned short num, int ch);
    void Stop();
    void ReserveStop();
    int PauseOn();
    int PauseOff();
    void Update();
    void StepIdle();
    void StepBegin();
    void StepSetChannel();
    void StepSetNextChannel();
    void StepPrepareFile();
    void StepNextFile();
    void StepSwapStreams();
    void StepWaitReady();
    void StepStart();
    void StepPrepareNext();
    void StepWaitEnd();
    void StepWaitBlank();
    void StepAdvance();
    void StepNextScript();
    void StepPaused();
    void StepError();
    void Clear();
    int GetFileCount();
    short GetNextFile();
    int GetNextChannel();

    int firstCh;             /* stream channel of the first player */
    int secondCh;             /* stream channel of the second player, -1 if none */
    int channel;             /* stream channel playing, -1 if none */
    CStream *cur;       /* the player in use */
    CStream *next;       /* the player preparing the next file */
    CStream *streams[2];
    int curIndex;            /* index of the player in use */
    int otherIndex;            /* index of the other player */
    int playing;            /* 0 idle, 1 playing */
    int step;            /* playing step */
    int savedStep;            /* step saved while paused */
    int fileIndex;            /* sound file of the script */
    int scriptIndex;            /* script of the node */
    unsigned short scriptCount; /* number of scripts */
    int blankLeft;            /* blank time left */
    Items items;          /* the node's scripts */
    int retries;           /* retries */
    int stopAfter;           /* stop after this script */
    int readyWait;           /* time waited for ready */
    int endWait;           /* time waited for the end */
};

/* @implements 0x0f8610 us _ZN5Radio6CStateC2Ev
   WHAT IT DOES: Creates the two stream players and makes the first one current (base object
   constructor). */
/* @implements 0x0f8694 us _ZN5Radio6CStateC1Ev
   WHAT IT DOES: The same, complete object constructor. */
CState::CState()
{
    streams[0] = new CStream;
    streams[1] = new CStream;
    otherIndex = 1;
    cur = streams[0];
    curIndex = 0;
    next = 0;
}

/* @implements 0x0f8718 us _ZN5Radio6CStateD2Ev
   WHAT IT DOES: Deletes the two stream players (base object destructor). */
/* @implements 0x0f8790 us _ZN5Radio6CStateD1Ev
   WHAT IT DOES: The same, complete object destructor. */
CState::~CState()
{
    if (streams[0]) {
        delete streams[0];
        streams[0] = 0;
    }
    if (streams[1]) {
        delete streams[1];
        streams[1] = 0;
    }
    cur = 0;
    next = 0;
}

/* @implements 0x0f8808 us _ZN5Radio6CState10InitializeEii
   WHAT IT DOES: Clears the state and sets the two players' stream channels (the first must be
   channel 0, the second channel 0 or none). Returns -1 for an invalid channel. */
int CState::Initialize(int ch, int ch2)
{
    Clear();
    if (ch < 0 || ch >= 1) {
        SoundDebugPrint("RadioState: StateManager Initialize Failed! Invalid Ch[%d]\n", ch);
        return -1;
    }
    RadioStreamSetupChannel(streams[0], ch, 0);
    channel = -1;
    firstCh = ch;
    if (ch2 >= 1) {
        SoundDebugPrint("RadioState: StateManager Initialize Failed! Invalid Another Ch[%d]\n", ch2);
        return -1;
    }
    if (ch2 >= 0)
        RadioStreamSetupChannel(streams[1], ch2, 0);
    secondCh = ch2;
    next = 0;
    return 0;
}

/* @implements 0x0f88b0 us _ZN5Radio6CState14GetCurrentFileEv
   WHAT IT DOES: The current script's current sound file, or -1. */
short CState::GetCurrentFile()
{
    short r = -1;
    if (items.e[scriptIndex].ent)
        r = items.e[scriptIndex].rec[fileIndex];
    return r;
}

/* @implements 0x0f88f4 us _ZN5Radio6CState15GetCurrentTableEv
   WHAT IT DOES: The current script's table, or -1. */
int CState::GetCurrentTable()
{
    int r = -1;
    Ent *e = items.e[scriptIndex].ent;
    if (e)
        r = e->table;
    return r;
}

/* @implements 0x0f8920 us _ZN5Radio6CState16GetCurrentScriptEv
   WHAT IT DOES: The current script's number, or -1. */
int CState::GetCurrentScript()
{
    int r = -1;
    Ent *e = items.e[scriptIndex].ent;
    if (e)
        r = e->script;
    return r;
}

/* @implements 0x0f894c us _ZN5Radio6CState11GetScriptIdEv
   WHAT IT DOES: The first script's id, or -1. */
int CState::GetScriptId()
{
    Ent *e = items.e[0].ent;
    if (!e)
        return -1;
    return e->id;
}

/* @implements 0x0f8964 us _ZN5Radio6CState12GetConditionEv
   WHAT IT DOES: The first script's word at +6, or -1. */
int CState::GetCondition()
{
    Ent *e = items.e[0].ent;
    if (!e)
        return -1;
    return e->cond;
}

/* @implements 0x0f897c us _ZN5Radio6CState15IsPlayingScriptEt
   WHAT IT DOES: Tells whether the node being played holds the script with the given id. */
int CState::IsPlayingScript(unsigned short id)
{
    int r = 0;
    if (items.e[0].ent) {
        for (int i = 0; i < scriptCount; i++) {
            if (items.e[i].ent->id == id) {
                r = 1;
                goto done;
            }
        }
        r = 0;
    }
done:
    return r;
}

/* @implements 0x0f89d0 us _ZN5Radio6CState14WillUseChannelEi
   WHAT IT DOES: Tells whether a later script of the node being played is on stream channel
   ch. */
int CState::WillUseChannel(int ch)
{
    if (channel < 0)
        return 0;
    for (int i = scriptIndex + 1; i < scriptCount; i++) {
        if (ch == GetSpeakerChannel(items.e[i].ent->speaker))
            return 1;
    }
    return 0;
}

/* @implements 0x0f8a74 us _ZN5Radio6CState8CanQueueEv
   WHAT IT DOES: Tells whether a new node may be queued: nothing is playing, or the node being
   played may be interrupted. */
int CState::CanQueue()
{
    int r = 1;
    if (items.e[0].ent) {
        int f = items.e[0].tab->flags & 8;
        r = f == 0;
    }
    return r;
}

/* @implements 0x0f8a98 us _ZN5Radio6CState8CanBeCutEv
   WHAT IT DOES: Tells whether the node being played does not interrupt (or nothing plays). */
int CState::CanBeCut()
{
    int r = 1;
    if (items.e[0].ent) {
        int f = items.e[0].tab->flags & 0x10;
        r = f == 0;
    }
    return r;
}

/* @implements 0x0f8abc us _ZN5Radio6CState6IsIdleEv
   WHAT IT DOES: Tells whether the state machine is idle. */
int CState::IsIdle()
{
    return playing == 0;
}

/* @implements 0x0f8ac8 us _ZN5Radio6CState7IsEmptyEv
   WHAT IT DOES: Tells whether the state machine is idle with no node. */
int CState::IsEmpty()
{
    if (playing == 0 && items.e[0].ent == 0)
        return 1;
    return 0;
}

/* @implements 0x0f8aec us _ZN5Radio6CState8TakeNodeEPNS_4NodeEti
   WHAT IT DOES: Takes a node to play: copies its scripts and sets the stream channel (the
   first player's when none is given). */
void CState::TakeNode(Node *n, unsigned short num, int ch)
{
    items = n->items;
    scriptCount = num;
    if (ch < 0)
        channel = firstCh;
    else
        channel = ch;
}

/* @implements 0x0f8b48 us _ZN5Radio6CState4StopEv
   WHAT IT DOES: Stops the player in use and clears the state. */
void CState::Stop()
{
    RadioStreamStop(cur);
    Clear();
}

/* @implements 0x0f8b78 us _ZN5Radio6CState11ReserveStopEv
   WHAT IT DOES: Asks for a stop after the script playing. */
void CState::ReserveStop()
{
    if (channel >= 0)
        stopAfter = 1;
}

/* @implements 0x0f8b90 us _ZN5Radio6CState7PauseOnEv
   WHAT IT DOES: Pauses the stream while playing. Returns -1 if it was not paused. */
int CState::PauseOn()
{
    if (playing != 1 || step == 12)
        return -1;
    if (RadioStreamPause(cur) < 0)
        return -1;
    savedStep = step;
    step = 12;
    SoundDebugPrint("RadioState: PauseOn Stream Ch[%d]\n", channel);
    return 0;
}

/* @implements 0x0f8c0c us _ZN5Radio6CState8PauseOffEv
   WHAT IT DOES: Resumes a paused stream. Returns -1 if it was not resumed. */
int CState::PauseOff()
{
    if (step == 12) {
        if (RadioStreamResume(cur) < 0)
            return -1;
        step = savedStep;
        SoundDebugPrint("RadioState: PauseOff Stream Ch[%d]\n", channel);
        return 0;
    }
    return -1;
}

/* @implements 0x0f8c6c us _ZN5Radio6CState6UpdateEv
   WHAT IT DOES: The per frame step: starts when idle with a node, else runs the playing step. */
void CState::Update()
{
    switch (playing) {
    case 0:
        StepIdle();
        break;
    case 1:
        switch (step) {
        case 0:
            StepBegin();
            break;
        case 1:
            StepSetChannel();
            break;
        case 2:
            StepSetNextChannel();
            break;
        case 3:
            StepPrepareFile();
            break;
        case 4:
            StepNextFile();
            break;
        case 5:
            StepWaitReady();
            break;
        case 6:
            StepStart();
            break;
        case 7:
            StepPrepareNext();
            break;
        case 8:
            StepWaitEnd();
            break;
        case 9:
            StepWaitBlank();
            break;
        case 10:
            StepAdvance();
            break;
        case 11:
            StepNextScript();
            break;
        case 12:
            StepPaused();
            break;
        case 13:
            StepError();
            break;
        default:
            StepError();
            break;
        }
        break;
    }
}

/* @implements 0x0f8db0 us _ZN5Radio6CState8StepIdleEv
   WHAT IT DOES: Starts playing once a node has been taken. */
void CState::StepIdle()
{
    if (items.e[0].ent)
        playing = 1;
}

/* @implements 0x0f8dc8 us _ZN5Radio6CState9StepBeginEv
   WHAT IT DOES: Step 0: makes the first player current and clears the counters. */
void CState::StepBegin()
{
    cur = streams[0];
    next = 0;
    step = 1;
    retries = 0;
    readyWait = 0;
    endWait = 0;
    curIndex = 0;
    otherIndex = 1;
}

/* @implements 0x0f8df4 us _ZN5Radio6CState14StepSetChannelEv
   WHAT IT DOES: Step 1: finds the stream channel of the script's speaker and sets it on the
   player, then goes to step 3. */
void CState::StepSetChannel()
{
    int spk = items.e[scriptIndex].ent->speaker;
    int ch = GetSpeakerChannel(spk);
    if (ch < 0) {
        SoundDebugPrint("RadioState: Invalid StreamCh:%d. Speaker:%d\n", ch, spk);
        step = 13;
    }
    if (RadioStreamSelectChannel(cur, ch) < 0) {
        SoundDebugPrint("RadioState: CheckCh Failed! SetStreamCh Failed\n");
        step = 13;
    }
    channel = ch;
    step = 3;
}

/* @implements 0x0f8eac us _ZN5Radio6CState18StepSetNextChannelEv
   WHAT IT DOES: Step 2: the same for a later script, unless the next file is already being
   prepared; then goes to step 4. */
void CState::StepSetNextChannel()
{
    int spk = items.e[scriptIndex].ent->speaker;
    int ch = GetSpeakerChannel(spk);
    if (ch < 0) {
        SoundDebugPrint("RadioState: Invalid StreamCh:%d. Speaker:%d\n", ch, spk);
        step = 13;
    }
    if (next == 0) {
        if (RadioStreamSelectChannel(cur, ch) < 0) {
            SoundDebugPrint("RadioState: CheckCh2 Failed! SetStreamCh Failed\n");
            step = 13;
        }
    }
    channel = ch;
    step = 4;
}

/* @implements 0x0f8f6c us _ZN5Radio6CState15StepPrepareFileEv
   WHAT IT DOES: Step 3: asks the player for the script's current sound file (step 5, or step
   7 when it is already loaded), retrying up to 6 times; a script without files waits out its
   blank time (step 9) or ends (step 10). */
void CState::StepPrepareFile()
{
    int num = GetFileCount();
    blankLeft = items.e[scriptIndex].ent->blank;
    if (num > 0) {
        int tbl = GetCurrentTable();
        int scr = GetCurrentFile();
        if (tbl >= 0 && scr >= 0) {
            int r;
            if (RadioStreamHasPreload(cur) == 1 && (r = RadioStreamGetPreload(cur, scr)) != 0) {
                if (RadioStreamTakePreload(cur, scr, r) >= 0) {
                    step = 7;
                    retries = 0;
                    goto done;
                }
            } else if (RadioStreamLoadFile(cur, tbl, scr) >= 0) {
                step = 5;
                retries = 0;
                goto done;
            }
            if (++retries >= 6) {
                SoundDebugPrint("RadioState: StreamReady Failed! RetryCnt %d\n", retries);
                step = 10;
                blankLeft = 0;
            }
        } else {
            SoundDebugPrint("RadioState: GetPlayFile Failed!\n");
            step = 10;
        }
    } else if (num == 0) {
        if (blankLeft > 0) {
            step = 9;
            SoundDebugPrint("RadioState: LinkIndex[%d/%d] BlankCnt[%d]\n", scriptIndex, scriptCount, blankLeft);
        } else {
            step = 10;
        }
    } else {
        SoundDebugPrint("RadioState: Invalid FileNum:%d\n", num);
        step = 13;
    }
done:
    g_radioReadyWait = 0;
}

/* @implements 0x0f90d4 us _ZN5Radio6CState12StepNextFileEv
   WHAT IT DOES: Step 4: the next file, on the other player when there is a second channel. */
void CState::StepNextFile()
{
    if (secondCh >= 0)
        StepSwapStreams();
    else
        StepPrepareFile();
}

/* @implements 0x0f910c us _ZN5Radio6CState15StepSwapStreamsEv
   WHAT IT DOES: Swaps to the other player (which has prepared the file) and checks the
   script's file, then waits for it (step 5); a script without files waits out its blank time
   or ends. */
void CState::StepSwapStreams()
{
    int num = GetFileCount();
    if (secondCh >= 0) {
        int k = 1 - curIndex;
        otherIndex = curIndex;
        cur = streams[k];
        curIndex = k;
    }
    blankLeft = items.e[scriptIndex].ent->blank;
    if (num > 0) {
        int tbl = GetCurrentTable();
        int scr = GetCurrentFile();
        if (tbl >= 0 && scr >= 0) {
            step = 5;
        } else {
            SoundDebugPrint("RadioState: GetPlayFile Failed!\n");
            step = 10;
        }
    } else if (num == 0) {
        if (blankLeft > 0) {
            step = 9;
            SoundDebugPrint("RadioState: LinkIndex[%d/%d] BlankCnt[%d]\n", scriptIndex, scriptCount, blankLeft);
        } else {
            step = 10;
        }
    } else {
        SoundDebugPrint("RadioState: Invalid FileNum:%d\n", num);
        step = 13;
    }
    g_radioReadyWait = 0;
}

/* @implements 0x0f9210 us _ZN5Radio6CState13StepWaitReadyEv
   WHAT IT DOES: Step 5: waits for the stream to be ready (then step 6), giving up after a
   while. */
void CState::StepWaitReady()
{
    g_radioReadyWait++;
    if (RadioStreamIsReady(cur) == 1) {
        step = 6;
        return;
    }
    readyWait += 16;
    if (readyWait >= 10000) {
        SoundDebugPrint("RadioState: IsReady Time Up! %d\n", readyWait);
        step = 13;
    }
}

/* @implements 0x0f9288 us _ZN5Radio6CState9StepStartEv
   WHAT IT DOES: Step 6: starts the stream, then step 7. */
void CState::StepStart()
{
    RadioStreamStart(cur);
    step = 7;
}

/* @implements 0x0f92b8 us _ZN5Radio6CState15StepPrepareNextEv
   WHAT IT DOES: Step 7: with a second channel, has the other player prepare the next file
   while this one plays; then step 8. */
void CState::StepPrepareNext()
{
    if (secondCh < 0) {
        step = 8;
        return;
    }
    int tbl = GetCurrentTable();
    short scr = GetNextFile();
    int ch = GetNextChannel();
    if (scr >= 0 && ch >= 0) {
        next = streams[otherIndex];
        if (curIndex == 0)
            ch = secondCh;
        RadioStreamSelectChannel(next, ch);
        if (RadioStreamLoadFile(next, tbl, scr) >= 0) {
            step = 8;
            retries = 0;
        } else if (++retries >= 6) {
            SoundDebugPrint("RadioState: StreamReady Failed! RetryCnt %d\n", retries);
            step = 10;
            blankLeft = 0;
        }
    } else {
        step = 8;
    }
}

/* @implements 0x0f93b8 us _ZN5Radio6CState11StepWaitEndEv
   WHAT IT DOES: Step 8: waits for the stream to end (then step 10), giving up after a while. */
void CState::StepWaitEnd()
{
    if (RadioStreamIsFinished(cur) == 1) {
        step = 10;
        return;
    }
    endWait += 16;
    if (endWait >= 20000) {
        SoundDebugPrint("RadioState: IsEnd Time Up! %d\n", endWait);
        step = 13;
    }
}

/* @implements 0x0f9420 us _ZN5Radio6CState13StepWaitBlankEv
   WHAT IT DOES: Step 9: waits out the blank time, then step 10. */
void CState::StepWaitBlank()
{
    blankLeft -= 16;
    if (blankLeft <= 0)
        step = 10;
}

/* @draft 0x0f9444 us _ZN5Radio6CState11StepAdvanceEv
   REMAINING DIFFERENCE: retail computes the next script index in place in v1 and hoists it
   above the blank-time test; here it stays below the test in t0.
   Cycle 2026-11-16: retail's addiu/seh sit in the blankLeft test's own block (after the lw), so the j++
   is hoisted by the scheduler, not by source order; j++ written above `if (blankLeft > 0)` instead puts
   it in the stopAfter branch's delay slot: 10 -> 30 words, reverted. The decider is j's copy: here the
   increment goes v1 = t0 + 1; t0 = seh v1 (two pseudos), retail one register in place.
   WHAT IT DOES: Step 10: goes on to the script's next file (step 4), stops when asked, waits
   out the blank time (step 9), goes on to the next script (step 11), or ends the node. */
void CState::StepAdvance()
{
    Ent *e = items.e[scriptIndex].ent;
    short k = fileIndex;
    k = k + 1;
    short script = scriptIndex;
    if (k < e->nfile) {
        step = 4;
        fileIndex = k;
    } else {
        if (stopAfter) {
            Clear();
            SoundDebugPrint("RadioState: Reserve Stop\n\n");
            return;
        }
        if (blankLeft > 0) {
            step = 9;
            return;
        }
        short j = script + 1;
        if (j >= scriptCount) {
            Clear();
            SoundDebugPrint("RadioState: End\n\n");
            return;
        }
        step = 11;
        scriptIndex = j;
    }
    retries = 0;
    readyWait = 0;
    endWait = 0;
}

/* @implements 0x0f9520 us _ZN5Radio6CState14StepNextScriptEv
   WHAT IT DOES: Step 11: starts the next script at its first file (step 2). */
void CState::StepNextScript()
{
    step = 2;
    fileIndex = 0;
}

/* @implements 0x0f9530 us _ZN5Radio6CState10StepPausedEv
   WHAT IT DOES: Step 12 (paused): nothing. */
void CState::StepPaused()
{
}

/* @implements 0x0f9538 us _ZN5Radio6CState9StepErrorEv
   WHAT IT DOES: Step 13 (error): clears the state. */
void CState::StepError()
{
    Clear();
    SoundDebugPrint("RadioState: Error: Radio State\n");
}

/* @implements 0x0f9560 us _ZN5Radio6CState5ClearEv
   WHAT IT DOES: Clears the state: no channel, no node, idle. */
void CState::Clear()
{
    stopAfter = 0;
    items.e[0].ent = 0;
    fileIndex = 0;
    scriptIndex = 0;
    scriptCount = 0;
    blankLeft = 0;
    playing = 0;
    step = 0;
    savedStep = 0;
    retries = 0;
    readyWait = 0;
    endWait = 0;
    channel = -1;
}

/* @implements 0x0f959c us _ZN5Radio6CState12GetFileCountEv
   WHAT IT DOES: The number of sound files of the current script, or -1. */
int CState::GetFileCount()
{
    int r = -1;
    Ent *e = items.e[scriptIndex].ent;
    if (e)
        r = e->nfile;
    return r;
}

/* @implements 0x0f95c8 us _ZN5Radio6CState11GetNextFileEv
   WHAT IT DOES: The sound file after the current one: the script's next file, else the next
   script's first file; -1 if none. */
short CState::GetNextFile()
{
    short r;
    Ent *e = items.e[scriptIndex].ent;
    if (e) {
        short j = scriptIndex;
        short k = fileIndex;
        k = k + 1;
        if (k < e->nfile) {
            r = items.e[j].rec[k];
        } else {
            j = j + 1;
            if (j < scriptCount) {
                if (items.e[j].ent->nfile)
                    r = items.e[j].rec[0];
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

/* @draft 0x0f966c us _ZN5Radio6CState14GetNextChannelEv
   REMAINING DIFFERENCE: retail loads and steps the next script index above the file test (in
   a0, this copied to a1); here the load fills the branch-likely slot.
   Cycle 2026-11-16: j = scriptIndex + 1 written above the k test gives retail's block shape and size
   (no branch-likely, 160 B) but 29 -> 31 words, reverted: j then lands in a1 with a copy
   (addiu v1,a1,1; seh a1,v1) and this stays in a0, where retail steps j in place in a0 and moves
   this to a1. Same in-place-increment register choice as StepAdvance; needs that cause first.
   WHAT IT DOES: The stream channel of the sound file after the current one; -1 if none. */
int CState::GetNextChannel()
{
    int r;
    Ent *e = items.e[scriptIndex].ent;
    if (e) {
        short file = fileIndex;
        short script = scriptIndex;
        short k = file + 1;
        short j = script + 1;
        if (k < e->nfile) {
            r = channel;
        } else {
            if (j < scriptCount && items.e[j].ent->nfile)
                r = GetSpeakerChannel(items.e[j].ent->speaker);
            else
                r = -1;
        }
    } else {
        r = -1;
    }
    return r;
}

}
