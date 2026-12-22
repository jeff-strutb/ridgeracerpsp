/* The work behind the streams: the stream's volume fade, the steps of the disc stream from opening
   a tune to its loops and its end, and the two channels that play one compressed sound each.

   In the original this file reads the disc in the background, hands the music to its two voices
   through a ring, and decodes the compressed sounds in threads. Here the tune is a track
   (rr/rr_audio.h) that the voices play directly, and a compressed sound is a track on one of the
   mixer's channels: opening is immediate and nothing can run dry. */
#include "sound/SasVoice.h"
#include "sound/SasVoiceTable.h"
#include "sound/SoundBus.h"
#include "sound/StreamChannels.h"
#include "sound/VoiceGroups.h"

enum {
    STREAM_VOICE = 29,          /* and 30: left and right */
    RING_BYTES = 0xc000,        /* three parts */
    RING_PART = 0x4000
};

StreamChan g_atracChannels[2];

static inline int BytesToSamples(int bytes) { return bytes / 16 * 28; }
static inline int SamplesToBytes(int samples) { return samples / 28 * 16; }

/* @from 0x11198c
   Fades the stream from its volume to vol over n milliseconds. */
int FadeStreamTo(int ch, int n, float vol)
{
    StreamInfo q;

    if (ch != 0)
        return NUSOUND_BAD_CHANNEL;
    if (nuSoundGetParam(0, &q) < 0)
        return NUSOUND_ERROR;
    g_streamFade[0].ticks = n;
    g_streamFade[0].level = (float)q.volume / 127.0f;
    g_streamFade[0].step = (vol - g_streamFade[0].level) / (float)n;
    return 0;
}

/* @from 0x111a1c
   Ends the fade where it is. */
int CancelStreamFade(int ch)
{
    if (ch != 0)
        return NUSOUND_BAD_CHANNEL;
    g_streamFade[0].level = 0;
    g_streamFade[0].step = 0;
    g_streamFade[0].ticks = 0;
    return 0;
}

/* @from 0x111a48
   Moves the fade on by n milliseconds, and stops the stream at its end. */
void StepStreamFade(int n)
{
    StreamFade *f = &g_streamFade[0];

    if (f->ticks > 0) {
        f->level = f->level + f->step * (float)n;
        nuSoundStreamChangeVolume(0, f->level);
        f->ticks = f->ticks - n;
        if (f->ticks <= 0)
            nuSoundStreamStop(0);
    }
}

/* @from 0x111acc
   Starts a tune whose beginning is in memory: as nuSoundStreamStart does it, in the original too. */
int nuSoundStreamStartPreLoad(int ch, const char *name, int tune)
{
    return nuSoundStreamStart(ch, name, tune);
}

/* @from 0x111ae8
   The same with a fade in. */
int nuSoundStreamFadeStartPreLoad(int ch, const char *name, int tune, int fade)
{
    return nuSoundStreamFadeStart(ch, name, tune, fade);
}

/* @from 0x111b0c
   Whether the disc is out of the drive: never. */
int IsDiscOut(void)
{
    return 0;
}

/* Back to the beginning of the tune, about to be opened. */
static void RewindStream(DiscStream *s, int hold)
{
    s->info.state = STREAM_OPENING;
    s->phase = 1;
    s->hold = hold;
    s->volume = 1.0f;
    s->info.cursor = 0;
    s->resumePos = 0;
    s->playPos = 0;
    s->dataPos = 0;
    s->ringStarted = 0;
    s->loopPhase = 0;
}

/* @from 0x111b18
   Opens a tune of the music pack; NUSOUND_ERROR while one is open or when there is none of that
   number. */
int OpenStreamFile(int ch, const char *name, int tune, int hold)
{
    DiscStream *s = &g_discStream[0];

    if (s->phase != 0)
        return NUSOUND_ERROR;
    /* a tune stopped in its last fade is still held, to be started again */
    if (s->track)
        aud_track_close(s->track);
    s->track = aud_track_open_bgm(tune);
    if (!s->track)
        return NUSOUND_ERROR;
    RewindStream(s, hold);
    return 0;
}

/* @from 0x111be0
   Starts voices ch and ch + 1 with the tune's left and right side, panned to either side of the
   tune's own pan, at its volume and on its buses. */
void StartStreamVoices(int ch)
{
    DiscStream *s = &g_discStream[0];
    int side, pan = -64, slot = 0;

    aud_voice_pause(3u << ch, 0);
    for (side = 0; side < 2; side++) {
        SasVoice *v;
        BusMix mix;
        int l, r;

        FindGroupSlot(127, &slot, 0);
        v = GetSasVoice(0, ch);
        v->pitch = 0;
        v->pan = s->headerPan;
        v->bus0 = s->busA;
        v->gain = 1.0f;
        v->volBase = 0.0f;
        v->bus1 = s->busB;
        v->send = s->send;
        v->flagBit2 = 1;
        v->curve = 1;
        v->vol = (float)s->volUnits / 1000.0f;
        v->pan2 = s->headerPan + pan;
        v->setPan = pan;
        v->setVol = s->volume;
        v->age = 0;
        v->setPitch = 0;
        v->rate = AUD_PITCH_ONE;
        v->bus = 0;
        v->sasPitch = AUD_PITCH_ONE;
        MixBusChain(v->bus0, &mix);
        v->level = CurveLevel(v->curve, rr_f2i(mix.vol * v->vol * 255.0f)) << 4;
        PanGains(v->pan2, &l, &r);
        l = l * v->level / 256;
        r = r * v->level / 256;
        v->last[0] = l;
        v->last[1] = r;
        v->last[2] = 0;
        v->last[3] = 0;
        v->state = SAS_STARTING;
        MarkSasVoiceKeyOn(ch);
        PutGroupVoice(127, slot, 0, ch);
        aud_voice_track(ch, s->track, side);
        aud_voice_adsr_simple(ch, 255, 8134);
        aud_voice_volume(ch, l, r, 0, 0);
        aud_voice_pitch(ch, AUD_PITCH_ONE);
        pan += 128;
        ch++;
    }
}

/* @from 0x111e04
   The disc stream's step. A tune goes round twice; when the third time has less than two seconds
   left it fades out, and once it is silent it starts again from its beginning. */
int StepDiscStream(void)
{
    DiscStream *s = &g_discStream[0];

    if (s->loopPhase == 2) {
        int length = StreamCursorToTime(0, s->length);
        int cursor = StreamCursorToTime(0, s->info.cursor);

        if (length - cursor < 2000) {
            nuSoundStreamFadeOut(0, 2000);
            s->loopPhase++;
        }
    }
    if (s->loopPhase >= 3 && s->info.state == STREAM_FREE)
        RewindStream(s, 0);
    return ReadDiscStream(0);
}

/* @from 0x111f18
   Holds the two voices of the stream where they are, or lets them go on. (The original gives them
   the lowest pitch there is, which creeps on.) */
void HoldStreamVoices(int ch, int flag)
{
    aud_voice_pause(3u << STREAM_VOICE, flag != 0);
    if (flag)
        g_discStream[0].heldSamples = g_samplesPlayed;
    else
        g_samplesPlayed = g_discStream[0].heldSamples;
}

static void CloseStream(DiscStream *s)
{
    s->phase = 0;
    s->info.state = STREAM_FREE;
    aud_track_close(s->track);
    s->track = NULL;
}

/* @from 0x1128c8
   Counts the next part of the ring as filled. When the tune's end falls into it, a tune that loops
   counts as gone round: the cursor and the data go on from the loop point. */
static void FillRingPart(DiscStream *s)
{
    int loop = (s->loopPoint + 27) / 28 * 16;

    if (s->length < s->dataPos + RING_PART) {
        if (s->loopPoint == -1) {
            s->dataPos = 0;
        } else {
            int last = s->length - s->dataPos;

            s->info.cursor = loop;
            s->dataPos = loop - last + RING_PART;
            s->loopPhase++;
        }
    } else {
        s->dataPos += RING_PART;
    }
}

/* Makes the tune ready where it is to start, and takes its header. */
static void CueStream(DiscStream *s)
{
    const AudTrackHead *h = aud_track_head(s->track);

    s->length = SamplesToBytes(h->length);
    s->rate = h->rate;
    s->loopPoint = h->loop_point;
    s->volUnits = h->volume;
    s->busA = h->bus_a;
    s->busB = h->bus_b;
    s->send = h->send;
    s->headerPan = (uint16_t)h->pan;
    /* too near the end there is no going on */
    if (s->resumePos == 0 || s->length < s->resumePos + 0x40000)
        s->resumePos = 0;
    else
        s->info.cursor = s->dataPos = s->resumePos;
    aud_track_cue(s->track, BytesToSamples(s->resumePos), -1, 0);
}

/* @from 0x111f98
   Moves the disc stream on: stops it, opens it, starts its voices, and while they play gives them
   the stream's volume and follows the cursor. */
int ReadDiscStream(int ch)
{
    DiscStream *s = &g_discStream[0];
    int pos = 0, old = 0;

    if (s->info.state == STREAM_FREE)
        return 0;
    if (s->info.state == STREAM_STOPPING) {
        StopSasVoice(STREAM_VOICE);
        StopSasVoice(STREAM_VOICE + 1);
        FreeGroupVoice(STREAM_VOICE);
        FreeGroupVoice(STREAM_VOICE + 1);
        aud_voice_pause(3u << STREAM_VOICE, 0);
        if (s->loopPhase < 3) {
            s->loopPhase = 0;
            CloseStream(s);
        } else {
            /* the fade before the restart is over: the tune stays open */
            s->phase = 0;
            s->info.state = STREAM_FREE;
        }
        return 0;
    }
    if (s->phase == 8 && s->loopPoint == -1 && GetSasVoice(0, STREAM_VOICE)->state == SAS_FREE) {
        CloseStream(s);
        return 0;
    }
    if (s->phase == 8) {
        if (s->info.state != STREAM_PAUSED) {
            old = s->playPos;
            pos = s->playPos = g_samplesPlayed / 28 * 16 % RING_BYTES;
            s->info.cursor += (pos - old + RING_BYTES) % RING_BYTES;
        }
        GetSasVoice(0, STREAM_VOICE)->setVol = s->volume;
        GetSasVoice(0, STREAM_VOICE + 1)->setVol = s->volume;
    }
    switch (s->phase) {
    case 1:
        CueStream(s);
        if (s->info.state == STREAM_PAUSED || s->hold == 1) {
            s->phase = 6;
        } else {
            s->info.state = STREAM_READY;
            s->phase = 7;
        }
        /* fall through */
    case 6:
        if (s->info.state != STREAM_PLAYING)
            break;
        s->phase = 7;
        /* fall through */
    case 7:
        StartStreamVoices(STREAM_VOICE);
        s->dataPos += s->length < RING_BYTES ? s->length : RING_BYTES;
        g_samplesPlayed = 0;
        s->info.state = STREAM_PLAYING;
        s->phase = 8;
        break;
    case 8:
        if (pos < old) {
            FillRingPart(s);
        } else if (pos >= RING_PART && old < RING_PART) {
            /* the first time round the ring is still full */
            if (s->ringStarted == 0)
                s->ringStarted = 1;
            else
                FillRingPart(s);
        } else if (pos >= 2 * RING_PART && old < 2 * RING_PART) {
            FillRingPart(s);
        }
        break;
    }
    return 0;
}

/* @from 0x1131dc
   Frees both channels, at full volume and looping. The sizes were those of the read buffers. */
int InitAtracChannels(int n0, int n1)
{
    int i;

    for (i = 0; i < 2; i++) {
        StreamChan *c = &g_atracChannels[i];

        c->state = CHAN_FREE;
        c->track = NULL;
        c->level = CurveLevel(1, 255) << 7;
        c->flag40 = 0;
        c->hold = 0;
        c->loops = -1;
    }
    return 0;
}

static void CloseChannel(int ch)
{
    StreamChan *c = &g_atracChannels[ch];

    aud_chan_stop(ch);
    if (c->track)
        aud_track_close(c->track);
    c->track = NULL;
    c->hold = 0;
    c->state = CHAN_FREE;
}

/* @from 0x113328
   Stops channel 0 and lets its sound go. */
int EndAtracChannels(void)
{
    CloseChannel(0);
    return 0;
}

static void PlayChannel(int ch)
{
    StreamChan *c = &g_atracChannels[ch];

    c->state = CHAN_PLAYING;
    aud_chan_volume(ch, c->level, c->level);
    aud_chan_play(ch, c->track);
}

/* @from 0x112c98
   Frees the channels whose sound has come to its end. The loop of the original's play thread,
   without its decoding. */
void StepStreamChannels(void)
{
    int i;

    for (i = 0; i < 2; i++)
        if (g_atracChannels[i].state == CHAN_PLAYING && !aud_chan_playing(i))
            CloseChannel(i);
}

/* Takes an opened track onto channel ch. */
static int OpenChannel(int ch, AudTrack *t, int hold)
{
    StreamChan *c = &g_atracChannels[ch];

    if (!t)
        return NUSOUND_ERROR;
    c->track = t;
    c->hold = hold;
    /* the decoder's loop count goes to channel 0's, whichever plays, and only sounds with a loop
       of their own go round */
    aud_track_cue(t, 0, c->loops, 0);
    if (hold)
        c->state = CHAN_HELD;
    else
        PlayChannel(ch);
    return 0;
}

/* @from 0x11338c 0x113050
   Plays a sound by its name on channel ch; NUSOUND_ERROR while the channel is busy. */
int StartAtracFile(int ch, const char *name)
{
    if (g_atracChannels[ch].state != CHAN_FREE)
        return NUSOUND_ERROR;
    return OpenChannel(ch, aud_track_open(name), 0);
}

/* @from 0x113424
   Plays a sound that is in memory on channel ch. */
int StartStreamChannel(int ch, const void *stream)
{
    if (g_atracChannels[ch].state != CHAN_FREE)
        return NUSOUND_ERROR;
    return OpenChannel(ch, stream ? aud_track_open_data(stream) : NULL, 0);
}

/* @from 0x113488
   Stops a playing channel. */
int FinishStreamChannel(int ch)
{
    if (g_atracChannels[ch].state != CHAN_PLAYING)
        return NUSOUND_ERROR;
    CloseChannel(ch);
    return 0;
}

/* @from 0x1134bc
   Keeps a flag (0 or 1) nothing reads. */
int SetStreamChannelFlag40(int ch, uint32_t v)
{
    if (v >= 2)
        return NUSOUND_ERROR;
    g_atracChannels[ch].flag40 = v;
    return 0;
}

/* @from 0x1134e8
   Opens a sound by its name on channel ch, to be let go by ReleaseAtracHold. */
int StartAtracFileHeld(int ch, const char *name)
{
    if (g_atracChannels[ch].state != CHAN_FREE)
        return NUSOUND_ERROR;
    return OpenChannel(ch, aud_track_open(name), 1);
}

/* @from 0x113580
   Lets a held channel play. */
int ReleaseAtracHold(int ch)
{
    StreamChan *c = &g_atracChannels[ch];

    if (c->state != CHAN_OPENING && c->state != CHAN_HELD)
        return NUSOUND_ERROR;
    c->hold = 2;
    PlayChannel(ch);
    return 0;
}

/* @from 0x1135b8
   Sets channel ch's volume, 0 to 1. */
int SetStreamChannelVolume(int ch, float x)
{
    StreamChan *c = &g_atracChannels[ch];

    c->level = CurveLevel(1, (int16_t)rr_f2i(x * 255.0f)) << 7;
    aud_chan_volume(ch, c->level, c->level);
    return 0;
}

/* @from 0x113610
   Sets how often channel ch's next sound loops, -1 for ever. */
int SetAtracLoopCount(int ch, int v)
{
    g_atracChannels[ch].loops = v;
    return 0;
}

/* @from 0x11362c
   Channel ch's state, CHAN_... */
int GetAtracState(int ch)
{
    return g_atracChannels[ch].state;
}
