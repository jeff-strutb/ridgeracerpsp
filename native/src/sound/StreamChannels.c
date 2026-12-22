/* The library's calls for the disc stream: starting a tune, readying one that waits to be told to
   go, stopping, pausing and fading it, and its cursor, volume and parameters. The states are moved
   on by StreamChannelThreads.c.

   The original also waits for the disc in the drive and gives the stream its read buffers; a tune
   comes out of the data file here (rr/rr_audio.h) and the drive is never empty. */
#include "sound/StreamChannels.h"

DiscStream g_discStream[1];
int32_t g_discStreamCount;
StreamFade g_streamFade[1];

static inline int BadChannel(int ch)
{
    return ch >= g_discStreamCount || ch < 0;
}

/* @from 0x110e54
   Sets up n (below 2) disc streams. */
int InitDiscStreams(int n)
{
    int i;

    if (n >= 2)
        return NUSOUND_ERROR;
    g_discStreamCount = n;
    for (i = 0; i < n; i++) {
        g_discStream[i].info.state = STREAM_FREE;
        g_discStream[i].volume = 1.0f;
    }
    return 0;
}

/* @from 0x110f10
   Stops the stream and lets its tune go. */
int EndDiscStreams(void)
{
    nuSoundStreamStop(-1);
    if (g_discStream[0].track) {
        aud_track_close(g_discStream[0].track);
        g_discStream[0].track = NULL;
    }
    return 0;
}

/* @from 0x110f58
   Starts a tune: a stream in use is stopped, given its full volume back and stepped once first. */
int nuSoundStreamStart(int ch, const char *name, int tune)
{
    DiscStream *c;

    if (BadChannel(ch))
        return NUSOUND_BAD_CHANNEL;
    c = &g_discStream[ch];
    if (c->info.state != STREAM_FREE) {
        nuSoundStreamStop(ch);
        c->volume = 1.0f;
        StepDiscStream();
    }
    g_streamFade[ch].ticks = 0;
    return OpenStreamFile(ch, name, tune, 0);
}

/* @from 0x111030
   Asks stream ch (-1: every stream) to stop, and ends its fade. */
int nuSoundStreamStop(int ch)
{
    int i;

    if (ch == -1) {
        /* the original also clears the word before its fades */
        for (i = 0; i < g_discStreamCount; i++)
            if (g_discStream[i].info.state)
                g_discStream[i].info.state = STREAM_STOPPING;
        return 0;
    }
    if (g_discStream[ch].info.state)
        g_discStream[ch].info.state = STREAM_STOPPING;
    g_streamFade[ch].ticks = 0;
    return 0;
}

/* @from 0x1110c8
   Pauses stream ch or lets it go on. One that had not begun to play when it was paused goes back
   to opening. */
int nuSoundStreamSetPause(int ch, int pause)
{
    DiscStream *c = &g_discStream[ch];

    if (pause) {
        if (c->info.state >= STREAM_OPENING && c->info.state <= STREAM_PLAYING) {
            c->info.state = STREAM_PAUSED;
            HoldStreamVoices(ch, pause);
        }
    } else if (c->info.state == STREAM_PAUSED) {
        if (g_discStream[0].phase < 6) {
            c->info.state = STREAM_OPENING;
        } else {
            c->info.state = STREAM_PLAYING;
            HoldStreamVoices(ch, pause);
        }
    }
    return 0;
}

/* @from 0x111160
   Readies a tune, which waits for its Go; a stream in use is stopped first. */
int nuSoundStreamReady(int ch, const char *name, int tune)
{
    if (BadChannel(ch))
        return NUSOUND_BAD_CHANNEL;
    if (g_discStream[ch].info.state) {
        nuSoundStreamStop(ch);
        StepDiscStream();
    }
    g_streamFade[ch].ticks = 0;
    return OpenStreamFile(ch, name, tune, 1);
}

/* @from 0x111228
   Lets a ready stream play (-1: every stream, whatever its state). */
int nuSoundStreamGo(int ch)
{
    int i;

    if (ch == -1) {
        for (i = 0; i < g_discStreamCount; i++)
            g_discStream[i].info.state = STREAM_PLAYING;
        return 0;
    }
    if (g_discStream[ch].info.state != STREAM_READY)
        return NUSOUND_WRONG_STATE;
    g_discStream[ch].info.state = STREAM_PLAYING;
    return 0;
}

/* @from 0x1112a8
   Takes no callback: the library never makes one. */
int SetStreamLoopCallback(void (*callback)(int), int unused)
{
    return 0;
}

/* @from 0x1112b0
   Fades stream ch out over ms: one still opening or ready is stopped at once, a playing or paused
   one gets a fade from its volume to 0. Ch -1 stops every stream that is not ready.
   NUSOUND_WRONG_STATE when nothing faded. */
int nuSoundStreamFadeOut(int ch, int ms)
{
    DiscStream *c;
    int i;

    if (ch == -1) {
        for (i = 0; i < g_discStreamCount; i++)
            if (g_discStream[i].info.state != STREAM_READY)
                nuSoundStreamStop(i);
        return 0;
    }
    c = &g_discStream[ch];
    if (c->info.state == STREAM_OPENING || c->info.state == STREAM_READY) {
        nuSoundStreamStop(ch);
        c->info.state = STREAM_STOPPING;
        return NUSOUND_WRONG_STATE;
    }
    if (c->info.state != STREAM_PLAYING && c->info.state != STREAM_PAUSED)
        return NUSOUND_WRONG_STATE;
    g_streamFade[ch].ticks = ms;
    g_streamFade[ch].level = c->volume;
    g_streamFade[ch].step = (0.0f - c->volume) / (float)ms;
    return 0;
}

/* @from 0x1113e4
   Fills info with stream ch's state and keeps length, rate and volume in the stream's own copy.
   Returns its phase. */
int nuSoundGetParam(int ch, StreamInfo *info)
{
    DiscStream *c;

    if (BadChannel(ch))
        return NUSOUND_BAD_CHANNEL;
    c = &g_discStream[ch];
    info->length = c->info.length = g_discStream[0].length;
    info->rate = c->info.rate = g_discStream[0].rate;
    info->volume = c->info.volume = rr_f2i(c->volume * 127.0f);
    info->copied8 = c->info.copied8;
    info->bufferFlag = c->info.bufferFlag;
    info->loop = c->info.loop;
    info->state = c->info.state;
    info->bus = c->info.bus;
    info->pan = c->info.pan + c->pan;
    info->copied24 = c->info.copied24;
    info->copied28 = c->info.copied28;
    info->cursor = c->info.cursor;
    info->copied36 = c->info.copied36;
    info->time = StreamCursorToTime(ch, info->length);
    return c->phase;
}

/* @from 0x1114f0
   Keeps the stream's buffer flag; its buffers are the platform's. */
int SetStreamBuffers(int ch, int a1, int a2, int flag)
{
    if (BadChannel(ch))
        return NUSOUND_BAD_CHANNEL;
    g_discStream[ch].info.bufferFlag = flag;
    return 0;
}

/* @from 0x11154c
   Returns 0. */
int StreamEmptyCall(void)
{
    return 0;
}

/* @from 0x1115ac
   Places the cursor of a stream that does not play yet `size` samples into the tune, rounded down
   to 256 blocks of 28. */
int nuSoundStreamSetPlayCursor(int ch, uint32_t size)
{
    int v;

    if (BadChannel(ch))
        return NUSOUND_BAD_CHANNEL;
    if (g_discStream[ch].info.state == STREAM_READY || g_discStream[ch].info.state == STREAM_PLAYING)
        return NUSOUND_ERROR;
    v = (int)((size / 28) << 4);
    v = v / 4096 * 4096;
    g_discStream[ch].resumePos = v;
    g_discStream[ch].info.cursor = v;
    return 0;
}

/* @from 0x111644
   Keeps a bus for stream ch; only nuSoundGetParam tells it. */
int SetStreamBus(int ch, int v)
{
    if (BadChannel(ch))
        return NUSOUND_BAD_CHANNEL;
    g_discStream[ch].info.bus = v;
    return 0;
}

/* @from 0x111690
   Keeps a loop value for stream ch, likewise. */
int SetStreamLoop(int ch, int v)
{
    if (BadChannel(ch))
        return NUSOUND_BAD_CHANNEL;
    g_discStream[ch].info.loop = (int16_t)v;
    return 0;
}

/* @from 0x1116e0
   Whether there is a stream ch: 0, or the error. */
int CheckStreamChannel(int ch)
{
    return BadChannel(ch) ? NUSOUND_BAD_CHANNEL : 0;
}

/* @from 0x111718
   Keeps a pan (-128 to 128) for stream ch, likewise. */
int SetStreamPan(int ch, int v)
{
    if (BadChannel(ch))
        return NUSOUND_BAD_CHANNEL;
    if (v < -128 || v > 128)
        return NUSOUND_ERROR;
    g_discStream[ch].pan = v;
    return 0;
}

/* @from 0x111774
   Sets stream ch's volume, not below 0. */
int nuSoundStreamChangeVolume(int ch, float v)
{
    if (BadChannel(ch))
        return NUSOUND_BAD_CHANNEL;
    if (v < 0.0f)
        v = 0.0f;
    g_discStream[ch].volume = v;
    return 0;
}

/* @from 0x1117d0
   Starts a tune that fades in over ms. (StepStreamFade stops the stream when a fade is over, this
   one too; the game never fades music in.) */
int nuSoundStreamFadeStart(int ch, const char *name, int tune, int ms)
{
    if (BadChannel(ch))
        return NUSOUND_BAD_CHANNEL;
    nuSoundStreamStart(ch, name, tune);
    g_streamFade[ch].ticks = ms;
    g_streamFade[ch].level = 0;
    g_streamFade[ch].step = 1.0f / (float)ms;
    return 0;
}

/* @from 0x111868
   Lets a ready stream play and fade in over ms. */
int nuSoundStreamFadeGo(int ch, int ms)
{
    if (BadChannel(ch))
        return NUSOUND_BAD_CHANNEL;
    nuSoundStreamGo(ch);
    g_streamFade[ch].ticks = ms;
    g_streamFade[ch].level = 0;
    g_streamFade[ch].step = 1.0f / (float)ms;
    return 0;
}

/* @from 0x111900
   How long a tune takes to reach a cursor, in milliseconds; the error while it is not open. */
int StreamCursorToTime(int ch, int cursor)
{
    if (g_discStream[ch].info.state < STREAM_READY || g_discStream[0].rate <= 0)
        return NUSOUND_WRONG_STATE;
    if (cursor < 17)
        return 0;
    return rr_f2i((float)(cursor / 16 * 28) / (float)g_discStream[0].rate * 1000.0f);
}
