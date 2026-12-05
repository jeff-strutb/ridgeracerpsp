/* The stream base object file (retail 0x09450c to 0x095660, Stream::CStreamBase). One streamed
   sound (music or the radio DJ) played through the sound library's stream functions: it
   selects a stream channel and a pack file, starts, readies, fades, pre-loads, pauses and
   stops the stream, places the play cursor, and swaps between two channels for a cross fade.
   Every failure is reported through the (empty) debug print. */

#include <string.h>

void SoundDebugPrint(const char *fmt, ...);

extern "C" {
int nuSoundStreamStart(int stream, const char *name, int id);
int nuSoundStreamReady(int stream, const char *name, int id);
int nuSoundStreamFadeStart(int stream, const char *name, int id, int fade);
int nuSoundStreamStartPreLoad(int stream, const char *name, int id, int buf, int size);
int nuSoundStreamFadeStartPreLoad(int stream, const char *name, int id, int fade, int buf, int size);
int nuSoundStreamSetPlayCursor(int stream, int cursor);
int nuSoundStreamGo(int stream);
int nuSoundStreamFadeGo(int stream, int fade);
int nuSoundStreamFadeOut(int stream, int fade);
int nuSoundStreamStop(int stream);
int nuSoundStreamSetPause(int stream, int pause);
int nuSoundStreamChangeVolume(int stream, int volume);
int nuSoundGetParam(int stream, void *info);
int StreamCursorToTime(int stream, int cursor);
}

int ClearLoopCount(int ch);  /* defined in StreamCallback.cpp */

/* The stream library's state (its own object file). */
namespace Stream {
struct CStreamState {
    int ready;
};
}
extern Stream::CStreamState *g_streamState;

/* The stream data packs (their own object file). */
namespace Stream {
class CStreamData {
public:
    int PreLoadIsHeaderRegistered(int pack);
    int PreLoadGetUnitSize(int pack);
    int PreLoadSearchBuff(int pack, int a);
    int GetFileName(int pack, int a, char *name);
    int GetOffset(int pack, int a);
};
}
extern Stream::CStreamData *g_streamData;

/* A stream's parameters as the library reports them. */
struct StreamInfo {
    int m0[4];
    unsigned short state;   /* play state: 0 stopped, 2 ready, 3 playing */
    unsigned short m18;
    int m20[3];
    int cursor;             /* play cursor */
    int m36;
    int length;
    int m44;
};

/* Which packs have their own header data. */
extern const int g_packHeaderFlags[] = { 0 };
/* The pack files. */
extern const char *const g_packFileNames[] = { "disc0:/PSP_GAME/USRDIR/Data/Sound/bgm_nps_pack.bin" };

namespace Stream {

class CStreamBase {
public:
    CStreamBase();
    virtual ~CStreamBase();
    int Setup(int ch, int pack);
    int SelectChannel(int ch);
    int SelectPack(int pack);
    int Start(int a);
    int Ready(int a);
    int StartFadeIn(int a, int fade);
    int StartPreloaded(int a, int buf);
    int StartFadeInPreloaded(int a, int fade, int buf);
    int StartAt(int a, int cursor);
    int ReadyAt(int a, int cursor);
    int StartFadeInAt(int a, int cursor, int fade);
    int Play();
    int PlayFadeIn(int fade);
    int FadeOut(int fade);
    int Stop();
    int Pause();
    int Resume();
    int SetVolume(int volume);
    int RestartAt(int cursor);
    int IsReady();
    int IsStopped();
    int IsPlaying();
    int BeginCrossFade(int ch);
    void EndCrossFade();
    int SetCrossFadeChannel(int ch);
    int CrossFadeStart(int a, int fade);
    int CrossFadeAt(int a, int cursor, int fade);
    int CrossFadeFromPosition(int a, int fade);
    int SwapChannelsStart(int a, int fade);
    int SwapChannelsAt(int a, int cursor, int fade);
    int SwapChannels();
    int HasPreloadSize();
    int QueryEntry(int a);
    int GetLength();
    int GetRemaining();
    int GetCursor();
    int SetupEntryHeader(int a);
    int GetEntryId(int a);
    int SelectEntry(int a);
    int SetPreloadSize(int size);
    int CursorToDataPosition(int cursor, int stereo);

    int defaultChannel;         /* the default channel */
    int channel;         /* the stream channel in use */
    int dataId;        /* the stream's data id */
    char packName[256];  /* the pack file's name */
    int preloadSize;       /* pre-load buffer size */
    int entry;      /* the pack entry selected as the stream data */
    int packInUse;       /* the pack in use */
    int crossFadeMode;       /* cross fade mode */
    int otherChannel;       /* the other channel of a cross fade */
};

/* @implements 0x09450c us _ZN6Stream11CStreamBaseC2Ev
   WHAT IT DOES: Makes a stream with no channel, no pack and no cross fade (base object
   constructor). */
/* @implements 0x094540 us _ZN6Stream11CStreamBaseC1Ev
   WHAT IT DOES: The same (complete object constructor). */
CStreamBase::CStreamBase()
{
    defaultChannel = -1;
    channel = -1;
    dataId = 0;
    preloadSize = 0;
    entry = -1;
    packInUse = -1;
    crossFadeMode = 0;
    otherChannel = -1;
}

/* @implements 0x094574 us _ZN6Stream11CStreamBaseD2Ev
   WHAT IT DOES: Forgets the channels and the cross fade (base object destructor). */
/* @implements 0x09459c us _ZN6Stream11CStreamBaseD1Ev
   WHAT IT DOES: The same (complete object destructor). */
/* @implements 0x0945c4 us _ZN6Stream11CStreamBaseD0Ev
   WHAT IT DOES: The same, then frees the object (deleting destructor). */
CStreamBase::~CStreamBase()
{
    defaultChannel = -1;
    channel = -1;
    dataId = 0;
    crossFadeMode = 0;
    otherChannel = -1;
}

/* @implements 0x094604 us _ZN6Stream11CStreamBase5SetupEii
   WHAT IT DOES: Selects the default channel, sizes the pre-load buffer from the pack's
   pre-load header when one is registered, and selects the pack file. Returns 0, or -1 for a
   bad channel. */
int CStreamBase::Setup(int ch, int pack)
{
    if (SelectChannel(ch) < 0) {
        SoundDebugPrint("StreamBase: Init Failed\n");
        return -1;
    }
    if (g_streamData && g_streamData->PreLoadIsHeaderRegistered(pack) == 1) {
        int size = g_streamData->PreLoadGetUnitSize(pack);
        if (size > 0)
            SetPreloadSize(size);
    }
    SelectPack(pack);
    return 0;
}

/* @implements 0x0946b4 us _ZN6Stream11CStreamBase13SelectChannelEi
   WHAT IT DOES: Selects the stream channel (only channel 0 exists), making it the default
   when there is none. Returns 0, or -1 for a bad channel. */
int CStreamBase::SelectChannel(int ch)
{
    int r;
    if (ch < 0 || ch >= 1) {
        SoundDebugPrint("StreamBase: Set Ch Failed! Invalid Ch[%d]\n", ch);
        r = -1;
    } else {
        channel = ch;
        if (defaultChannel < 0)
            defaultChannel = ch;
        r = 0;
    }
    return r;
}

/* @implements 0x094704 us _ZN6Stream11CStreamBase10SelectPackEi
   WHAT IT DOES: Selects the pack file (only pack 0 exists) and takes its name. Returns 0, or
   -1 for a bad pack or the pack already in use. */
int CStreamBase::SelectPack(int pack)
{
    if (pack < 0 || pack >= 1) {
        SoundDebugPrint("StreamBase: SetPackFile Failed! Invalid PackID[%d]\n", pack);
        return -1;
    }
    if (packInUse != pack) {
        strcpy(packName, g_packFileNames[pack]);
        packInUse = pack;
        return 0;
    }
    return -1;
}

/* @implements 0x094768 us _ZN6Stream11CStreamBase5StartEi
   WHAT IT DOES: Starts the stream. Returns 0, or -1. */
int CStreamBase::Start(int a)
{
    if (g_streamState->ready != 1)
        return -1;
    if (SelectEntry(a) < 0) {
        SoundDebugPrint("StreamBase: Start Failed!\n");
        return -1;
    }
    int r = nuSoundStreamStart(channel, packName, dataId);
    if (r < 0) {
        SoundDebugPrint("StreamBase: Start Failed! nuSoundStreamStart ERROR CODE:0x%x\n", r);
        return -1;
    }
    ClearLoopCount(channel);
    return 0;
}

/* @implements 0x094804 us _ZN6Stream11CStreamBase5ReadyEi
   WHAT IT DOES: Readies the stream without playing it. Returns 0, or -1. */
int CStreamBase::Ready(int a)
{
    if (g_streamState->ready != 1)
        return -1;
    if (SelectEntry(a) < 0) {
        SoundDebugPrint("StreamBase: Ready Failed!\n");
        return -1;
    }
    int r = nuSoundStreamReady(channel, packName, dataId);
    if (r < 0) {
        SoundDebugPrint("StreamBase: Ready Failed! nuSoundStreamReady ERROR CODE:0x%x\n", r);
        return -1;
    }
    ClearLoopCount(channel);
    return 0;
}

/* @implements 0x0948a0 us _ZN6Stream11CStreamBase11StartFadeInEii
   WHAT IT DOES: Starts the stream with a fade in. Returns 0, or -1. */
int CStreamBase::StartFadeIn(int a, int fade)
{
    if (g_streamState->ready != 1)
        return -1;
    if (SelectEntry(a) < 0) {
        SoundDebugPrint("StreamBase: FadeStart Failed!\n");
        return -1;
    }
    int r = nuSoundStreamFadeStart(channel, packName, dataId, fade);
    if (r < 0) {
        SoundDebugPrint("StreamBase: Ready Failed! nuSoundStreamFadeStart ERROR CODE:0x%x\n", r);
        return -1;
    }
    ClearLoopCount(channel);
    return 0;
}

/* @draft 0x094948 us _ZN6Stream11CStreamBase14StartPreloadedEii
   WHAT IT DOES: Starts the stream from a pre-load buffer; without a buffer or a buffer size
   it starts it normally. Returns 0, or -1.
   Remaining difference: the error string addresses. Retail computes the pre-load error's
   address at its log block (lui in the bltz slot) and the start error's before its bgez, and
   uses bltzl for the first failure; here it is the other way round.
   RTL (ce2): the two ERROR CODE blocks are still separate; after reload crossjumping shares
   their print call, and here the first one's lui/addiu end up above its bltz (post-reload
   if-case speculation of the branch target), so no block keeps its own address in front of the
   shared call. Retail keeps that first block whole (addiu at +0x94 falls into the jal). */
int CStreamBase::StartPreloaded(int a, int buf)
{
    int r;
    if (g_streamState->ready != 1)
        return -1;
    if (SelectEntry(a) < 0) {
        SoundDebugPrint("StreamBase: StartPreLoad Failed!\n");
        return -1;
    }
    if (buf == 0) {
        SoundDebugPrint("StreamBase: Warning: StartPreLoad Failed! Not Alloc Buff\n");
    } else if (preloadSize > 0) {
        r = nuSoundStreamStartPreLoad(channel, packName, dataId, buf, preloadSize);
        if (r < 0) {
            SoundDebugPrint("StreamBase: StartPreLoad Failed! nuSoundStreamStartPreLoad ERROR CODE:0x%x\n", r);
            return -1;
        }
        ClearLoopCount(channel);
        return 0;
    } else {
        SoundDebugPrint("StreamBase: Warning: StartPreLoad Failed! Invalid BuffSize[%d]\n");
    }
    r = nuSoundStreamStart(channel, packName, dataId);
    if (r < 0) {
        SoundDebugPrint("StreamBase: StartPreLoad Failed! nuSoundStreamStart ERROR CODE:0x%x\n", r);
        return -1;
    }
    ClearLoopCount(channel);
    return 0;
}

/* @draft 0x094a34 us _ZN6Stream11CStreamBase20StartFadeInPreloadedEiii
   WHAT IT DOES: Starts the stream with a fade in from a pre-load buffer; without a buffer or
   a buffer size it fades it in normally. Returns 0, or -1.
   Remaining difference: as for StartPreloaded (error string address placement and bltzl; see its
   RTL note on crossjumping and the speculated lui/addiu). */
int CStreamBase::StartFadeInPreloaded(int a, int fade, int buf)
{
    int r;
    if (g_streamState->ready != 1)
        return -1;
    if (SelectEntry(a) < 0) {
        SoundDebugPrint("StreamBase: FadeStartPreLoad Failed!\n");
        return -1;
    }
    if (buf == 0) {
        SoundDebugPrint("StreamBase: Warning: FadeStartPreLoad Failed! Not Alloc Buff\n");
    } else if (preloadSize > 0) {
        r = nuSoundStreamFadeStartPreLoad(channel, packName, dataId, fade, buf, preloadSize);
        if (r < 0) {
            SoundDebugPrint("StreamBase: FadeStartPreLoad Failed! nuSoundStreamFadeStartPreLoad ERROR CODE:0x%x\n", r);
            return -1;
        }
        ClearLoopCount(channel);
        return 0;
    } else {
        SoundDebugPrint("StreamBase: Warning: FadeStartPreLoad Failed! Invalid BuffSize[%d]\n");
    }
    r = nuSoundStreamFadeStart(channel, packName, dataId, fade);
    if (r < 0) {
        SoundDebugPrint("StreamBase: FadeStartPreLoad Failed! nuSoundStreamFadeStart ERROR CODE:0x%x\n", r);
        return -1;
    }
    ClearLoopCount(channel);
    return 0;
}

/* @implements 0x094b34 us _ZN6Stream11CStreamBase7StartAtEii
   WHAT IT DOES: Starts the stream and places its play cursor. Returns 0, or -1. */
int CStreamBase::StartAt(int a, int cursor)
{
    if (Start(a) < 0)
        return -1;
    int r = nuSoundStreamSetPlayCursor(channel, cursor);
    if (r < 0) {
        SoundDebugPrint("StreamBase: StartSetCursor Failed! nuSoundStreamSetPlayCursor ERROR CODE:0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x094ba0 us _ZN6Stream11CStreamBase7ReadyAtEii
   WHAT IT DOES: Readies the stream and places its play cursor. Returns 0, or -1. */
int CStreamBase::ReadyAt(int a, int cursor)
{
    if (Ready(a) < 0)
        return -1;
    int r = nuSoundStreamSetPlayCursor(channel, cursor);
    if (r < 0) {
        SoundDebugPrint("StreamBase: ReadySetCursor Failed! nuSoundStreamSetPlayCursor ERROR CODE:0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x094c0c us _ZN6Stream11CStreamBase13StartFadeInAtEiii
   WHAT IT DOES: Fades the stream in and places its play cursor. Returns 0, or -1. */
int CStreamBase::StartFadeInAt(int a, int cursor, int fade)
{
    if (StartFadeIn(a, fade) < 0)
        return -1;
    int r = nuSoundStreamSetPlayCursor(channel, cursor);
    if (r < 0) {
        SoundDebugPrint("StreamBase: FadeStartSetCursor Failed! nuSoundStreamSetPlayCursor ERROR CODE:0x%x \n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x094c7c us _ZN6Stream11CStreamBase4PlayEv
   WHAT IT DOES: Plays a readied stream. Returns 0, or -1. */
int CStreamBase::Play()
{
    if (!IsReady()) {
        SoundDebugPrint("StreamBase: Go Failed! Status is Not Ready \n");
        return -1;
    }
    int r = nuSoundStreamGo(channel);
    if (r < 0) {
        SoundDebugPrint("StreamBase: Go Failed! nuSoundStreamGo ERROR CODE:0x%x\n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x094cec us _ZN6Stream11CStreamBase10PlayFadeInEi
   WHAT IT DOES: Plays a readied stream with a fade in. Returns 0, or -1. */
int CStreamBase::PlayFadeIn(int fade)
{
    if (!IsReady()) {
        SoundDebugPrint("StreamBase: FadeGo Failed! Status is Not Ready \n");
        return -1;
    }
    int r = nuSoundStreamFadeGo(channel, fade);
    if (r < 0) {
        SoundDebugPrint("StreamBase: FadeGo Failed! nuSoundStreamFadeGo ERROR CODE:0x%x\n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x094d6c us _ZN6Stream11CStreamBase7FadeOutEi
   WHAT IT DOES: Fades the stream out. Returns 0, or -1. */
int CStreamBase::FadeOut(int fade)
{
    int r = nuSoundStreamFadeOut(channel, fade);
    if (r < 0) {
        SoundDebugPrint("StreamBase: FadeOut Failed! nuSoundStreamFadeOut ERROR CODE:0x%x\n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x094db0 us _ZN6Stream11CStreamBase4StopEv
   WHAT IT DOES: Stops the stream. Returns 0, or -1. */
int CStreamBase::Stop()
{
    int r = nuSoundStreamStop(channel);
    if (r < 0) {
        SoundDebugPrint("StreamBase: Stop Failed! nuSoundStreamStop ERROR CODE:0x%x\n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x094df4 us _ZN6Stream11CStreamBase5PauseEv
   WHAT IT DOES: Pauses the stream. Returns 0, or -1. */
int CStreamBase::Pause()
{
    int r = nuSoundStreamSetPause(channel, 1);
    if (r < 0) {
        SoundDebugPrint("StreamBase: PausOn Failed! nuSoundStreamSetPause ERROR CODE:0x%x\n", r);
        return -1;
    }
    SoundDebugPrint("StreamBase: PauseOn\n");
    return 0;
}

/* @implements 0x094e44 us _ZN6Stream11CStreamBase6ResumeEv
   WHAT IT DOES: Resumes the stream. Returns 0, or -1. */
int CStreamBase::Resume()
{
    int r = nuSoundStreamSetPause(channel, 0);
    if (r < 0) {
        SoundDebugPrint("StreamBase: PausOff Failed! nuSoundStreamSetPause ERROR CODE:0x%x\n", r);
        return -1;
    }
    SoundDebugPrint("StreamBase: PauseOff\n");
    return 0;
}

/* @implements 0x094e94 us _ZN6Stream11CStreamBase9SetVolumeEi
   WHAT IT DOES: Changes the stream's volume. Returns 0, or -1. */
int CStreamBase::SetVolume(int volume)
{
    int r = nuSoundStreamChangeVolume(channel, volume);
    if (r < 0) {
        SoundDebugPrint("StreamBase: ChangeVolume Failed! nuSoundStreamChangeVolume ERROR CODE:0x%x\n", r);
        return -1;
    }
    return 0;
}

/* @implements 0x094ed8 us _ZN6Stream11CStreamBase9RestartAtEi
   WHAT IT DOES: Starts the stream again from a saved cursor. Returns 0, or -1. */
int CStreamBase::RestartAt(int cursor)
{
    if (g_streamState->ready != 1)
        return -1;
    if (cursor < 0) {
        SoundDebugPrint("StreamBase: StartContinue Failed! Invalid Cursor[%d]\n", cursor);
        return -1;
    }
    int r = nuSoundStreamStart(channel, packName, dataId);
    if (r < 0) {
        SoundDebugPrint("StreamBase: StartContinue Failed! nuSoundStreamStart ERROR CODE:0x%x\n", r);
        return -1;
    }
    nuSoundStreamSetPlayCursor(channel, CursorToDataPosition(cursor, 0));
    return 0;
}

/* @implements 0x094f84 us _ZN6Stream11CStreamBase7IsReadyEv
   WHAT IT DOES: Whether the stream is ready. */
int CStreamBase::IsReady()
{
    StreamInfo info;
    nuSoundGetParam(channel, &info);
    return info.state == 2;
}

/* @implements 0x094fb0 us _ZN6Stream11CStreamBase9IsStoppedEv
   WHAT IT DOES: Whether the stream is stopped. */
int CStreamBase::IsStopped()
{
    StreamInfo info;
    nuSoundGetParam(channel, &info);
    return info.state == 0;
}

/* @implements 0x094fd8 us _ZN6Stream11CStreamBase9IsPlayingEv
   WHAT IT DOES: Whether the stream is playing. */
int CStreamBase::IsPlaying()
{
    StreamInfo info;
    nuSoundGetParam(channel, &info);
    return info.state == 3;
}

/* @implements 0x095004 us _ZN6Stream11CStreamBase14BeginCrossFadeEi
   WHAT IT DOES: Turns on cross fade mode with the given channel as the other one. Returns 0,
   or -1 for a bad channel or the default channel. */
int CStreamBase::BeginCrossFade(int ch)
{
    int r;
    if (ch < 0 || ch >= 1) {
        SoundDebugPrint("StreamBase: SetCrossFadeCh Failed! Invalid Ch[%d]\n", ch);
        r = -1;
    } else if (defaultChannel == ch) {
        SoundDebugPrint("StreamBase: SetCrossFadeCh Failed! Ch[%d] equal Default\n", ch);
        r = -1;
    } else {
        crossFadeMode = 1;
        otherChannel = ch;
        r = 0;
    }
    return r;
}

/* @implements 0x09505c us _ZN6Stream11CStreamBase12EndCrossFadeEv
   WHAT IT DOES: Turns cross fade mode off and goes back to the default channel. */
void CStreamBase::EndCrossFade()
{
    SelectChannel(defaultChannel);
    otherChannel = -1;
    crossFadeMode = 0;
}

/* @implements 0x095090 us _ZN6Stream11CStreamBase19SetCrossFadeChannelEi
   WHAT IT DOES: Sets the other channel of a cross fade. Returns 0, or -1. */
int CStreamBase::SetCrossFadeChannel(int ch)
{
    if (!crossFadeMode) {
        SoundDebugPrint("StreamBase: Set AnotherCh Failed! Not CrossFade Mode\n");
        return -1;
    }
    if (ch < 0 || ch >= 1) {
        SoundDebugPrint("StreamBase: Set AnotherCh Failed! Invalid Ch[%d]\n", ch);
        return -1;
    }
    otherChannel = ch;
    return 0;
}

/* @implements 0x0950ec us _ZN6Stream11CStreamBase14CrossFadeStartEii
   WHAT IT DOES: Cross fades to a stream from its start. */
int CStreamBase::CrossFadeStart(int a, int fade)
{
    return CrossFadeAt(a, 0, fade);
}

/* @implements 0x09510c us _ZN6Stream11CStreamBase11CrossFadeAtEiii
   WHAT IT DOES: Cross fades to a stream: fades the current channel out, swaps to the other
   channel and fades the new stream in there (at a cursor when one is given). Outside cross
   fade mode it simply starts the stream. Returns 0, or -1. */
int CStreamBase::CrossFadeAt(int a, int cursor, int fade)
{
    int r;
    if (crossFadeMode) {
        FadeOut(fade);
        int old = channel;
        SelectChannel(otherChannel);
        otherChannel = old;
        if (cursor) {
            if (StartFadeInAt(a, cursor, fade) < 0)
                return -1;
        } else {
            if (StartFadeIn(a, fade) < 0)
                return -1;
        }
    } else {
        SoundDebugPrint("StreamBase: Cannot CrossFade! Not CrossFade Mode\n");
        if (cursor) {
            if (StartAt(a, cursor) < 0)
                return -1;
        } else {
            if (Start(a) < 0)
                return -1;
        }
    }
    return 0;
}

/* @implements 0x0951f4 us _ZN6Stream11CStreamBase21CrossFadeFromPositionEii
   WHAT IT DOES: Cross fades to a stream at the current stream's play position. */
int CStreamBase::CrossFadeFromPosition(int a, int fade)
{
    StreamInfo info;
    nuSoundGetParam(channel, &info);
    return CrossFadeAt(a, CursorToDataPosition(info.cursor, 1), fade);
}

/* @implements 0x09525c us _ZN6Stream11CStreamBase17SwapChannelsStartEii
   WHAT IT DOES: Swaps channels to a stream from its start. */
int CStreamBase::SwapChannelsStart(int a, int fade)
{
    return SwapChannelsAt(a, 0, fade);
}

/* @implements 0x09527c us _ZN6Stream11CStreamBase14SwapChannelsAtEiii
   WHAT IT DOES: Fades the current channel out, swaps to the other channel and starts the new
   stream there without a fade (at a cursor when one is given). Returns 0, or -1. */
int CStreamBase::SwapChannelsAt(int a, int cursor, int fade)
{
    int r;
    if (crossFadeMode) {
        FadeOut(fade);
        int old = channel;
        SelectChannel(otherChannel);
        otherChannel = old;
    } else {
        SoundDebugPrint("StreamBase: Cannot CrossFade! Not CrossFade Mode\n");
    }
    if (cursor) {
        if (StartAt(a, cursor) < 0)
            return -1;
    } else {
        if (Start(a) < 0)
            return -1;
    }
    return 0;
}

/* @implements 0x095330 us _ZN6Stream11CStreamBase12SwapChannelsEv
   WHAT IT DOES: Exchanges the stream channel and the other cross fade channel. Returns 0, or
   -1. */
int CStreamBase::SwapChannels()
{
    int other = otherChannel;
    if (SetCrossFadeChannel(channel) < 0) {
        SoundDebugPrint("StreamBase: ExchangeCh Failed! SetAnotherCh Error\n");
        return -1;
    }
    if (SelectChannel(other) < 0) {
        SoundDebugPrint("StreamBase: ExchangeCh Failed! SetStreamCh Error\n");
        return -1;
    }
    return 0;
}

/* @implements 0x0953a8 us _ZN6Stream11CStreamBase14HasPreloadSizeEv
   WHAT IT DOES: Whether a pre-load buffer size is set. */
int CStreamBase::HasPreloadSize()
{
    return preloadSize > 0;
}

/* @implements 0x0953b4 us _ZN6Stream11CStreamBase10QueryEntryEi
   WHAT IT DOES: Asks the stream data about an entry of the current pack (0x095bc4). */
int CStreamBase::QueryEntry(int a)
{
    return g_streamData->PreLoadSearchBuff(packInUse, a);
}

/* @implements 0x0953e0 us _ZN6Stream11CStreamBase9GetLengthEv
   WHAT IT DOES: Returns the stream's parameter at +40 (its length). */
int CStreamBase::GetLength()
{
    StreamInfo info;
    nuSoundGetParam(channel, &info);
    return info.length;
}

/* @implements 0x095404 us _ZN6Stream11CStreamBase12GetRemainingEv
   WHAT IT DOES: Returns what is left to play: the length less the converted play cursor. */
int CStreamBase::GetRemaining()
{
    StreamInfo info;
    nuSoundGetParam(channel, &info);
    int done = StreamCursorToTime(channel, info.cursor);
    return info.length - done;
}

/* @implements 0x095448 us _ZN6Stream11CStreamBase9GetCursorEv
   WHAT IT DOES: Returns the play cursor, or -1 when the stream is not playing. */
int CStreamBase::GetCursor()
{
    StreamInfo info;
    int r = nuSoundGetParam(channel, &info);
    if (r < 0) {
        SoundDebugPrint("StreamBase: GetPlayCursor Failed! nuSoundGetParam ERROR CODE:0x%x\n", r);
        return -1;
    }
    if (info.state == 0) {
        SoundDebugPrint("StreamBase: GetPlayCursor Failed! Not Play\n");
        return -1;
    }
    return info.cursor;
}

/* @implements 0x0954ac us _ZN6Stream11CStreamBase16SetupEntryHeaderEi
   WHAT IT DOES: For a pack with header data, sets up the stream data's header for an entry.
   Returns 0, or -1. */
int CStreamBase::SetupEntryHeader(int a)
{
    int r;
    if (g_packHeaderFlags[packInUse])
        r = g_streamData->GetFileName(packInUse, a, packName) < 0 ? -1 : 0;
    else
        r = 0;
    return r;
}

/* @implements 0x09550c us _ZN6Stream11CStreamBase10GetEntryIdEi
   WHAT IT DOES: Returns the stream data's id of an entry of the current pack. */
int CStreamBase::GetEntryId(int a)
{
    return g_streamData->GetOffset(packInUse, a);
}

/* @implements 0x095538 us _ZN6Stream11CStreamBase11SelectEntryEi
   WHAT IT DOES: Selects an entry of the current pack as the stream's data. Returns 0, or -1. */
int CStreamBase::SelectEntry(int a)
{
    if (SetupEntryHeader(a) < 0)
        return -1;
    int id = GetEntryId(a);
    dataId = id;
    if (id < 0)
        return -1;
    entry = a;
    return 0;
}

/* @implements 0x095598 us _ZN6Stream11CStreamBase14SetPreloadSizeEi
   WHAT IT DOES: Sets the pre-load buffer size, rounded down to whole 2048 byte sectors.
   Returns 0, or -1 for a size that is not positive. */
int CStreamBase::SetPreloadSize(int size)
{
    int rem = size % 2048;
    if (size <= 0) {
        SoundDebugPrint("StreamBase: SetPreLoadBuffSize Failed! Invalid Size:%d\n", size);
        return -1;
    }
    if (rem > 0)
        SoundDebugPrint("StreamBase: Warning: SetPreLoadBuffSize Size:%d Remainder:%d\n", size, rem);
    preloadSize = size - rem;
    return 0;
}

/* @implements 0x095624 us _ZN6Stream11CStreamBase20CursorToDataPositionEii
   WHAT IT DOES: Converts a play cursor into a data position: per channel (two for stereo),
   in 16 sample blocks of 28 bytes. */
int CStreamBase::CursorToDataPosition(int cursor, int stereo)
{
    int n = stereo ? 2 : 1;
    return cursor / n / 16 * 28;
}

}
