/* StreamChannels.h: the sound library's streams (src/sound/StreamChannels.c,
   StreamChannelThreads.c, StreamCallback.cpp): the disc stream, which is the music of a race, on
   voices 29 and 30, and the two stream channels, which play the jingles.

   Reading, decoding and buffering are the platform's (rr/rr_audio.h). What stays here is what the
   game sees of a stream: its states, its cursor, its loops, fades and pauses. */
#ifndef RR_SOUND_STREAMCHANNELS_H
#define RR_SOUND_STREAMCHANNELS_H

#include "rr/rr_audio.h"
#include "rr/rr_types.h"
#include "sound/NuSound.h"

enum {
    NUSOUND_BAD_CHANNEL = (int)0x8000000a,
    NUSOUND_WRONG_STATE = (int)0x8000000c
};

/* StreamInfo.state */
enum { STREAM_FREE, STREAM_OPENING, STREAM_READY, STREAM_PLAYING, STREAM_PAUSED, STREAM_STOPPING };

/* What a stream reports about itself. Lengths and cursors are bytes of one channel of the PSP's
   ADPCM, 16 bytes for 28 samples: the game saves and compares them in that unit. */
typedef struct StreamInfo {
    int32_t  length;
    int32_t  rate;
    uint8_t  copied8;
    uint8_t  bufferFlag;
    int32_t  loop;
    uint16_t state;             /* STREAM_... */
    uint16_t bus;
    int16_t  volume;            /* 0 to 127 */
    int16_t  pan;
    int32_t  copied24;
    int32_t  copied28;
    int32_t  cursor;
    int32_t  copied36;
    int32_t  time;              /* the whole length in milliseconds */
    int32_t  unk_2c;
} StreamInfo;
RR_SIZE32(StreamInfo, 0x30);
RR_OFF32(StreamInfo, state, 0x10);
RR_OFF32(StreamInfo, cursor, 0x20);
RR_OFF32(StreamInfo, time, 0x28);

/* The disc stream. Not the original's record: its file handle, read buffers and voice rings are
   gone with the reading, and the tune's header is the track's. */
typedef struct DiscStream {
    StreamInfo info;
    AudTrack *track;            /* the tune, or NULL */
    int32_t length;             /* of its header: see StreamInfo */
    int32_t rate;
    int32_t loopPoint;          /* samples; -1: it plays once */
    int32_t volUnits;           /* thousandths */
    uint16_t busA, busB;
    int32_t send;
    int32_t headerPan;
    int32_t phase;              /* 0 closed, 1 opening, 6 held, 7 about to start, 8 playing */
    int32_t hold;               /* wait in phase 6 until it is told to go */
    int32_t resumePos;          /* where it starts */
    /* The original hands the tune to its voices through a ring of three parts of 0x4000 bytes, and
       takes a loop as made when the part with the tune's end is filled. The cursor, the loop count
       and so the fade before the restart follow from that; these two keep that count. */
    int32_t playPos;            /* in the ring, from g_samplesPlayed */
    int32_t dataPos;            /* the tune's data in the ring so far */
    int32_t ringStarted;
    int32_t heldSamples;        /* g_samplesPlayed when it was paused */
    int32_t loopPhase;          /* loops made; past the second the tune fades and starts again */
    int32_t pan;                /* what SetStreamPan was given; only reported */
    float   volume;
} DiscStream;

/* A stream's volume fade. */
typedef struct StreamFade {
    float   level;
    float   step;               /* per millisecond */
    int32_t ticks;              /* milliseconds left */
} StreamFade;
RR_SIZE32(StreamFade, 0xc);

/* StreamChan.state */
enum { CHAN_FREE, CHAN_OPENING, CHAN_HELD, CHAN_PLAYING, CHAN_ENDING = 5 };

/* A channel for one compressed sound at a time (the jingles). The original's reader threads and
   decoder handles are the platform's track and channel now. */
typedef struct StreamChan {
    int32_t state;              /* CHAN_... */
    AudTrack *track;
    int32_t level;              /* 0 to 0x8000 */
    int32_t flag40;
    int32_t hold;               /* 1: opened, but not to play yet */
    int32_t loops;              /* -1 for ever */
} StreamChan;

extern DiscStream g_discStream[1];
extern int32_t g_discStreamCount;
extern StreamFade g_streamFade[1];
extern StreamChan g_atracChannels[2];
extern int32_t g_streamLoopCounts[1];

/* ---- the disc stream ----
   Tunes go by their number in the music pack (`tune`); `name`, the pack's file name, is kept for
   the calls' sake. Only stream 0 exists. */
int InitDiscStreams(int n);
int EndDiscStreams(void);
int nuSoundStreamStart(int ch, const char *name, int tune);
int nuSoundStreamStop(int ch);                              /* -1: all */
int nuSoundStreamSetPause(int ch, int pause);
int nuSoundStreamReady(int ch, const char *name, int tune); /* opens it and waits for Go */
int nuSoundStreamGo(int ch);
int SetStreamLoopCallback(void (*callback)(int), int unused);
int nuSoundStreamFadeOut(int ch, int ms);
int nuSoundGetParam(int ch, StreamInfo *info);              /* returns its phase */
int SetStreamBuffers(int ch, int a1, int a2, int flag);
int StreamEmptyCall(void);
int nuSoundStreamSetPlayCursor(int ch, uint32_t size);      /* samples from the start */
int SetStreamBus(int ch, int v);
int SetStreamLoop(int ch, int v);
int CheckStreamChannel(int ch);
int SetStreamPan(int ch, int v);
int nuSoundStreamChangeVolume(int ch, float v);
int nuSoundStreamFadeStart(int ch, const char *name, int tune, int ms);
int nuSoundStreamFadeGo(int ch, int ms);
int StreamCursorToTime(int ch, int cursor);                 /* milliseconds */

int FadeStreamTo(int ch, int ms, float vol);
int CancelStreamFade(int ch);
void StepStreamFade(int ms);
int nuSoundStreamStartPreLoad(int ch, const char *name, int tune);
int nuSoundStreamFadeStartPreLoad(int ch, const char *name, int tune, int ms);
int IsDiscOut(void);                                        /* never */
int OpenStreamFile(int ch, const char *name, int tune, int hold);
void StartStreamVoices(int ch);
int StepDiscStream(void);
void HoldStreamVoices(int ch, int flag);
int ReadDiscStream(int ch);

/* ---- the stream channels ---- */
int InitAtracChannels(int n0, int n1);
int EndAtracChannels(void);
/* Once a frame: a channel whose sound has ended becomes free. */
void StepStreamChannels(void);
int StartAtracFile(int ch, const char *name);
/* Plays a converted jingle, a file of the packages RallyX_BGM, SoundCarGet and so on. */
int StartStreamChannel(int ch, const void *stream);
int FinishStreamChannel(int ch);
int SetStreamChannelFlag40(int ch, uint32_t v);
int StartAtracFileHeld(int ch, const char *name);
int ReleaseAtracHold(int ch);
int SetStreamChannelVolume(int ch, float x);
int SetAtracLoopCount(int ch, int v);
int GetAtracState(int ch);

/* ---- the loop callback ---- */
void OnStreamLoop(int ch);
void ResetStreamLoops(void);
int GetLoopCount(int ch);
int ClearLoopCount(int ch);
void ClearAllLoopCounts(void);

#endif
