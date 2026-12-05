/* The GU library (retail 0x1158d8 to 0x131018, the part that is not libc/libm): the GE command
   list builder the game links in from the SDK. It keeps the current display list (D_282888:
   start and write pointer), a GuSettings block of callbacks and a state bit mask, and writes GE
   commands as words (command byte in the top 8 bits). The functions are the SDK's sceGu* family
   in the order they were linked. */

/* The GE display list being built: start of the buffer and the next word to write. */
struct GuList {
    unsigned int *start;
    unsigned int *current;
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
int D_282898;
int D_28289c;
int D_282940;
int D_282838;

int sceKernelSetEventFlag(int flag, unsigned int bits);
int sceGeListUpdateStallAddr(int list, void *stall);
int sceGeBreak(int mode, void *buf);
int sceGeContinue(void);
void f_115984(int cmd, int arg);
void f_115a08(int cmd, float arg);
void f_115aac(void);
void f_118200(int a, int b);
void f_12937c(int a, int b);
extern int D_282878[4];
extern int D_282870;
extern int D_282874;
extern int D_28bcc0;
int sceKernelDeleteEventFlag(int flag);
int sceGeUnsetCallback(int id);
void f_1166d4(int a, int b);
void f_116898(int a, int b);

/* One GU context: 92 bytes, three of them at D_282724. */
struct GuContext {
    int m0[19];
    int m76;
    int m80;
    int m84;
    int m88;
};
extern struct GuContext D_282724[3];
extern int D_1d7e08;

/* @implements 0x1158d8 us f_1158d8
   WHAT IT DOES: GE signal callback: logs the signal id and tells the waiting thread.
   HOW: stores the 16 bit id in the 16 entry history ring (signed modulo, as written), calls the
   user's signal handler if there is one, then sets bit 1 of the settings' event flag.
   WAITS: no
   entry: id = signal id, s = the GuSettings passed when the callback was registered; exit: none */
void f_1158d8(int id, struct GuSettings *s)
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

/* @implements 0x115954 us f_115954
   WHAT IT DOES: GE finish callback: calls the user's finish handler if there is one.
   HOW: s->fin(id & 0xffff) when set.
   WAITS: no
   entry: id = finish id, s = the GuSettings; exit: none */
void f_115954(int id, struct GuSettings *s)
{
    if (s->fin)
        s->fin(id & 0xffff);
}

/* @draft 0x115984 us f_115984
   NOTE: 10 of 12 words differ, register allocation only: retail keeps the list pointer in a3, the
   mask in a2 and the shifted command in v0; ours a2, v1 and a0. Not explained.
   WHAT IT DOES: Appends one GE command word to the display list.
   HOW: (cmd << 24) | (arg & 0xffffff) at the write pointer, which then moves on by one word.
   WAITS: no
   entry: cmd = command byte, arg = 24 bit argument; exit: none */
void f_115984(int cmd, int arg)
{
    struct GuList *l = D_282888;
    unsigned int *p = l->current;
    unsigned int c = cmd << 24;
    *p++ = c | (arg & 0xffffff);
    l->current = p;
}

/* @implements 0x1159b4 us f_1159b4
   WHAT IT DOES: Appends a GE command word and, when drawing is not held back, lets the GE run up
   to the new end of the list.
   HOW: f_115984, then sceGeListUpdateStallAddr(D_282890..., current) unless D_282940 or D_28288c.
   WAITS: no
   entry: cmd, arg as f_115984; exit: none */
void f_1159b4(int cmd, int arg)
{
    f_115984(cmd, arg);
    if (D_282940)
        return;
    if (D_28288c)
        return;
    sceGeListUpdateStallAddr(D_282838, D_282888->current);
}

/* @implements 0x115db4 us f_115db4
   WHAT IT DOES: Forwards a command and a float argument to f_115a08 unchanged.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_115db4(int cmd, float arg)
{
    f_115a08(cmd, arg);
}

/* @implements 0x115dd0 us f_115dd0
   WHAT IT DOES: Forwards a command and an integer argument to f_115984 unchanged.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_115dd0(int cmd, int arg)
{
    f_115984(cmd, arg);
}

/* @implements 0x115f60 us f_115f60
   WHAT IT DOES: Shuts the GE callback down: deletes the event flag and unregisters the GE callback.
   HOW: two calls.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_115f60(void)
{
    sceKernelDeleteEventFlag(D_282870);
    sceGeUnsetCallback(D_282874);
}

/* @implements 0x11648c us f_11648c
   WHAT IT DOES: Breaks the GE list in execution (sceGuBreak): mode, and the library's 16 byte break buffer.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_11648c(int mode)
{
    sceGeBreak(mode, D_282878);
}

/* @implements 0x1164ac us f_1164ac
   WHAT IT DOES: Resumes the GE after a break (sceGuContinue).
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_1164ac(void)
{
    sceGeContinue();
}

/* @implements 0x116a74 us f_116a74
   WHAT IT DOES: Picks one of two routines by whether b is non-zero.
   HOW: pass-through of both arguments.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_116a74(int a, int b)
{
    if (!b)
        f_116898(a, b);
    else
        f_1166d4(a, b);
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

/* @implements 0x118104 us f_118104
   WHAT IT DOES: Sends GE command 54 with two bytes packed into its argument.
   HOW: a in bits 0-7, b in bits 8-15.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118104(int a, int b)
{
    f_115984(54, (b << 8) | a);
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
    f_115984(83, a);
}

/* @implements 0x118380 us f_118380
   WHAT IT DOES: Sends GE command 91 with a float argument.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118380(float arg)
{
    f_115a08(91, arg);
}

/* @implements 0x1183d0 us f_1183d0
   WHAT IT DOES: Sends GE command 56 with an integer argument.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_1183d0(int a)
{
    f_115984(56, a);
}

/* @implements 0x1184d8 us f_1184d8
   WHAT IT DOES: Sends GE command 94 with a one bit flag.
   HOW: a masked to bit 0.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1184d8(int a)
{
    f_115984(94, a & 1);
}

/* @implements 0x118738 us f_118738
   WHAT IT DOES: Sends GE command 198 with two bytes packed into its argument.
   HOW: a in bits 0-7, b in bits 8-15.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118738(int a, int b)
{
    f_115984(198, (b << 8) | a);
}

/* @implements 0x1187ac us f_1187ac
   WHAT IT DOES: Sends GE command 202 with a 24 bit argument.
   HOW: a masked to 24 bits.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1187ac(int a)
{
    f_115984(202, a & 0xffffff);
}

/* @implements 0x1187d8 us f_1187d8
   WHAT IT DOES: Sends GE command 199 with two bytes packed into its argument.
   HOW: a in bits 0-7, b in bits 8-15.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1187d8(int a, int b)
{
    f_115984(199, (b << 8) | a);
}

/* @implements 0x118928 us f_118928
   WHAT IT DOES: Sends GE command 204 with argument 0.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118928(void)
{
    f_115984(204, 0);
}

/* @implements 0x118a88 us f_118a88
   WHAT IT DOES: Sends GE command 203 with the float 0.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118a88(void)
{
    f_115a08(203, 0.0f);
}

/* @implements 0x118aa8 us f_118aa8
   WHAT IT DOES: Sends GE command 208 with a float argument.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118aa8(float arg)
{
    f_115a08(208, arg);
}

/* @implements 0x118c80 us f_118c80
   WHAT IT DOES: Sends GE command 222 with an integer argument.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118c80(int a)
{
    f_115984(222, a);
}

/* @implements 0x118ca0 us f_118ca0
   WHAT IT DOES: Sends GE command 231 with an integer argument.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118ca0(int a)
{
    f_115984(231, a);
}

/* @implements 0x118ddc us f_118ddc
   WHAT IT DOES: Sends GE command 230 with a four bit argument.
   HOW: a masked to 4 bits.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118ddc(int a)
{
    f_115984(230, a & 0xf);
}

/* @implements 0x118e00 us f_118e00
   WHAT IT DOES: Sends GE command 221 with three bytes packed into its argument.
   HOW: a, b, c in bits 0-7, 8-15, 16-23.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_118e00(int a, int b, int c)
{
    f_115984(221, (c << 16) | (b << 8) | a);
}

/* @implements 0x118f70 us f_118f70
   WHAT IT DOES: Sends GE command 44 + n with a float argument (a run of consecutive float registers).
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118f70(int n, float arg)
{
    f_115a08(n + 44, arg);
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

/* @draft 0x11b4ec us f_11b4ec
   NOTE: retail returns through a0 (ori a0 / move a0,zero / move v0,a0, 40 bytes); ours is 44 bytes
   with the return value in v0 and a branch-likely. Not explained.
   WHAT IT DOES: Takes the "busy" flag: returns 0 and clears it if it was 1, else the error code 0x80420100.
   HOW: compare with 1, clear on a match.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b4ec(void)
{
    int r = 0x80420100;
    if (D_28bcc0 == 1) {
        D_28bcc0 = 0;
        r = 0;
    }
    return r;
}

/* @implements 0x125954 us f_125954
   WHAT IT DOES: Calls f_12937c with a second argument of 0.
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_125954(int a)
{
    f_12937c(a, 0);
}
