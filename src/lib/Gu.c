/* The GU library (retail 0x1158d8 to 0x131018, the part that is not libc/libm): the GE command
   list builder the game links in from the SDK. It keeps the current display list (D_282888:
   start and write pointer), a GuSettings block of callbacks and a state bit mask, and writes GE
   commands as words (command byte in the top 8 bits). The functions are the SDK's sceGu* family
   in the order they were linked. */

/* The GE display list being built: start of the buffer and the next word to write. */
struct GuList {
    unsigned int *start;
    unsigned int *current;
    int prev;
};

/* The callbacks and the signal log kept by the GE callbacks. */
struct GuSettings {
    int sig;
    void (*fin)(int);
    unsigned short signalHistory[16];
    int signalOffset;
    int kernelEventFlag;
};

struct GuList *D_282888;
extern int D_28288c;
int D_282890;
int D_282894;

int D_282940;
int D_282838[2];

int sceKernelSetEventFlag(int flag, unsigned int bits);
int sceGeListUpdateStallAddr(int list, void *stall);
int sceGeBreak(int mode, void *buf);
int sceGeContinue(void);
void GuPutCommand(int cmd, int arg);
void GuPutFloatCommand(int cmd, float arg);
void f_115aac(void);
void f_118200(unsigned int flags, unsigned int v);
extern int D_282878[4];
extern int D_282898;
extern unsigned int D_28289c;
extern int D_282870;
extern int D_282874;
int sceKernelDeleteEventFlag(int flag);
int sceGeUnsetCallback(int id);
void f_1166d4(int a);
void f_116898(int a);
int sceGeListEnQueue(void *list, void *stall, int cbid, void *arg);
int sceGeListEnQueueHead(void *list, void *stall, int cbid, void *arg);
int sceGeListSync(int id, int mode);
int sceGeDrawSync(int mode);
extern int D_28286c;

/* One GU context: 92 bytes, three of them at D_282724. */
struct GuContext {
    int m0[13];
    int m52;
    int m56;
    int m60[4];
    int m76;
    int m80;
    int m84;
    int m88;
};
extern struct GuContext D_282724[3];

extern int D_282844[2];
extern int D_1d7e08;

extern int D_282840;
extern int D_2828a0[4];
int sceDisplaySetFrameBuf(int addr, int width, int format, int sync);
void f_118a88(void);

/* One 16 byte record of the table at D_1b3ca4; bytes 11 to 13 are used. */
struct GuRec16 {
    char pad0;
    unsigned char b1, b2, b3, b4, b5, b6, b7;
    unsigned char b8, b9, b10;
    unsigned char b11, b12, b13, b14, b15;
};
extern struct GuRec16 D_1b3ca4[];

extern int D_282720;
void GuPutAndStall(int cmd, int arg);

int sceKernelWaitEventFlag(int flag, unsigned int bits, int mode, unsigned int *out, void *timeout);
int sceKernelClearEventFlag(int flag, unsigned int bits);

int sceDisplaySetMode(int mode, int width, int height);
void GuScissor(int x, int y, int w, int h);

int sceGeSetCallback(void *cb);
unsigned int sceGeEdramGetAddr(void);
int sceKernelCreateEventFlag(const char *name, int attr, unsigned int bits, void *opt);
extern char D_1b38d0[];
void f_115c84(void);

extern int D_1b3c44[8];
extern int D_1b3c64[8];
extern int D_1b3c84[8];

extern int D_2828c0[];

extern int D_282890;
extern int D_282720;

void f_11610c(int *m);

/* @implements 0x1158d8 us GuSignalCallback
   WHAT IT DOES: GE signal callback: logs the signal id and tells the waiting thread.
   HOW: stores the 16 bit id in the 16 entry history ring (signed modulo, as written), calls the
   user's signal handler if there is one, then sets bit 1 of the settings' event flag.
   WAITS: no
   entry: id = signal id, s = the GuSettings passed when the callback was registered; exit: none */
void GuSignalCallback(int id, struct GuSettings *s)
{
    int n = s->signalOffset;
    int sig = s->sig;
    int v = id & 0xffff;
    s->signalHistory[n % 16] = v;
    s->signalOffset = n + 1;
    if (sig)
        ((void (*)(int))sig)(v);
    sceKernelSetEventFlag(s->kernelEventFlag, 1);
}

/* @implements 0x115954 us GuFinishCallback
   WHAT IT DOES: GE finish callback: calls the user's finish handler if there is one.
   HOW: s->fin(id & 0xffff) when set.
   WAITS: no
   entry: id = finish id, s = the GuSettings; exit: none */
void GuFinishCallback(int id, struct GuSettings *s)
{
    if (s->fin)
        s->fin(id & 0xffff);
}

/* @draft 0x115984 us GuPutCommand
   NOTE: 10 of 12 words differ, register allocation only: retail keeps the list pointer in a3, the
   mask in a2 and the shifted command in v0; ours a2, v1 and a0. Not explained.
   WHAT IT DOES: Appends one GE command word to the display list.
   HOW: (cmd << 24) | (arg & 0xffffff) at the write pointer, which then moves on by one word.
   WAITS: no
   entry: cmd = command byte, arg = 24 bit argument; exit: none */
void GuPutCommand(int cmd, int arg)
{
    struct GuList *l = D_282888;
    unsigned int *p = l->current;
    unsigned int c = cmd << 24;
    *p++ = c | (arg & 0xffffff);
    l->current = p;
}

/* @implements 0x1159b4 us GuPutAndStall
   WHAT IT DOES: Appends a GE command word and, when drawing is not held back, lets the GE run up
   to the new end of the list.
   HOW: GuPutCommand, then sceGeListUpdateStallAddr(D_282890..., current) unless D_282940 or D_28288c.
   WAITS: no
   entry: cmd, arg as GuPutCommand; exit: none */
void GuPutAndStall(int cmd, int arg)
{
    GuPutCommand(cmd, arg);
    if (D_282940)
        return;
    if (D_28288c)
        return;
    sceGeListUpdateStallAddr(D_282838[0], D_282888->current);
}

/* @draft 0x115a08 us GuPutFloatCommand
   NOTE: 2 words: retail keeps the float bits in a1 (mfc1 a1 / srl a1,a1,8); ours uses v0 then a1. Not explained.
   WHAT IT DOES: Appends a GE command word whose argument is a float: its top 24 bits.
   HOW: the float's bit pattern shifted right by 8.
   WAITS: no
   entry: see the signature; exit: see the signature */
void GuPutFloatCommand(int cmd, float arg)
{
    union {
        float f;
        unsigned int i;
    } t;
    t.f = arg;
    GuPutCommand(cmd, t.i >> 8);
}

/* @implements 0x115a28 us GuScissor
   WHAT IT DOES: Sets the scissor rectangle (sceGuScissor): commands 21 and 22 take the corners packed as y<<10|x.
   HOW: the second corner is x+w-1, y+h-1.
   WAITS: no
   entry: see the signature; exit: see the signature */
void GuScissor(int x, int y, int w, int h)
{
    int x2 = x + w - 1;
    int y2 = y + h - 1;
    GuPutCommand(21, (y << 10) | x);
    GuPutCommand(22, (y2 << 10) | x2);
}

/* @implements 0x115a84 us f_115a84
   WHAT IT DOES: Returns the number of the highest set bit among bits 9 down to 1 (1 if none).
   HOW: counts i down from 9 until bit i of a is set.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_115a84(int a)
{
    int i = 9;
    do {
        if ((a >> i) & 1)
            break;
        i--;
    } while (i > 0);
    return i;
}

/* One queued debug character: screen position, ABGR colour and the character minus 32 (16 bytes). */
struct GuDbgChar {
    int x, y;
    unsigned int color;
    signed char c;
};
extern int D_28a944[2];
struct GuDbgQueue {
    struct GuDbgChar chars[1024];
};
extern struct GuDbgQueue D_282944[2];
extern unsigned int D_1b35d0[][2];

/* @draft 0x115aac us f_115aac
   NOTE: 4 bytes over (476 against 472), structure and branch layout equal; retail spills D_282840 to sp+0 and keeps x in s0, e in t9, y in t8, the format in t4 (caller-saved); ours keeps D_282840 in s8 and x in t9. Allocation priority not worked out.
   WHAT IT DOES: Flushes the queued debug text of the current context: draws each character's 8x8 bitmap into the frame buffer, pixel by pixel, then empties the queue.
   HOW: for each entry that lies fully on the screen, walks the glyph's 64 bits (two words, 32 pixels each, row by row), storing the colour (two halfwords for the 8888 format) where a bit is set.
   WAITS: no
   entry: reads D_282720 (context), the queue D_282944 and its count D_28a944, the frame buffer block D_2828a0 and offset D_282840; exit: queue count 0 */
void f_115aac(void)
{
    int ctx = D_282720;
    int n = D_28a944[ctx];
    struct GuDbgChar *e = D_282944[ctx].chars;
    int *blk = D_2828a0;
    unsigned int bits = 0, m = 0;
    if (n == 0)
        return;
    for (; n != 0; n--, e++) {
        int x = e->x;
        int y = e->y;
        const unsigned int *g;
        unsigned int color;
        int row;
        if ((unsigned int)(y + 7) < blk[7] && (unsigned int)(x + 7) < blk[6] && y >= 0 && x >= 0) {
        g = D_1b35d0[e->c];
        color = e->color;
        for (row = 0; row < 8; row++) {
            int col;
            int idx;
            char *p16, *p32;
            if (row == 0) {
                bits = g[0];
                m = 1;
            } else if (row == 4) {
                bits = g[1];
                m = 1;
            }
            idx = x + (y + row) * blk[1];
            p16 = (char *)(D_282840 + idx * 2 + blk[2]);
            p32 = (char *)(D_282840 + idx * 4 + blk[2]);
            for (col = 7; col >= 0; col--) {
                if (blk[0] == 3) {
                    if (bits & m) {
                        *(unsigned short *)(p32 + 0x40000000 + 2) = color >> 16;
                        *(unsigned short *)(p32 + 0x40000000) = color;
                    }
                } else if (bits & m) {
                    *(unsigned short *)(p16 + 0x40000000) = color;
                }
                m <<= 1;
                p16 += 2;
                p32 += 4;
            }
        }
        }
    }
    D_28a944[D_282720] = 0;
}

/* @draft 0x115c84 us f_115c84
   NOTE: 4 words: the stores of D_282720 and D_282940 are in the other order (and their %hi registers swapped); written in either source order one of the two pairs differs. sched1 tie not worked out.
   WHAT IT DOES: Resets the GU state: loads the default display block (480 x 272), clears the state flags and call stack counters and sets the three contexts to their defaults.
   HOW: a local table of eight words is copied into D_2828a0; the contexts are cleared in a loop.
   WAITS: no
   entry: none; exit: none */
void f_115c84(void)
{
    int init[8] = {1, 480, 0, 0, 0, 0, 480, 272};
    int i;
    D_282890 = 0;
    D_2828a0[0] = init[0];
    D_28289c = 0;
    D_282940 = 0;
    D_282720 = 0;
    D_2828a0[1] = init[1];
    D_2828a0[2] = init[2];
    D_2828a0[3] = init[3];
    D_2828a0[4] = init[4];
    D_2828a0[5] = init[5];
    D_2828a0[6] = init[6];
    D_2828a0[7] = init[7];
    D_282894 = 0;
    D_282898 = 0;
    for (i = 0; i < 3; i++) {
        D_282724[i].m0[3] = 0;
        D_282724[i].m0[4] = 0;
        D_282724[i].m0[5] = 0;
        D_282724[i].m0[6] = 0;
        D_282724[i].m0[7] = 0;
        D_282724[i].m0[8] = 0;
        D_282724[i].m0[9] = 1;
        D_282724[i].m0[10] = 0;
        D_282724[i].m60[0] = 0;
        D_282724[i].m60[1] = 0;
        D_282724[i].m60[2] = 0;
        D_282724[i].m60[3] = 0;
        D_282724[i].m76 = 0;
        D_282724[i].m80 = 0;
        D_282724[i].m84 = 0xffff;
        D_282724[i].m88 = 0;
        D_282724[i].m0[11] = 0;
        D_282724[i].m0[12] = 0;
        D_282724[i].m52 = 0;
        D_282724[i].m56 = 0;
    }
    D_282844[0] = 0;
    D_282844[1] = 0;
}

/* @implements 0x115db4 us f_115db4
   WHAT IT DOES: Forwards a command and a float argument to GuPutFloatCommand unchanged.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_115db4(int cmd, float arg)
{
    GuPutFloatCommand(cmd, arg);
}

/* @implements 0x115dd0 us f_115dd0
   WHAT IT DOES: Forwards a command and an integer argument to GuPutCommand unchanged.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_115dd0(int cmd, int arg)
{
    GuPutCommand(cmd, arg);
}

/* @implements 0x115dec us f_115dec
   WHAT IT DOES: Reserves n bytes (rounded up to words) in the display list behind a jump: writes a base-address command and a jump over the reserved space, moves the write pointer past it and returns the address of the reserved space.
   HOW: end = current + (n + 3) / 4 * 4 + 8; command 16 gets bits 24 to 27 of end, command 8 (jump) the low 24 bits; lets the GE run unless a list is being built (D_28288c).
   WAITS: no
   entry: n; exit: the start of the reserved space */
unsigned int *f_115dec(int n)
{
    struct GuList *l = D_282888;
    unsigned int *p = l->current;
    unsigned int end = (unsigned int)p + (n + 3) / 4 * 4 + 8;
    *p++ = ((end >> 8) & 0xf0000) | 0x10000000;
    *p++ = (end & 0xffffff) | 0x08000000;
    l->current = (unsigned int *)end;
    if (!D_28288c)
        sceGeListUpdateStallAddr(D_282838[0], (void *)end);
    return p;
}

/* @draft 0x115e98 us f_115e98
   NOTE: 3 words: retail stores the event flag into the settings before loading D_282838[0] for the final sync; ours loads first (it can tell the
   two objects apart). The settings access here is a cast of D_282844.
   WHAT IT DOES: Starts the GU: registers the GE callbacks, remembers the edram address, queues the first list, sets up the signal event flag and waits for the list.
   HOW: callback block {signal handler, settings, finish handler, settings}.
   WAITS: yes, in the list sync
   entry: none; exit: none */
void f_115e98(void)
{
    struct {
        void (*sig)(int, struct GuSettings *);
        struct GuSettings *sigarg;
        void (*fin)(int, struct GuSettings *);
        struct GuSettings *finarg;
    } cb;
    struct GuSettings *s = (struct GuSettings *)D_282844;
    cb.sig = GuSignalCallback;
    cb.sigarg = s;
    cb.fin = GuFinishCallback;
    cb.finarg = s;
    D_282874 = sceGeSetCallback(&cb);
    D_282840 = sceGeEdramGetAddr();
    D_282838[0] = sceGeListEnQueue((void *)((unsigned int)D_1b38d0 & 0x1fffffff), 0, D_282874, 0);
    f_115c84();
    s->kernelEventFlag = sceKernelCreateEventFlag("SceGuSignal", 512, 3, 0);
    sceGeListSync(D_282838[0], 0);
}

/* @implements 0x115f60 us GuTerm
   WHAT IT DOES: Shuts the GE callback down: deletes the event flag and unregisters the GE callback.
   HOW: two calls.
   WAITS: no
   entry: see the signature; exit: see the signature */
void GuTerm(void)
{
    sceKernelDeleteEventFlag(D_282870);
    sceGeUnsetCallback(D_282874);
}

/* @draft 0x115f8c us f_115f8c
   NOTE: 376 against 384 bytes: structure and constants match (dither table, GE queue call, address commands); the first block is scheduled
   differently (retail stores the type into D_28288c in the delay slot of the type == 0 branch and keeps s1/s2 for the settings and state flag). Cause not named.
   WHAT IT DOES: Starts building a display list (sceGuStart): makes context `type` the current one, points its start and write pointer at the list (uncached), remembers the enclosing context, and for the first context queues the list on the GE; the first time ever it also loads the default dither matrix and states; then sets the draw buffer address commands.
   HOW: list | 0x40000000; context chain through the +8 field.
   WAITS: no
   entry: type, list; exit: none */
void f_115f8c(int type, unsigned int list)
{
    struct GuContext *c = &D_282724[type];
    list |= 0x40000000;
    D_282888 = (struct GuList *)c;
    c->m0[2] = D_28288c;
    c->m0[0] = list;
    c->m0[1] = list;
    D_28288c = type;
    if (type == 0) {
        D_28286c = 0;
        D_282838[0] = sceGeListEnQueue((void *)list, (void *)list, D_282874, 0);
    }
    if (!D_282890) {
        int dither[16] = {-4, 0, -3, 1, 2, -2, 3, -1, -3, 1, -4, 0, 3, -1, 2, -2};
        f_11610c(dither);
        f_118104(16, 16);
        f_1181e0(7);
        f_118380(1.0f);
        f_118a20(1.0f, 1.0f);
        D_282890 = 1;
    }
    if (D_28288c == 0) {
        int w = D_2828a0[1];
        if (w) {
            GuPutCommand(156, D_2828a0[2] & 0xffffff);
            GuPutCommand(157, ((D_2828a0[2] & 0xff000000) >> 8) | w);
        }
    }
}

/* @implements 0x11610c us f_11610c
   WHAT IT DOES: Packs a 16 entry table of 4 bit values into four words (four nibbles each, low nibble first) and sends them as commands 226 to 229.
   HOW: m[4k + j] & 15 shifted left by 4 * j.
   WAITS: no
   entry: m; exit: none */
void f_11610c(int *m)
{
    int w[4];
    w[0] = (m[0] & 0xf) | ((m[1] & 0xf) << 4) | ((m[2] & 0xf) << 8) | ((m[3] & 0xf) << 12);
    w[1] = (m[4] & 0xf) | ((m[5] & 0xf) << 4) | ((m[6] & 0xf) << 8) | ((m[7] & 0xf) << 12);
    w[2] = (m[8] & 0xf) | ((m[9] & 0xf) << 4) | ((m[10] & 0xf) << 8) | ((m[11] & 0xf) << 12);
    w[3] = (m[12] & 0xf) | ((m[13] & 0xf) << 4) | ((m[14] & 0xf) << 8) | ((m[15] & 0xf) << 12);
    GuPutCommand(226, w[0]);
    GuPutCommand(227, w[1]);
    GuPutCommand(228, w[2]);
    GuPutCommand(229, w[3]);
}

/* @implements 0x116258 us f_116258
   WHAT IT DOES: (sceGuFinish) Closes the display list being built: ends it with the finish (command 15) or call-return commands, lets the GE run, goes back to the enclosing list and returns the size of the closed one in bytes.
   HOW: list types 0 and 2 end with command 15 and a stall on 12; call mode 1 with commands 14 and 12; otherwise command 11 alone.
   WAITS: no
   entry: id; exit: bytes written to the closed list */
int f_116258(void)
{
    struct GuList *l;
    int idx, cur, st;
    if (D_28288c == 0 || D_28288c == 2) {
        GuPutCommand(15, 0);
        GuPutAndStall(12, 0);
    } else if (D_282898 == 1) {
        GuPutCommand(14, 0x120000);
        GuPutCommand(12, 0);
        GuPutAndStall(0, 0);
    } else {
        GuPutCommand(11, 0);
    }
    l = D_282888;
    idx = l->prev;
    st = (int)l->start;
    cur = (int)l->current;
    D_28288c = idx;
    D_282888 = (struct GuList *)&D_282724[idx];
    return cur - st;
}

/* @implements 0x11632c us f_11632c
   WHAT IT DOES: (sceGuFinishId) Closes the display list being built: ends it with the finish (command 15) or call-return commands, lets the GE run, goes back to the enclosing list and returns the size of the closed one in bytes.
   HOW: list types 0 and 2 end with command 15 and a stall on 12; call mode 1 with commands 14 and 12; otherwise command 11 alone.
   WAITS: no
   entry: id; exit: bytes written to the closed list */
int f_11632c(unsigned short id)
{
    struct GuList *l;
    int idx, cur, st;
    if (D_28288c == 0 || D_28288c == 2) {
        GuPutCommand(15, id);
        GuPutAndStall(12, 0);
    } else if (D_282898 == 1) {
        GuPutCommand(14, 0x120000);
        GuPutCommand(12, 0);
        GuPutAndStall(0, 0);
    } else {
        GuPutCommand(11, 0);
    }
    l = D_282888;
    idx = l->prev;
    st = (int)l->start;
    cur = (int)l->current;
    D_28288c = idx;
    D_282888 = (struct GuList *)&D_282724[idx];
    return cur - st;
}

/* @implements 0x116404 us GuCallMode
   WHAT IT DOES: Sets the GU call mode.
   HOW: stores v in D_282898.
   WAITS: no
   entry: see the signature; exit: see the signature */
void GuCallMode(int v)
{
    D_282898 = v;
}

/* @implements 0x116410 us f_116410
   WHAT IT DOES: Sends command 14 with a byte and a 16 bit value, then command 12, and for a == 3 also 15 and 12 again; finishes with GuPutAndStall.
   HOW: straight calls.
   WAITS: no
   entry: a, b; exit: none */
void f_116410(int a, int b)
{
    GuPutCommand(14, (b & 0xffff) | ((a & 0xff) << 16));
    GuPutCommand(12, 0);
    if (a == 3) {
        GuPutCommand(15, 0);
        GuPutCommand(12, 0);
    }
    GuPutAndStall(0, 0);
}

/* @implements 0x11648c us GuBreak
   WHAT IT DOES: Breaks the GE list in execution (sceGuBreak): mode, and the library's 16 byte break buffer.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void GuBreak(int mode)
{
    sceGeBreak(mode, D_282878);
}

/* @implements 0x1164ac us GuContinue
   WHAT IT DOES: Resumes the GE after a break (sceGuContinue).
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void GuContinue(void)
{
    sceGeContinue();
}

/* @implements 0x1164c8 us f_1164c8
   WHAT IT DOES: Sends a signal command: with call mode 1 commands 14 and 12 then a plain stall, otherwise command 16 and a stall on 10.
   HOW: bit fields cut from a.
   WAITS: no
   entry: a; exit: none */
void f_1164c8(unsigned int a)
{
    if (D_282898 == 1) {
        GuPutCommand(14, (a >> 16) | 0x110000);
        GuPutCommand(12, a & 0xffff);
        GuPutAndStall(0, 0);
    } else {
        GuPutCommand(16, (a >> 8) & 0xf0000);
        GuPutAndStall(10, a & 0xffffff);
    }
}

/* @draft 0x116558 us f_116558
   NOTE: 124 against 108 bytes: retail sets a0, a1 and a3 once before the branch and shares the tail that stores the id;
   ours copies the list to t0 and sets the arguments again in the second arm. Cause not named.
   WHAT IT DOES: Queues a display list on the GE (tail or head), remembering its id in the second slot of D_282838.
   HOW: mode 1 queues at the head; the argument block is {8, a2}; the callback id is D_282874.
   WAITS: no
   entry: mode, list, a2; exit: none */
void f_116558(int mode, void *list, int a2)
{
    struct {
        int size;
        int arg;
    } args;
    int id;
    D_28286c = 0;
    args.size = 8;
    args.arg = a2;
    if (mode == 1)
        id = sceGeListEnQueueHead(list, 0, D_282874, &args);
    else
        id = sceGeListEnQueue(list, 0, D_282874, &args);
    D_282838[1] = id;
}

/* @implements 0x1165c4 us f_1165c4
   WHAT IT DOES: Returns how many bytes of the display list have been written.
   HOW: current minus start.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_1165c4(void)
{
    return (int)D_282888->current - (int)D_282888->start;
}

/* @implements 0x1165dc us f_1165dc
   WHAT IT DOES: Waits for the GE: type 0 for drawing to finish, 3 for the first list, 4 for the second.
   HOW: switch over the type; 0 for the other types.
   WAITS: yes
   entry: type, mode; exit: the SDK status */
int f_1165dc(int type, int mode)
{
    switch (type) {
    case 0:
        return sceGeDrawSync(mode);
    case 1:
    case 2:
        break;
    case 3:
        return sceGeListSync(D_282838[0], mode);
    case 4:
        return sceGeListSync(D_282838[1], mode);
    }
    return 0;
}

/* @draft 0x116648 us f_116648
   NOTE: 144 against 140 bytes: retail has no guard before the scan loop (the i < count test is made once into a register and again at the
   top of each pass, the i < 16 test at the bottom); ours rotates the loop and guards it. Loop forms tried: i < n && i < 16, i < 16 && i < n, break inside.
   WHAT IT DOES: Waits until the 16 bit signal id is in the signal history (the GE signal callback's log).
   HOW: scans the history (at most 16 entries, signalOffset valid ones); if absent, waits on the event flag and clears it, then scans again.
   WAITS: yes, on the settings' event flag
   entry: id; exit: none */
void f_116648(int id)
{
    struct GuSettings *s = (struct GuSettings *)D_282844;
    unsigned int v = id & 0xffff;
    for (;;) {
        int i;
        for (i = 0; i < 16 && i < s->signalOffset; i++) {
            if (s->signalHistory[i] == v)
                return;
        }
        sceKernelWaitEventFlag(s->kernelEventFlag, 1, 0, 0, 0);
        sceKernelClearEventFlag(s->kernelEventFlag, ~1);
    }
}

/* @implements 0x1166d4 us f_1166d4
   WHAT IT DOES: Enables one of the 22 GU states (sceGuEnable): sends the state's command with 1 (the scissor test and the clip plane have code of their own) and sets the state's bit in D_28289c.
   HOW: switch over the state number.
   WAITS: no
   entry: state; exit: none */
void f_1166d4(int state)
{
    switch (state) {
    case 0:
        GuPutCommand(34, 1);
        break;
    case 1:
        GuPutCommand(35, 1);
        break;
    case 2:
        D_282724[D_28288c].m0[3] = 1;
        GuPutCommand(212, (D_282724[D_28288c].m0[5] << 10) | D_282724[D_28288c].m0[4]);
        GuPutCommand(213, (D_282724[D_28288c].m0[7] << 10) | D_282724[D_28288c].m0[6]);
        break;
    case 3:
        GuPutCommand(36, 1);
        break;
    case 4:
        GuPutCommand(33, 1);
        break;
    case 5:
        GuPutCommand(29, 1);
        break;
    case 6:
        GuPutCommand(32, 1);
        break;
    case 7:
        GuPutCommand(31, 1);
        break;
    case 8:
        GuPutCommand(28, 1);
        break;
    case 9:
        GuPutCommand(30, 1);
        break;
    case 10:
        GuPutCommand(23, 1);
        break;
    case 11:
        GuPutCommand(24, 1);
        break;
    case 12:
        GuPutCommand(25, 1);
        break;
    case 13:
        GuPutCommand(26, 1);
        break;
    case 14:
        GuPutCommand(27, 1);
        break;
    case 15:
        GuPutCommand(37, 1);
        break;
    case 16:
        GuPutCommand(38, 1);
        break;
    case 17:
        GuPutCommand(39, 1);
        break;
    case 18:
        GuPutCommand(40, 1);
        break;
    case 19:
        GuPutCommand(81, 1);
        break;
    case 20:
        GuPutCommand(56, 1);
        break;
    case 21:
        {
            struct GuContext *c = &D_282724[D_28288c];
            int t = c->m0[12];
            c->m0[11] = 0x10000;
            GuPutCommand(201, t | 0x10000);
        }
        break;
    }
    if (state < 22)
        D_28289c |= 1 << state;
}

/* @implements 0x116898 us f_116898
   WHAT IT DOES: Disables one of the 22 GU states (sceGuDisable): as f_1166d4 with 0, clearing the bit.
   HOW: switch over the state number.
   WAITS: no
   entry: state; exit: none */
void f_116898(int state)
{
    int *blk = D_2828a0;
    switch (state) {
    case 0:
        GuPutCommand(34, 0);
        break;
    case 1:
        GuPutCommand(35, 0);
        break;
    case 2:
        {
            int h = blk[7] - 1;
            int w = blk[6] - 1;
            D_282724[D_28288c].m0[3] = 0;
            GuPutCommand(212, 0);
            GuPutCommand(213, (h << 10) | w);
        }
        break;
    case 3:
        GuPutCommand(36, 0);
        break;
    case 4:
        GuPutCommand(33, 0);
        break;
    case 5:
        GuPutCommand(29, 0);
        break;
    case 6:
        GuPutCommand(32, 0);
        break;
    case 7:
        GuPutCommand(31, 0);
        break;
    case 8:
        GuPutCommand(28, 0);
        break;
    case 9:
        GuPutCommand(30, 0);
        break;
    case 10:
        GuPutCommand(23, 0);
        break;
    case 11:
        GuPutCommand(24, 0);
        break;
    case 12:
        GuPutCommand(25, 0);
        break;
    case 13:
        GuPutCommand(26, 0);
        break;
    case 14:
        GuPutCommand(27, 0);
        break;
    case 15:
        GuPutCommand(37, 0);
        break;
    case 16:
        GuPutCommand(38, 0);
        break;
    case 17:
        GuPutCommand(39, 0);
        break;
    case 18:
        GuPutCommand(40, 0);
        break;
    case 19:
        GuPutCommand(81, 0);
        break;
    case 20:
        GuPutCommand(56, 0);
        break;
    case 21:
        {
            struct GuContext *c = &D_282724[D_28288c];
            int t = c->m0[12];
            c->m0[11] = 0;
            GuPutCommand(201, t);
        }
        break;
    }
    if (state < 22)
        D_28289c &= ~(1 << state);
}

/* @implements 0x116a44 us GuGetStatus
   WHAT IT DOES: Returns whether one of the 22 GU state bits is set.
   HOW: shift the state mask by the state number and take bit 0.
   WAITS: no
   entry: see the signature; exit: see the signature */
int GuGetStatus(int state)
{
    int r = 0;
    if (state < 22)
        r = (D_28289c >> state) & 1;
    return r;
}

/* @implements 0x116a68 us GuGetAllStatus
   WHAT IT DOES: Returns the mask of GU state bits.
   HOW: reads D_28289c.
   WAITS: no
   entry: see the signature; exit: see the signature */
int GuGetAllStatus(void)
{
    return D_28289c;
}

/* @implements 0x116a74 us f_116a74
   WHAT IT DOES: Picks one of two routines by whether b is non-zero.
   HOW: pass-through of both arguments.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_116a74(int a, int b)
{
    if (!b)
        f_116898(a);
    else
        f_1166d4(a);
}

/* @implements 0x116aa4 us f_116aa4
   WHAT IT DOES: Applies a mask of the 22 GU states: each state whose bit is set is enabled, each other disabled.
   HOW: loop over 0 to 21.
   WAITS: no
   entry: mask; exit: none */
void f_116aa4(unsigned int mask)
{
    int i;
    for (i = 0; i < 22; i++) {
        if ((mask >> i) & 1)
            f_1166d4(i);
        else
            f_116898(i);
    }
}

/* @implements 0x116b04 us GuSetMatrix
   WHAT IT DOES: sceGuSetMatrix: loads a projection (0), view (1), model (2) or texture (3) matrix into the GE.
   HOW: writes the matrix-number command with 0, then the element command once per element; the 3x4 matrices
   send the first three floats of each of four rows, the projection all 16.
   WAITS: no
   entry: type, m = 16 floats; exit: none */
void GuSetMatrix(int type, const float *m)
{
    switch (type) {
    case 0:
        GuPutFloatCommand(62, 0.0f);
        GuPutFloatCommand(63, m[0]);
        GuPutFloatCommand(63, m[1]);
        GuPutFloatCommand(63, m[2]);
        GuPutFloatCommand(63, m[3]);
        GuPutFloatCommand(63, m[4]);
        GuPutFloatCommand(63, m[5]);
        GuPutFloatCommand(63, m[6]);
        GuPutFloatCommand(63, m[7]);
        GuPutFloatCommand(63, m[8]);
        GuPutFloatCommand(63, m[9]);
        GuPutFloatCommand(63, m[10]);
        GuPutFloatCommand(63, m[11]);
        GuPutFloatCommand(63, m[12]);
        GuPutFloatCommand(63, m[13]);
        GuPutFloatCommand(63, m[14]);
        GuPutFloatCommand(63, m[15]);
        break;
    case 1:
        GuPutFloatCommand(60, 0.0f);
        GuPutFloatCommand(61, m[0]);
        GuPutFloatCommand(61, m[1]);
        GuPutFloatCommand(61, m[2]);
        GuPutFloatCommand(61, m[4]);
        GuPutFloatCommand(61, m[5]);
        GuPutFloatCommand(61, m[6]);
        GuPutFloatCommand(61, m[8]);
        GuPutFloatCommand(61, m[9]);
        GuPutFloatCommand(61, m[10]);
        GuPutFloatCommand(61, m[12]);
        GuPutFloatCommand(61, m[13]);
        GuPutFloatCommand(61, m[14]);
        break;
    case 2:
        GuPutFloatCommand(58, 0.0f);
        GuPutFloatCommand(59, m[0]);
        GuPutFloatCommand(59, m[1]);
        GuPutFloatCommand(59, m[2]);
        GuPutFloatCommand(59, m[4]);
        GuPutFloatCommand(59, m[5]);
        GuPutFloatCommand(59, m[6]);
        GuPutFloatCommand(59, m[8]);
        GuPutFloatCommand(59, m[9]);
        GuPutFloatCommand(59, m[10]);
        GuPutFloatCommand(59, m[12]);
        GuPutFloatCommand(59, m[13]);
        GuPutFloatCommand(59, m[14]);
        break;
    case 3:
        GuPutFloatCommand(64, 0.0f);
        GuPutFloatCommand(65, m[0]);
        GuPutFloatCommand(65, m[1]);
        GuPutFloatCommand(65, m[2]);
        GuPutFloatCommand(65, m[4]);
        GuPutFloatCommand(65, m[5]);
        GuPutFloatCommand(65, m[6]);
        GuPutFloatCommand(65, m[8]);
        GuPutFloatCommand(65, m[9]);
        GuPutFloatCommand(65, m[10]);
        GuPutFloatCommand(65, m[12]);
        GuPutFloatCommand(65, m[13]);
        GuPutFloatCommand(65, m[14]);
        break;
    }
}

/* @implements 0x116dfc us f_116dfc
   WHAT IT DOES: Sets up a draw: command 18 when b is set, then base address and address commands for d (command 2) and e (command 1), then the draw command 4 with a << 16 | c, and lets the GE run.
   HOW: each address is split: bits 24 to 27 into command 16, the low 24 bits into the command itself.
   WAITS: no
   entry: a, b, c, d, e; exit: none */
void f_116dfc(int a, int b, int c, void *d, void *e)
{
    if (b)
        GuPutCommand(18, b);
    if (d) {
        GuPutCommand(16, ((unsigned int)d >> 8) & 0xf0000);
        GuPutCommand(2, (unsigned int)d & 0xffffff);
    }
    if (e) {
        GuPutCommand(16, ((unsigned int)e >> 8) & 0xf0000);
        GuPutCommand(1, (unsigned int)e & 0xffffff);
    }
    GuPutAndStall(4, (a << 16) | c);
}

/* @draft 0x116ec4 us f_116ec4
   NOTE: 8 words, saved register assignment only (retail: e s0, a s1, f s2, d s3, c s4; ours permutes s1 to s3); the loop is for (n = 0; n < d - 1; n++).
   WHAT IT DOES: Draws d copies of one primitive: command 18 when b is set, two address pairs for e and f, command 4 with a << 16 | c repeated d - 1 times and the last one with a stall.
   HOW: loop of GuPutCommand then GuPutAndStall.
   WAITS: no
   entry: a, b, c, d, e, f; exit: none */
void f_116ec4(int a, int b, int c, int d, void *e, void *f)
{
    int v, n;
    if (b)
        GuPutCommand(18, b);
    if (e) {
        GuPutCommand(16, ((unsigned int)e >> 8) & 0xf0000);
        GuPutCommand(2, (unsigned int)e & 0xffffff);
    }
    if (f) {
        GuPutCommand(16, ((unsigned int)f >> 8) & 0xf0000);
        GuPutCommand(1, (unsigned int)f & 0xffffff);
    }
    v = (a << 16) | c;
    for (n = 0; n < d - 1; n++)
        GuPutCommand(4, v);
    GuPutAndStall(4, v);
}

/* @implements 0x116fb8 us f_116fb8
   WHAT IT DOES: As f_116dfc, with the draw command 5 and c << 8 | b, command 18 taken from a.
   HOW: each address is split: bits 24 to 27 into command 16, the low 24 bits into the command itself.
   WAITS: no
   entry: a, b, c, d, e; exit: none */
void f_116fb8(int a, int b, int c, void *d, void *e)
{
    if (a)
        GuPutCommand(18, a);
    if (d) {
        GuPutCommand(16, ((unsigned int)d >> 8) & 0xf0000);
        GuPutCommand(2, (unsigned int)d & 0xffffff);
    }
    if (e) {
        GuPutCommand(16, ((unsigned int)e >> 8) & 0xf0000);
        GuPutCommand(1, (unsigned int)e & 0xffffff);
    }
    GuPutAndStall(5, (c << 8) | b);
}

/* @implements 0x117088 us f_117088
   WHAT IT DOES: As f_116dfc with draw command 6 and the argument e << 18 | d << 16 | c << 8 | b, command 18 taken from a.
   HOW: address pairs for the last two pointers.
   WAITS: no
   entry: a, b, c, d, e, f, g; exit: none */
void f_117088(int a, int b, int c, int d, int e, void *f, void *g)
{
    if (a)
        GuPutCommand(18, a);
    if (f) {
        GuPutCommand(16, ((unsigned int)f >> 8) & 0xf0000);
        GuPutCommand(2, (unsigned int)f & 0xffffff);
    }
    if (g) {
        GuPutCommand(16, ((unsigned int)g >> 8) & 0xf0000);
        GuPutCommand(1, (unsigned int)g & 0xffffff);
    }
    GuPutAndStall(6, (e << 18) | (d << 16) | (c << 8) | b);
}

/* @implements 0x117180 us f_117180
   WHAT IT DOES: Calls a list: command 18 when a is set, two address pairs for c and d, command 7, and records the return address in the call stack D_2828c0 before the base and return commands 16 and 9.
   HOW: D_2828c0[D_282940++] = current write pointer.
   WAITS: no
   entry: a, b, c, d; exit: none */
void f_117180(int a, int b, void *c, void *d)
{
    if (a)
        GuPutCommand(18, a);
    if (c) {
        GuPutCommand(16, ((unsigned int)c >> 8) & 0xf0000);
        GuPutCommand(2, (unsigned int)c & 0xffffff);
    }
    if (d) {
        GuPutCommand(16, ((unsigned int)d >> 8) & 0xf0000);
        GuPutCommand(1, (unsigned int)d & 0xffffff);
    }
    GuPutCommand(7, b);
    D_2828c0[D_282940++] = (int)D_282888->current;
    GuPutCommand(16, 0);
    GuPutCommand(9, 0);
}

/* @implements 0x117288 us GuEndObject
   WHAT IT DOES: sceGuEndObject: closes a bounding-box call; the call's return slot is rewritten to jump to the current write position.
   HOW: pops the saved position off the call stack D_2828c0, makes it the write pointer, writes base (16) and the command 9 with the address bits, restores the write pointer and tells the GE the new stall address.
   WAITS: no
   entry: none; exit: none */
void GuEndObject(void)
{
    unsigned int *cur = D_282888->current;
    D_282888->current = (unsigned int *)D_2828c0[D_282940 - 1];
    GuPutCommand(16, ((unsigned int)cur >> 8) & 0xf0000);
    GuPutCommand(9, (unsigned int)cur & 0xffffff);
    D_282888->current = cur;
    sceGeListUpdateStallAddr(D_282838[0], cur);
    D_282940--;
}

/* Two 2D sprite corners: texture u,v then screen x,y,z, as 16 bit values at unaligned addresses in the draw buffer. */
struct __attribute__((packed)) GuSpriteVert {
    unsigned short u, v, x, y, z;
};

/* @implements 0x11732c us f_11732c
   WHAT IT DOES: Draws one sprite as two 16 bit corner vertices (primitive 6, vertex type 0x800102: 16 bit texture and position, 2D). The second corner is the first plus the four extents in the current context's +60 array; flipU / flipV exchange the corners' u, v (1: u, 2: v, 3: both) and y, x and y, x (1: y, 2: x and y, 3: x).
   HOW: allocates 20 bytes in the draw buffer, fills them, swaps fields per the two flip arguments through a stack temporary, draws.
   WAITS: no
   entry: x, y, z, u, v, flipU, flipV; exit: none */
void f_11732c(int x, int y, int z, int u, int v, int flipU, int flipV)
{
    struct { unsigned short u, v, x, y; } t;
    struct GuSpriteVert *p = (struct GuSpriteVert *)f_115dec(20);
    unsigned short zz = z;

    p[0].u = u;
    p[0].v = v;
    p[0].x = x;
    p[0].y = y;
    p[0].z = zz;
    p[1].u = (unsigned short)D_282724[D_28288c].m60[0] + u;
    p[1].v = (unsigned short)D_282724[D_28288c].m60[1] + v;
    p[1].x = (unsigned short)D_282724[D_28288c].m60[2] + x;
    p[1].y = (unsigned short)D_282724[D_28288c].m60[3] + y;
    p[1].z = zz;
    switch (flipU) {
    case 0:
        break;
    case 1:
        t.u = p[0].u;
        p[0].u = p[1].u;
        p[1].u = t.u;
        break;
    case 2:
        t.v = p[0].v;
        p[0].v = p[1].v;
        p[1].v = t.v;
        break;
    case 3:
        t.u = p[0].u;
        t.v = p[0].v;
        p[0].u = p[1].u;
        p[0].v = p[1].v;
        p[1].u = t.u;
        p[1].v = t.v;
        break;
    }
    switch (flipV) {
    case 0:
        break;
    case 1:
        t.y = p[0].y;
        p[0].y = p[1].y;
        p[1].y = t.y;
        break;
    case 2:
        t.x = p[0].x;
        t.y = p[0].y;
        p[0].x = p[1].x;
        p[0].y = p[1].y;
        p[1].x = t.x;
        p[1].y = t.y;
        break;
    case 3:
        t.x = p[0].x;
        p[0].x = p[1].x;
        p[1].x = t.x;
        break;
    }
    f_116dfc(6, 0x800102, 2, 0, p);
}

/* @implements 0x117738 us f_117738
   WHAT IT DOES: Stores four values into the current GU context's array at +60.
   HOW: D_282724[D_28288c].m60[0..3] = a, b, c, d.
   WAITS: no
   entry: see the signature; exit: none */
void f_117738(int a, int b, int c, int d)
{
    struct GuContext *x = &D_282724[D_28288c];
    x->m60[0] = a;
    x->m60[1] = b;
    x->m60[2] = c;
    x->m60[3] = d;
}

/* @implements 0x1178a8 us f_1178a8
   WHAT IT DOES: Sets one field of the current GU context.
   HOW: D_282724 is the array of three 92 byte contexts, D_28288c the index of the current one.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1178a8(int v)
{
    D_282724[D_28288c].m76 = v;
}

/* @implements 0x1178d0 us f_1178d0
   WHAT IT DOES: Sets one field of the current GU context.
   HOW: as f_1178a8, field at +80.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1178d0(int v)
{
    D_282724[D_28288c].m80 = v;
}

/* @implements 0x1178f8 us f_1178f8
   WHAT IT DOES: Sets one field of the current GU context.
   HOW: as f_1178a8, field at +84.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1178f8(int v)
{
    D_282724[D_28288c].m84 = v;
}

/* One vertex of the clear rectangles (12 bytes): colour, then 16 bit screen x, y and depth. */
struct GuClearVert {
    unsigned int color;
    unsigned short x, y, z, pad;
};

/* @draft 0x117920 us GuClear
   NOTE: 30 words, all the one swap of saved registers: retail keeps the colour in s0 and the vertex pointer in s1, ours the reverse (global-alloc priority: v ranks above color in ours; declaration order does not change it).
   WHAT IT DOES: sceGuClear: clears the buffers named in the flags (bit 8 colour, 9 stencil, 10 depth) by drawing sprites in clear mode. The colour is the context's clear colour with its clear stencil value packed into the format's alpha bits; the depth is its clear depth.
   HOW: bit 4 (fast clear) draws sixteen vertices as 64 pixel wide strips, otherwise two vertices span the draw buffer (D_2828a0[6] by [7]). Clear mode is switched on with command 211 and off again afterwards.
   WAITS: no
   entry: flags; exit: none */
void GuClear(unsigned int flags)
{
    struct GuClearVert *v;
    unsigned int color = 0;
    int count;
    int *blk = D_2828a0;
    int fmt = blk[0];
    if (fmt == 3)
        color = (D_282724[D_28288c].m80 << 24) | (D_282724[D_28288c].m76 & 0xffffff);
    else if (fmt == 1)
        color = (D_282724[D_28288c].m80 << 31) | (D_282724[D_28288c].m76 & 0xffffff);
    else if (fmt == 2)
        color = (D_282724[D_28288c].m80 << 28) | (D_282724[D_28288c].m76 & 0xffffff);
    else if (fmt == 0)
        color = D_282724[D_28288c].m76 & 0xffffff;
    if (flags & 0x10) {
        int i;
        v = (struct GuClearVert *)f_115dec(192);
        count = 16;
        for (i = 0; i < 16; i++) {
            v[i].color = color;
            v[i].x = ((i / 2) + (i % 2)) << 6;
            v[i].y = (i % 2) * blk[7];
            v[i].z = D_282724[D_28288c].m84;
        }
    } else {
        v = (struct GuClearVert *)f_115dec(24);
        count = 2;
        v[0].color = color;
        v[0].x = 0;
        v[0].y = 0;
        v[0].z = D_282724[D_28288c].m84;
        v[1].color = color;
        v[1].x = blk[6];
        v[1].y = blk[7];
        v[1].z = D_282724[D_28288c].m84;
    }
    GuPutCommand(211, ((flags & 7) << 8) | 1);
    f_116dfc(6, 0x80011c, count, 0, v);
    GuPutCommand(211, 0);
}

/* @implements 0x117b98 us f_117b98
   WHAT IT DOES: Sets the draw buffer (sceGuDrawBuffer): format, address and width into the display block, a default depth buffer address and width when none was set, and sends commands 210, 156, 157, 158 and 159.
   HOW: the depth address defaults to the draw address plus height * width * 4.
   WAITS: no
   entry: a, b, c; exit: none */
void f_117b98(int a, int b, int c)
{
    int t = D_2828a0[4];
    D_2828a0[0] = a;
    D_2828a0[2] = b;
    D_2828a0[1] = c;
    if (!t) {
        if (D_2828a0[7])
            D_2828a0[4] = b + ((D_2828a0[7] * c) << 2);
    }
    if (!D_2828a0[5])
        D_2828a0[5] = c;
    GuPutCommand(210, a);
    GuPutCommand(156, D_2828a0[2] & 0xffffff);
    GuPutCommand(157, ((D_2828a0[2] & 0xff000000) >> 8) | c);
    GuPutCommand(158, D_2828a0[4] & 0xffffff);
    GuPutCommand(159, ((D_2828a0[4] & 0xff000000) >> 8) | D_2828a0[5]);
}

/* @implements 0x117c90 us f_117c90
   WHAT IT DOES: Sends GE commands 210, 156 and 157: one value, then an address split over two commands with a third value merged into the top part.
   HOW: address split: low 24 bits, then bits 24-31 shifted down to bit 16.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_117c90(int a, unsigned int b, int c)
{
    GuPutCommand(210, a);
    GuPutCommand(156, b & 0xffffff);
    GuPutCommand(157, ((b & 0xff000000) >> 8) | c);
}

/* @implements 0x117cf8 us f_117cf8
   WHAT IT DOES: Sets the two address words of the display block (D_2828a0 +16 and +20) and sends commands 158 and 159: the low 24 bits, then the top byte moved down 8 merged with the second word.
   HOW: the second word is only changed when it is zero or differs from b.
   WAITS: no
   entry: a, b; exit: none */
void f_117cf8(int a, int b)
{
    int t = D_2828a0[5];
    D_2828a0[4] = a;
    if (!t) {
        D_2828a0[5] = b;
        t = b;
    }
    if (t != b)
        D_2828a0[5] = b;
    GuPutCommand(158, D_2828a0[4] & 0xffffff);
    GuPutCommand(159, ((D_2828a0[4] & 0xff000000) >> 8) | D_2828a0[5]);
}

/* @implements 0x117d74 us f_117d74
   WHAT IT DOES: Sets the display size: stores width and height and the buffer offset in the display block, sets the scissor and the display mode, and shows the frame buffer when the display is on.
   HOW: the stride word (+4) is only changed when it is zero or differs from d.
   WAITS: no
   entry: w, h, c, d; exit: none */
void f_117d74(int w, int h, int c, int d)
{
    int t = D_2828a0[1];
    D_2828a0[6] = w;
    D_2828a0[7] = h;
    D_2828a0[3] = c;
    if (!t) {
        D_2828a0[1] = d;
        t = d;
    }
    if (t != d)
        D_2828a0[1] = d;
    GuScissor(0, 0, D_2828a0[6], D_2828a0[7]);
    sceDisplaySetMode(0, D_2828a0[6], D_2828a0[7]);
    if (D_282894 == 1)
        sceDisplaySetFrameBuf(D_282840 + D_2828a0[3], d, D_2828a0[0], 1);
}

/* @draft 0x117e34 us f_117e34
   NOTE: 100 against 104 bytes: retail passes the parameter itself as the address in the off case (a0 untouched), zeroes a1/a2 and sets a3 = 1
   before the branch and sets a3 = 1 again inside the on arm; ours emits one li a3. Cause not named.
   WHAT IT DOES: Switches the display on (non-zero) or off, through the frame buffer call; returns the previous setting.
   HOW: on: the frame buffer at D_282840 plus the offset in D_2828a0[3], with the width, pixel format of the display block; off: all zero.
   WAITS: no
   entry: on; exit: previous value of D_282894 */
int f_117e34(int on)
{
    int old;
    int addr = on, width = 0, format = 0;
    if (on) {
        addr = D_282840 + D_2828a0[3];
        width = D_2828a0[1];
        format = D_2828a0[0];
    }
    sceDisplaySetFrameBuf(addr, width, format, 1);
    old = D_282894;
    D_282894 = on;
    return old;
}

/* @implements 0x117e9c us f_117e9c
   WHAT IT DOES: Swaps the two display buffers (D_2828a0 +8 and +12), shows the new one when the display is on, flips D_282720 and returns the new +8.
   HOW: f_115aac first.
   WAITS: no
   entry: none; exit: D_2828a0[2] */
int f_117e9c(void)
{
    int t;
    f_115aac();
    t = D_2828a0[2];
    D_2828a0[2] = D_2828a0[3];
    D_2828a0[3] = t;
    if (D_282894 == 1)
        sceDisplaySetFrameBuf(D_282840 + t, D_2828a0[1], D_2828a0[0], 0);
    D_282720 = D_282720 == 0;
    return D_2828a0[2];
}

/* @implements 0x117f20 us f_117f20
   WHAT IT DOES: Sends commands 66, 67, 69 and 70 with floats made from four integers: c / 2, -d / 2, a and b.
   HOW: four GuPutFloatCommand calls.
   WAITS: no
   entry: a, b, c, d; exit: none */
void f_117f20(int a, int b, int c, int d)
{
    float x = (float)(c / 2);
    float y = (float)(-d / 2);
    float z = (float)a;
    float w = (float)b;
    GuPutFloatCommand(66, x);
    GuPutFloatCommand(67, y);
    GuPutFloatCommand(69, z);
    GuPutFloatCommand(70, w);
}

/* @draft 0x117fb4 us f_117fb4
   NOTE: same size; the order of the float set-up and the two context stores differs (retail interleaves the stores with the float chain). Cause not named.
   WHAT IT DOES: Sets a range (lo, hi) of the current context: stores the ends at +32 and +36, sends command 68 with the middle minus a, command 71 with the middle plus a context float, then 214 and 215 with the sorted ends.
   HOW: middle = (a + b) / 2 as a float.
   WAITS: no
   entry: a, b; exit: none */
void f_117fb4(int a, int b, int c)
{
    struct GuContext *x = &D_282724[D_28288c];
    float mid, d, e;
    int lo = a, hi = b;
    x->m0[8] = a;
    x->m0[9] = b;
    mid = (float)((a + b) / 2);
    d = mid - (float)a;
    if (a >= b) {
        lo = b;
        hi = a;
    }
    e = mid + (float)x->m0[10];
    GuPutFloatCommand(68, d);
    GuPutFloatCommand(71, e);
    GuPutCommand(214, lo);
    GuPutCommand(215, hi);
}

/* @draft 0x118080 us f_118080
   WHAT IT DOES: Stores a into the current context at +40 and calls f_117fb4 with the context's values at +32 and +36.
   HOW: indexes D_282724 by D_28288c.
   WAITS: no
   entry: a; exit: none */
void f_118080(int a)
{
    struct GuContext *x = &D_282724[D_28288c];
    x->m0[10] = a;
    f_117fb4(x->m0[8], x->m0[9], a);
}

/* @implements 0x1180c8 us GuOffset
   WHAT IT DOES: Sets the drawing offset (sceGuOffset): commands 76 and 77 take 12.4 fixed point.
   HOW: x and y shifted left by 4.
   WAITS: no
   entry: see the signature; exit: see the signature */
void GuOffset(int x, int y)
{
    int ox = x << 4;
    int oy = y << 4;
    GuPutCommand(76, ox);
    GuPutCommand(77, oy);
}

/* @implements 0x118104 us f_118104
   WHAT IT DOES: Sends GE command 54 with two bytes packed into its argument.
   HOW: a in bits 0-7, b in bits 8-15.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118104(int a, int b)
{
    GuPutCommand(54, (b << 8) | a);
}

/* @draft 0x118128 us f_118128
   NOTE: retail is a three way test chain (4, 2, 0) with li a0,55 repeated in the delay slots (84 bytes); the
   if chain is 72 bytes (if-converted), a switch 96. Source shape not found.
   WHAT IT DOES: Sends GE command 55 with a code for a mode value (4 -> 0, 2 -> 1, 0 -> 2); other values send nothing.
   HOW: compare chain.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118128(int a)
{
    int v;
    if (a == 4)
        v = 0;
    else if (a == 2)
        v = 1;
    else if (a == 0)
        v = 2;
    else
        return;
    GuPutCommand(55, v);
}

/* @implements 0x11817c us f_11817c
   WHAT IT DOES: Sends a 32 bit colour as two GE commands (92: RGB, 93: alpha).
   HOW: GE commands 92 and 93 take the colour's low 24 bits and its top byte.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_11817c(unsigned int c)
{
    GuPutCommand(92, c & 0xffffff);
    GuPutCommand(93, c >> 24);
}

/* @implements 0x1181c0 us f_1181c0
   WHAT IT DOES: Calls f_118200 with the first argument 7.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_1181c0(int a)
{
    f_118200(7, a);
}

/* @implements 0x1181e0 us f_1181e0
   WHAT IT DOES: Sends GE command 83 with an integer argument.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_1181e0(int a)
{
    GuPutCommand(83, a);
}

/* @implements 0x118200 us f_118200
   WHAT IT DOES: Sends colour commands chosen by the bits of flags: bit 0 commands 85 and 88 (low 24 bits, top byte), bit 1 command 86, bit 2 command 87 (low 24 bits).
   HOW: three tests.
   WAITS: no
   entry: flags, v; exit: none */
void f_118200(unsigned int flags, unsigned int v)
{
    if (flags & 1) {
        GuPutCommand(85, v & 0xffffff);
        GuPutCommand(88, v >> 24);
    }
    if (flags & 2)
        GuPutCommand(86, v & 0xffffff);
    if (flags & 4)
        GuPutCommand(87, v & 0xffffff);
}

/* @implements 0x1182b4 us f_1182b4
   WHAT IT DOES: Sends a 32 bit colour as two GE commands (85: RGB, 88: alpha).
   HOW: GE commands 85 and 88 take the colour's low 24 bits and its top byte.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1182b4(unsigned int c)
{
    GuPutCommand(85, c & 0xffffff);
    GuPutCommand(88, c >> 24);
}

/* @implements 0x1182f8 us f_1182f8
   WHAT IT DOES: Sends commands 84, 86, 85 and 87 with four 24 bit values.
   HOW: four GuPutCommand calls; the second and third values are swapped on the way.
   WAITS: no
   entry: a, b, c, d; exit: none */
void f_1182f8(int a, int b, int c, int d)
{
    GuPutCommand(84, a & 0xffffff);
    GuPutCommand(86, c & 0xffffff);
    GuPutCommand(85, b & 0xffffff);
    GuPutCommand(87, d & 0xffffff);
}

/* @implements 0x118380 us f_118380
   WHAT IT DOES: Sends GE command 91 with a float argument.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118380(float arg)
{
    GuPutFloatCommand(91, arg);
}

/* @draft 0x11839c us f_11839c
   NOTE: retail is a branch (bnez, li a0,155 duplicated in the delay slot and fall-through, 52 bytes); ours folds the test into sltiu (36 bytes). Source shape not found.
   WHAT IT DOES: Sends GE command 155 with 0 when a is set, else 1.
   HOW: conditional argument.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_11839c(int a)
{
    GuPutCommand(155, a ? 0 : 1);
}

/* @implements 0x1183d0 us f_1183d0
   WHAT IT DOES: Sends GE command 56 with an integer argument.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_1183d0(int a)
{
    GuPutCommand(56, a);
}

/* @draft 0x1183f0 us f_1183f0
   NOTE: 2 words: retail has move a1,zero before the beq and li a0,80 in its delay slot; ours the other way round.
   WHAT IT DOES: Sends GE command 80 with 1 when a is 1, else 0.
   HOW: conditional argument.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1183f0(int a)
{
    int v = 0;
    if (a == 1)
        v = 1;
    GuPutCommand(80, v);
}

/* @draft 0x118428 us f_118428
   NOTE: 156 against 176 bytes: retail keeps the table offset (s4), its base (s3) and the record (s0), then copies the record into s4 in the
   first call's delay slot and uses the copy for the last command; ours keeps one pointer. Cause not named.
   WHAT IT DOES: Sends three float arguments from p to the commands named by bytes 2, 3 and 4 of record i of the 16 byte table, then the command named by byte 1 with a 2 bit mode and a kind flag.
   HOW: kind 8 gives 2, kind 6 gives 1, else 0.
   WAITS: no
   entry: i, mode, kind, p; exit: none */
void f_118428(int i, int mode, int kind, float *p)
{
    struct GuRec16 *r = &D_1b3ca4[i];
    int m = mode & 3;
    int k;
    GuPutFloatCommand(r->b2, p[0]);
    GuPutFloatCommand(r->b3, p[1]);
    GuPutFloatCommand(r->b4, p[2]);
    k = (kind == 8) ? 2 : (kind == 6);
    GuPutCommand(r->b1, (m << 8) | k);
}

/* @implements 0x1184d8 us f_1184d8
   WHAT IT DOES: Sends GE command 94 with a one bit flag.
   HOW: a masked to bit 0.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1184d8(int a)
{
    GuPutCommand(94, a & 1);
}

/* @implements 0x1184fc us f_1184fc
   WHAT IT DOES: Sends three float arguments to the commands named by bytes 11, 12 and 13 of record i of a 16 byte table.
   HOW: three GuPutFloatCommand calls.
   WAITS: no
   entry: i, x, y, z; exit: none */
void f_1184fc(int i, float x, float y, float z)
{
    struct GuRec16 *r = &D_1b3ca4[i];
    GuPutFloatCommand(r->b11, x);
    GuPutFloatCommand(r->b12, y);
    GuPutFloatCommand(r->b13, z);
}

/* @implements 0x118560 us f_118560
   WHAT IT DOES: Sends five float arguments to the commands named by bytes 14, 15, 5, 6 and 7 of record i of the 16 byte table.
   HOW: five GuPutFloatCommand calls; the last three read p[0..2].
   WAITS: no
   entry: i, p, x, y; exit: none */
void f_118560(int i, float *p, float x, float y)
{
    struct GuRec16 *r = &D_1b3ca4[i];
    GuPutFloatCommand(r->b14, x);
    GuPutFloatCommand(r->b15, y);
    GuPutFloatCommand(r->b5, p[0]);
    GuPutFloatCommand(r->b6, p[1]);
    GuPutFloatCommand(r->b7, p[2]);
}

/* @implements 0x1185dc us f_1185dc
   WHAT IT DOES: Sends a 24 bit value v to the commands of record i of the 16 byte table that the bits of mode select (1: byte 8, 2: byte 9, 3: both, 4: byte 10, 6: bytes 9 and 10).
   HOW: switch over the mode.
   WAITS: no
   entry: i, mode, v; exit: none */
void f_1185dc(int i, int mode, int v)
{
    int w = v & 0xffffff;
    switch (mode) {
    case 1:
        GuPutCommand(D_1b3ca4[i].b8, w);
        break;
    case 2:
        GuPutCommand(D_1b3ca4[i].b9, w);
        break;
    case 3:
        GuPutCommand(D_1b3ca4[i].b8, w);
        GuPutCommand(D_1b3ca4[i].b9, w);
        break;
    case 4:
        GuPutCommand(D_1b3ca4[i].b10, w);
        break;
    case 6:
        GuPutCommand(D_1b3ca4[i].b9, w);
        GuPutCommand(D_1b3ca4[i].b10, w);
        break;
    }
}

/* @implements 0x1186c8 us f_1186c8
   WHAT IT DOES: Sets the clear-colour like pair: stores a in the current context at +88, sends command 194 with three packed bytes and command 195 with a, then refreshes.
   HOW: b << 16 | c << 8 | d.
   WAITS: no
   entry: a, b, c, d; exit: none */
void f_1186c8(int a, int b, int c, int d)
{
    D_282724[D_28288c].m88 = a;
    GuPutCommand(194, (b << 16) | (c << 8) | d);
    GuPutCommand(195, a);
    f_118a88();
}

/* @implements 0x118738 us f_118738
   WHAT IT DOES: Sends GE command 198 with two bytes packed into its argument.
   HOW: a in bits 0-7, b in bits 8-15.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118738(int a, int b)
{
    GuPutCommand(198, (b << 8) | a);
}

/* @implements 0x11875c us f_11875c
   WHAT IT DOES: Sets the low 16 bits of a context field from a and b (b in the upper byte), and sends command 201 with them merged into another field.
   HOW: field +48 = b << 8 | a; command 201 argument = field +44 | field +48.
   WAITS: no
   entry: a, b; exit: none */
void f_11875c(int a, int b)
{
    struct GuContext *x = &D_282724[D_28288c];
    int v = (b << 8) | a;
    int t = x->m0[11];
    x->m0[12] = v;
    GuPutCommand(201, t | v);
}

/* @implements 0x1187ac us f_1187ac
   WHAT IT DOES: Sends GE command 202 with a 24 bit argument.
   HOW: a masked to 24 bits.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1187ac(int a)
{
    GuPutCommand(202, a & 0xffffff);
}

/* @implements 0x1187d8 us f_1187d8
   WHAT IT DOES: Sends GE command 199 with two bytes packed into its argument.
   HOW: a in bits 0-7, b in bits 8-15.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1187d8(int a, int b)
{
    GuPutCommand(199, (b << 8) | a);
}

/* @implements 0x1187fc us f_1187fc
   WHAT IT DOES: Sends command 200 with a (low bits) and a signed byte scaled from the float f (f * 16, limited to -128..127) in bits 16 to 23.
   HOW: clamp then shift.
   WAITS: no
   entry: a, f; exit: none */
void f_1187fc(int a, float f)
{
    int v = (int)(f * 16.0f);
    if (v >= 128)
        v = 127;
    else if (v < -128)
        v = -128;
    GuPutCommand(200, (v << 16) | a);
}

/* @implements 0x118858 us f_118858
   WHAT IT DOES: Sets the low field of GE command 192 (kept in the current context at +56), sends it with the high field (+52), and sends command 193 with two more 2 bit fields.
   HOW: fields masked to 2 bits.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118858(int a, int b, int c)
{
    struct GuContext *x = &D_282724[D_28288c];
    int lo = a & 3;
    x->m56 = lo;
    GuPutCommand(192, x->m52 | lo);
    GuPutCommand(193, ((c & 3) << 8) | (b & 3));
}

/* @implements 0x1188d8 us f_1188d8
   WHAT IT DOES: Sets the high field of GE command 192 (kept in the current context at +52) and sends it with the low field (+56).
   HOW: a masked to 2 bits, shifted left by 8.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1188d8(int a)
{
    struct GuContext *c = &D_282724[D_28288c];
    int v = (a & 3) << 8;
    c->m52 = v;
    GuPutCommand(192, v | c->m56);
}

/* @implements 0x118928 us f_118928
   WHAT IT DOES: Sends GE command 204 with argument 0.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118928(void)
{
    GuPutCommand(204, 0);
}

/* @draft 0x118948 us f_118948
   NOTE: 1 word: retail issues `lui v0,0xf` before `srl s0,s0,8` for the upper-part computation, ours the reverse (sched1 tie, not worked out).
   WHAT IT DOES: Sends three commands whose numbers come from three eight entry tables indexed by i: a 24 bit value, an upper part merged with c, and the two highest-bit numbers of a and b packed; then refreshes.
   HOW: f_115a84 gives the highest set bit of a value.
   WAITS: no
   entry: i, a, b, c, d; exit: none */
void f_118948(int i, int a, int b, int c, int d)
{
    int p = f_115a84(a);
    int q = f_115a84(b);
    int hi = (d >> 8) & 0xf0000;
    GuPutCommand(D_1b3c44[i], d & 0xffffff);
    GuPutCommand(D_1b3c64[i], hi | c);
    GuPutCommand(D_1b3c84[i], (q << 8) | p);
    f_118a88();
}

/* @implements 0x118a20 us f_118a20
   WHAT IT DOES: Sends GE commands 72 and 73 with two float arguments.
   HOW: two calls.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118a20(float a, float b)
{
    GuPutFloatCommand(72, a);
    GuPutFloatCommand(73, b);
}

/* @implements 0x118a54 us f_118a54
   WHAT IT DOES: Sends GE commands 74 and 75 with two float arguments.
   HOW: two calls.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118a54(float a, float b)
{
    GuPutFloatCommand(74, a);
    GuPutFloatCommand(75, b);
}

/* @implements 0x118a88 us f_118a88
   WHAT IT DOES: Sends GE command 203 with the float 0.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118a88(void)
{
    GuPutFloatCommand(203, 0.0f);
}

/* @implements 0x118aa8 us f_118aa8
   WHAT IT DOES: Sends GE command 208 with a float argument.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118aa8(float arg)
{
    GuPutFloatCommand(208, arg);
}

/* @implements 0x118ac4 us f_118ac4
   WHAT IT DOES: Sends GE command 197 with four fields packed into its argument.
   HOW: a at bit 0, b at bit 2, c at bit 8, d at bit 16.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118ac4(int a, int b, int c, int d)
{
    GuPutCommand(197, (d << 16) | (c << 8) | (b << 2) | a);
}

/* @implements 0x118afc us f_118afc
   WHAT IT DOES: Sends GE commands 176, 177 and 196: an address split over two commands (low 24 bits, then bits 24-27 shifted down) and a second value.
   HOW: address split.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118afc(int a, unsigned int b)
{
    GuPutCommand(176, b & 0xffffff);
    GuPutCommand(177, (b >> 8) & 0xf0000);
    GuPutCommand(196, a);
}

/* @implements 0x118b64 us GuFog
   WHAT IT DOES: Sets the fog (sceGuFog): colour, the far plane and the reciprocal of the fog range.
   HOW: distance = far - near, inverted unless zero.
   WAITS: no
   entry: see the signature; exit: see the signature */
void GuFog(float near, float far, unsigned int color)
{
    float range = far - near;
    float distance = 0.0f;
    if (range != 0.0f)
        distance = 1.0f / range;
    GuPutCommand(207, color & 0xffffff);
    GuPutFloatCommand(205, far);
    GuPutFloatCommand(206, distance);
}

/* @implements 0x118bdc us f_118bdc
   WHAT IT DOES: Sends GE commands 216, 217 and 218: a 2 bit mode and two 24 bit values.
   HOW: three GuPutCommand calls.
   WAITS: no
   entry: a, b, c; exit: none */
void f_118bdc(int a, int b, int c)
{
    GuPutCommand(216, a & 3);
    GuPutCommand(217, b & 0xffffff);
    GuPutCommand(218, c & 0xffffff);
}

/* @implements 0x118c48 us f_118c48
   WHAT IT DOES: Sends GE command 219 with three bytes packed into its argument.
   HOW: b and c masked to a byte, a in bits 0-7.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118c48(int a, int b, int c)
{
    GuPutCommand(219, ((c & 0xff) << 16) | ((b & 0xff) << 8) | a);
}

/* @implements 0x118c80 us f_118c80
   WHAT IT DOES: Sends GE command 222 with an integer argument.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118c80(int a)
{
    GuPutCommand(222, a);
}

/* @implements 0x118ca0 us f_118ca0
   WHAT IT DOES: Sends GE command 231 with an integer argument.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118ca0(int a)
{
    GuPutCommand(231, a);
}

/* @implements 0x118cc0 us f_118cc0
   WHAT IT DOES: Sends a 32 bit colour as two GE commands (232: RGB, 233: alpha).
   HOW: GE commands 232 and 233 take the colour's low 24 bits and its top byte.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118cc0(unsigned int c)
{
    GuPutCommand(232, c & 0xffffff);
    GuPutCommand(233, c >> 24);
}

/* @implements 0x118d04 us f_118d04
   WHAT IT DOES: Sets the scissor like region of the current context (x, y, x + w - 1, y + h - 1) and, when the context's flag at +12 is set, sends commands 212 and 213 with the corners.
   HOW: y << 10 | x.
   WAITS: no
   entry: x, y, w, h; exit: none */
void f_118d04(int x, int y, int w, int h)
{
    struct GuContext *c = &D_282724[D_28288c];
    int x2 = x + w - 1;
    int y2 = y + h - 1;
    c->m0[4] = x;
    c->m0[5] = y;
    c->m0[6] = x2;
    c->m0[7] = y2;
    if (c->m0[3]) {
        GuPutCommand(212, (y << 10) | x);
        GuPutCommand(213, (y2 << 10) | x2);
    }
}

/* @implements 0x118da4 us f_118da4
   WHAT IT DOES: Sends GE command 220 with three bytes packed into its argument.
   HOW: as f_118c48.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118da4(int a, int b, int c)
{
    GuPutCommand(220, ((c & 0xff) << 16) | ((b & 0xff) << 8) | a);
}

/* @implements 0x118ddc us f_118ddc
   WHAT IT DOES: Sends GE command 230 with a four bit argument.
   HOW: a masked to 4 bits.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118ddc(int a)
{
    GuPutCommand(230, a & 0xf);
}

/* @implements 0x118e00 us f_118e00
   WHAT IT DOES: Sends GE command 221 with three bytes packed into its argument.
   HOW: a, b, c in bits 0-7, 8-15, 16-23.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118e00(int a, int b, int c)
{
    GuPutCommand(221, (c << 16) | (b << 8) | a);
}

/* @implements 0x118e30 us GuBlendFunc
   WHAT IT DOES: Sets the blend function (sceGuBlendFunc): operation, source and destination factors, and the two fixed colours.
   HOW: commands 223, 224, 225.
   WAITS: no
   entry: see the signature; exit: see the signature */
void GuBlendFunc(int op, int src, int dest, unsigned int srcfix, unsigned int destfix)
{
    GuPutCommand(223, (op << 8) | (dest << 4) | src);
    GuPutCommand(224, srcfix & 0xffffff);
    GuPutCommand(225, destfix & 0xffffff);
}

/* @implements 0x118ea8 us f_118ea8
   WHAT IT DOES: Loads a 4x3 matrix from a 4x4 float matrix into the GE: command 42 with the index times 12, then command 43 with the twelve floats.
   HOW: m[0..2], m[4..6], m[8..10], m[12..14].
   WAITS: no
   entry: i, m; exit: none */
void f_118ea8(int i, float *m)
{
    GuPutCommand(42, i * 12);
    GuPutFloatCommand(43, m[0]);
    GuPutFloatCommand(43, m[1]);
    GuPutFloatCommand(43, m[2]);
    GuPutFloatCommand(43, m[4]);
    GuPutFloatCommand(43, m[5]);
    GuPutFloatCommand(43, m[6]);
    GuPutFloatCommand(43, m[8]);
    GuPutFloatCommand(43, m[9]);
    GuPutFloatCommand(43, m[10]);
    GuPutFloatCommand(43, m[12]);
    GuPutFloatCommand(43, m[13]);
    GuPutFloatCommand(43, m[14]);
}

/* @implements 0x118f70 us f_118f70
   WHAT IT DOES: Sends GE command 44 + n with a float argument (a run of consecutive float registers).
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118f70(int n, float arg)
{
    GuPutFloatCommand(n + 44, arg);
}

/* @draft 0x118f8c us f_118f8c
   NOTE: 4 bytes short (328 against 332), 46 of 83 words differ: retail packs the 4 fmt 2 components with sra/sll pairs ((g>>4)<<4) where ours folds to andi 0xf0; the order of the component extraction and the copy of x (retail: move t6,a0 early, move t0,t6 after the b mask) are not reproduced.
   WHAT IT DOES: Queues the characters of a string for the debug text printer (flushed by f_115aac): each becomes an entry of 16 bytes with its screen position, colour (converted to the frame buffer's pixel format) and character minus 32. A newline returns x to its starting value and moves y down 8; each other character moves x right 8. Nothing is queued once the context's 1024 entries are full.
   HOW: the ABGR colour is packed to 565, 5551 or 4444 by the format at D_2828a0[0], or kept for 8888.
   WAITS: no
   entry: x, y, color (ABGR), s; exit: none */
void f_118f8c(int x, int y, unsigned int color, const char *s)
{
    int n = D_28a944[D_282720];
    struct GuDbgChar *e = D_282944[D_282720].chars;
    int cx;
    e += n;
    if (n < 1024) {
        int fmt = D_2828a0[0];
        int g = (color >> 8) & 0xff;
        int b = (color >> 16) & 0xff;
        int r, a;
        int c;
        cx = x;
        r = color & 0xff;
        a = (color >> 24) & 0xff;
        if (fmt == 0) {
            color = ((b >> 3) << 11) | ((g >> 2) << 5) | (r >> 3);
        } else if (fmt == 1) {
            color = ((a >> 7) << 15) | ((b >> 3) << 10) | ((g >> 3) << 5) | (r >> 3);
        } else if (fmt == 2) {
            color = ((a >> 4) << 12) | ((b >> 4) << 8) | ((g >> 4) << 4) | (r >> 4);
        }
        while ((c = *s) != 0) {
            if (c == 10) {
                cx = x;
                y += 8;
            } else {
                e->x = cx;
                n++;
                e->c = c - 32;
                cx += 8;
                e->y = y;
                e->color = color;
                e++;
            }
            s++;
        }
        D_28a944[D_282720] = n;
    }
}

/* @implements 0x1190d8 us f_1190d8
   WHAT IT DOES: Calls f_115aac.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_1190d8(void)
{
    f_115aac();
}

/* @draft 0x1190f4 us f_1190f4
   NOTE: retail reads/writes entry 0 through %lo off the lui and entry 1 through an addiu-formed base +4; ours forms the base for both (64 bytes, retail 60). Source shape not found.
   WHAT IT DOES: Replaces one of two saved values by index (1 or 4) and returns the old one (0 for any other index).
   HOW: D_282844 holds the two values.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_1190f4(int which, int v)
{
    int old = 0;
    if (which == 1) {
        old = D_282844[0];
        D_282844[0] = v;
    } else if (which == 4) {
        old = D_282844[1];
        D_282844[1] = v;
    }
    return old;
}

/* @implements 0x125028 us f_125028
   WHAT IT DOES: Library stub that returns 0.
   HOW: returns zero.
   WAITS: no
   entry: none; exit: 0 */
int f_125028(void)
{
    return 0;
}
