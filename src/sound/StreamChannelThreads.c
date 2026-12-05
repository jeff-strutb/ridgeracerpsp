/* The stream channel threads and volume state (retail 0x11198c to 0x11362c): the stream
   library's fade and volume step (D_291a48), the open and play wrappers, the file open of the
   disc stream (D_291980) and the per channel 128-byte records (D_291a54) that hold each
   channel's reader thread, buffer and state. Errors: 0x80000000 for a channel in the wrong
   state, 0x8000000a for a bad argument. */

#include <string.h>

#define MIN(a, b) ((a) < (b) ? (a) : (b))

struct VolState {
    float m0;
    float m4;
    int m8;
};

struct StreamChan {
    int state;
    int count;
    void *buf;
    int *m12;
    int m16;
    int m20;
    int m24;
    int m28;
    int m32;
    int m36;
    int m40;
    int m44;
    int m48;
    int thread;
    int thread2;
    int m60;
    char name[64];
};

struct StreamFile {
    char m0[16];
    unsigned short m16;
    char m18[14];
    int m32;
    char m36[8];
    signed char m44;
    char m45[3];
    int m48;
    int m52;
    int m56;
    int m60;
    unsigned short m64;
    unsigned short m66;
    int m68;
    int m72;
    unsigned short m76;
    char m78[2];
    int m80;
    int m84;
    int m88;
    int m92;
    int m96;
    int m100;
    int m104;
    int m108;
    int m112;
    int m116;
    int m120;
    int m124;
    int m128;
    int m132;
    int m136;
    int m140;
    char m144[8];
    int m152;
    char m156[20];
    float m176;
    char m180[4];
    char *m184;
    char *m188;
    char *m192;
};

struct SasSlot {
    unsigned char m0;
    char m1[3];
    int m4;
    char m8;
    unsigned char m9;
    unsigned char m10;
    unsigned char m11;
    unsigned char m12;
    unsigned char m13;
    char m14;
    unsigned char m15;
    char m16[8];
    int m24;
    short m28;
    char m30[6];
    float m36;
    short m40;
    short m42;
    float m44;
    char m48[4];
    float m52;
    short m56;
    short m58;
    short m60;
    short m62;
    short m64;
    short m66;
    short m68;
    short m70;
    short m72;
};

struct StreamQuery {
    char m0[20];
    short m20;
    char m22[26];
};

extern struct VolState D_291a48;
extern struct StreamChan D_291a54[];
extern struct StreamFile D_291980;
extern int D_291a0c;

int f_110630(int t, int level);
int f_111900(int ch, int a1);
int f_1112b0(int ch, int ms);
int f_111f98(int ch);
int f_112aa8(int a0, int a1, int a2);
int sceIoLseekAsync(int fd, long long offset, int whence);
int f_110f58(int stream, const char *name, int id);
int f_1117d0(int stream, const char *name, int id, int fade);
int f_1113e4(int stream, void *info);
int f_111030(int stream);
int f_111774(int stream, float volume);
struct SasSlot *f_10d160(int a, int ch);
void f_10d228(int ch);
int f_110dbc(int prio, int *slot, int grp);
void f_110df0(int prio, int slot, int grp, int ch);
int f_10dfcc(short id, float *mix);
void f_110664(int pan, int *l, int *r);
void f_10d274(int ch);
int f_11b1a8(int ch, int a, int b);
int f_11af28(int ch, int l, int r, int sl, int sr);
int f_11af8c(int ch, int pitch);
int f_112b70(int nch, int pos, int n, int dst, int blk);
void *f_125c4c(int align, int size);
int f_112c98(int args, void *argp);
int f_113050(int args, void *argp);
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
int f_119dc8(int channel, int samples);
int f_119f80(int channel, int left, int right, void *buf);
int ErrorPrint(const char *s);
void *memset(void *d, int c, unsigned int n);
int sceKernelStartThread(int thid, unsigned int arglen, void *argp);
int sceKernelWaitThreadEnd(int thid, unsigned int *timeout);
int sceKernelDeleteThread(int thid);
int sceIoOpenAsync(const char *file, int flags, int mode);
void free(void *p);

/* @implements 0x11198c us f_11198c
   WHAT IT DOES: Starts a stream fade step: reads the stream's length and sets the volume
   state from it. DRAFT: not yet compared. */
int f_11198c(int a0, int n, float vol)
{
    struct StreamQuery q;

    if (a0 != 0)
        return 0x8000000a;
    if (f_1113e4(0, &q) < 0)
        return 0x80000000;
    D_291a48.m8 = n;
    D_291a48.m0 = (float)q.m20 / 127.0f;
    D_291a48.m4 = (vol - D_291a48.m0) / (float)n;
    return 0;
}

/* @implements 0x111a1c us f_111a1c
   WHAT IT DOES: Resets the volume state to zero when the argument is zero. DRAFT. */
int f_111a1c(int a0)
{
    if (a0 == 0) {
        D_291a48.m0 = 0;
        D_291a48.m4 = 0;
        D_291a48.m8 = 0;
        return 0;
    }
    return 0x8000000a;
}

/* @implements 0x111a48 us f_111a48
   WHAT IT DOES: Advances the volume fade by n steps and stops the stream when none remain.
   DRAFT. */
void f_111a48(int n)
{
    if (D_291a48.m8 > 0) {
        D_291a48.m0 = D_291a48.m0 + D_291a48.m4 * (float)n;
        f_111774(0, D_291a48.m0);
        D_291a48.m8 = D_291a48.m8 - n;
        if (D_291a48.m8 <= 0)
            f_111030(0);
    }
}

/* @implements 0x111acc us f_111acc
   WHAT IT DOES: Starts stream stream from the named pack with id (passes through to 0x110f58).
   DRAFT. */
int f_111acc(int stream, const char *name, int id)
{
    return f_110f58(stream, name, id);
}

/* @implements 0x111ae8 us f_111ae8
   WHAT IT DOES: Starts stream stream from the named pack with id and a fade (0x1117d0). DRAFT. */
int f_111ae8(int stream, const char *name, int id, int fade)
{
    return f_1117d0(stream, name, id, fade);
}

/* @implements 0x111b04 us f_111b04
   WHAT IT DOES: Does nothing. DRAFT. */
void f_111b04(void)
{
}

/* @implements 0x111b0c us f_111b0c
   WHAT IT DOES: Returns the UMD check value D_291a0c. DRAFT. */
int f_111b0c(void)
{
    return D_291a0c;
}

/* @implements 0x111b18 us f_111b18
   WHAT IT DOES: Opens the disc stream file name and resets its state; returns 0x80000000 if
   it is already open or fails to open. DRAFT. */
int f_111b18(int unused, const char *name, int a2, int a3)
{
    int fd;

    if (D_291980.m100 != 0)
        return 0x80000000;
    fd = sceIoOpenAsync(name, 1, 0);
    D_291980.m104 = fd;
    if (fd < 0)
        return 0x80000000;
    D_291980.m16 = 1;
    D_291980.m100 = 1;
    D_291980.m108 = a2;
    D_291980.m112 = a3;
    D_291980.m152 = -1;
    D_291980.m176 = 1.0f;
    D_291980.m84 = 0;
    D_291980.m96 = 0;
    D_291980.m88 = 0;
    D_291980.m92 = 0;
    D_291980.m116 = 0;
    D_291980.m124 = 0;
    D_291980.m128 = 0;
    D_291980.m32 = 0;
    D_291980.m132 = 0;
    D_291980.m136 = 0;
    D_291980.m140 = 0;
    return 0;
}

/* @draft 0x111be0 us f_111be0
   WHAT IT DOES: Sets up the two stream voices ch and ch + 1 (left and right, panned -64 and
   +64 from the stream's pan) from the disc stream's header: rate, format bytes, volume and
   pan, then starts them on their SAS voices with full pitch.
   DRAFT: 16 words differ in two places. (1) Register choice: retail holds the D_291980.m64
   byte (lreg pseudo 206, insn 63, copied to a0 for f_10dfcc) in v1 and base + pan (pseudo
   220, insn 91, stored to m70) in a2; here they are v0 and v1, and sched2 then orders the
   m11/m12/m13/m15/m10 byte stores and the 1.0f load differently. Named cause (cycle
   2026-11-16, lreg dump): local-alloc gives 206 the first free register, v0, because base
   (pseudo 191, v0) dies at the m40 store (insn 57) before 206 is born; 206 cannot load earlier
   since its QImode load depends on the m42/m40 stores (char aliases them). Retail must have
   had v0 busy across 206's life; no source shape found that does that, so no change made.
   (2) +0x18c: retail loads the l halfword (84(sp)) before the sb s5,0(s0) store, here after
   it (sched2 order at the f_10d274 call). */
void f_111be0(int ch)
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

        f_110dbc(127, &slot, 0);
        v = f_10d160(0, ch);
        rate = (float)D_291980.m72 / 1000.0f;
        base = D_291980.m76;
        v->m42 = 0;
        v->m40 = base;
        v->m24 = 0;
        v->m11 = D_291980.m64;
        v->m44 = 1.0f;
        v->m12 = D_291980.m66;
        v->m15 = 1;
        v->m13 = D_291980.m68;
        v->m10 = 1;
        v->m36 = rate;
        v->m70 = base + pan;
        v->m56 = pan;
        v->m52 = D_291980.m176;
        v->m4 = 0;
        v->m58 = 0;
        v->m28 = 4096;
        v->m9 = 0;
        v->m72 = 4096;
        f_10dfcc(v->m11, mix);
        v->m68 = f_110630(v->m10, (int)(mix[0] * v->m36 * 255.0f)) << 4;
        f_110664(v->m70, &l, &r);
        v->m64 = 0;
        v->m66 = 0;
        l = l * v->m68 / 256;
        r = r * v->m68 / 256;
        v->m0 = 1;
        v->m60 = l;
        v->m62 = r;
        f_10d274(ch);
        f_110df0(127, slot, 0, ch);
        f_11b1a8(ch, 255, 8134);
        f_11af28(ch, l, r, 0, 0);
        f_11af8c(ch, 4096);
        pan += 128;
        ch++;
    }
}

/* @implements 0x111e04 us f_111e04
   WHAT IT DOES: The disc stream's step: in phase 2, once the two positions read by 0x111900
   are within 2000 of each other, starts the 2000 ms fade (0x1112b0) and moves to phase 3;
   before phase 3, a stream that is not playing is rewound to its start and its state reset.
   Then runs the stream's reader step (0x111f98) and returns its result. */
int f_111e04(void)
{
    if (D_291980.m128 == 2) {
        int a = f_111900(0, D_291980.m52);
        int b = f_111900(0, D_291980.m32);
        if (a - b < 2000) {
            f_1112b0(0, 2000);
            D_291980.m128++;
        }
    }
    if (D_291980.m128 >= 3 && D_291980.m16 == 0) {
        sceIoLseekAsync(D_291980.m104, D_291980.m108, 0);
        D_291980.m100 = 3;
        D_291980.m16 = 1;
        D_291980.m152 = -1;
        D_291980.m176 = 1.0f;
        D_291980.m112 = 0;
        D_291980.m84 = 0;
        D_291980.m96 = 0;
        D_291980.m88 = 0;
        D_291980.m92 = 0;
        D_291980.m116 = 0;
        D_291980.m124 = 0;
        D_291980.m128 = 0;
        D_291980.m32 = 0;
        D_291980.m136 = 0;
        D_291980.m132 = 0;
    }
    return f_111f98(0);
}

/* @implements 0x111f18 us f_111f18
   WHAT IT DOES: Sets the flag word of the two stream voices 29 and 30 (4096 when flag is zero,
   else 1) and updates each. DRAFT. */
void f_111f18(int unused, int flag)
{
    int i;

    for (i = 0; i < 2; i++) {
        struct SasSlot *v = f_10d160(0, i + 29);
        if (flag)
            v->m72 = 1;
        else
            v->m72 = 4096;
        f_10d228(i + 29);
    }
}

/* The disc stream's header (read at offset 0, 2048 bytes). */
struct StreamHeader {
    char m0[8];
    int m8;
    unsigned char m12;
    char m13[3];
    int m16;
    int m20;
    int m24;
    int m28;
    unsigned short m32;
    char m34[2];
    unsigned short m36;
    char m38[2];
    int m40;
    char m44[4];
    unsigned short m48;
    char m50[1998];
};

extern struct StreamHeader D_281ed0;
extern int D_281698;

int sceIoPollAsync(int fd, long long *res);
void sceKernelDcacheWritebackAll(void);
int f_10f608(int ch);
void f_110d24(int ch);
void f_1128c8(int part);
int f_11afdc(int ch, int a, int b, int c);
void f_111be0(int ch);

/* @draft 0x111f98 us f_111f98
   WHAT IT DOES: The disc stream's reader step. A stopping stream (state 5) stops voices 29 and
   30 and closes the file once its last async call is done; a stream whose voice 29 has ended is
   closed. From phase 8 on it tracks the play position (D_281698 samples, 28 per 16-byte block,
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
int f_111f98(int ch)
{
    long long res = 0;
    int pos, old, bs, off;
    int size;

    if (D_291980.m16 == 0)
        return 0;
    if (D_291980.m16 == 5 && D_291980.m100 != 10) {
        f_10f608(29);
        f_10f608(30);
        f_110d24(29);
        f_110d24(30);
        if (D_291980.m128 < 3) {
            if ((D_291980.m100 >= 1 && D_291980.m100 <= 5) || D_291980.m116 > 0) {
                D_291980.m100 = 10;
            } else {
                D_291980.m100 = 0;
                D_291980.m16 = 0;
                D_291980.m128 = 0;
                sceIoClose(D_291980.m104);
                return 0;
            }
        } else {
            D_291980.m100 = 0;
            D_291980.m16 = 0;
            return 0;
        }
    }
    if (D_291980.m100 == 10) {
        if (sceIoPollAsync(D_291980.m104, &res) == 0) {
            D_291980.m100 = 0;
            D_291980.m16 = 0;
            D_291980.m128 = 0;
            sceIoClose(D_291980.m104);
        }
        return 0;
    }
    if (D_291980.m116 == -1 && f_10d160(0, 29)->m0 == 0) {
        D_291980.m16 = 0;
        D_291980.m100 = 0;
        sceIoClose(D_291980.m104);
        return 0;
    }
    old = 0;
    pos = 0;
    bs = D_291980.m48;
    if (D_291980.m100 >= 8) {
        if (D_291980.m16 != 4) {
            old = D_291980.m96;
            pos = D_291980.m96 = D_281698 / 28 * 16 % 0xc000;
            D_291980.m32 += (pos - old + 0xc000) % 0xc000;
        }
        f_10d160(0, 29)->m52 = D_291980.m176;
        f_10d160(0, 30)->m52 = D_291980.m176;
        if (D_291980.m124 >= 0x20000 / D_291980.m44 && D_291980.m116 == 0) {
            D_291980.m124 = 0;
            off = 0;
            if (D_291980.m92)
                off = 0x20000;
            if (D_291980.m52 - D_291980.m88 >= 0x10000 && D_291980.m52 - D_291980.m88 < 0x20000
                && D_291980.m152 == -1) {
                D_291980.m152 = D_291980.m120 - D_291980.m88 * D_291980.m44 / (bs * 2) * bs * 2 - 0x20000;
                if ((unsigned int)D_291980.m152 > 0x20000)
                    D_291980.m152 = 0x20000;
                sceIoReadAsync(D_291980.m104, D_291980.m192 + off, D_291980.m152);
                D_291980.m116 = 2;
            } else {
                sceIoReadAsync(D_291980.m104, D_291980.m192 + off, 0x20000);
                D_291980.m116 = 1;
                D_291980.m92 ^= 1;
            }
        }
        if (D_291980.m116 == 1) {
            if (sceIoPollAsync(D_291980.m104, &res) == 0) {
                sceKernelDcacheWritebackAll();
                D_291980.m116 = 0;
            }
        } else if (D_291980.m116 == 2) {
            if (sceIoPollAsync(D_291980.m104, &res) == 0) {
                int seek = (D_291980.m60 + 27) / 28 * 16 / bs * bs * D_291980.m44;
                sceKernelDcacheWritebackAll();
                if (D_291980.m60 == -1) {
                    D_291980.m116 = -1;
                } else {
                    sceIoLseekAsync(D_291980.m104, D_291980.m108 + seek + 2048, 0);
                    D_291980.m116 = 3;
                }
            }
        } else if (D_291980.m116 == 3) {
            if (sceIoPollAsync(D_291980.m104, &res) == 0) {
                int o = 0;
                if (D_291980.m92)
                    o = 0x20000;
                if (D_291980.m152 == 0x20000) {
                    D_291980.m116 = 0;
                } else {
                    sceIoReadAsync(D_291980.m104, D_291980.m192 + o + D_291980.m152,
                                   0x20000 - D_291980.m152);
                    D_291980.m116 = 1;
                }
                D_291980.m92 ^= 1;
            }
        }
    }
    switch (D_291980.m100) {
    case 1:
        if (sceIoPollAsync(D_291980.m104, &res) != 0)
            return 0;
        if (D_291980.m108 > 0) {
            sceIoLseekAsync(D_291980.m104, D_291980.m108, 0);
            D_291980.m100 = 3;
        } else {
            sceIoReadAsync(D_291980.m104, &D_281ed0, 2048);
            D_291980.m100 = 2;
        }
        break;
    case 2:
        if (sceIoPollAsync(D_291980.m104, &res) != 0)
            return 0;
        if (res < 2048)
            return 0x80000000;
        sceKernelDcacheWritebackAll();
        size = D_281ed0.m8;
        D_291980.m44 = D_281ed0.m12;
        D_291980.m48 = D_281ed0.m16;
        D_291980.m52 = size;
        D_291980.m60 = D_281ed0.m20;
        D_291980.m56 = D_281ed0.m24;
        D_291980.m72 = D_281ed0.m28;
        D_291980.m64 = D_281ed0.m32;
        D_291980.m66 = D_281ed0.m36;
        D_291980.m68 = D_281ed0.m40;
        D_291980.m76 = D_281ed0.m48;
        D_291980.m120 = (size + 2047) / D_291980.m48 * D_291980.m48 * 2;
        if (D_291980.m132 == 0 || size < D_291980.m132 + 0x40000) {
            D_291980.m132 = 0;
            if (size < 0x40000)
                sceIoReadAsync(D_291980.m104, D_291980.m192, size);
            else
                sceIoReadAsync(D_291980.m104, D_291980.m192, 0x40000);
            D_291980.m100 = 5;
        } else {
            sceIoLseekAsync(D_291980.m104, D_291980.m132 * 2, 1);
            D_291980.m100 = 4;
            D_291980.m32 = D_291980.m88 = D_291980.m132;
        }
        break;
    case 3:
        if (sceIoPollAsync(D_291980.m104, &res) == 0) {
            sceIoReadAsync(D_291980.m104, &D_281ed0, 2048);
            D_291980.m100 = 2;
        }
        break;
    case 4:
        if (sceIoPollAsync(D_291980.m104, &res) != 0)
            return 0;
        sceIoReadAsync(D_291980.m104, D_291980.m192, 0x40000);
        D_291980.m100 = 5;
        break;
    case 5:
        if (sceIoPollAsync(D_291980.m104, &res) != 0)
            return 0;
        sceKernelDcacheWritebackAll();
        if (D_291980.m16 == 4 || D_291980.m112 == 1) {
            D_291980.m100 = 6;
        } else {
            D_291980.m16 = 2;
            D_291980.m100 = 7;
        }
        /* fall through */
    case 6:
        if (D_291980.m16 != 3)
            break;
        D_291980.m100 = 7;
        /* fall through */
    case 7:
        f_111be0(29);
        if (D_291980.m52 < 0xc000) {
            int r = f_112b70(D_291980.m44, 0, D_291980.m52, 0, D_291980.m48);
            D_291980.m124 = r;
            D_291980.m88 += r;
            D_291980.m84 = r;
            f_11afdc(29, (int)D_291980.m184, D_291980.m52, 1);
            f_11afdc(30, (int)D_291980.m188, D_291980.m52, 1);
            D_291980.m184[D_291980.m52 / 16 * 16 - 15] = 3;
            D_291980.m188[D_291980.m52 / 16 * 16 - 15] = 3;
        } else {
            int r = f_112b70(D_291980.m44, 0, 0xc000, 0, D_291980.m48);
            D_291980.m124 = r;
            D_291980.m88 += r;
            D_291980.m84 = r;
            f_11afdc(29, (int)D_291980.m184, 0xc000, 1);
            f_11afdc(30, (int)D_291980.m188, 0xc000, 1);
            D_291980.m184[0xbff1] = 3;
            D_291980.m188[0xbff1] = 3;
        }
        D_281698 = 0;
        D_291980.m16 = 3;
        D_291980.m100 = 8;
        break;
    case 8:
        if (pos < old) {
            f_1128c8(1);
            D_291980.m124 += 0x4000;
        } else if ((pos >= 0x4000) & (old < 0x4000)) {
            if (D_291980.m136 == 0) {
                D_291980.m136 = 1;
                return 0;
            }
            f_1128c8(2);
            D_291980.m124 += 0x4000;
            D_291980.m184[0xbff1] = 3;
            D_291980.m188[0xbff1] = 3;
        } else if ((pos >= 0x8000) & (old < 0x8000)) {
            f_1128c8(0);
            D_291980.m124 += 0x4000;
        }
        break;
    }
    return 0;
}

/* @draft 0x1128c8 us f_1128c8
   WHAT IT DOES: Moves the next 16 KB of the read buffer k into the voice ring (0x112aa8).
   When the file's data runs out first, copies what is left and either marks the end of both
   voice buffers (no loop point) or restarts the ring at the loop point (the block holding
   sample m60, rounded to 2048-byte lines) and steps the loop count.
   Remaining difference: register choice only. Retail gives the loop-point position p s0 and
   builds pos % 2048 in it; here p gets s1 and the remainder a temporary (global allocation
   order of p and dst). */
void f_1128c8(int k)
{
    int pos = (D_291980.m60 + 27) / 28 * 16;
    int r;

    if (D_291980.m52 < D_291980.m88 + 0x4000) {
        if (D_291980.m60 == -1) {
            r = f_112aa8(D_291980.m84, D_291980.m52 - D_291980.m88, k << 14);
            D_291980.m88 = 0;
            D_291980.m184[r - 15] = 7;
            D_291980.m188[r - 15] = 7;
        } else {
            int p;
            int dst = k << 14;

            r = f_112aa8(D_291980.m84, D_291980.m52 - D_291980.m88, dst);
            p = pos % 2048;
            p += (D_291980.m84 + r) / 2048 * 2048;
            p += 2048;
            D_291980.m32 = pos;
            D_291980.m88 = pos;
            dst += r;
            f_112aa8(p % 0x20000, 0x4000 - r, dst);
            p -= r;
            p += 0x4000;
            D_291980.m84 = p % 0x20000;
            D_291980.m88 = D_291980.m88 - r + 0x4000;
            D_291980.m152 = -1;
            D_291980.m128++;
        }
    } else {
        r = f_112aa8(D_291980.m84, 0x4000, k << 14);
        D_291980.m84 = (D_291980.m84 + r) % 0x20000;
        D_291980.m88 += 0x4000;
    }
}

/* @draft 0x112aa8 us f_112aa8
   WHAT IT DOES: Writes n bytes into the disc stream buffer at its position, wrapping at 0x20000
   and advancing the position. DRAFT. */
int f_112aa8(int a0, int a1, int a2)
{
    struct StreamFile *f = &D_291980;
    int size = 0x20000;
    int pos = f->m84 + a1;
    int wrap = pos - size;
    int first = a1 - wrap;
    int res;

    if (size < pos) {
        res = 0;
        f_112b70(f->m44, a0, first, a2, f->m48);
        f_112b70(f->m44, 0, wrap, a2 + first, f->m48);
    } else {
        res = f_112b70(f->m44, a0, a1, a2, f->m48);
    }
    f->m84 = wrap;
    return res;
}

/* @implements 0x112b70 us f_112b70
   WHAT IT DOES: Copies n bytes of interleaved stream data starting at byte pos of the read
   buffer into the voice buffers at dst, one block of blk bytes per channel at a time (the
   second channel's block follows the first's when nch is 2); returns the bytes copied. */
int f_112b70(int nch, int pos, int n, int dst, int blk)
{
    int done = 0;

    while (n > 0) {
        int k = MIN(n, blk);
        int q = pos / blk;
        int off = pos - q * blk;
        int base = q * blk * nch;

        if (blk < off + k)
            k = blk - off;
        memcpy(D_291980.m184 + dst + done, D_291980.m192 + base + off, k);
        n -= k;
        pos += k;
        if (nch == 2)
            memcpy(D_291980.m188 + dst + done, D_291980.m192 + blk + base + off, k);
        done += k;
    }
    return done;
}

/* @draft 0x112c98 us f_112c98
   WHAT IT DOES: The ATRAC3 play thread for the channel passed in argp: registers the channel's
   data with the ATRAC decoder (printing the error code and returning -1 on failure), sets its
   loop count, opens audio channel ch + 1 and waits for the read thread when asked to. Then it
   decodes frame after frame into the work buffer, refilling the stream with an async read once
   fewer than m32 frames remain, outputs every whole 2048-sample block (silent on the first
   pass of a fade in), and keeps the stream fed, until the stream ends or is stopped. Pads the
   last block with silence, releases the decoder, closes the file and exits.
   Remaining difference: one instruction. Where the two start paths join, retail builds the
   channel's address in a0, stores state 3 through it and copies it to the loop's pointer
   (move s1,a0); here the address goes straight into s1, which shifts every later word by
   one. The rest of the function lines up word for word. */
int f_112c98(int args, void *argp)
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
    struct StreamChan *p = &D_291a54[ch];
    struct StreamChan *c;
    int r;

    end = 0;
    p->m16 = r = sceAtracSetDataAndGetID(p->buf, p->m36);
    if (r != 0) {
        iprintf("error in sceAtracSetData (error code 0x%X)\n", r);
        return -1;
    }
    sceAtracSetLoopNum(0, p->m60);
    f_119dc8(ch + 1, 2048);
    sceAtracGetRemainFrame(p->m16, &remain);
    p->m32 = remain / 2;
    p->state = 2;
    if (p->m48 == 1) {
        while (p->m48 != 2)
            sceDisplayWaitVblankStart();
    }
    D_291a54[ch].state = 3;
    c = &D_291a54[ch];
    do {
        sceAtracDecodeData(c->m16, c->m12 + pos, &samples, &end, &remain);
        if (reading == 0 && remain != -1 && remain < c->m32) {
            sceAtracGetStreamDataInfo(c->m16, &wptr, &wsize, &rpos);
            if (c->m44 < wsize)
                wsize = c->m44;
            if (c->m36 != rpos) {
                sceIoLseek(c->m20, rpos, 0);
                c->m36 = rpos;
            }
            sceIoReadAsync(c->m20, wptr, wsize);
            reading = 1;
        }
        pos += samples;
        if (pos - written >= 2048) {
            int n = (pos - written) & ~63;

            f_119dc8(ch + 1, n);
            if (D_291a54[ch].m28 == 1) {
                f_119f80(ch + 1, 0, 0, D_291a54[ch].m12 + written);
                D_291a54[ch].m28 = 2;
            } else {
                f_119f80(ch + 1, D_291a54[ch].m24, D_291a54[ch].m24, D_291a54[ch].m12 + written);
            }
            written += n;
        }
        if (pos >= 6144) {
            pos -= written;
            memcpy(c->m12, c->m12 + written, pos * 4);
            written = 0;
        }
        if ((remain == 0) & (reading > 0)) {
            sceIoGetAsyncStat(c->m20, 0, &res);
            ErrorPrint("nuSoundAtrac3:file read is too slow !");
        } else {
            if (sceIoGetAsyncStat(c->m20, 1, &res) == 0)
                reading = -1;
            if (reading >= 0)
                continue;
        }
        sceAtracAddStreamData(c->m16, (unsigned int)res);
        reading = 0;
        c->m36 += (int)res;
    } while (D_291a54[ch].m28 != 2 && end == 0);
    D_291a54[ch].state = 5;
    D_291a54[ch].m28 = 0;
    if (D_291a54[ch].m24 > 0 && pos - written > 0) {
        int pad = written - pos + 2048;

        memset(D_291a54[ch].m12 + pos, 0, pad * 4);
        f_119f80(ch + 1, 0, 0, D_291a54[ch].m12 + written);
    }
    sceAtracReleaseAtracID(D_291a54[ch].m16);
    if (D_291a54[ch].m20 != 0)
        sceIoClose(D_291a54[ch].m20);
    D_291a54[ch].state = 0;
    sceKernelExitThread(0);
    return 0;
}

/* @implements 0x113050 us f_113050
   WHAT IT DOES: The ATRAC3 read thread for the channel passed in argp: block size 1024 for a
   host0: file, else the channel's buffer size; opens the channel's file (printing its name and
   returning -1 when that fails), waits for the open, reads the file into the channel's buffer,
   waits for the read, notes the bytes read, starts the play thread and exits. */
int f_113050(int args, void *argp)
{
    long long res;
    int ch = *(int *)argp;

    if (memcmp(D_291a54[ch].name, "host0", 5) == 0)
        D_291a54[ch].m44 = 1024;
    else
        D_291a54[ch].m44 = D_291a54[ch].count;
    D_291a54[ch].m20 = sceIoOpenAsync(D_291a54[ch].name, 1, 0);
    if (D_291a54[ch].m20 < 0) {
        iprintf("cannot open %s\n", D_291a54[ch].name);
        return -1;
    }
    while (sceIoGetAsyncStat(D_291a54[ch].m20, 1, &res) != 0)
        sceDisplayWaitVblankStart();
    sceIoReadAsync(D_291a54[ch].m20, D_291a54[ch].buf, D_291a54[ch].count);
    while (sceIoGetAsyncStat(D_291a54[ch].m20, 1, &res) != 0)
        sceDisplayWaitVblankStart();
    D_291a54[ch].m36 = res;
    sceKernelStartThread(D_291a54[ch].thread2, 4, &ch);
    sceKernelExitThread(0);
    return 0;
}

/* @draft 0x1131dc us f_1131dc
   WHAT IT DOES: Sets up the two ATRAC3 channels: their buffer sizes n0 and n1, every field
   cleared (full volume, no file), each one's data buffer (n + 2 bytes, none when n is not
   positive) and 32764-byte work buffer, then creates the play thread (0x112c98) and the read
   thread (0x113050).
   Remaining difference: the thread handles' stores reuse the table's high half from the entry
   block in a saved register (s3, 16 more bytes of frame); retail rebuilds it with lui after the
   loops. GCSE's PRE finds the end block's high half redundant with the entry's (reg 225);
   retail's must not reach it. Statement order matches retail. */
int f_1131dc(int n0, int n1)
{
    struct StreamChan *c;
    int i;

    D_291a54[0].count = n0;
    D_291a54[1].count = n1;
    for (i = 0; i < 2; i++) {
        c = &D_291a54[i];
        c->state = 0;
        c->buf = 0;
        c->m12 = 0;
        c->m16 = 0;
        c->m20 = 0;
        c->m24 = f_110630(1, 255) << 7;
        c->m28 = 0;
        c->m32 = 0;
        c->m36 = 0;
        c->m40 = 0;
        c->m48 = 0;
        c->thread = 0;
        c->thread2 = 0;
        c->m44 = 0;
        c->m60 = -1;
    }
    for (i = 0; i < 2; i++) {
        c = &D_291a54[i];
        if (c->count > 0)
            c->buf = f_125c4c(64, c->count + 2);
        else
            c->buf = 0;
        c->m12 = f_125c4c(64, 32764);
    }
    D_291a54[0].thread2 = sceKernelCreateThread("ATRAC3 play thread", f_112c98, 17, 0x10000, 0, 0);
    D_291a54[0].thread = sceKernelCreateThread("ATRAC3 read thread", f_113050, 112, 0x10000, 0, 0);
    return 0;
}

/* @draft 0x113328 us f_113328
   WHAT IT DOES: Frees channel 0's buffer and ends and deletes its two reader threads. DRAFT. */
int f_113328(void)
{
    if (D_291a54[0].count > 0)
        free(D_291a54[0].buf);
    sceKernelWaitThreadEnd(D_291a54[0].thread, 0);
    sceKernelDeleteThread(D_291a54[0].thread);
    sceKernelWaitThreadEnd(D_291a54[0].thread2, 0);
    sceKernelDeleteThread(D_291a54[0].thread2);
    return 0;
}

/* @implements 0x11338c us f_11338c
   WHAT IT DOES: Copies the name into channel ch and starts its reader thread (0x80000000 if
   the channel is busy). DRAFT. */
int f_11338c(int ch, const char *name)
{
    int n;

    if (D_291a54[ch].state != 0)
        return 0x80000000;
    n = strlen(name);
    memcpy(D_291a54[ch].name, name, n);
    D_291a54[ch].state = 1;
    D_291a54[ch].m48 = 0;
    return sceKernelStartThread(D_291a54[ch].thread, 4, &ch);
}

/* @implements 0x113424 us f_113424
   WHAT IT DOES: Starts channel ch's second reader thread with its buffer and count. DRAFT. */
int f_113424(int ch, void *buf, int n)
{
    struct StreamChan *c = &D_291a54[ch];

    if (c->state != 0)
        return 0x80000000;
    c->state = 1;
    c->buf = buf;
    c->m36 = n;
    c->m20 = 0;
    c->m48 = 0;
    return sceKernelStartThread(c->thread2, 4, &ch);
}

/* @implements 0x113488 us f_113488
   WHAT IT DOES: Marks channel ch as done (state 3 gives 0 and sets m28), else 0x80000000. DRAFT. */
int f_113488(int ch)
{
    struct StreamChan *c = &D_291a54[ch];

    if (c->state == 3) {
        c->m28 = 1;
        return 0;
    }
    return 0x80000000;
}

/* @implements 0x1134bc us f_1134bc
   WHAT IT DOES: Stores a value below 2 in channel ch's m40, else 0x80000000. DRAFT. */
int f_1134bc(int ch, unsigned int v)
{
    struct StreamChan *c = &D_291a54[ch];

    if (v >= 2)
        return 0x80000000;
    c->m40 = v;
    return 0;
}

/* @implements 0x1134e8 us f_1134e8
   WHAT IT DOES: Copies the name into channel ch and starts its first reader thread with m48 = 1
   (0x80000000 if busy). DRAFT. */
int f_1134e8(int ch, const char *name)
{
    int n;

    if (D_291a54[ch].state != 0)
        return 0x80000000;
    n = strlen(name);
    memcpy(D_291a54[ch].name, name, n);
    D_291a54[ch].state = D_291a54[ch].m48 = 1;
    return sceKernelStartThread(D_291a54[ch].thread, 4, &ch);
}

/* @implements 0x113580 us f_113580
   WHAT IT DOES: Sets m48 to 2 when the state is 1 or 2, else 0x80000000. DRAFT. */
int f_113580(int ch)
{
    struct StreamChan *c = &D_291a54[ch];

    if ((unsigned int)(c->state - 1) < 2) {
        c->m48 = 2;
        return 0;
    }
    return 0x80000000;
}

/* @implements 0x1135b8 us f_1135b8
   WHAT IT DOES: Converts a float level to a voice level (0x110630) and stores it shifted in
   m24. DRAFT. */
int f_1135b8(int ch, float x)
{
    struct StreamChan *c = &D_291a54[ch];

    c->m24 = f_110630(1, (short)(int)(x * 255.0f)) << 7;
    return 0;
}

/* @implements 0x113610 us f_113610
   WHAT IT DOES: Stores a value in channel ch's m60. DRAFT. */
int f_113610(int ch, int v)
{
    D_291a54[ch].m60 = v;
    return 0;
}

/* @implements 0x11362c us f_11362c
   WHAT IT DOES: Returns channel ch's state. DRAFT. */
int f_11362c(int ch)
{
    return D_291a54[ch].state;
}
