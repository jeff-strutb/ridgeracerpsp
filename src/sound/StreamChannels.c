/* The stream channels (retail 0x110e2c to 0x111900): the two disc stream channels of the sound
   library, 196 bytes each (g_discStream, the count in g_discStreamCount), with the UMD check callback that
   sets g_umdReady, the channel's three 64-byte buffers, and the per-channel 12-byte slot records
   (g_streamFade) that hold a start time. Errors: 0x8000000a for a bad channel, 0x8000000c for a
   channel in the wrong state, 0x80000000 for a count out of range. */

struct Chan {
    int length;
    int rate;
    unsigned char m8;
    unsigned char m9;
    char m10[2];
    int m12;
    unsigned short state;
    unsigned short m18;
    short volUnits;
    short panBase;
    int m24;
    int m28;
    int cursor;
    int m36;
    char m40[12];
    int dataLength;
    int dataRate;
    int m60;
    char m64[36];
    int phase;
    int fd;
    char m108[24];
    int resumePos;
    char m136[4];
    int discOut;
    int voiceBufSize;
    int readBufSize;
    char m152[20];
    int pan;
    float volume;
    char m180[4];
    void *voiceBufL;
    void *voiceBufR;
    void *readBuf;
};

struct Info {
    int length;
    int rate;
    unsigned char m8;
    unsigned char m9;
    char m10[2];
    int m12;
    short state;
    short m18;
    short volume;
    short pan;
    int m24;
    int m28;
    int cursor;
    int m36;
    int time;
    char m44[4];
};

struct Slot {
    float level;
    float step;
    int ticks;
};

extern struct Chan g_discStream[];
extern int g_discStreamCount;
extern int g_umdReady;
extern struct Slot g_streamFade[];
extern int g_umdCallback;
extern const float kStreamStartVolume;
extern const float kStreamResetVolume;
extern const float kStreamVolumeUnits;
extern const float kStreamFadeInLevel;
extern const float kStreamFadeGoLevel;
extern const float kStreamMsPerSecond;

int sceUmdCheckMedium(void);
int sceKernelCreateCallback(const char *, int (*)(int, int, void *), void *);
int sceUmdRegisterUMDCallBack(int);
void *memalign(unsigned int align, unsigned int size);
void free(void *p);
int OpenStreamFile(int ch, int a1, int a2, int a3);
int StepDiscStream(void);
void HoldStreamVoices(int ch, int a1);
int nuSoundStreamStart(int ch, int a1, int a2);
int nuSoundStreamGo(int ch);
int nuSoundStreamStop(int ch);
int StreamCursorToTime(int ch, int a1);

static __inline__ int badch(int ch)
{
    return (ch >= g_discStreamCount) | (ch < 0);
}

/* @implements 0x110e2c us UmdStateChanged
   WHAT IT DOES: UMD callback: sets g_umdReady to 1 when the disc is not busy (flags 0x30 clear), else 0. */
int UmdStateChanged(int a, int flags, void *p)
{
    if (flags & 0x30)
        g_umdReady = 0;
    else
        g_umdReady = 1;
    return 0;
}

/* @implements 0x110e54 us InitDiscStreams
   WHAT IT DOES: Sets up n (below 2) disc stream channels, checks the UMD and registers the UMD callback. */
int InitDiscStreams(int n)
{
    int i;
    if (n >= 2)
        return 0x80000000;
    g_discStreamCount = n;
    for (i = 0; i < n; i++) {
        g_discStream[i].state = 0;
        g_discStream[i].fd = -1;
        g_discStream[i].volume = kStreamStartVolume;
    }
    if (sceUmdCheckMedium())
        g_discStream[0].discOut = 0;
    else
        g_discStream[0].discOut = 1;
    g_umdCallback = sceKernelCreateCallback("UMD Check", UmdStateChanged, 0);
    sceUmdRegisterUMDCallBack(g_umdCallback);
    return 0;
}

/* @implements 0x110f10 us EndDiscStreams
   WHAT IT DOES: Stops channel 0 slot and frees the three buffers of channel 0. */
int EndDiscStreams(void)
{
    nuSoundStreamStop(-1);
    free(g_discStream[0].readBuf);
    free(g_discStream[0].voiceBufL);
    free(g_discStream[0].voiceBufR);
    return 0;
}

/* @implements 0x110f58 us nuSoundStreamStart
   WHAT IT DOES: Starts stream ch from file name with id: a busy stream is stopped (0x111030),
   reset to full volume and stepped once (0x111e04) first; the slot's fade count is cleared
   and the file is opened (0x111b18), whose result is returned. 0x8000000a for a bad channel. */
int nuSoundStreamStart(int ch, int name, int id)
{
    struct Chan *c;

    if (badch(ch))
        return 0x8000000a;
    c = &g_discStream[ch];
    if (c->state != 0) {
        nuSoundStreamStop(ch);
        c->volume = kStreamResetVolume;
        StepDiscStream();
    }
    g_streamFade[ch].ticks = 0;
    return OpenStreamFile(ch, name, id, 0);
}

/* @implements 0x111030 us nuSoundStreamStop
   WHAT IT DOES: Moves a playing channel (state 1..4) to state 5 (all channels when ch is -1) and clears its slot word. */
int nuSoundStreamStop(int ch)
{
    int i;
    if (ch == -1) {
        for (i = 0; i < g_discStreamCount; i++)
            if (g_discStream[i].state)
                g_discStream[i].state = 5;
    } else {
        if (g_discStream[ch].state)
            g_discStream[ch].state = 5;
    }
    g_streamFade[ch].ticks = 0;
    return 0;
}

/* @implements 0x1110c8 us nuSoundStreamSetPause
   WHAT IT DOES: Advances channel ch's state machine; with a1 zero it moves a state-4 channel on to 3 or 1. */
int nuSoundStreamSetPause(int ch, int a1)
{
    if (a1) {
        if ((unsigned short)(g_discStream[ch].state - 1) < 3) {
            g_discStream[ch].state = 4;
            HoldStreamVoices(ch, a1);
        }
    } else {
        if (g_discStream[ch].state == 4) {
            if (g_discStream[0].phase < 6) {
                g_discStream[ch].state = 1;
            } else {
                g_discStream[ch].state = 3;
                HoldStreamVoices(ch, a1);
            }
        }
    }
    return 0;
}

/* @implements 0x111160 us nuSoundStreamReady
   WHAT IT DOES: Starts channel ch: stops it first if it is busy, clears its slot word, then calls 0x111b18. */
int nuSoundStreamReady(int ch, int a1, int a2)
{
    int r = 0x8000000a;
    if (!badch(ch)) {
        if (g_discStream[ch].state) {
            nuSoundStreamStop(ch);
            StepDiscStream();
        }
        g_streamFade[ch].ticks = 0;
        r = OpenStreamFile(ch, a1, a2, 1);
    }
    return r;
}

/* @draft 0x111228 us nuSoundStreamGo
   WHAT IT DOES: Marks a channel state 2 as 3 (all channels when ch is -1, which sets every channel to 3). 
   Remaining difference: block order only. Retail keeps the state 3 store on the fall-through
   of a bne and puts the all-channels loop last; here the store block (state == 2) is placed
   out of line, as the equality-compare prediction makes it unlikely. */
int nuSoundStreamGo(int ch)
{
    int i;

    if (ch == -1) {
        for (i = 0; i < g_discStreamCount; i++)
            g_discStream[i].state = 3;
        return 0;
    }
    if (g_discStream[ch].state != 2)
        return 0x8000000c;
    g_discStream[ch].state = 3;
    return 0;
}

/* @implements 0x1112a8 us f_1112a8
   WHAT IT DOES: Empty stub that reports success. */
int f_1112a8(void)
{
    return 0;
}

/* @draft 0x1112b0 us nuSoundStreamFadeOut
   WHAT IT DOES: Fades stream ch out over ms: a stream still opening or starting (state 1 or
   2) is stopped at once (state 5); a playing one (state 3 or 4) gets a fade from its volume
   to 0 in its slot. Ch -1 stops every stream not in state 2. 0x8000000c when nothing faded.
   Remaining difference: register choice. The result gets a0 here (so ch is copied to a2)
   where retail gives it v1 and keeps ch in a0. Block order and statements match. */
int nuSoundStreamFadeOut(int ch, int ms)
{
    struct Chan *c;
    int i;
    int r;

    if (ch == -1) {
        for (i = 0; i < g_discStreamCount; i++) {
            if (g_discStream[i].state != 2)
                nuSoundStreamStop(i);
        }
        r = 0;
    } else {
        c = &g_discStream[ch];
        if ((unsigned short)(c->state - 1) < 2) {
            nuSoundStreamStop(ch);
            c->state = 5;
            r = 0x8000000c;
        } else {
            r = 0x8000000c;
            if ((unsigned short)(c->state - 3) < 2) {
                float v = c->volume;

                g_streamFade[ch].ticks = ms;
                g_streamFade[ch].level = v;
                g_streamFade[ch].step = (0.0f - v) / (float)ms;
                r = 0;
            }
        }
    }
    return r;
}

/* @draft 0x1113e4 us nuSoundGetParam
   WHAT IT DOES: Fills info with stream ch's state: the disc stream's length and loop words
   (also kept in the channel), its format bytes, volume (0..127), state, pan, position and
   the played time from 0x111900; returns the channel's sub-state, 0x8000000a for a bad
   channel.
   Remaining difference: retail reads the channel's fields ahead of the stores into info (the
   +16..+39 block through its own base register, t4), as if read into locals or copied by an
   inline on a sub-record; here each store follows its load. */
int nuSoundGetParam(int ch, struct Info *info)
{
    int len, rate, loop, vol;
    unsigned char kind, flag;
    int state, bus, pan, m24, m28, m32, m36;

    if (badch(ch))
        return 0x8000000a;
    len = g_discStream[0].dataLength;
    g_discStream[ch].length = len;
    info->length = len;
    rate = g_discStream[0].dataRate;
    kind = g_discStream[ch].m8;
    flag = g_discStream[ch].m9;
    loop = g_discStream[ch].m12;
    vol = (int)(g_discStream[ch].volume * kStreamVolumeUnits);
    g_discStream[ch].rate = rate;
    info->m9 = flag;
    info->m12 = loop;
    info->rate = rate;
    info->m8 = kind;
    pan = g_discStream[ch].panBase + g_discStream[ch].pan;
    state = g_discStream[ch].state;
    bus = g_discStream[ch].m18;
    m24 = g_discStream[ch].m24;
    m28 = g_discStream[ch].m28;
    m32 = g_discStream[ch].cursor;
    m36 = g_discStream[ch].m36;
    g_discStream[ch].volUnits = vol;
    info->state = state;
    info->m18 = bus;
    info->pan = pan;
    info->m24 = m24;
    info->m28 = m28;
    info->cursor = m32;
    info->m36 = m36;
    info->volume = vol;
    info->time = StreamCursorToTime(ch, len);
    return g_discStream[ch].phase;
}

/* @implements 0x1114f0 us SetStreamBuffers
   WHAT IT DOES: Sets channel ch's flag byte and its two 32-bit limits (0xc000 and 0x40000). */
int SetStreamBuffers(int ch, int a1, int a2, int flag)
{
    int r = 0x8000000a;
    if (!badch(ch)) {
        g_discStream[ch].readBufSize = 0x40000;
        g_discStream[ch].voiceBufSize = 0xc000;
        g_discStream[ch].m9 = flag;
        r = 0;
    }
    return r;
}

/* @implements 0x11154c us f_11154c
   WHAT IT DOES: Empty stub that reports success. */
int f_11154c(void)
{
    return 0;
}

/* @implements 0x111554 us AllocStreamBuffers
   WHAT IT DOES: Allocates channel 0's three 64-byte buffers (sizes from its two size words). */
int AllocStreamBuffers(void)
{
    g_discStream[0].readBuf = memalign(64, g_discStream[0].readBufSize);
    g_discStream[0].voiceBufL = memalign(64, g_discStream[0].voiceBufSize);
    g_discStream[0].voiceBufR = memalign(64, g_discStream[0].voiceBufSize);
    return 0;
}

/* @implements 0x1115ac us nuSoundStreamSetPlayCursor
   WHAT IT DOES: Sets channel ch's cursor and resume position to size / 28 blocks in 4096-byte steps, unless it is playing. */
int nuSoundStreamSetPlayCursor(int ch, unsigned int size)
{
    int v;
    if (badch(ch))
        return 0x8000000a;
    if (g_discStream[ch].state == 2 || g_discStream[ch].state == 3)
        return 0x80000000;
    v = (int)((size / 28) << 4);
    v = v / 4096 * 4096;
    g_discStream[ch].resumePos = v;
    g_discStream[ch].cursor = v;
    return 0;
}

/* @implements 0x111644 us f_111644
   WHAT IT DOES: Stores a halfword into channel ch's m18. */
int f_111644(int ch, int v)
{
    int r = 0x8000000a;
    if (!badch(ch)) {
        g_discStream[ch].m18 = v;
        r = 0;
    }
    return r;
}

/* @implements 0x111690 us f_111690
   WHAT IT DOES: Stores a sign-extended halfword value into channel ch's m12. */
int f_111690(int ch, int v)
{
    int r = 0x8000000a;
    if (!badch(ch)) {
        g_discStream[ch].m12 = (short)v;
        r = 0;
    }
    return r;
}

/* @implements 0x1116e0 us CheckStreamChannel
   WHAT IT DOES: Returns 0x8000000a for a bad channel, else 0. */
int CheckStreamChannel(int ch)
{
    return badch(ch) ? 0x8000000a : 0;
}

/* @implements 0x111718 us SetStreamPan
   WHAT IT DOES: Stores value v (in -128..128) into channel ch's pan; errors otherwise. */
int SetStreamPan(int ch, int v)
{
    int r;
    if (badch(ch)) {
        r = 0x8000000a;
    } else if ((unsigned)(v + 128) >= 257) {
        r = 0x80000000;
    } else {
        g_discStream[ch].pan = v;
        r = 0;
    }
    return r;
}

/* @implements 0x111774 us nuSoundStreamChangeVolume
   WHAT IT DOES: Stores a float (clamped at zero) into channel ch's volume. */
int nuSoundStreamChangeVolume(int ch, float v)
{
    int r = 0x8000000a;
    if (!badch(ch)) {
        if (v < 0.0f)
            v = 0.0f;
        g_discStream[ch].volume = v;
        r = 0;
    }
    return r;
}

/* @implements 0x1117d0 us nuSoundStreamFadeStart
   WHAT IT DOES: Calls 0x110f58, then stores slot ch's record: size a3, a 0 word and 1/(float)a3 as a float. */
int nuSoundStreamFadeStart(int ch, int a1, int a2, int a3)
{
    if (badch(ch))
        return 0x8000000a;
    nuSoundStreamStart(ch, a1, a2);
    g_streamFade[ch].ticks = a3;
    g_streamFade[ch].level = 0;
    g_streamFade[ch].step = kStreamFadeInLevel / (float)a3;
    return 0;
}

/* @implements 0x111868 us nuSoundStreamFadeGo
   WHAT IT DOES: Calls 0x111228 for ch, then stores slot ch's record: a1, a 0 word and D/(float)a1. */
int nuSoundStreamFadeGo(int ch, int a1)
{
    if (badch(ch))
        return 0x8000000a;
    nuSoundStreamGo(ch);
    g_streamFade[ch].ticks = a1;
    g_streamFade[ch].level = 0;
    g_streamFade[ch].step = kStreamFadeGoLevel / (float)a1;
    return 0;
}

/* @implements 0x111900 us StreamCursorToTime
   WHAT IT DOES: Returns a scaled duration for a 1-state channel from the stream's rate; 0 for a short one. */
int StreamCursorToTime(int ch, int a1)
{
    int r = 0x8000000c;

    if (g_discStream[ch].state >= 2 && g_discStream[0].dataRate > 0) {
        r = 0;
        if (a1 >= 17)
            r = (int)((float)(a1 / 16 * 28) / (float)g_discStream[0].dataRate * kStreamMsPerSecond);
    }
    return r;
}
