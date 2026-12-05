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

int D_282940;
int D_282838;

int sceKernelSetEventFlag(int flag, unsigned int bits);
int sceGeListUpdateStallAddr(int list, void *stall);
int sceGeBreak(int mode, void *buf);
int sceGeContinue(void);
void GuPutCommand(int cmd, int arg);
void GuPutFloatCommand(int cmd, float arg);
void f_115aac(void);
void f_118200(int a, int b);
extern int D_282878[4];
extern int D_282898;
extern unsigned int D_28289c;
extern int D_282870;
extern int D_282874;
extern int D_28bcc0;
extern char D_28bd00[];
extern int D_28bca8[4];
int sceAudioChangeChannelConfig(int ch, int cfg);
int sceAudioGetChannelRestLen(int ch);
int __sceSasSetKeyOn(void *core, int voice);
int __sceSasSetKeyOff(void *core, int voice);
int __sceSasGetEnvelopeHeight(void *core, int voice);
int __sceSasRevType(void *core, int type);
int __sceSasGetEndFlag(void *core);
int __sceSasSetNoise(void *core, int voice, int v);
int sceKernelDeleteEventFlag(int flag);
int sceGeUnsetCallback(int id);
void f_1166d4(int a, int b);
void f_116898(int a, int b);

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

/* One 76 byte record of the table at D_28b7d4. */
struct GuRec76 {
    int m0[7];
    unsigned int m28;
    int m32[11];
};
extern struct GuRec76 D_28b7d4[8];
extern int D_282844[2];
extern int D_1d7e08;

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
    sceGeListUpdateStallAddr(D_282838, D_282888->current);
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

/* @implements 0x116404 us GuCallMode
   WHAT IT DOES: Sets the GU call mode.
   HOW: stores v in D_282898.
   WAITS: no
   entry: see the signature; exit: see the signature */
void GuCallMode(int v)
{
    D_282898 = v;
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

/* @implements 0x1165c4 us f_1165c4
   WHAT IT DOES: Returns how many bytes of the display list have been written.
   HOW: current minus start.
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_1165c4(void)
{
    return (int)D_282888->current - (int)D_282888->start;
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

/* @implements 0x1184d8 us f_1184d8
   WHAT IT DOES: Sends GE command 94 with a one bit flag.
   HOW: a masked to bit 0.
   WAITS: no
   entry: see the signature; exit: see the signature */
void f_1184d8(int a)
{
    GuPutCommand(94, a & 1);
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

/* @implements 0x118f70 us f_118f70
   WHAT IT DOES: Sends GE command 44 + n with a float argument (a run of consecutive float registers).
   HOW: one call.
   WAITS: no
   entry: see the signature; exit: none */
void f_118f70(int n, float arg)
{
    GuPutFloatCommand(n + 44, arg);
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

/* @draft 0x11954c us f_11954c
   NOTE: register allocation only: retail puts the table base in a2 and the 0x8044 hi in v0; ours reuses v0 for the base.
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

/* @draft 0x119ea0 us f_119ea0
   NOTE: structure and size match retail (early return of the error code, call inline); only the instruction
   order differs (retail schedules the flag load / table address first). Cause not found.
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

/* @draft 0x119edc us f_119edc
   NOTE: structure and size match retail (early return of the error code, call inline); only the instruction
   order differs (retail schedules the flag load / table address first). Cause not found.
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

/* @draft 0x11aeb0 us f_11aeb0
   NOTE: structure and size match retail (early return of the error code, call inline); only the instruction
   order differs (retail schedules the flag load / table address first). Cause not found.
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

/* @draft 0x11aeec us f_11aeec
   NOTE: structure and size match retail (early return of the error code, call inline); only the instruction
   order differs (retail schedules the flag load / table address first). Cause not found.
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

/* @draft 0x11b038 us f_11b038
   NOTE: structure and size match retail (early return of the error code, call inline); only the instruction
   order differs (retail schedules the flag load / table address first). Cause not found.
   WHAT IT DOES: Sets the noise parameter of a SAS voice.
   HOW: returns the error code 0x80420100 until the SAS core is set up (D_28bcc0).
   WAITS: no
   entry: see the signature; exit: see the signature */
int f_11b038(int voice, int v)
{
    int r = 0x80420100;
    if (D_28bcc0)
        r = __sceSasSetNoise(&D_28bd00, voice, v);
    return r;
}

/* @draft 0x11b1fc us f_11b1fc
   NOTE: structure and size match retail (early return of the error code, call inline); only the instruction
   order differs (retail schedules the flag load / table address first). Cause not found.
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

/* @draft 0x11b238 us f_11b238
   NOTE: structure and size match retail (early return of the error code, call inline); only the instruction
   order differs (retail schedules the flag load / table address first). Cause not found.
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

/* @draft 0x11b30c us f_11b30c
   NOTE: structure and size match retail (early return of the error code, call inline); only the instruction
   order differs (retail schedules the flag load / table address first). Cause not found.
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

int f_117fb4(int a, int b, int c);

/* @implements 0x125028 us f_125028
   WHAT IT DOES: Library stub that returns 0.
   HOW: returns zero.
   WAITS: no
   entry: none; exit: 0 */
int f_125028(void)
{
    return 0;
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

/* @draft 0x119cfc us f_119cfc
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
