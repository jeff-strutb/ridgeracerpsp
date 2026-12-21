/* The stream channel threads and volume state (retail 0x11198c to 0x11362c): the stream
   library's fade and volume step (g_streamFade), the open and play wrappers, the file open of the
   disc stream (g_discStream) and the per channel 128-byte records (g_atracChannels) that hold each
   channel's reader thread, buffer and state. Errors: 0x80000000 for a channel in the wrong
   state, 0x8000000a for a bad argument. */

#include <string.h>

#define MIN(a, b) ((a) < (b) ? (a) : (b))

struct VolState {
    float level;
    float step;
    int ticks;
};

struct StreamChan {
    int state;
    int count;
    void *buf;
    int *workBuf;
    int atracId;
    int fd;
    int level;
    int stop;
    int lowFrames;
    int filePos;
    int m40;
    int readSize;
    int hold;
    int thread;
    int thread2;
    int loops;
    char name[64];
};

struct StreamFile {
    char m0[16];
    unsigned short state;
    char m18[14];
    int cursor;
    char m36[8];
    signed char channels;
    char m45[3];
    int blockSize;
    int length;
    int rate;
    int loopPoint;
    unsigned short busA;
    unsigned short busB;
    int send;
    int volUnits;
    unsigned short pan;
    char m78[2];
    int m80;
    int readPos;
    int dataPos;
    int readHalf;
    int playPos;
    int phase;
    int fd;
    int startOffset;
    int hold;
    int readState;
    int totalSize;
    int consumed;
    int loopPhase;
    int resumePos;
    int ringStarted;
    int discOut;
    char m144[8];
    int partialRead;
    char m156[20];
    float volume;
    char m180[4];
    char *voiceBufL;
    char *voiceBufR;
    char *readBuf;
};

struct SasSlot {
    unsigned char state;
    char m1[3];
    int age;
    char m8;
    unsigned char group;
    unsigned char curve;
    unsigned char busA;
    unsigned char busB;
    unsigned char send;
    char m14;
    unsigned char m15;
    char m16[8];
    int volBase;
    short rate;
    char m30[6];
    float vol;
    short pan;
    short pitch;
    float gain;
    char m48[4];
    float setVol;
    short setPan;
    short setPitch;
    short left;
    short right;
    short sendLeft;
    short sendRight;
    short levelNow;
    short panNow;
    short sasPitch;
};

struct StreamQuery {
    char m0[20];
    short volume;
    char m22[26];
};

extern struct VolState g_streamFade;
extern struct StreamChan g_atracChannels[];
extern struct StreamFile g_discStream;
extern int g_umdReady;

int CurveLevel(int t, int level);
int StreamCursorToTime(int ch, int a1);
int nuSoundStreamFadeOut(int ch, int ms);
int ReadDiscStream(int ch);
int CopyToStreamRing(int a0, int a1, int a2);
int sceIoLseekAsync(int fd, long long offset, int whence);
int nuSoundStreamStart(int stream, const char *name, int id);
int nuSoundStreamFadeStart(int stream, const char *name, int id, int fade);
int nuSoundGetParam(int stream, void *info);
int nuSoundStreamStop(int stream);
int nuSoundStreamChangeVolume(int stream, float volume);
struct SasSlot *GetSasVoice(int a, int ch);
void MarkSasVoicePitch(int ch);
int FindGroupSlot(int prio, int *slot, int grp);
void PutGroupVoice(int prio, int slot, int grp, int ch);
int MixBusChain(short id, float *mix);
void PanGains(int pan, int *l, int *r);
void MarkSasVoiceKeyOn(int ch);
int SasSetSimpleADSR(int ch, int a, int b);
int SasSetVolume(int ch, int l, int r, int sl, int sr);
int SasSetPitch(int ch, int pitch);
int CopyInterleaved(int nch, int pos, int n, int dst, int blk);
void *memalign(int align, int size);
int AtracPlayThread(int args, void *argp);
int AtracReadThread(int args, void *argp);
int sceKernelCreateThread(const char *name, int (*entry)(int, void *), int prio, int stack, int attr, void *opt);
void *memcpy(void *d, const void *s, unsigned int n);
int sceIoGetAsyncStat(int fd, int poll, long long *res);
int sceIoReadAsync(int fd, void *data, int size);
int sceDisplayWaitVblankStart(void);
int sceKernelExitThread(int status);
int iprintf(const char *fmt, ...);
int sceAtracSetDataAndGetID(void *buf, int size);
int sceAtracSetLoopNum(int id, int n);
int sceAtracGetRemainFrame(int id, int *remain);
int sceAtracDecodeData(int id, int *out, int *samples, int *end, int *remain);
int sceAtracGetStreamDataInfo(int id, unsigned char **wptr, unsigned int *avail, unsigned int *rpos);
int sceAtracAddStreamData(int id, unsigned int n);
int sceAtracReleaseAtracID(int id);
int sceIoLseek(int fd, long long offset, int whence);
int sceIoClose(int fd);
int AudioSetDataLength(int channel, int samples);
int AudioOutputPannedBlocking(int channel, int left, int right, void *buf);
int puts(const char *s);
void *memset(void *d, int c, unsigned int n);
int sceKernelStartThread(int thid, unsigned int arglen, void *argp);
int sceKernelWaitThreadEnd(int thid, unsigned int *timeout);
int sceKernelDeleteThread(int thid);
int sceIoOpenAsync(const char *file, int flags, int mode);
void free(void *p);

/* The disc stream's header (read at offset 0, 2048 bytes). */
struct StreamHeader {
    char m0[8];
    int length;
    unsigned char channels;
    char m13[3];
    int blockSize;
    int loopPoint;
    int rate;
    int volUnits;
    unsigned short busA;
    char m34[2];
    unsigned short busB;
    char m38[2];
    int send;
    char m44[4];
    unsigned short pan;
    char m50[1998];
};

/* @implements 0x11198c us FadeStreamTo
   WHAT IT DOES: Starts a stream fade step: reads the stream's length and sets the volume
   state from it. */
int FadeStreamTo(int a0, int n, float vol)
{
    struct StreamQuery q;

    if (a0 != 0)
        return 0x8000000a;
    if (nuSoundGetParam(0, &q) < 0)
        return 0x80000000;
    g_streamFade.ticks = n;
    g_streamFade.level = (float)q.volume / 127.0f;
    g_streamFade.step = (vol - g_streamFade.level) / (float)n;
    return 0;
}

/* @implements 0x111a1c us CancelStreamFade
   WHAT IT DOES: Resets the volume state to zero when the argument is zero. */
int CancelStreamFade(int a0)
{
    if (a0 == 0) {
        g_streamFade.level = 0;
        g_streamFade.step = 0;
        g_streamFade.ticks = 0;
        return 0;
    }
    return 0x8000000a;
}

/* @implements 0x111a48 us StepStreamFade
   WHAT IT DOES: Advances the volume fade by n steps and stops the stream when none remain.
   */
void StepStreamFade(int n)
{
    if (g_streamFade.ticks > 0) {
        g_streamFade.level = g_streamFade.level + g_streamFade.step * (float)n;
        nuSoundStreamChangeVolume(0, g_streamFade.level);
        g_streamFade.ticks = g_streamFade.ticks - n;
        if (g_streamFade.ticks <= 0)
            nuSoundStreamStop(0);
    }
}

/* @implements 0x111acc us nuSoundStreamStartPreLoad
   WHAT IT DOES: Starts stream stream from the named pack with id (passes through to 0x110f58).
   */
int nuSoundStreamStartPreLoad(int stream, const char *name, int id)
{
    return nuSoundStreamStart(stream, name, id);
}

/* @implements 0x111ae8 us nuSoundStreamFadeStartPreLoad
   WHAT IT DOES: Starts stream stream from the named pack with id and a fade (0x1117d0). */
int nuSoundStreamFadeStartPreLoad(int stream, const char *name, int id, int fade)
{
    return nuSoundStreamFadeStart(stream, name, id, fade);
}

/* @implements 0x111b04 us f_111b04
   WHAT IT DOES: Does nothing. */
void f_111b04(void)
{
}

/* @implements 0x111b0c us IsDiscOut
   WHAT IT DOES: Returns the UMD check value g_umdReady. */
int IsDiscOut(void)
{
    return g_umdReady;
}

/* @implements 0x111b18 us OpenStreamFile
   WHAT IT DOES: Opens the disc stream file name and resets its state; returns 0x80000000 if
   it is already open or fails to open. */
int OpenStreamFile(int unused, const char *name, int a2, int a3)
{
    int fd;

    if (g_discStream.phase != 0)
        return 0x80000000;
    fd = sceIoOpenAsync(name, 1, 0);
    g_discStream.fd = fd;
    if (fd < 0)
        return 0x80000000;
    g_discStream.state = 1;
    g_discStream.phase = 1;
    g_discStream.startOffset = a2;
    g_discStream.hold = a3;
    g_discStream.partialRead = -1;
    g_discStream.volume = 1.0f;
    g_discStream.readPos = 0;
    g_discStream.playPos = 0;
    g_discStream.dataPos = 0;
    g_discStream.readHalf = 0;
    g_discStream.readState = 0;
    g_discStream.consumed = 0;
    g_discStream.loopPhase = 0;
    g_discStream.cursor = 0;
    g_discStream.resumePos = 0;
    g_discStream.ringStarted = 0;
    g_discStream.discOut = 0;
    return 0;
}

/* @draft 0x111be0 us StartStreamVoices
   WHAT IT DOES: Sets up the two stream voices ch and ch + 1 (left and right, panned -64 and
   +64 from the stream's pan) from the disc stream's header: rate, format bytes, volume and
   pan, then starts them on their SAS voices with full pitch.
   DRAFT: 16 words differ in two places. (1) Register choice: retail holds the g_discStream.busA
   byte (lreg pseudo 206, insn 63, copied to a0 for MixBusChain) in v1 and base + pan (pseudo
   220, insn 91, stored to m70) in a2; here they are v0 and v1, and sched2 then orders the
   m11/m12/m13/m15/m10 byte stores and the 1.0f load differently. Named cause (cycle
   2026-11-16, lreg dump): local-alloc gives 206 the first free register, v0, because base
   (pseudo 191, v0) dies at the m40 store (insn 57) before 206 is born; 206 cannot load earlier
   since its QImode load depends on the m42/m40 stores (char aliases them). Retail must have
   had v0 busy across 206's life; no source shape found that does that, so no change made.
   (2) +0x18c: retail loads the l halfword (84(sp)) before the sb s5,0(s0) store, here after
   it (sched2 order at the MarkSasVoiceKeyOn call). */
void StartStreamVoices(int ch)
{
    float mix[20];
    int slot = 0;
    int l, r;
    int i;
    int pan = -64;
    float rate;
    int base;

    for (i = 0; i < 2; i++) {
        struct SasSlot *v;

        FindGroupSlot(127, &slot, 0);
        v = GetSasVoice(0, ch);
        rate = (float)g_discStream.volUnits / 1000.0f;
        base = g_discStream.pan;
        v->pitch = 0;
        v->pan = base;
        v->volBase = 0;
        v->busA = g_discStream.busA;
        v->gain = 1.0f;
        v->busB = g_discStream.busB;
        v->m15 = 1;
        v->send = g_discStream.send;
        v->curve = 1;
        v->vol = rate;
        v->panNow = base + pan;
        v->setPan = pan;
        v->setVol = g_discStream.volume;
        v->age = 0;
        v->setPitch = 0;
        v->rate = 4096;
        v->group = 0;
        v->sasPitch = 4096;
        MixBusChain(v->busA, mix);
        v->levelNow = CurveLevel(v->curve, (int)(mix[0] * v->vol * 255.0f)) << 4;
        PanGains(v->panNow, &l, &r);
        v->sendLeft = 0;
        v->sendRight = 0;
        l = l * v->levelNow / 256;
        r = r * v->levelNow / 256;
        v->state = 1;
        v->left = l;
        v->right = r;
        MarkSasVoiceKeyOn(ch);
        PutGroupVoice(127, slot, 0, ch);
        SasSetSimpleADSR(ch, 255, 8134);
        SasSetVolume(ch, l, r, 0, 0);
        SasSetPitch(ch, 4096);
        pan += 128;
        ch++;
    }
}

/* @implements 0x111e04 us StepDiscStream
   WHAT IT DOES: The disc stream's step: in phase 2, once the two positions read by 0x111900
   are within 2000 of each other, starts the 2000 ms fade (0x1112b0) and moves to phase 3;
   before phase 3, a stream that is not playing is rewound to its start and its state reset.
   Then runs the stream's reader step (0x111f98) and returns its result. */
int StepDiscStream(void)
{
    if (g_discStream.loopPhase == 2) {
        int a = StreamCursorToTime(0, g_discStream.length);
        int b = StreamCursorToTime(0, g_discStream.cursor);
        if (a - b < 2000) {
            nuSoundStreamFadeOut(0, 2000);
            g_discStream.loopPhase++;
        }
    }
    if (g_discStream.loopPhase >= 3 && g_discStream.state == 0) {
        sceIoLseekAsync(g_discStream.fd, g_discStream.startOffset, 0);
        g_discStream.phase = 3;
        g_discStream.state = 1;
        g_discStream.partialRead = -1;
        g_discStream.volume = 1.0f;
        g_discStream.hold = 0;
        g_discStream.readPos = 0;
        g_discStream.playPos = 0;
        g_discStream.dataPos = 0;
        g_discStream.readHalf = 0;
        g_discStream.readState = 0;
        g_discStream.consumed = 0;
        g_discStream.loopPhase = 0;
        g_discStream.cursor = 0;
        g_discStream.ringStarted = 0;
        g_discStream.resumePos = 0;
    }
    return ReadDiscStream(0);
}

/* @implements 0x111f18 us HoldStreamVoices
   WHAT IT DOES: Sets the flag word of the two stream voices 29 and 30 (4096 when flag is zero,
   else 1) and updates each. */
void HoldStreamVoices(int unused, int flag)
{
    int i;

    for (i = 0; i < 2; i++) {
        struct SasSlot *v = GetSasVoice(0, i + 29);
        if (flag)
            v->sasPitch = 1;
        else
            v->sasPitch = 4096;
        MarkSasVoicePitch(i + 29);
    }
}

extern struct StreamHeader g_streamHeader;
extern int g_samplesPlayed;

int sceIoPollAsync(int fd, long long *res);
void sceKernelDcacheWritebackAll(void);
int StopSasVoice(int ch);
void FreeGroupVoice(int ch);
void RefillStreamRing(int part);
int SasSetVoice(int ch, int a, int b, int c);
void StartStreamVoices(int ch);

/* @draft 0x111f98 us ReadDiscStream
   WHAT IT DOES: The disc stream's reader step. A stopping stream (state 5) stops voices 29 and
   30 and closes the file once its last async call is done; a stream whose voice 29 has ended is
   closed. From phase 8 on it tracks the play position (g_samplesPlayed samples, 28 per 16-byte block,
   in a 0xc000-byte ring), sets both voices' volume, starts the next 0x20000-byte async read
   (clipped near the end of the data) and polls it. Then the phase switch: open, seek to the
   start offset, read and copy the 2048-byte header, read the first 0x40000 bytes (or seek to a
   resume position), set up and start the voices, and in phase 8 refill the voice ring as the
   position crosses 0x4000 and 0x8000. Returns 0, or 0x80000000 when the header read is short.
   Remaining difference: 7 words, the order of the header field loads after the division
   (retail: +48 third, then +20 +32 +36 +12 +24 +28 +40; here +20 third, then +48 +12 +24 +28
   +32 +36 +40). sched2 ranks these equal-priority loads by dependent count, then by luid;
   the +20 load gets a third dependent here (its register a2 is reused by the m132 load), so it
   is taken before +48. No arrangement found gives +48 that rank; direct global accesses and a
   header pointer local (the latter adds alias dependences in sched2) were both analysed. */
int ReadDiscStream(int ch)
{
    long long res = 0;
    int pos, old, bs, off;
    int size;

    if (g_discStream.state == 0)
        return 0;
    if (g_discStream.state == 5 && g_discStream.phase != 10) {
        StopSasVoice(29);
        StopSasVoice(30);
        FreeGroupVoice(29);
        FreeGroupVoice(30);
        if (g_discStream.loopPhase < 3) {
            if ((g_discStream.phase >= 1 && g_discStream.phase <= 5) || g_discStream.readState > 0) {
                g_discStream.phase = 10;
            } else {
                g_discStream.phase = 0;
                g_discStream.state = 0;
                g_discStream.loopPhase = 0;
                sceIoClose(g_discStream.fd);
                return 0;
            }
        } else {
            g_discStream.phase = 0;
            g_discStream.state = 0;
            return 0;
        }
    }
    if (g_discStream.phase == 10) {
        if (sceIoPollAsync(g_discStream.fd, &res) == 0) {
            g_discStream.phase = 0;
            g_discStream.state = 0;
            g_discStream.loopPhase = 0;
            sceIoClose(g_discStream.fd);
        }
        return 0;
    }
    if (g_discStream.readState == -1 && GetSasVoice(0, 29)->state == 0) {
        g_discStream.state = 0;
        g_discStream.phase = 0;
        sceIoClose(g_discStream.fd);
        return 0;
    }
    old = 0;
    pos = 0;
    bs = g_discStream.blockSize;
    if (g_discStream.phase >= 8) {
        if (g_discStream.state != 4) {
            old = g_discStream.playPos;
            pos = g_discStream.playPos = g_samplesPlayed / 28 * 16 % 0xc000;
            g_discStream.cursor += (pos - old + 0xc000) % 0xc000;
        }
        GetSasVoice(0, 29)->setVol = g_discStream.volume;
        GetSasVoice(0, 30)->setVol = g_discStream.volume;
        if (g_discStream.consumed >= 0x20000 / g_discStream.channels && g_discStream.readState == 0) {
            g_discStream.consumed = 0;
            off = 0;
            if (g_discStream.readHalf)
                off = 0x20000;
            if (g_discStream.length - g_discStream.dataPos >= 0x10000 && g_discStream.length - g_discStream.dataPos < 0x20000
                && g_discStream.partialRead == -1) {
                g_discStream.partialRead = g_discStream.totalSize - g_discStream.dataPos * g_discStream.channels / (bs * 2) * bs * 2 - 0x20000;
                if ((unsigned int)g_discStream.partialRead > 0x20000)
                    g_discStream.partialRead = 0x20000;
                sceIoReadAsync(g_discStream.fd, g_discStream.readBuf + off, g_discStream.partialRead);
                g_discStream.readState = 2;
            } else {
                sceIoReadAsync(g_discStream.fd, g_discStream.readBuf + off, 0x20000);
                g_discStream.readState = 1;
                g_discStream.readHalf ^= 1;
            }
        }
        if (g_discStream.readState == 1) {
            if (sceIoPollAsync(g_discStream.fd, &res) == 0) {
                sceKernelDcacheWritebackAll();
                g_discStream.readState = 0;
            }
        } else if (g_discStream.readState == 2) {
            if (sceIoPollAsync(g_discStream.fd, &res) == 0) {
                int seek = (g_discStream.loopPoint + 27) / 28 * 16 / bs * bs * g_discStream.channels;
                sceKernelDcacheWritebackAll();
                if (g_discStream.loopPoint == -1) {
                    g_discStream.readState = -1;
                } else {
                    sceIoLseekAsync(g_discStream.fd, g_discStream.startOffset + seek + 2048, 0);
                    g_discStream.readState = 3;
                }
            }
        } else if (g_discStream.readState == 3) {
            if (sceIoPollAsync(g_discStream.fd, &res) == 0) {
                int o = 0;
                if (g_discStream.readHalf)
                    o = 0x20000;
                if (g_discStream.partialRead == 0x20000) {
                    g_discStream.readState = 0;
                } else {
                    sceIoReadAsync(g_discStream.fd, g_discStream.readBuf + o + g_discStream.partialRead,
                                   0x20000 - g_discStream.partialRead);
                    g_discStream.readState = 1;
                }
                g_discStream.readHalf ^= 1;
            }
        }
    }
    switch (g_discStream.phase) {
    case 1:
        if (sceIoPollAsync(g_discStream.fd, &res) != 0)
            return 0;
        if (g_discStream.startOffset > 0) {
            sceIoLseekAsync(g_discStream.fd, g_discStream.startOffset, 0);
            g_discStream.phase = 3;
        } else {
            sceIoReadAsync(g_discStream.fd, &g_streamHeader, 2048);
            g_discStream.phase = 2;
        }
        break;
    case 2:
        if (sceIoPollAsync(g_discStream.fd, &res) != 0)
            return 0;
        if (res < 2048)
            return 0x80000000;
        sceKernelDcacheWritebackAll();
        size = g_streamHeader.length;
        g_discStream.channels = g_streamHeader.channels;
        g_discStream.blockSize = g_streamHeader.blockSize;
        g_discStream.length = size;
        g_discStream.loopPoint = g_streamHeader.loopPoint;
        g_discStream.rate = g_streamHeader.rate;
        g_discStream.volUnits = g_streamHeader.volUnits;
        g_discStream.busA = g_streamHeader.busA;
        g_discStream.busB = g_streamHeader.busB;
        g_discStream.send = g_streamHeader.send;
        g_discStream.pan = g_streamHeader.pan;
        g_discStream.totalSize = (size + 2047) / g_discStream.blockSize * g_discStream.blockSize * 2;
        if (g_discStream.resumePos == 0 || size < g_discStream.resumePos + 0x40000) {
            g_discStream.resumePos = 0;
            if (size < 0x40000)
                sceIoReadAsync(g_discStream.fd, g_discStream.readBuf, size);
            else
                sceIoReadAsync(g_discStream.fd, g_discStream.readBuf, 0x40000);
            g_discStream.phase = 5;
        } else {
            sceIoLseekAsync(g_discStream.fd, g_discStream.resumePos * 2, 1);
            g_discStream.phase = 4;
            g_discStream.cursor = g_discStream.dataPos = g_discStream.resumePos;
        }
        break;
    case 3:
        if (sceIoPollAsync(g_discStream.fd, &res) == 0) {
            sceIoReadAsync(g_discStream.fd, &g_streamHeader, 2048);
            g_discStream.phase = 2;
        }
        break;
    case 4:
        if (sceIoPollAsync(g_discStream.fd, &res) != 0)
            return 0;
        sceIoReadAsync(g_discStream.fd, g_discStream.readBuf, 0x40000);
        g_discStream.phase = 5;
        break;
    case 5:
        if (sceIoPollAsync(g_discStream.fd, &res) != 0)
            return 0;
        sceKernelDcacheWritebackAll();
        if (g_discStream.state == 4 || g_discStream.hold == 1) {
            g_discStream.phase = 6;
        } else {
            g_discStream.state = 2;
            g_discStream.phase = 7;
        }
        /* fall through */
    case 6:
        if (g_discStream.state != 3)
            break;
        g_discStream.phase = 7;
        /* fall through */
    case 7:
        StartStreamVoices(29);
        if (g_discStream.length < 0xc000) {
            int r = CopyInterleaved(g_discStream.channels, 0, g_discStream.length, 0, g_discStream.blockSize);
            g_discStream.consumed = r;
            g_discStream.dataPos += r;
            g_discStream.readPos = r;
            SasSetVoice(29, (int)g_discStream.voiceBufL, g_discStream.length, 1);
            SasSetVoice(30, (int)g_discStream.voiceBufR, g_discStream.length, 1);
            g_discStream.voiceBufL[g_discStream.length / 16 * 16 - 15] = 3;
            g_discStream.voiceBufR[g_discStream.length / 16 * 16 - 15] = 3;
        } else {
            int r = CopyInterleaved(g_discStream.channels, 0, 0xc000, 0, g_discStream.blockSize);
            g_discStream.consumed = r;
            g_discStream.dataPos += r;
            g_discStream.readPos = r;
            SasSetVoice(29, (int)g_discStream.voiceBufL, 0xc000, 1);
            SasSetVoice(30, (int)g_discStream.voiceBufR, 0xc000, 1);
            g_discStream.voiceBufL[0xbff1] = 3;
            g_discStream.voiceBufR[0xbff1] = 3;
        }
        g_samplesPlayed = 0;
        g_discStream.state = 3;
        g_discStream.phase = 8;
        break;
    case 8:
        if (pos < old) {
            RefillStreamRing(1);
            g_discStream.consumed += 0x4000;
        } else if ((pos >= 0x4000) & (old < 0x4000)) {
            if (g_discStream.ringStarted == 0) {
                g_discStream.ringStarted = 1;
                return 0;
            }
            RefillStreamRing(2);
            g_discStream.consumed += 0x4000;
            g_discStream.voiceBufL[0xbff1] = 3;
            g_discStream.voiceBufR[0xbff1] = 3;
        } else if ((pos >= 0x8000) & (old < 0x8000)) {
            RefillStreamRing(0);
            g_discStream.consumed += 0x4000;
        }
        break;
    }
    return 0;
}

/* @draft 0x1128c8 us RefillStreamRing
   WHAT IT DOES: Moves the next 16 KB of the read buffer k into the voice ring (0x112aa8).
   When the file's data runs out first, copies what is left and either marks the end of both
   voice buffers (no loop point) or restarts the ring at the loop point (the block holding
   of the loop point, rounded to 2048-byte lines) and steps the loop count.
   Remaining difference: register choice only. Retail gives the loop-point position p s0 and
   builds pos % 2048 in it; here p gets s1 and the remainder a temporary (global allocation
   order of p and dst). */
void RefillStreamRing(int k)
{
    int pos = (g_discStream.loopPoint + 27) / 28 * 16;
    int r;

    if (g_discStream.length < g_discStream.dataPos + 0x4000) {
        if (g_discStream.loopPoint == -1) {
            r = CopyToStreamRing(g_discStream.readPos, g_discStream.length - g_discStream.dataPos, k << 14);
            g_discStream.dataPos = 0;
            g_discStream.voiceBufL[r - 15] = 7;
            g_discStream.voiceBufR[r - 15] = 7;
        } else {
            int dst = k << 14;
            int p;

            r = CopyToStreamRing(g_discStream.readPos, g_discStream.length - g_discStream.dataPos, dst);
            p = pos % 2048 + (g_discStream.readPos + r) / 2048 * 2048 + 2048;
            g_discStream.cursor = pos;
            g_discStream.dataPos = pos;
            dst += r;
            CopyToStreamRing(p % 0x20000, 0x4000 - r, dst);
            g_discStream.readPos = (p - r + 0x4000) % 0x20000;
            g_discStream.dataPos = g_discStream.dataPos - r + 0x4000;
            g_discStream.partialRead = -1;
            g_discStream.loopPhase++;
        }
    } else {
        r = CopyToStreamRing(g_discStream.readPos, 0x4000, k << 14);
        g_discStream.readPos = (g_discStream.readPos + r) % 0x20000;
        g_discStream.dataPos += 0x4000;
    }
}

/* @draft 0x112aa8 us CopyToStreamRing
   WHAT IT DOES: Writes n bytes into the disc stream buffer at its position, wrapping at 0x20000
   and advancing the position. */
int CopyToStreamRing(int from, int n, int dst)
{
    struct StreamFile *f = &g_discStream;
    int size = 0x20000;
    int end = f->readPos + n;
    int over = end - size;
    int first = n - over;
    int done = 0;

    if (end > size) {
        CopyInterleaved(f->channels, from, first, dst, f->blockSize);
        CopyInterleaved(f->channels, 0, over, dst + first, f->blockSize);
        f->readPos = over;
    } else {
        done = CopyInterleaved(f->channels, from, n, dst, f->blockSize);
    }
    return done;
}

/* @implements 0x112b70 us CopyInterleaved
   WHAT IT DOES: Copies n bytes of interleaved stream data starting at byte pos of the read
   buffer into the voice buffers at dst, one block of blk bytes per channel at a time (the
   second channel's block follows the first's when nch is 2); returns the bytes copied. */
int CopyInterleaved(int nch, int pos, int n, int dst, int blk)
{
    int done = 0;

    while (n > 0) {
        int k = MIN(n, blk);
        int q = pos / blk;
        int off = pos - q * blk;
        int base = q * blk * nch;

        if (blk < off + k)
            k = blk - off;
        memcpy(g_discStream.voiceBufL + dst + done, g_discStream.readBuf + base + off, k);
        n -= k;
        pos += k;
        if (nch == 2)
            memcpy(g_discStream.voiceBufR + dst + done, g_discStream.readBuf + blk + base + off, k);
        done += k;
    }
    return done;
}

/* @draft 0x112c98 us AtracPlayThread
   WHAT IT DOES: The ATRAC3 play thread for the channel passed in argp: registers the channel's
   data with the ATRAC decoder (printing the error code and returning -1 on failure), sets its
   loop count, opens audio channel ch + 1 and waits for the read thread when asked to. Then it
   decodes frame after frame into the work buffer, refilling the stream with an async read once
   fewer than lowFrames frames remain, outputs every whole 2048-sample block (silent on the first
   pass of a fade in), and keeps the stream fed, until the stream ends or is stopped. Pads the
   last block with silence, releases the decoder, closes the file and exits.
   Remaining difference: one instruction. Where the two start paths join, retail builds the
   channel's address in a0, stores state 3 through it and copies it to the loop's pointer
   (move s1,a0); here the address goes straight into s1, which shifts every later word by
   one. The rest of the function lines up word for word. */
int AtracPlayThread(int args, void *argp)
{
    int remain;
    int samples;
    int end;
    unsigned char *wptr;
    unsigned int wsize;
    unsigned int rpos;
    long long res;
    int ch = *(int *)argp;
    int written = 0;
    int reading = 0;
    int pos = 0;
    struct StreamChan *p = &g_atracChannels[ch];
    struct StreamChan *c;
    int r;

    end = 0;
    p->atracId = r = sceAtracSetDataAndGetID(p->buf, p->filePos);
    if (r != 0) {
        iprintf("error in sceAtracSetData (error code 0x%X)\n", r);
        return -1;
    }
    sceAtracSetLoopNum(0, p->loops);
    AudioSetDataLength(ch + 1, 2048);
    sceAtracGetRemainFrame(p->atracId, &remain);
    p->lowFrames = remain / 2;
    p->state = 2;
    if (p->hold == 1) {
        while (p->hold != 2)
            sceDisplayWaitVblankStart();
    }
    g_atracChannels[ch].state = 3;
    c = &g_atracChannels[ch];
    do {
        sceAtracDecodeData(c->atracId, c->workBuf + pos, &samples, &end, &remain);
        if (reading == 0 && remain != -1 && remain < c->lowFrames) {
            sceAtracGetStreamDataInfo(c->atracId, &wptr, &wsize, &rpos);
            if (c->readSize < wsize)
                wsize = c->readSize;
            if (c->filePos != rpos) {
                sceIoLseek(c->fd, rpos, 0);
                c->filePos = rpos;
            }
            sceIoReadAsync(c->fd, wptr, wsize);
            reading = 1;
        }
        pos += samples;
        if (pos - written >= 2048) {
            int n = (pos - written) & ~63;

            AudioSetDataLength(ch + 1, n);
            if (g_atracChannels[ch].stop == 1) {
                AudioOutputPannedBlocking(ch + 1, 0, 0, g_atracChannels[ch].workBuf + written);
                g_atracChannels[ch].stop = 2;
            } else {
                AudioOutputPannedBlocking(ch + 1, g_atracChannels[ch].level, g_atracChannels[ch].level, g_atracChannels[ch].workBuf + written);
            }
            written += n;
        }
        if (pos >= 6144) {
            pos -= written;
            memcpy(c->workBuf, c->workBuf + written, pos * 4);
            written = 0;
        }
        if ((remain == 0) & (reading > 0)) {
            sceIoGetAsyncStat(c->fd, 0, &res);
            puts("nuSoundAtrac3:file read is too slow !");
        } else {
            if (sceIoGetAsyncStat(c->fd, 1, &res) == 0)
                reading = -1;
            if (reading >= 0)
                continue;
        }
        sceAtracAddStreamData(c->atracId, (unsigned int)res);
        reading = 0;
        c->filePos += (int)res;
    } while (g_atracChannels[ch].stop != 2 && end == 0);
    g_atracChannels[ch].state = 5;
    g_atracChannels[ch].stop = 0;
    if (g_atracChannels[ch].level > 0 && pos - written > 0) {
        int pad = written - pos + 2048;

        memset(g_atracChannels[ch].workBuf + pos, 0, pad * 4);
        AudioOutputPannedBlocking(ch + 1, 0, 0, g_atracChannels[ch].workBuf + written);
    }
    sceAtracReleaseAtracID(g_atracChannels[ch].atracId);
    if (g_atracChannels[ch].fd != 0)
        sceIoClose(g_atracChannels[ch].fd);
    g_atracChannels[ch].state = 0;
    sceKernelExitThread(0);
    return 0;
}

/* @implements 0x113050 us AtracReadThread
   WHAT IT DOES: The ATRAC3 read thread for the channel passed in argp: block size 1024 for a
   host0: file, else the channel's buffer size; opens the channel's file (printing its name and
   returning -1 when that fails), waits for the open, reads the file into the channel's buffer,
   waits for the read, notes the bytes read, starts the play thread and exits. */
int AtracReadThread(int args, void *argp)
{
    long long res;
    int ch = *(int *)argp;

    if (memcmp(g_atracChannels[ch].name, "host0", 5) == 0)
        g_atracChannels[ch].readSize = 1024;
    else
        g_atracChannels[ch].readSize = g_atracChannels[ch].count;
    g_atracChannels[ch].fd = sceIoOpenAsync(g_atracChannels[ch].name, 1, 0);
    if (g_atracChannels[ch].fd < 0) {
        iprintf("cannot open %s\n", g_atracChannels[ch].name);
        return -1;
    }
    while (sceIoGetAsyncStat(g_atracChannels[ch].fd, 1, &res) != 0)
        sceDisplayWaitVblankStart();
    sceIoReadAsync(g_atracChannels[ch].fd, g_atracChannels[ch].buf, g_atracChannels[ch].count);
    while (sceIoGetAsyncStat(g_atracChannels[ch].fd, 1, &res) != 0)
        sceDisplayWaitVblankStart();
    g_atracChannels[ch].filePos = res;
    sceKernelStartThread(g_atracChannels[ch].thread2, 4, &ch);
    sceKernelExitThread(0);
    return 0;
}

/* @draft 0x1131dc us InitAtracChannels
   WHAT IT DOES: Sets up the two ATRAC3 channels: their buffer sizes n0 and n1, every field
   cleared (full volume, no file), each one's data buffer (n + 2 bytes, none when n is not
   positive) and 32764-byte work buffer, then creates the play thread (0x112c98) and the read
   thread (0x113050).
   Remaining difference: the thread handles' stores reuse the table's high half from the entry
   block in a saved register (s3, 16 more bytes of frame); retail rebuilds it with lui after the
   loops. GCSE's PRE finds the end block's high half redundant with the entry's (reg 225);
   retail's must not reach it. Statement order matches retail. */
int InitAtracChannels(int n0, int n1)
{
    struct StreamChan *c;
    int i;

    g_atracChannels[0].count = n0;
    g_atracChannels[1].count = n1;
    for (i = 0; i < 2; i++) {
        c = &g_atracChannels[i];
        c->state = 0;
        c->buf = 0;
        c->workBuf = 0;
        c->atracId = 0;
        c->fd = 0;
        c->level = CurveLevel(1, 255) << 7;
        c->stop = 0;
        c->lowFrames = 0;
        c->filePos = 0;
        c->m40 = 0;
        c->hold = 0;
        c->thread = 0;
        c->thread2 = 0;
        c->readSize = 0;
        c->loops = -1;
    }
    for (i = 0; i < 2; i++) {
        c = &g_atracChannels[i];
        if (c->count > 0)
            c->buf = memalign(64, c->count + 2);
        else
            c->buf = 0;
        c->workBuf = memalign(64, 32764);
    }
    g_atracChannels[0].thread2 = sceKernelCreateThread("ATRAC3 play thread", AtracPlayThread, 17, 0x10000, 0, 0);
    g_atracChannels[0].thread = sceKernelCreateThread("ATRAC3 read thread", AtracReadThread, 112, 0x10000, 0, 0);
    return 0;
}

/* @draft 0x113328 us EndAtracChannels
   WHAT IT DOES: Frees channel 0's buffer and ends and deletes its two reader threads. */
int EndAtracChannels(void)
{
    if (g_atracChannels[0].count > 0)
        free(g_atracChannels[0].buf);
    sceKernelWaitThreadEnd(g_atracChannels[0].thread, 0);
    sceKernelDeleteThread(g_atracChannels[0].thread);
    sceKernelWaitThreadEnd(g_atracChannels[0].thread2, 0);
    sceKernelDeleteThread(g_atracChannels[0].thread2);
    return 0;
}

/* @implements 0x11338c us StartAtracFile
   WHAT IT DOES: Copies the name into channel ch and starts its reader thread (0x80000000 if
   the channel is busy). */
int StartAtracFile(int ch, const char *name)
{
    int n;

    if (g_atracChannels[ch].state != 0)
        return 0x80000000;
    n = strlen(name);
    memcpy(g_atracChannels[ch].name, name, n);
    g_atracChannels[ch].state = 1;
    g_atracChannels[ch].hold = 0;
    return sceKernelStartThread(g_atracChannels[ch].thread, 4, &ch);
}

/* @implements 0x113424 us StartStreamChannel
   WHAT IT DOES: Starts channel ch's second reader thread with its buffer and count. */
int StartStreamChannel(int ch, void *buf, int n)
{
    struct StreamChan *c = &g_atracChannels[ch];

    if (c->state != 0)
        return 0x80000000;
    c->state = 1;
    c->buf = buf;
    c->filePos = n;
    c->fd = 0;
    c->hold = 0;
    return sceKernelStartThread(c->thread2, 4, &ch);
}

/* @implements 0x113488 us FinishStreamChannel
   WHAT IT DOES: Marks channel ch as done (state 3 gives 0 and asks the play thread to stop), else 0x80000000. */
int FinishStreamChannel(int ch)
{
    struct StreamChan *c = &g_atracChannels[ch];

    if (c->state == 3) {
        c->stop = 1;
        return 0;
    }
    return 0x80000000;
}

/* @implements 0x1134bc us f_1134bc
   WHAT IT DOES: Stores a value below 2 in channel ch's m40, else 0x80000000. */
int f_1134bc(int ch, unsigned int v)
{
    struct StreamChan *c = &g_atracChannels[ch];

    if (v >= 2)
        return 0x80000000;
    c->m40 = v;
    return 0;
}

/* @implements 0x1134e8 us StartAtracFileHeld
   WHAT IT DOES: Copies the name into channel ch and starts its read thread, held before playing
   (0x80000000 if busy). */
int StartAtracFileHeld(int ch, const char *name)
{
    int n;

    if (g_atracChannels[ch].state != 0)
        return 0x80000000;
    n = strlen(name);
    memcpy(g_atracChannels[ch].name, name, n);
    g_atracChannels[ch].state = g_atracChannels[ch].hold = 1;
    return sceKernelStartThread(g_atracChannels[ch].thread, 4, &ch);
}

/* @implements 0x113580 us ReleaseAtracHold
   WHAT IT DOES: Lets a held channel play when its state is 1 or 2, else 0x80000000. */
int ReleaseAtracHold(int ch)
{
    struct StreamChan *c = &g_atracChannels[ch];

    if ((unsigned int)(c->state - 1) < 2) {
        c->hold = 2;
        return 0;
    }
    return 0x80000000;
}

/* @implements 0x1135b8 us SetStreamChannelVolume
   WHAT IT DOES: Converts a float level to a voice level (0x110630) and stores it shifted as the
   channel's level. */
int SetStreamChannelVolume(int ch, float x)
{
    struct StreamChan *c = &g_atracChannels[ch];

    c->level = CurveLevel(1, (short)(int)(x * 255.0f)) << 7;
    return 0;
}

/* @implements 0x113610 us SetAtracLoopCount
   WHAT IT DOES: Sets channel ch's loop count. */
int SetAtracLoopCount(int ch, int v)
{
    g_atracChannels[ch].loops = v;
    return 0;
}

/* @implements 0x11362c us GetAtracState
   WHAT IT DOES: Returns channel ch's state. */
int GetAtracState(int ch)
{
    return g_atracChannels[ch].state;
}
