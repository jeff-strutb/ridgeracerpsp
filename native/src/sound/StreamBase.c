/* One streamed sound, played through the library's stream functions: it selects a stream channel and
   a pack, starts, readies, fades, pauses and stops the stream, places its cursor, and swaps between
   two channels for a cross fade. */
#include <stdlib.h>
#include <string.h>

#include "sound/StreamBase.h"
#include "sound/StreamChannels.h"
#include "sound/StreamManager.h"

const CStreamBaseVtbl CStreamBase_vtbl = {CStreamBase_Fini, CStreamBase_Delete};
/* Which packs have their own header data. */
const int32_t g_packHeaderFlags[1] = {0};
/* The packs' files. */
const char *const g_packFileNames[1] = {"disc0:/PSP_GAME/USRDIR/Data/Sound/bgm_nps_pack.bin"};

/* @from 0x09450c 0x094540
   Makes a stream with no channel, no pack and no cross fade. */
void CStreamBase_Init(CStreamBase *self)
{
    self->vt = &CStreamBase_vtbl;
    self->defaultChannel = -1;
    self->channel = -1;
    self->dataId = 0;
    self->preloadSize = 0;
    self->entry = -1;
    self->packInUse = -1;
    self->crossFadeMode = 0;
    self->otherChannel = -1;
}

/* @from 0x094574 0x09459c
   Forgets the channels and the cross fade. */
void CStreamBase_Fini(CStreamBase *self)
{
    self->defaultChannel = -1;
    self->channel = -1;
    self->dataId = 0;
    self->crossFadeMode = 0;
    self->otherChannel = -1;
}

/* @from 0x0945c4
   The same, then frees the object. */
void CStreamBase_Delete(CStreamBase *self)
{
    CStreamBase_Fini(self);
    free(self);
}

/* @from 0x094604
   Selects the default channel, sizes the pre-load buffer from the pack's
   pre-load header when one is registered, and selects the pack file. Returns 0, or -1 for a
   bad channel. */
int CStreamBase_Setup(CStreamBase *self, int ch, int pack)
{
    if (CStreamBase_SelectChannel(self, ch) < 0)
        return -1;
    if (g_streamData && CStreamData_PreLoadIsHeaderRegistered(g_streamData, pack) == 1) {
        int size = CStreamData_PreLoadGetUnitSize(g_streamData, pack);
        if (size > 0)
            CStreamBase_SetPreloadSize(self, size);
    }
    CStreamBase_SelectPack(self, pack);
    return 0;
}

/* @from 0x0946b4
   Selects the stream channel (only channel 0 exists), making it the default
   when there is none. Returns 0, or -1 for a bad channel. */
int CStreamBase_SelectChannel(CStreamBase *self, int ch)
{
    int r;
    if (ch < 0 || ch >= 1) {
        r = -1;
    } else {
        self->channel = ch;
        if (self->defaultChannel < 0)
            self->defaultChannel = ch;
        r = 0;
    }
    return r;
}

/* @from 0x094704
   Selects the pack file (only pack 0 exists) and takes its name. Returns 0, or
   -1 for a bad pack or the pack already in use. */
int CStreamBase_SelectPack(CStreamBase *self, int pack)
{
    if (pack < 0 || pack >= 1)
        return -1;
    if (self->packInUse != pack) {
        strcpy(self->packName, g_packFileNames[pack]);
        self->packInUse = pack;
        return 0;
    }
    return -1;
}

/* @from 0x094768
   Starts the stream. Returns 0, or -1. */
int CStreamBase_Start(CStreamBase *self, int a)
{
    if (g_streamState->ready != 1)
        return -1;
    if (CStreamBase_SelectEntry(self, a) < 0)
        return -1;
    int r = nuSoundStreamStart(self->channel, self->packName, self->dataId);
    if (r < 0)
        return -1;
    ClearLoopCount(self->channel);
    return 0;
}

/* @from 0x094804
   Readies the stream without playing it. Returns 0, or -1. */
int CStreamBase_Ready(CStreamBase *self, int a)
{
    if (g_streamState->ready != 1)
        return -1;
    if (CStreamBase_SelectEntry(self, a) < 0)
        return -1;
    int r = nuSoundStreamReady(self->channel, self->packName, self->dataId);
    if (r < 0)
        return -1;
    ClearLoopCount(self->channel);
    return 0;
}

/* @from 0x0948a0
   Starts the stream with a fade in. Returns 0, or -1. */
int CStreamBase_StartFadeIn(CStreamBase *self, int a, int fade)
{
    if (g_streamState->ready != 1)
        return -1;
    if (CStreamBase_SelectEntry(self, a) < 0)
        return -1;
    int r = nuSoundStreamFadeStart(self->channel, self->packName, self->dataId, fade);
    if (r < 0)
        return -1;
    ClearLoopCount(self->channel);
    return 0;
}

/* @from 0x094948
   Starts the stream from a pre-load buffer; without a buffer or a buffer size
   it starts it normally. Returns 0, or -1. */
int CStreamBase_StartPreloaded(CStreamBase *self, int a, const void *buf)
{
    int r;
    if (g_streamState->ready != 1)
        return -1;
    if (CStreamBase_SelectEntry(self, a) < 0)
        return -1;
    if (!buf) {
        r = nuSoundStreamStart(self->channel, self->packName, self->dataId);
        if (r < 0)
            return -1;
    } else if (self->preloadSize <= 0) {
        r = nuSoundStreamStart(self->channel, self->packName, self->dataId);
        if (r < 0)
            return -1;
    } else {
        r = nuSoundStreamStartPreLoad(self->channel, self->packName, self->dataId);
        if (r < 0)
            return -1;
    }
    ClearLoopCount(self->channel);
    return 0;
}

/* @from 0x094a34
   Starts the stream with a fade in from a pre-load buffer; without a buffer or
   a buffer size it fades it in normally. Returns 0, or -1. */
int CStreamBase_StartFadeInPreloaded(CStreamBase *self, int a, int fade, const void *buf)
{
    int r;
    if (g_streamState->ready != 1)
        return -1;
    if (CStreamBase_SelectEntry(self, a) < 0)
        return -1;
    if (!buf) {
        r = nuSoundStreamFadeStart(self->channel, self->packName, self->dataId, fade);
        if (r < 0)
            return -1;
    } else if (self->preloadSize <= 0) {
        r = nuSoundStreamFadeStart(self->channel, self->packName, self->dataId, fade);
        if (r < 0)
            return -1;
    } else {
        r = nuSoundStreamFadeStartPreLoad(self->channel, self->packName, self->dataId, fade);
        if (r < 0)
            return -1;
    }
    ClearLoopCount(self->channel);
    return 0;
}

/* @from 0x094b34
   Starts the stream and places its play cursor. Returns 0, or -1. */
int CStreamBase_StartAt(CStreamBase *self, int a, int cursor)
{
    if (CStreamBase_Start(self, a) < 0)
        return -1;
    int r = nuSoundStreamSetPlayCursor(self->channel, cursor);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x094ba0
   Readies the stream and places its play cursor. Returns 0, or -1. */
int CStreamBase_ReadyAt(CStreamBase *self, int a, int cursor)
{
    if (CStreamBase_Ready(self, a) < 0)
        return -1;
    int r = nuSoundStreamSetPlayCursor(self->channel, cursor);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x094c0c
   Fades the stream in and places its play cursor. Returns 0, or -1. */
int CStreamBase_StartFadeInAt(CStreamBase *self, int a, int cursor, int fade)
{
    if (CStreamBase_StartFadeIn(self, a, fade) < 0)
        return -1;
    int r = nuSoundStreamSetPlayCursor(self->channel, cursor);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x094c7c
   Plays a readied stream. Returns 0, or -1. */
int CStreamBase_Play(CStreamBase *self)
{
    if (!CStreamBase_IsReady(self))
        return -1;
    int r = nuSoundStreamGo(self->channel);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x094cec
   Plays a readied stream with a fade in. Returns 0, or -1. */
int CStreamBase_PlayFadeIn(CStreamBase *self, int fade)
{
    if (!CStreamBase_IsReady(self))
        return -1;
    int r = nuSoundStreamFadeGo(self->channel, fade);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x094d6c
   Fades the stream out. Returns 0, or -1. */
int CStreamBase_FadeOut(CStreamBase *self, int fade)
{
    int r = nuSoundStreamFadeOut(self->channel, fade);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x094db0
   Stops the stream. Returns 0, or -1. */
int CStreamBase_Stop(CStreamBase *self)
{
    int r = nuSoundStreamStop(self->channel);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x094df4
   Pauses the stream. Returns 0, or -1. */
int CStreamBase_Pause(CStreamBase *self)
{
    int r = nuSoundStreamSetPause(self->channel, 1);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x094e44
   Resumes the stream. Returns 0, or -1. */
int CStreamBase_Resume(CStreamBase *self)
{
    int r = nuSoundStreamSetPause(self->channel, 0);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x094e94
   Changes the stream's volume. Returns 0, or -1. */
int CStreamBase_SetVolume(CStreamBase *self, float volume)
{
    int r = nuSoundStreamChangeVolume(self->channel, volume);
    if (r < 0)
        return -1;
    return 0;
}

/* @from 0x094ed8
   Starts the stream again from a saved cursor. Returns 0, or -1. */
int CStreamBase_RestartAt(CStreamBase *self, int cursor)
{
    if (g_streamState->ready != 1)
        return -1;
    if (cursor < 0)
        return -1;
    int r = nuSoundStreamStart(self->channel, self->packName, self->dataId);
    if (r < 0)
        return -1;
    nuSoundStreamSetPlayCursor(self->channel, CStreamBase_CursorToDataPosition(self, cursor, 0));
    return 0;
}

/* @from 0x094f84
   Whether the stream is ready. */
int CStreamBase_IsReady(CStreamBase *self)
{
    StreamInfo info;
    nuSoundGetParam(self->channel, &info);
    return info.state == STREAM_READY;
}

/* @from 0x094fb0
   Whether the stream is stopped. */
int CStreamBase_IsStopped(CStreamBase *self)
{
    StreamInfo info;
    nuSoundGetParam(self->channel, &info);
    return info.state == STREAM_FREE;
}

/* @from 0x094fd8
   Whether the stream is playing. */
int CStreamBase_IsPlaying(CStreamBase *self)
{
    StreamInfo info;
    nuSoundGetParam(self->channel, &info);
    return info.state == STREAM_PLAYING;
}

/* @from 0x095004
   Turns on cross fade mode with the given channel as the other one. Returns 0,
   or -1 for a bad channel or the default channel. */
int CStreamBase_BeginCrossFade(CStreamBase *self, int ch)
{
    int r;
    if (ch < 0 || ch >= 1) {
        r = -1;
    } else if (self->defaultChannel == ch) {
        r = -1;
    } else {
        self->crossFadeMode = 1;
        self->otherChannel = ch;
        r = 0;
    }
    return r;
}

/* @from 0x09505c
   Turns cross fade mode off and goes back to the default channel. */
void CStreamBase_EndCrossFade(CStreamBase *self)
{
    CStreamBase_SelectChannel(self, self->defaultChannel);
    self->otherChannel = -1;
    self->crossFadeMode = 0;
}

/* @from 0x095090
   Sets the other channel of a cross fade. Returns 0, or -1. */
int CStreamBase_SetCrossFadeChannel(CStreamBase *self, int ch)
{
    if (!self->crossFadeMode)
        return -1;
    if (ch < 0 || ch >= 1)
        return -1;
    self->otherChannel = ch;
    return 0;
}

/* @from 0x0950ec
   Cross fades to a stream from its start. */
int CStreamBase_CrossFadeStart(CStreamBase *self, int a, int fade)
{
    return CStreamBase_CrossFadeAt(self, a, 0, fade);
}

/* @from 0x09510c
   Cross fades to a stream: fades the current channel out, swaps to the other
   channel and fades the new stream in there (at a cursor when one is given). Outside cross
   fade mode it simply starts the stream. Returns 0, or -1. */
int CStreamBase_CrossFadeAt(CStreamBase *self, int a, int cursor, int fade)
{
    if (self->crossFadeMode) {
        CStreamBase_FadeOut(self, fade);
        int old = self->channel;
        CStreamBase_SelectChannel(self, self->otherChannel);
        self->otherChannel = old;
        if (cursor) {
            if (CStreamBase_StartFadeInAt(self, a, cursor, fade) < 0)
                return -1;
        } else {
            if (CStreamBase_StartFadeIn(self, a, fade) < 0)
                return -1;
        }
    } else {
        if (cursor) {
            if (CStreamBase_StartAt(self, a, cursor) < 0)
                return -1;
        } else {
            if (CStreamBase_Start(self, a) < 0)
                return -1;
        }
    }
    return 0;
}

/* @from 0x0951f4
   Cross fades to a stream at the current stream's play position. */
int CStreamBase_CrossFadeFromPosition(CStreamBase *self, int a, int fade)
{
    StreamInfo info;
    nuSoundGetParam(self->channel, &info);
    return CStreamBase_CrossFadeAt(self, a, CStreamBase_CursorToDataPosition(self, info.cursor, 1), fade);
}

/* @from 0x09525c
   Swaps channels to a stream from its start. */
int CStreamBase_SwapChannelsStart(CStreamBase *self, int a, int fade)
{
    return CStreamBase_SwapChannelsAt(self, a, 0, fade);
}

/* @from 0x09527c
   Fades the current channel out, swaps to the other channel and starts the new
   stream there without a fade (at a cursor when one is given). Returns 0, or -1. */
int CStreamBase_SwapChannelsAt(CStreamBase *self, int a, int cursor, int fade)
{
    if (self->crossFadeMode) {
        CStreamBase_FadeOut(self, fade);
        int old = self->channel;
        CStreamBase_SelectChannel(self, self->otherChannel);
        self->otherChannel = old;
    } else {
    }
    if (cursor) {
        if (CStreamBase_StartAt(self, a, cursor) < 0)
            return -1;
    } else {
        if (CStreamBase_Start(self, a) < 0)
            return -1;
    }
    return 0;
}

/* @from 0x095330
   Exchanges the stream channel and the other cross fade channel. Returns 0, or
   -1. */
int CStreamBase_SwapChannels(CStreamBase *self)
{
    int other = self->otherChannel;
    if (CStreamBase_SetCrossFadeChannel(self, self->channel) < 0)
        return -1;
    if (CStreamBase_SelectChannel(self, other) < 0)
        return -1;
    return 0;
}

/* @from 0x0953a8
   Whether a pre-load buffer size is set. */
int CStreamBase_HasPreloadSize(CStreamBase *self)
{
    return self->preloadSize > 0;
}

/* @from 0x0953b4
   Asks the stream data about an entry of the current pack. */
void *CStreamBase_QueryEntry(CStreamBase *self, int a)
{
    return CStreamData_PreLoadSearchBuff(g_streamData, self->packInUse, a);
}

/* @from 0x0953e0
   How long the stream is, in milliseconds. */
int CStreamBase_GetLength(CStreamBase *self)
{
    StreamInfo info;
    nuSoundGetParam(self->channel, &info);
    return info.time;
}

/* @from 0x095404
   What is left of it, in milliseconds. */
int CStreamBase_GetRemaining(CStreamBase *self)
{
    StreamInfo info;
    nuSoundGetParam(self->channel, &info);
    int done = StreamCursorToTime(self->channel, info.cursor);
    return info.time - done;
}

/* @from 0x095448
   Returns the play cursor, or -1 when the stream is not playing. */
int CStreamBase_GetCursor(CStreamBase *self)
{
    StreamInfo info;
    int r = nuSoundGetParam(self->channel, &info);
    if (r < 0)
        return -1;
    if (info.state == STREAM_FREE)
        return -1;
    return info.cursor;
}

/* @from 0x0954ac
   For a pack with header data, sets up the stream data's header for an entry.
   Returns 0, or -1. */
int CStreamBase_SetupEntryHeader(CStreamBase *self, int a)
{
    int r;
    if (g_packHeaderFlags[self->packInUse])
        r = CStreamData_GetFileName(g_streamData, self->packInUse, a, self->packName) < 0 ? -1 : 0;
    else
        r = 0;
    return r;
}

/* @from 0x09550c
   Returns the stream data's id of an entry of the current pack. */
int CStreamBase_GetEntryId(CStreamBase *self, int a)
{
    return CStreamData_GetOffset(g_streamData, self->packInUse, a);
}

/* @from 0x095538
   Selects an entry of the current pack as the stream's data. Returns 0, or -1. */
int CStreamBase_SelectEntry(CStreamBase *self, int a)
{
    if (CStreamBase_SetupEntryHeader(self, a) < 0)
        return -1;
    int id = CStreamBase_GetEntryId(self, a);
    self->dataId = id;
    if (id < 0)
        return -1;
    self->entry = a;
    return 0;
}

/* @from 0x095598
   Sets the pre-load buffer size, rounded down to whole 2048 byte sectors.
   Returns 0, or -1 for a size that is not positive. */
int CStreamBase_SetPreloadSize(CStreamBase *self, int size)
{
    int rem = size % 2048;
    if (size <= 0)
        return -1;
    self->preloadSize = size - rem;
    return 0;
}

/* @from 0x095624
   Converts a play cursor into a data position: per channel (two for stereo),
   in 16 sample blocks of 28 bytes. */
int CStreamBase_CursorToDataPosition(CStreamBase *self, int cursor, int stereo)
{
    int n = stereo ? 2 : 1;
    return cursor / n / 16 * 28;
}
