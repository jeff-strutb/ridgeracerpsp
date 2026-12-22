/* rr_audio.h: the sound the game makes.
 *
 * Three layers, all mixed on the host's audio callback at 44100 Hz, stereo float:
 *
 *   voices     32 sample voices with pitch, four volumes, an envelope and a shared reverb: what
 *              sound/SasVoice.c, SasVoiceTable.c and the disc stream drive;
 *   tracks     long lossless sound (music, speech, movie sound) read and decoded ahead by a worker;
 *   channels   four plain stereo outputs that play a track: the jingles and the movies.
 *
 * Time runs in grains of AUD_GRAIN samples. Whatever the game sets takes effect at the start of
 * the next grain; envelopes step once per sample. Any function may be called from any thread
 * unless it says otherwise; none of them waits for sound to play.
 */
#ifndef RR_AUDIO_H
#define RR_AUDIO_H

#include "rr/rr_types.h"

enum {
    AUD_RATE     = 44100,
    AUD_GRAIN    = 256,             /* samples between two looks at the game's settings */
    AUD_VOICES   = 32,
    AUD_CHANNELS = 4,
    AUD_PITCH_ONE = 0x1000,         /* a voice's pitch: one sample per output sample */
    AUD_PITCH_MAX = 0x4000,
    AUD_VOL_ONE  = 0x1000,          /* a voice's and the reverb's volumes: 0 .. this */
    AUD_CHAN_VOL_ONE = 0x8000,      /* a channel's volumes: 0 .. this */
    AUD_ENV_MAX  = 0x40000000       /* full envelope height */
};

/* Starts the mixer and the output device. Returns 1; also with no output device, when aud_pump
   keeps the voices' time instead. Calling it again does nothing. */
int  aud_init(void);
void aud_shutdown(void);
/* Call once per game step (1/60 s). It does something only when there is no output device: then it
   mixes a sixtieth of a second and throws it away, so that sounds still end. */
void aud_pump(void);
/* Holds everything, sound and time (the window is hidden, the program is in the background). */
void aud_suspend(int on);
/* The player's own volume over the whole mix, 0 .. 1; no part of the game's mixing. */
void aud_set_output_volume(float v);

/* ============================================================================================
   Voices
   ============================================================================================ */

/* What the voice plays from the next key on: 16-bit mono samples, which must stay where they are
   while it plays. loop_start -1: once, then the voice ends; else after sample loop_end - 1 it
   goes on at loop_start for ever. loop_end 0 means frames. */
void aud_voice_pcm(int ch, const int16_t *pcm, uint32_t frames, int32_t loop_start, uint32_t loop_end);
/* White noise in place of a sample; freq 0 .. 63 as the synthesiser counts it. */
void aud_voice_noise(int ch, int freq);

void aud_voice_pitch(int ch, int pitch);                    /* AUD_PITCH_ONE = 1.0 */
void aud_voice_volume(int ch, int l, int r, int send_l, int send_r);    /* -AUD_VOL_ONE .. AUD_VOL_ONE */

/* The envelope in the packed form of the sound banks (the tone's two "adsr" words). */
void aud_voice_adsr_simple(int ch, int adsr1, int adsr2);
/* The same in full: rates are height per sample (a DIRECT "rate" is the height itself). */
enum {
    AUD_CURVE_LINEAR_INC, AUD_CURVE_LINEAR_DEC, AUD_CURVE_LINEAR_BENT,
    AUD_CURVE_EXP_DEC, AUD_CURVE_EXP_INC, AUD_CURVE_DIRECT
};
enum { AUD_ENV_ATTACK = 1, AUD_ENV_DECAY = 2, AUD_ENV_SUSTAIN = 4, AUD_ENV_RELEASE = 8 };
void aud_voice_adsr(int ch, int which, int attack, int decay, int sustain, int release);
void aud_voice_adsr_mode(int ch, int which, int attack, int decay, int sustain, int release);
void aud_voice_sustain_level(int ch, int level);            /* 0 .. AUD_ENV_MAX */

void aud_voice_key_on(int ch);          /* starts the sample and the envelope from their beginning */
void aud_voice_key_off(int ch);         /* the envelope goes to its release */
void aud_voice_stop(int ch);            /* silent and ended at the next grain */
void aud_voice_pause(uint32_t mask, int on);    /* bit ch: voice ch keeps its place and is silent */

/* Bit ch set: voice ch is not sounding (never started, ran out, or released to nothing). A voice
   keyed on counts as sounding from the grain that starts it. */
uint32_t aud_end_flags(void);
int      aud_voice_envelope(int ch);    /* envelope height, 0 .. AUD_ENV_MAX */

/* The end flags of every grain mixed since the last call, oldest first: fills flags with up to max
   of them and returns how many. This is how the game follows its voices grain by grain, as its own
   output thread did, without running on the audio thread:
       while ((n = aud_grains(f, 64)) > 0) for (i = 0; i < n; i++) StepSasVoiceStates(f[i]);
   Call it from the game thread only. At most the last 1024 grains (6 s) are kept. */
int aud_grains(uint32_t *flags, int max);
/* Samples mixed since aud_init, whole grains (the game's g_samplesPlayed). */
uint64_t aud_samples_played(void);

/* ---- the reverb ---- */
enum {
    AUD_REV_OFF = -1, AUD_REV_ROOM, AUD_REV_STUDIO_A, AUD_REV_STUDIO_B, AUD_REV_STUDIO_C,
    AUD_REV_HALL, AUD_REV_SPACE, AUD_REV_ECHO, AUD_REV_DELAY, AUD_REV_PIPE, AUD_REV_COUNT
};
void aud_reverb_type(int type);                     /* clears what still rings when it changes */
void aud_reverb_param(int delay, int feedback);     /* 0 .. 127: ECHO and DELAY only */
void aud_reverb_volume(int l, int r);               /* 0 .. AUD_VOL_ONE: how much is heard */
void aud_reverb_on(int dry, int wet);               /* whether the voices, the reverb are heard */

/* ============================================================================================
   Tracks
   ============================================================================================ */

/* A track as the converter stores it: this header, then `blocks + 1` offsets (uint64_t, from the
   start of the FLAC data) to every FLAC frame and the end, then the FLAC data, a complete .flac
   file. A blob holds exactly that; so does a file of kind RR_KIND_STREAM, whose root it is.
   Positions and lengths count samples of one channel. */
typedef struct AudTrackHead {
    char     magic[4];              /* "RRT1" */
    uint32_t head_size;             /* sizeof(AudTrackHead) */
    char     name[40];
    uint32_t rate;                  /* 44100 for everything on the disc */
    uint32_t channels;              /* 1 or 2 */
    uint32_t frames;                /* samples stored */
    uint32_t length;                /* the original's length: frames without the passage below */
    int32_t  loop_point;            /* the original's loop point, -1: plays once */
    /* Where playing goes back, in stored samples. The disc's music is ADPCM, whose decoder carries
       its state over the jump, so the first samples after a jump differ from those after the
       intro: that passage is stored once more behind `length`, and the loop closes after it. */
    int32_t  loop_start;            /* loop_point + the passage, or -1 */
    uint32_t loop_end;              /* length + the passage */
    int32_t  volume;                /* thousandths; these five are the disc header's own */
    int32_t  bus_a, bus_b, send, pan;
    uint32_t block;                 /* samples in every FLAC frame but the last */
    uint32_t blocks;
    uint32_t max_bytes;             /* the longest FLAC frame */
    uint32_t pad;
    uint64_t flac_size;
    uint8_t  md5[16];               /* of the samples, as in the FLAC STREAMINFO */
} AudTrackHead;

typedef struct AudTrack AudTrack;

/* The music by its number in the pack (0 .. 29) as "bgm/00" .. "bgm/29"; movie sound as
   "movie/opening/sound0" (a movie's first sound) and so on; NULL when there is none. The same track may be open many times. */
AudTrack *aud_track_open(const char *name);
AudTrack *aud_track_open_bgm(int number);
/* A converted RR_KIND_STREAM file, e.g. rr_pack_get("RallyX_BGM", "BGM1"). The data must outlive it. */
AudTrack *aud_track_open_data(const void *data);
int       aud_bgm_count(void);
/* Closing a track silences the voices and channels that play it. */
void aud_track_close(AudTrack *t);
const AudTrackHead *aud_track_head(const AudTrack *t);

/* Makes the track ready to play from `start` (a sample of the original, so below length), with
   `loops` jumps back at the end (-1: for ever; ignored without a loop point unless whole is set,
   when it repeats from its beginning). Whoever plays the track now is silenced. The first second
   is decoded before it returns, so it can be heard at the next grain. */
void aud_track_cue(AudTrack *t, uint32_t start, int loops, int whole);

/* Voice ch plays one side of a cued track (0 left, 1 right) from the next key on, in place of a
   sample: the music on voices 29 and 30. Two voices with the same pitch, started by the same
   call of aud_voices_key_on, stay together to the sample. */
void aud_voice_track(int ch, AudTrack *t, int side);
void aud_voices_key_on(uint32_t mask);

/* Where the listener is: samples of the original from its beginning (0 .. length), after a jump
   back counted from the loop point again. */
uint32_t aud_track_position(const AudTrack *t);
int      aud_track_loops(const AudTrack *t);        /* jumps back so far */
uint64_t aud_track_played(const AudTrack *t);       /* samples heard since the cue, jumps or not */
int      aud_track_finished(const AudTrack *t);     /* it was played to its end */

/* ============================================================================================
   Channels
   ============================================================================================ */

/* The game uses channel 0 for its jingles (StartStreamChannel) and channel 1 for movies. A channel
   plays the track where it was cued; volume starts at AUD_CHAN_VOL_ONE. */
void aud_chan_play(int chan, AudTrack *t);
void aud_chan_stop(int chan);
void aud_chan_pause(int chan, int on);
void aud_chan_volume(int chan, int l, int r);               /* 0 .. AUD_CHAN_VOL_ONE */
/* Moves both volumes to target (0 .. 1 of what aud_chan_volume set) over ms, then stops the
   channel when stop is set. */
void aud_chan_fade(int chan, float target, int ms, int stop);
int  aud_chan_playing(int chan);                            /* 1 until the track's end or a stop */

#endif
