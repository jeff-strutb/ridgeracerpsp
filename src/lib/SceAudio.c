/* @cflags: -frename-registers */
/* The SDK's sceAudio and sceSas wrapper library (retail 0x119130 to 0x11b4ec), linked between
   the GU library and newlib. Every function here is built with register renaming (-frename-registers):
   the %hi parts of addresses and of the 0x8044xxxx / 0x8042xxxx error constants sit in registers of
   their own instead of sharing the destination's. */

extern int D_28a94c;
extern char D_28a954[];
extern char D_28a9c4[];
extern char *D_28bca0;
extern char *D_28bca4;
extern int D_28bc94[3];
extern int D_28bcc0;
extern char D_28bd00[];
extern int D_28bca8[4];
int sceAudioChangeChannelConfig(int ch, int cfg);
int sceAudioGetChannelRestLen(int ch);
int sceAudioChReserve(int ch, int samples, int format);
int sceAudioChRelease(int ch);
int sceAudioOutputBlocking(int ch, int vol, void *buf);
int sceKernelCreateThread(const char *name, int (*entry)(int, void *), int prio, int stack, int attr, void *opt);
int sceKernelDeleteThread(int thid);
int sceKernelStartThread(int thid, int len, void *arg);
int sceKernelExitThread(int status);
int sceKernelWaitThreadEnd(int thid, void *timeout);
int sceKernelDelayThread(unsigned int us);
extern int D_28a950;
extern char D_28a9d4[];
int f_11a0c4(void *rec);
int f_119fe8(int argc, void *argp);
int sceAudioChangeChannelVolume(int ch, unsigned int l, unsigned int r);
int sceAudioOutputPanned(int ch, unsigned int l, unsigned int r, void *buf);
int sceAudioOutputPannedBlocking(int ch, unsigned int l, unsigned int r, void *buf);
int sceAudioSetChannelDataLen(int ch, unsigned int len);
int __sceSasSetKeyOn(void *core, int voice);
int __sceSasSetKeyOff(void *core, int voice);
int __sceSasGetEnvelopeHeight(void *core, int voice);
int __sceSasRevType(void *core, int type);
int __sceSasGetEndFlag(void *core);
int __sceSasSetNoise(void *core, int voice, int v);
int __sceSasSetSL(void *core, int voice, int v);
int __sceSasSetSimpleADSR(void *core, int voice, int a, int b);
int __sceSasRevVON(void *core, int a, int b);
int __sceSasRevEVOL(void *core, int a, int b);
int __sceSasRevParam(void *core, int a, int b);
int __sceSasCore(void *core, int out);
int __sceSasSetVolume(void *core, int voice, int l, int r, int el, int er);
int __sceSasSetPitch(void *core, int voice, int pitch);
int __sceSasSetVoice(void *core, int voice, int a, int b, int c);
int __sceSasSetADSR(void *core, int voice, int flags, int a, int d, int s, int r);
int __sceSasInit(void *core, int grain, int voices, int mode, int rate);
int __sceSasSetADSRmode(void *core, int voice, int flags, int a, int d, int s, int r);

/* One 76 byte record of the table at D_28b7d4 (eight of them). */
struct AudRecA {
    int m0, m4, m8, m12, m16, m20;
    unsigned int m24;
    unsigned int m28;
    int m32, m36, m40, m44, m48, m52, m56, m60, m64, m68, m72;
};
extern struct AudRecA D_28b7d4[8];

/* One 76 byte record of the table at D_28ba34, which follows the first (eight of them). */
struct AudRecB {
    int m0, m4, m8, m12, m16, m20, m24;
    int m28;
    int m32, m36, m40, m44, m48, m52, m56, m60, m64, m68, m72;
};
extern struct AudRecB D_28ba34[8];

/* @implements 0x11954c us f_11954c
   WHAT IT DOES: Reads field +28 of entry i of a table of eight 76 byte records, or the error code 0x80440005 when i is out of range.
   HOW: bounds check then index.
   WAITS: no
   entry: see the signature; exit: see the signature */
unsigned int f_11954c(unsigned int i)
{
    unsigned int v = 0x80440005;
    if (i < 8)
        v = D_28b7d4[i].m28;
    return v;
}

/* @implements 0x119ea0 us f_119ea0
   WHAT IT DOES: Changes the configuration of audio channel ch (0 to 3) through its reserved hardware channel.
   HOW: error code 0x80440010 for a channel number out of range.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_119ea0(unsigned int ch, int cfg)
{
    if (ch < 4)
        return sceAudioChangeChannelConfig(D_28bca8[ch], cfg);
    return 0x80440010;
}

/* @implements 0x119edc us f_119edc
   WHAT IT DOES: Returns how many samples audio channel ch (0 to 3) still has queued.
   HOW: error code 0x80440010 for a channel number out of range.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_119edc(unsigned int ch)
{
    if (ch < 4)
        return sceAudioGetChannelRestLen(D_28bca8[ch]);
    return 0x80440010;
}

/* @implements 0x11aeb0 us f_11aeb0
   WHAT IT DOES: Starts a SAS voice (key on).
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11aeb0(int voice)
{
    if (D_28bcc0)
        return __sceSasSetKeyOn(&D_28bd00, voice);
    return 0x80420100;
}

/* @implements 0x11aeec us f_11aeec
   WHAT IT DOES: Releases a SAS voice (key off).
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11aeec(int voice)
{
    if (D_28bcc0)
        return __sceSasSetKeyOff(&D_28bd00, voice);
    return 0x80420100;
}

/* @implements 0x11b038 us f_11b038
   WHAT IT DOES: Sets the noise parameter of a SAS voice.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b038(int voice, int v)
{
    if (!D_28bcc0)
        return 0x80420100;
    return __sceSasSetNoise(&D_28bd00, voice, v);
}

/* @implements 0x11b1fc us f_11b1fc
   WHAT IT DOES: Returns the SAS end flag mask (which voices have finished), 0 until the SAS core is set up.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b1fc(void)
{
    if (D_28bcc0)
        return __sceSasGetEndFlag(&D_28bd00);
    return 0;
}

/* @implements 0x11b238 us f_11b238
   WHAT IT DOES: Returns the current envelope height of a SAS voice.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b238(int voice)
{
    if (D_28bcc0)
        return __sceSasGetEnvelopeHeight(&D_28bd00, voice);
    return 0x80420100;
}

/* @implements 0x11b30c us f_11b30c
   WHAT IT DOES: Sets the SAS reverb type.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b30c(int type)
{
    if (D_28bcc0)
        return __sceSasRevType(&D_28bd00, type);
    return 0x80420100;
}

/* @implements 0x11b4ec us f_11b4ec
   WHAT IT DOES: Takes the "busy" flag: returns 0 and clears it if it was 1, else the error code 0x80420100.
   HOW: compare with 1, clear on a match.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b4ec(void)
{
    if (D_28bcc0 != 1)
        return 0x80420100;
    D_28bcc0 = 0;
    return 0;
}

int f_117fb4(int a, int b, int c);

/* @implements 0x119cfc us f_119cfc
   WHAT IT DOES: Claims record i of the eight record table at D_28b7d4: sets its flag at +28.
   HOW: returns 0x80440005 for a bad index, else 0 (a record already claimed stays claimed).
   WAITS: no
   entry: i = record index; exit: 0 or the error code */
int f_119cfc(unsigned int i)
{
    int r = 0x80440005;
    if (i < 8) {
        r = 0;
        if (D_28b7d4[i].m28 == 0)
            D_28b7d4[i].m28 = 1;
    }
    return r;
}

/* @implements 0x11b15c us f_11b15c
   WHAT IT DOES: Sets the sustain level of a SAS voice.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: the SDK status */
int f_11b15c(int voice, int v)
{
    if (!D_28bcc0)
        return 0x80420100;
    return __sceSasSetSL(&D_28bd00, voice, v);
}

/* @implements 0x11b1a8 us f_11b1a8
   WHAT IT DOES: Sets the simple ADSR of a SAS voice.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: the SDK status */
inline int f_11b1a8(int voice, int a, int b)
{
    if (!D_28bcc0)
        return 0x80420100;
    return __sceSasSetSimpleADSR(&D_28bd00, voice, a, b);
}

/* @implements 0x11b274 us f_11b274
   WHAT IT DOES: Sets the reverb voice-on mask of the SAS core.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: the SDK status */
int f_11b274(int a, int b)
{
    if (!D_28bcc0)
        return 0x80420100;
    return __sceSasRevVON(&D_28bd00, a, b);
}

/* @implements 0x11b2c0 us f_11b2c0
   WHAT IT DOES: Sets the reverb effect volume of the SAS core.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: the SDK status */
int f_11b2c0(int a, int b)
{
    if (!D_28bcc0)
        return 0x80420100;
    return __sceSasRevEVOL(&D_28bd00, a, b);
}

/* @implements 0x11b348 us f_11b348
   WHAT IT DOES: Sets the reverb parameters of the SAS core.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: the SDK status */
int f_11b348(int a, int b)
{
    if (!D_28bcc0)
        return 0x80420100;
    return __sceSasRevParam(&D_28bd00, a, b);
}

/* @implements 0x11af28 us f_11af28
   WHAT IT DOES: Sets the volumes of a SAS voice.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: the SDK status */
inline int f_11af28(int voice, int l, int r, int el, int er)
{
    if (!D_28bcc0)
        return 0x80420100;
    return __sceSasSetVolume(&D_28bd00, voice, l, r, el, er);
}

/* @implements 0x11afdc us f_11afdc
   WHAT IT DOES: Sets the sample source of a SAS voice.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: the SDK status */
int f_11afdc(int voice, int a, int b, int c)
{
    if (!D_28bcc0)
        return 0x80420100;
    return __sceSasSetVoice(&D_28bd00, voice, a, b, c);
}

/* @implements 0x11b084 us f_11b084
   WHAT IT DOES: Sets the ADSR of a SAS voice.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: the SDK status */
int f_11b084(int voice, int flags, int a, int d, int s, int r)
{
    if (!D_28bcc0)
        return 0x80420100;
    return __sceSasSetADSR(&D_28bd00, voice, flags, a, d, s, r);
}

/* @implements 0x11b0f0 us f_11b0f0
   WHAT IT DOES: Sets the ADSR curve modes of a SAS voice.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: the SDK status */
int f_11b0f0(int voice, int flags, int a, int d, int s, int r)
{
    if (!D_28bcc0)
        return 0x80420100;
    return __sceSasSetADSRmode(&D_28bd00, voice, flags, a, d, s, r);
}

/* @implements 0x11af8c us f_11af8c
   WHAT IT DOES: Sets the pitch of a SAS voice.
   HOW: error code 0x80420100 until the SAS core is set up, 0x80420012 for a zero pitch.
   WAITS: no
   entry: see the signature; exit: the SDK status */
inline int f_11af8c(int voice, int pitch)
{
    if (!D_28bcc0)
        return 0x80420100;
    if (!pitch)
        return 0x80420012;
    return __sceSasSetPitch(&D_28bd00, voice, pitch);
}

/* @implements 0x11b394 us f_11b394
   WHAT IT DOES: Mixes one grain of SAS output into the buffer out.
   HOW: error code 0x80420100 until the SAS core is set up, 0x80420005 for a null or unaligned
   (not a multiple of 64) buffer.
   WAITS: no
   entry: see the signature; exit: the SDK status */
int f_11b394(unsigned int out)
{
    if (!D_28bcc0)
        return 0x80420100;
    if (!out)
        return 0x80420005;
    if (out & 0x3f)
        return 0x80420005;
    return __sceSasCore(&D_28bd00, out);
}

extern const signed char D_1b3e40[10];

/* @draft 0x11a27c us f_11a27c
   NOTE: 76 of 81 words differ but the code is the same instruction for instruction (316 against 324 bytes: ours loses the delay slot fill); only the saved registers are permuted: retail flags s0, -16 s1, h1 s2, h2 s3; ours -16 s0, h1 s1, h2 s2, flags s3. Allocation order not worked out.
   WHAT IT DOES: Decodes one 16 byte ADPCM (VAG style) block into 28 16 bit samples. Byte 0 holds the shift (low nibble) and the filter number (high nibble), byte 1 the block flag, bytes 2 to 15 two 4 bit residues each (low nibble first).
   HOW: each sample is (residue scaled by the shift + last * c0 + last2 * c1) >> 6 clamped to 16 bits, with the two coefficients taken from the five entry table D_1b3e40 (c0 at the filter number, c1 five bytes on). A block flagged 7 (end) is not decoded.
   WAITS: no
   entry: out = 28 samples, blk = the block, h1 = the previous sample, h2 = the one before it (both updated); exit: the block flag */
int f_11a27c(short *out, const unsigned char *blk, int *h1, int *h2)
{
    int pred = blk[0] >> 4;
    int shift = blk[0] & 0xf;
    int flags = blk[1];
    int s2 = *h2;
    int s1 = *h1;
    int c0 = D_1b3e40[pred];
    int c1 = D_1b3e40[pred + 5];
    int i;
    int lo, hi;
    if (flags == 7)
        return 7;
    for (i = 0; i < 14; i++) {
        int b = (signed char)blk[2 + i];
        int t;
        hi = (b & -16) << (14 - shift);
        t = s2 * c1;
        s2 = (b << 28) >> (shift + 10);
        lo = (s2 + s1 * c0 + t) >> 6;
        if (lo > 32767)
            lo = 32767;
        if (lo < -32768)
            lo = -32768;
        t = lo * c0 + s1 * c1;
        hi = (hi + t) >> 6;
        if (hi > 32767)
            hi = 32767;
        if (hi < -32768)
            hi = -32768;
        out[2 * i] = lo;
        out[2 * i + 1] = hi;
        s2 = lo;
        s1 = hi;
    }
    *h1 = hi;
    *h2 = lo;
    return flags;
}

/* @implements 0x11b3ec us f_11b3ec
   WHAT IT DOES: sceSasInit: sets up the SAS core (grain 256, 32 voices, 44100 Hz) and gives every voice its default pitch, envelope and volume; marks the core ready.
   HOW: returns the error code 0x80420101 when already set up. The per-voice setters are the wrappers above, inlined with their ready-flag test (still clear during the loop).
   WAITS: no
   entry: none; exit: 0 or the error code */
int f_11b3ec(void)
{
    int r;
    int i;
    if (D_28bcc0)
        return 0x80420101;
    r = __sceSasInit(&D_28bd00, 256, 32, 0, 0xac44);
    if (r)
        return r;
    for (i = 0; i < 32; i++) {
        f_11af8c(i, 4096);
        f_11b1a8(i, 15, 24512);
        f_11af28(i, 0, 0, 0, 0);
    }
    D_28bcc0 = 1;
    return 0;
}

/* @implements 0x119e38 us f_119e38
   WHAT IT DOES: Sets the volumes of audio channel ch (0 to 3).
   HOW: error code 0x80440010 for a bad channel, 0x8044000a for a volume above 0x8000.
   WAITS: no
   entry: see the signature; exit: the SDK status */
int f_119e38(unsigned int ch, unsigned int l, unsigned int r)
{
    if (ch >= 4)
        return 0x80440010;
    if (l > 0x8000)
        return 0x8044000a;
    if (r > 0x8000)
        return 0x8044000a;
    return sceAudioChangeChannelVolume(D_28bca8[ch], l, r);
}

/* @implements 0x119f18 us f_119f18
   WHAT IT DOES: Plays a buffer on audio channel ch (0 to 3) at the given volumes, without blocking.
   HOW: error codes as f_119e38.
   WAITS: no
   entry: see the signature; exit: the SDK status */
int f_119f18(unsigned int ch, unsigned int l, unsigned int r, void *buf)
{
    if (ch >= 4)
        return 0x80440010;
    if (l > 0x8000)
        return 0x8044000a;
    if (r > 0x8000)
        return 0x8044000a;
    return sceAudioOutputPanned(D_28bca8[ch], l, r, buf);
}

/* @implements 0x119f80 us f_119f80
   WHAT IT DOES: As f_119f18, but waits until the buffer has been taken.
   HOW: error codes as f_119e38.
   WAITS: yes, in the SDK call
   entry: see the signature; exit: the SDK status */
int f_119f80(unsigned int ch, unsigned int l, unsigned int r, void *buf)
{
    if (ch >= 4)
        return 0x80440010;
    if (l > 0x8000)
        return 0x8044000a;
    if (r > 0x8000)
        return 0x8044000a;
    return sceAudioOutputPannedBlocking(D_28bca8[ch], l, r, buf);
}

/* @implements 0x119dc8 us f_119dc8
   WHAT IT DOES: Sets the sample count of audio channel ch (0 to 3).
   HOW: error code 0x80440010 for a bad channel, 0x80440011 for a count outside 64..0x10000 or not a multiple of 64.
   WAITS: no
   entry: see the signature; exit: the SDK status */
int f_119dc8(unsigned int ch, unsigned int len)
{
    if (ch >= 4)
        return 0x80440010;
    if (len - 64 > 0xff80)
        return 0x80440011;
    if (len & 0x3f)
        return 0x80440011;
    return sceAudioSetChannelDataLen(D_28bca8[ch], len);
}

/* @implements 0x119c9c us f_119c9c
   WHAT IT DOES: Marks record i (0 to 7) of the first table as ending, if it is in use, and clears its flag in the second table.
   HOW: error code 0x80440005 for a bad index; sets bits 18 and 20 of m24.
   WAITS: no
   entry: see the signature; exit: 0 or the error code */
int f_119c9c(unsigned int i)
{
    if (i >= 8)
        return 0x80440005;
    if (D_28b7d4[i].m28) {
        D_28b7d4[i].m24 |= 0x140000;
        D_28ba34[i].m28 = 0;
    }
    return 0;
}

/* @implements 0x119bb0 us f_119bb0
   WHAT IT DOES: Sets the low byte of the mode word of record i (0 to 7) to 1 or 2.
   HOW: error code 0x80440005 for a bad index, 0x80440008 for any other value.
   WAITS: no
   entry: see the signature; exit: 0 or the error code */
int f_119bb0(unsigned int i, unsigned int v)
{
    if (i >= 8)
        return 0x80440005;
    if (v - 1 >= 2)
        return 0x80440008;
    D_28b7d4[i].m24 = (D_28b7d4[i].m24 & ~0xff) | v;
    return 0;
}

/* @implements 0x119b50 us f_119b50
   WHAT IT DOES: Reads the two values at +8 and +12 of record i (0 to 7) through the pointers a and b.
   HOW: error code 0x80440005 for a bad index, 0x8044000a for a null pointer.
   WAITS: no
   entry: see the signature; exit: 0 or the error code */
int f_119b50(unsigned int i, int *a, int *b)
{
    if (i >= 8)
        return 0x80440005;
    if (!a)
        return 0x8044000a;
    if (!b)
        return 0x8044000a;
    *a = D_28b7d4[i].m8;
    *b = D_28b7d4[i].m12;
    return 0;
}

/* @implements 0x119af4 us f_119af4
   WHAT IT DOES: Sets the two values at +8 and +12 of record i (0 to 7), each at most 0x1000.
   HOW: error code 0x80440005 for a bad index, 0x8044000a for a value above 0x1000.
   WAITS: no
   entry: see the signature; exit: 0 or the error code */
int f_119af4(unsigned int i, unsigned int a, unsigned int b)
{
    if (i >= 8)
        return 0x80440005;
    if (a > 0x1000)
        return 0x8044000a;
    if (b > 0x1000)
        return 0x8044000a;
    D_28b7d4[i].m8 = a;
    D_28b7d4[i].m12 = b;
    return 0;
}

/* @implements 0x119c10 us f_119c10
   WHAT IT DOES: Resets record i (0 to 7): one in use gets bits 17 and 20 set in m24 and its second-table entry cleared; the others just have their counters cleared.
   HOW: error code 0x80440005 for a bad index; inline, so f_119d40 carries a copy.
   WAITS: no
   entry: see the signature; exit: 0 or the error code */
inline int f_119c10(unsigned int i)
{
    if (i >= 8)
        return 0x80440005;
    if (D_28b7d4[i].m28) {
        D_28b7d4[i].m24 |= 0x120000;
        D_28ba34[i].m28 = 0;
        D_28ba34[i].m32 = 0;
        D_28ba34[i].m48 = 0;
        D_28ba34[i].m52 = 0;
        D_28ba34[i].m40 = 0;
        D_28ba34[i].m44 = 0;
    } else {
        D_28b7d4[i].m32 = 0;
        D_28b7d4[i].m48 = 0;
        D_28b7d4[i].m52 = 0;
        D_28b7d4[i].m40 = 0;
        D_28b7d4[i].m44 = 0;
    }
    return 0;
}

/* @implements 0x119d40 us f_119d40
   WHAT IT DOES: Resets all eight records.
   HOW: loop over 0 to 7 calling f_119c10.
   WAITS: no
   entry: none; exit: none */
void f_119d40(void)
{
    int i;
    for (i = 0; i < 8; i++)
        f_119c10(i);
}

/* @implements 0x119a54 us f_119a54
   WHAT IT DOES: Sets the two values at +8 and +12 of record i (0 to 7) from levels 0 to 127, scaled to 0 to 4096.
   HOW: (level << 12) / 127; error code 0x80440005 for a bad index, 0x8044000a for a level of 128 or more.
   WAITS: no
   entry: see the signature; exit: 0 or the error code */
int f_119a54(unsigned int i, unsigned int a, unsigned int b)
{
    if (i >= 8)
        return 0x80440005;
    if (a >= 128)
        return 0x8044000a;
    if (b >= 128)
        return 0x8044000a;
    D_28b7d4[i].m8 = ((int)a << 12) / 127;
    D_28b7d4[i].m12 = ((int)b << 12) / 127;
    return 0;
}

/* @draft 0x119130 us f_119130
   NOTE: 356 against 360 bytes: retail keeps the error code in v1 and the flag in a0, ours the reverse (global allocation ranks the two pseudos the other way round); the two loops follow.
   WHAT IT DOES: Sets up the audio library once: clears the two record tables and reserves four hardware channels.
   HOW: error code 0x80440001 if already set up or if a reservation fails (the ones already made are released first).
   WAITS: no
   entry: none; exit: 0 or the error code */
int f_119130(void)
{
    int i;
    char *p;
    int r;
    if (D_28a94c)
        return 0x80440001;
    D_28bca4 = D_28a954;
    D_28bca0 = D_28a9c4;
    p = (char *)D_28b7d4;
    for (i = 0; i < 608; i++)
        *p++ = 0;
    p = (char *)D_28ba34;
    for (i = 0; i < 608; i++)
        *p++ = 0;
    r = sceAudioChReserve(-1, 448, 0);
    D_28bc94[1] = r;
    if (r < 0)
        return 0x80440001;
    r = sceAudioChReserve(-1, 256, 0);
    D_28bca8[0] = r;
    if (r < 0) {
        sceAudioChRelease(D_28bc94[1]);
        return 0x80440001;
    }
    r = sceAudioChReserve(-1, 256, 0);
    D_28bca8[1] = r;
    if (r < 0) {
        sceAudioChRelease(D_28bc94[1]);
        sceAudioChRelease(D_28bca8[0]);
        return 0x80440001;
    }
    r = sceAudioChReserve(-1, 256, 0);
    D_28bca8[2] = r;
    if (r < 0) {
        sceAudioChRelease(D_28bc94[1]);
        sceAudioChRelease(D_28bca8[0]);
        sceAudioChRelease(D_28bca8[1]);
        return 0x80440001;
    }
    D_28a94c = 1;
    return 0;
}

/* @draft 0x119298 us f_119298
   NOTE: 368 bytes against 344. Retail lays the non-streaming arm out in line and shares one epilogue with the
   error exits; ours lays the streaming arm in line and copies the epilogue (bbro). Source order of the arms does not
   change ours. Retail also keeps the error code in v1 and the index test in t0, ours the reverse (global
   allocation ranks the two pseudos the other way round; same in f_119130). Cause not named.
   WHAT IT DOES: Sets up record i (0 to 7) to play a buffer: start, length, mode flags; clears its counters.
   HOW: error codes 0x80440005 bad index, 0x80440007 length over 0x180000 (or not positive), 0x80440009 record in use,
   0x80440006 null buffer; with flag 0x400 (streaming) buffer and length must be 0 and are not stored.
   WAITS: no
   entry: see the signature; exit: 0 or the error code */
int f_119298(unsigned int i, void *buf, int len, int flags)
{
    if (i >= 8)
        return 0x80440005;
    if ((unsigned int)len > 0x180000)
        return 0x80440007;
    if (f_11954c(i))
        return 0x80440009;
    if (!(flags & 0x400)) {
        if (!buf)
            return 0x80440006;
        if (len <= 0)
            return 0x80440007;
        D_28b7d4[i].m0 = (int)buf;
        D_28b7d4[i].m4 = len;
        D_28b7d4[i].m24 = flags;
        D_28b7d4[i].m12 = 4096;
        D_28b7d4[i].m60 = 112;
        D_28b7d4[i].m64 = 0;
    } else {
        if (buf)
            return 0x80440006;
        if (len)
            return 0x80440007;
        D_28b7d4[i].m24 = flags;
        D_28b7d4[i].m12 = 4096;
        D_28b7d4[i].m60 = 112;
        D_28b7d4[i].m64 = 0;
        D_28b7d4[i].m0 = 0;
        D_28b7d4[i].m4 = 0;
    }
    D_28b7d4[i].m32 = 0;
    D_28b7d4[i].m28 = 0;
    D_28b7d4[i].m8 = 4096;
    D_28b7d4[i].m48 = 0;
    D_28b7d4[i].m52 = 0;
    D_28b7d4[i].m40 = 0;
    D_28b7d4[i].m44 = 0;
    D_28b7d4[i].m36 = 0;
    D_28b7d4[i].m16 = 0;
    D_28b7d4[i].m20 = 0;
    return 0;
}

/* @implements 0x1193f0 us f_1193f0
   WHAT IT DOES: Reads the two values at +8 and +12 of record i (0 to 7), scaled down by 32, through the pointers a and b.
   HOW: v <= 0 gives 0, v < 128 gives v / 32, else (v - 1) / 32; error codes 0x80440005 bad index, 0x8044000a null pointer.
   WAITS: no
   entry: see the signature; exit: 0 or the error code */
int f_1193f0(unsigned int i, int *a, int *b)
{
    int v;
    if (i >= 8)
        return 0x80440005;
    if (!a)
        return 0x8044000a;
    if (!b)
        return 0x8044000a;
    v = D_28b7d4[i].m8;
    if (v <= 0)
        *a = 0;
    else if (v >= 128)
        *a = (v - 1) / 32;
    else
        *a = v / 32;
    v = D_28b7d4[i].m12;
    if (v <= 0)
        *b = 0;
    else if (v >= 128)
        *b = (v - 1) / 32;
    else
        *b = v / 32;
    return 0;
}

/* @implements 0x1194e0 us f_1194e0
   WHAT IT DOES: Returns through out how much of record i (0 to 7) is still to be played.
   HOW: 0 if the record is not in use or streams (flag 0x400), else m4 - m32; error codes 0x80440005 bad index, 0x8044000c null pointer.
   WAITS: no
   entry: see the signature; exit: 0 or the error code */
int f_1194e0(unsigned int i, int *out)
{
    if (i >= 8)
        return 0x80440005;
    if (!out)
        return 0x8044000c;
    if (D_28b7d4[i].m28 && !(D_28b7d4[i].m24 & 0x400))
        *out = D_28b7d4[i].m4 - D_28b7d4[i].m32;
    else
        *out = 0;
    return 0;
}

/* @draft 0x1199d0 us f_1199d0
   NOTE: 2 words: the order of the three stores at the end (bca4, a94c, bca0 in retail); source orders tried give other rotations; the sched1 weights that decide it are not worked out.
   WHAT IT DOES: Shuts the audio library down: releases the four reserved channels and forgets the tables.
   HOW: error code 0x80440002 unless it was set up (D_28a94c is 1).
   WAITS: no
   entry: none; exit: 0 or the error code */
int f_1199d0(void)
{
    if (D_28a94c != 1)
        return 0x80440002;
    sceAudioChRelease(D_28bc94[1]);
    sceAudioChRelease(D_28bca8[0]);
    sceAudioChRelease(D_28bca8[1]);
    sceAudioChRelease(D_28bca8[2]);
    D_28bca0 = 0;
    D_28a94c = 0;
    D_28bca4 = 0;
    return 0;
}

/* @implements 0x119580 us f_119580
   WHAT IT DOES: Starts record i (0 to 7) with the two levels (0 to 127, scaled to 0 to 4096).
   HOW: error codes 0x80440005 bad index, 0x8044000a bad level, 0x80440006 nothing to play (no buffer and not streaming).
   A record already started has the new levels and a restart request (bits 16 and 20 of m24) put on the second table.
   WAITS: no
   entry: see the signature; exit: 0 or the error code */
int f_119580(unsigned int i, unsigned int a, unsigned int b)
{
    if (i >= 8)
        return 0x80440005;
    if (a >= 128)
        return 0x8044000a;
    if (b >= 128)
        return 0x8044000a;
    if (!D_28b7d4[i].m0 && !(D_28b7d4[i].m24 & 0x400))
        return 0x80440006;
    if (D_28b7d4[i].m28) {
        D_28ba34[i].m28 = 1;
        D_28ba34[i].m32 = 0;
        D_28ba34[i].m48 = 0;
        D_28ba34[i].m52 = 0;
        D_28b7d4[i].m24 |= 0x110000;
        D_28ba34[i].m8 = ((int)a << 12) / 127;
        D_28ba34[i].m12 = ((int)b << 12) / 127;
        D_28ba34[i].m40 = 0;
        D_28ba34[i].m44 = 0;
    } else {
        D_28b7d4[i].m28 = 1;
        D_28b7d4[i].m32 = 0;
        D_28b7d4[i].m48 = 0;
        D_28b7d4[i].m52 = 0;
        D_28b7d4[i].m40 = 0;
        D_28b7d4[i].m8 = ((int)a << 12) / 127;
        D_28b7d4[i].m12 = ((int)b << 12) / 127;
        D_28b7d4[i].m44 = 0;
    }
    return 0;
}

/* @draft 0x1197e4 us f_1197e4
   NOTE: 228 against 236 bytes: retail lays the success arm (DelayThread, state 3) out of line and the error return in line, ours the reverse; s1 and s2 swapped. Cause not named.
   WHAT IT DOES: Starts the audio mixing thread "SceWaveMain" at priority prio (8 to 119).
   HOW: error codes 0x80440003 unless the library is set up (D_28a94c is 1) or the thread cannot be made or started,
   0x80440012 for a priority out of range; on success D_28a94c becomes 3.
   WAITS: 10 ms after the start
   entry: prio; exit: 0 or the error code */
int f_1197e4(int prio)
{
    int r;
    if (D_28a94c != 1)
        return 0x80440003;
    if ((unsigned int)(prio - 8) >= 112)
        return 0x80440012;
    D_28a950 = 0;
    D_28bc94[0] = sceKernelCreateThread("SceWaveMain", f_119fe8, prio, 4096, 0, 0);
    if (D_28bc94[0] < 0)
        return 0x80440003;
    D_28bc94[2] = prio;
    if (sceKernelStartThread(D_28bc94[0], 12, D_28bc94) == 0) {
        sceKernelDelayThread(10000);
        D_28a94c = 3;
        return 0;
    }
    return 0x80440003;
}

/* @draft 0x1198d0 us f_1198d0
   NOTE: 5 words: retail puts the base of D_28a950 in s1 and the constant 1 in s2, ours the reverse (pseudo ranking).
   WHAT IT DOES: Stops the audio mixing thread: resets all eight records, tells the thread to end, waits for it and deletes it.
   HOW: error code 0x80440004 unless it is running (D_28a94c is 3); afterwards D_28a94c is 1.
   WAITS: yes, until the thread has ended
   entry: none; exit: 0 or the error code */
int f_1198d0(void)
{
    int i;
    if (D_28a94c != 3)
        return 0x80440004;
    for (i = 0; i < 8; i++)
        f_119c10(i);
    D_28a950 = 1;
    sceKernelWaitThreadEnd(D_28bc94[0], 0);
    sceKernelDeleteThread(D_28bc94[0]);
    D_28a950 = 0;
    D_28a94c = 1;
    return 0;
}

/* @implements 0x119fe8 us f_119fe8
   WHAT IT DOES: Body of the audio mixing thread: mixes 16 voices into one of two buffers and plays it, until told to stop.
   HOW: argp[1] is the output channel; the buffer index alternates between 0 and 1; at the end the channel is silenced.
   WAITS: yes, in the blocking output call
   entry: argc, argp (the D_28bc94 block); exit: 0 */
int f_119fe8(int argc, void *argp)
{
    int *a = (int *)argp;
    int idx = 0;
    while (!D_28a950) {
        int off = idx * 1792;
        char *buf = D_28a9d4 + off;
        int k;
        for (k = 15; k >= 0; k--) {
            f_11a0c4(buf);
            buf += 112;
        }
        sceAudioOutputBlocking(a[1], 0x8000, D_28a9d4 + off);
        idx = (idx + 1) % 2;
    }
    sceAudioOutputBlocking(a[1], 0, 0);
    sceKernelExitThread(0);
    return 0;
}

/* @draft 0x1196ec us f_1196ec
   NOTE: 7 words: the store order in the in-use arm (retail: 8, 28, 12, 44, 24, 32, 48, 52, 40); sched1 weights not worked out.
   WHAT IT DOES: Starts record i (0 to 7) with the two raw levels a and b (each at most 0x1000).
   HOW: as f_119580 without the scaling; error codes 0x80440005 bad index, 0x8044000a bad level, 0x80440006 nothing to play.
   WAITS: no
   entry: see the signature; exit: 0 or the error code */
int f_1196ec(unsigned int i, unsigned int a, unsigned int b)
{
    if (i >= 8)
        return 0x80440005;
    if (a > 0x1000)
        return 0x8044000a;
    if (b > 0x1000)
        return 0x8044000a;
    if (!D_28b7d4[i].m0 && !(D_28b7d4[i].m24 & 0x400))
        return 0x80440006;
    if (D_28b7d4[i].m28) {
        D_28ba34[i].m28 = 1;
        D_28ba34[i].m12 = b;
        D_28ba34[i].m44 = 0;
        D_28b7d4[i].m24 |= 0x110000;
        D_28ba34[i].m32 = 0;
        D_28ba34[i].m48 = 0;
        D_28ba34[i].m52 = 0;
        D_28ba34[i].m40 = 0;
        D_28ba34[i].m8 = a;
    } else {
        D_28b7d4[i].m28 = 1;
        D_28b7d4[i].m8 = a;
        D_28b7d4[i].m12 = b;
        D_28b7d4[i].m44 = 0;
        D_28b7d4[i].m32 = 0;
        D_28b7d4[i].m48 = 0;
        D_28b7d4[i].m52 = 0;
        D_28b7d4[i].m40 = 0;
    }
    return 0;
}
