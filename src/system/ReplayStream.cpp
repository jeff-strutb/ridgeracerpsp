/* The stream replayer of the object at retail 0x161df8 to 0x1634c0 (object 447). It holds a
   recorded command stream (one opcode byte, then that command's arguments) and a target
   object at +12, and plays the stream back: each opcode is looked up in a table of pointers to
   member functions (g_replayOps), and the member reads its arguments from the cursor and calls
   the matching virtual method of the target. The wrapper's own forwarding methods are in
   ProxyForward.cpp (same object). */

/* The target the commands are played on. Only its vtable matters here: slot n (sn) is the
   method at byte offset 4 * n. Slot 2 adds a reference, 3 locks and 4 releases it. */
class Replay;
struct Node;
class Target {
public:
    virtual int s0();
    virtual int s1();
    virtual int s2();
    virtual int s3(Node *seed);
    virtual int s4();
    virtual int s5();
    virtual int s6();
    virtual int s7();
    virtual int s8();
    virtual int s9();
    virtual int s10();
    virtual int s11();
    virtual int s12();
    virtual int s13();
    virtual int s14(int v);

    virtual int s15(int v);
    virtual int s16();
    virtual int s17();
    virtual int s18(int v);
    virtual int s19(int v);
    virtual int s20(double d);
    virtual int s21(int v);
    virtual int s22();
    virtual int s23();
    virtual int s24();
    virtual int s25();
    virtual int s26();
    virtual int s27();
    virtual int s28();
    virtual int s29();
    virtual int s30();
    virtual int s31();
    virtual int s32();
    virtual int s33();
    virtual int s34();
    virtual int s35();
    virtual int s36();
    virtual int s37();
    virtual int s38();
    virtual int s39();
    virtual int s40();
    virtual int s41();
    virtual int s42();
    virtual int s43();
    virtual int s44();
    virtual int s45();
    virtual int s46();
    virtual int s47();
    virtual int s48();
    virtual int s49();
    virtual int s50();
    virtual int s51();
    virtual int s52();
    virtual int s53();
    virtual int s54();
    virtual int s55();
    virtual int s56();
    virtual int s57(int n);
    virtual int s58(int n);
    virtual int s59();
    virtual int s60();
    virtual int s61();
    virtual int s62(int off, int a, int n);
    virtual int s63(int n);
    virtual int s64(int n);
    virtual int s65(int mode);
    virtual int s66();
    virtual int s67();
    virtual int s68();
    virtual int s69();
    virtual int s70();
    virtual int s71();
    virtual int s72();
    virtual int s73();
    virtual int s74();
    virtual int s75();
    virtual void s76(Replay *r);
    virtual void s77(Replay *r);
    virtual int s78(Node *seed, int a2, int a3);
    virtual const char *s79();
};

struct OwnerInfo {
    int pad[10];
    unsigned flags; /* +40: bit 0 set when the owner's target is used */
};

/* The object that owns the replayer: its buffer, its info block and its target. */
struct Owner {
    int m0;
    float m4;
    char *buffer;       /* +8 */
    OwnerInfo *info;    /* +12 */
    int pad[54];
    Target *target;     /* +232 */
    int pad2[2];
    Node *root;         /* +244 */
    int pad3[3];
    int m260;
};

/* A node of the tree the commands walk: only its parent link (+20) is read here. */
struct Node {
    int pad[5];
    Node *parent;
};

typedef void (Replay::*Op)();

class Replay {
public:
    Owner *owner;           /* +0 */
    Node *seed;             /* +4 the node every command starts from */
    void *provider;         /* +8 */
    Target *target;         /* +12 */
    char *base;             /* +16 start of the command buffer */
    unsigned char *cursor;  /* +20 */
    Node *handler;          /* +24 the current node */
    void runOp();
};

extern Op g_replayOps[256];

extern "C" {
void RunReplayFrom(Replay *self, int len);
void RunReplayOps(Replay *self);
signed char ReadReplayByte(unsigned char **pp);
double ReadReplayDouble(unsigned char **pp);
short ReadReplayShort(unsigned char **pp);
int ReadReplayInt(unsigned char **pp);
void MovieControllerStop(Node *h);
void MovieControllerPlay(Node *h);
void MovieControllerGotoFrame(Node *h, int *p);
void MovieControllerNextFrame(Node *h);
void MovieControllerPrevFrame(Node *h);
void MovieControllerGotoLabel(Node *h, int *p);
void MovieSetRange(Owner *o, int v, Node *seed);
void f_15c104(Owner *o, int v, Node *handler, void *provider);
void f_15c13c(Owner *o, unsigned char *p, Node *handler, void *provider);
Node *f_15e168(Node *n, int id, int a);
Node *f_15bfe4(Owner *o, int id);
int strncpy_(char *d, const char *s, int n) __asm__("strncpy");
}

/* @draft 0x161df8 us f_161df8
   WHAT IT DOES: attaches the replayer to its owner: remembers the owner and, when the owner
   uses a target, takes the owner's target and adds a reference to it.
   HOW: stores the owner, reads bit 0 of the owner's info flags, copies the owner's target
   pointer when it is set (else 0), and calls the target's reference method (slot 2).
   WAITS: no
   entry: a0 = replayer, a1 = owner; exit: replayer's owner and target set
   Remaining difference: same words except register choice (retail keeps self in a3 for the
   first store and the target in v1; ours uses a0 and a2). Cause not found. */
extern "C" void f_161df8(Replay *self, Owner *owner)
{
    self->owner = owner;
    self->target = (owner->info->flags & 1) ? owner->target : 0;
    if (self->target)
        self->target->s2();
}

/* @implements 0x161e48 us RunReplayScript
   WHAT IT DOES: starts a replay: sets the handler seed, clears the provider and runs the
   buffer from offset len.
   HOW: stores a2 as the seed, zero as the provider, then calls RunReplayFrom(self, len).
   WAITS: no
   entry: a0 = replayer, a1 = start offset, a2 = seed; exit: stream played */
extern "C" void RunReplayScript(Replay *self, int len, Node *seed)
{
    self->seed = seed;
    self->provider = 0;
    RunReplayFrom(self, len);
}

/* @implements 0x161e6c us RunReplayProviderScript
   WHAT IT DOES: starts a replay taking its seed and provider from a provider object.
   HOW: stores the provider at +8 and its +32 field as the seed, then calls RunReplayFrom(self, len).
   WAITS: no
   entry: a0 = replayer, a1 = start offset, a2 = provider; exit: stream played */
struct Provider {
    int pad[8];
    Node *seed; /* +32 */
};

extern "C" void RunReplayProviderScript(Replay *self, int len, Provider *prov)
{
    self->seed = prov->seed;
    self->provider = prov;
    RunReplayFrom(self, len);
}

/* @draft 0x161e94 us PlayReplayStream
   WHAT IT DOES: asks the target to open a command stream and plays it: the target's slot 78
   returns the offset of the commands (or a negative error), the commands are run, and the
   target's name is copied out.
   HOW: stores a1 as seed and handler and clears the provider, locks the target (slot 3), calls
   slot 78 with a1..a3. On a negative result it unlocks the target (slot 4) and returns -1.
   Otherwise it sets the cursor to the owner's buffer plus the result, runs RunReplayOps, copies
   the target's name (slot 79) into out (or stores a NUL when there is no target), unlocks
   the target and returns 0.
   WAITS: no
   entry: a0 = replayer, a1 = seed, a2, a3 = open arguments, t0 = out, t1 = out size;
   exit: 0 or -1
   Remaining difference: only the final release call (error path): retail loads the method
   into a1 and moves a0 after it, ours moves a0 first. Cause not found. */
extern "C" int PlayReplayStream(Replay *self, Node *seed, int a2, int a3, char *out, int outlen)
{
    self->seed = seed;
    self->handler = seed;
    self->provider = 0;
    self->target->s3(seed);
    int r = self->target->s78(seed, a2, a3);
    if (r < 0) {
        self->target->s4();
        return -1;
    }
    char *buf = self->owner->buffer;
    self->cursor = (unsigned char *)(buf + r);
    self->base = buf;
    RunReplayOps(self);
    if (self->target)
        strncpy_(out, (const char *)self->target->s79(), outlen);
    else
        out[0] = 0;
    self->target->s4();
    return 0;
}

/* @implements 0x161fbc us ReplayKeyUp
   WHAT IT DOES: lets the target take over the replayer (slot 77), when there is a target.
   HOW: calls slot 77 of the target with the replayer as the argument.
   WAITS: no
   entry: a0 = replayer; exit: none */
extern "C" void ReplayKeyUp(Replay *self)
{
    if (self->target)
        self->target->s77(self);
}

/* @implements 0x161ff8 us ReplayKeyDown
   WHAT IT DOES: same as ReplayKeyUp with slot 76.
   WAITS: no
   entry: a0 = replayer; exit: target's result */
extern "C" void ReplayKeyDown(Replay *self)
{
    if (self->target)
        self->target->s76(self);
}

/* @implements 0x162034 us RunReplayOps
   WHAT IT DOES: runs the command stream from the cursor until its terminating zero byte.
   HOW: reads an opcode, advances the cursor past it, and calls the member function that the
   opcode selects from the table g_replayOps on the replayer.
   WAITS: no
   entry: a0 = replayer; exit: cursor at the terminator */
extern "C" void RunReplayOps(Replay *self)
{
    while (self->cursor && *self->cursor) {
        Op f = g_replayOps[*self->cursor++];
        (self->*f)();
    }
}

/* @draft 0x1620ec us RunReplayFrom
   WHAT IT DOES: points the replayer at the owner's buffer at offset len and runs it, with the
   target locked (slot 3) while it runs and released (slot 4) after.
   HOW: does nothing when the owner uses a target and the replayer has none. Else sets base,
   cursor and handler, locks the target, calls RunReplayOps and unlocks the target.
   WAITS: no
   entry: a0 = replayer, a1 = start offset; exit: stream played
   Remaining difference: same blocks; retail keeps the target in a3 and the offset in a1,
   ours puts the offset in a3 and the target in a2. Cause not found. */
extern "C" void RunReplayFrom(Replay *self, int len)
{
    Owner *o = self->owner;
    if ((o->info->flags & 1) && !self->target)
        return;
    self->base = o->buffer;
    self->cursor = (unsigned char *)(self->base + len);
    self->handler = self->seed;
    if (self->target)
        self->target->s3(self->seed);
    RunReplayOps(self);
    if (self->target)
        self->target->s4();
}

/* @draft 0x162194 us ReadReplayDouble
   WHAT IT DOES: skips 8 bytes of the stream and returns a double (read but never
   filled in).
   WAITS: no
   entry: a0 = pointer to the cursor; exit: v0:v1
   Remaining difference: retail loads the two words after the cursor store; with a volatile
   local ours loads them first. A plain local is optimised away, so how retail kept the
   stack slot is not known. */
extern "C" double ReadReplayDouble(unsigned char **pp)
{
    char v[8];
    *pp += 8;
    return *(double *)v;
}

/* @implements 0x1621b4 us ReadReplayInt
   WHAT IT DOES: reads a 32 bit little endian value from the stream and advances the cursor.
   WAITS: no
   entry: a0 = pointer to the cursor; exit: the value */
extern "C" int ReadReplayInt(unsigned char **pp)
{
    unsigned char *p = *pp;
    int v = p[0] | (p[1] << 8) | (p[2] << 16) | (p[3] << 24);
    *pp = p + 4;
    return v;
}

/* @implements 0x1621ec us ReadReplayShort
   WHAT IT DOES: reads a signed 16 bit little endian value from the stream and advances the
   cursor.
   WAITS: no
   entry: a0 = pointer to the cursor; exit: the value */
extern "C" short ReadReplayShort(unsigned char **pp)
{
    unsigned char *p = *pp;
    short v = p[0] | (p[1] << 8);
    *pp = p + 2;
    return v;
}

/* @implements 0x162210 us ReadReplayByte
   WHAT IT DOES: reads a signed byte from the stream and advances the cursor.
   WAITS: no
   entry: a0 = pointer to the cursor; exit: the value */
extern "C" signed char ReadReplayByte(unsigned char **pp)
{
    signed char *p = (signed char *)*pp;
    signed char v = *p;
    *pp = (unsigned char *)(p + 1);
    return v;
}

/* @implements 0x162224 us ReplayOpPlay
   WHAT IT DOES: passes the call on to the handler's MovieControllerPlay when there is a handler.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpPlay(Replay *self)
{
    if (self->handler)
        MovieControllerPlay(self->handler);
}

/* @implements 0x162254 us ReplayOpStop
   WHAT IT DOES: as ReplayOpPlay with MovieControllerStop.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpStop(Replay *self)
{
    if (self->handler)
        MovieControllerStop(self->handler);
}

/* @implements 0x162284 us ReplayOpNextFrame
   WHAT IT DOES: as ReplayOpPlay with MovieControllerNextFrame.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpNextFrame(Replay *self)
{
    if (self->handler)
        MovieControllerNextFrame(self->handler);
}

/* @implements 0x1622b4 us ReplayOpPrevFrame
   WHAT IT DOES: as ReplayOpPlay with MovieControllerPrevFrame.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpPrevFrame(Replay *self)
{
    if (self->handler)
        MovieControllerPrevFrame(self->handler);
}

/* @implements 0x1622e4 us ReplayOpGotoFrame
   WHAT IT DOES: reads a 32 bit value from the stream and hands it to the handler (MovieControllerGotoFrame).
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpGotoFrame(Replay *self)
{
    int v = ReadReplayInt(&self->cursor);
    if (self->handler)
        MovieControllerGotoFrame(self->handler, &v);
}

/* @implements 0x162330 us ReplayOpGotoLabel
   WHAT IT DOES: as ReplayOpGotoFrame with MovieControllerGotoLabel.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpGotoLabel(Replay *self)
{
    int v = ReadReplayInt(&self->cursor);
    if (self->handler)
        MovieControllerGotoLabel(self->handler, &v);
}

/* @draft 0x16237c us f_16237c
   WHAT IT DOES: follows a path of node ids: a count byte, then that many 32 bit ids. Id -2
   goes to the parent node, id -1 to the owner's root node, any other id to the child with
   that id (found, or made by the owner). After the path the target (slot 13 when the current
   node is the seed, else slot 10) is told.
   HOW: starts at the seed, loops over the ids moving the current node, falls back to the
   seed when the current node was lost, then calls the target.
   WAITS: no
   entry: a0 = replayer; exit: handler = the node reached
   Remaining difference: same operations; retail places the code after the loop first and the
   loop body after it (loop entered by a branch), ours keeps the loop inline. Cause not
   found. */
extern "C" void f_16237c(Replay *self)
{
    unsigned char count = *self->cursor++;
    if (count == 0) {
        self->handler = self->seed;
    } else {
        self->handler = self->seed;
        for (int n = count; n != 0; n--) {
            int v = ReadReplayInt(&self->cursor);
            if (v == -2) {
                if (self->handler)
                    self->handler = self->handler->parent;
            } else if (v == -1) {
                self->handler = self->owner->root;
            } else {
                if (self->handler)
                    self->handler = f_15e168(self->handler, v, 1);
                if (!self->handler)
                    self->handler = f_15bfe4(self->owner, v);
            }
        }
    }
    if (!self->handler)
        self->handler = self->seed;
    if (self->target) {
        if (self->handler == self->seed)
            self->target->s13();
        else
            self->target->s10();
    }
}

/* @implements 0x1626ec us ReplayOpSetTargetByName
   WHAT IT DOES: asks the target for a handler (slot 11) and takes it as the new handler when
   it returns one.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpSetTargetByName(Replay *self)
{
    Node *h = (Node *)self->target->s11();
    if (h)
        self->handler = h;
}

/* @draft 0x162870 us f_162870
   WHAT IT DOES: tells the target (slot 21) the owner's value scaled to 1000 ths:
   owner->m4 * 1000 / owner->m260, as an integer.
   WAITS: no
   entry: a0 = replayer
   Remaining difference: three register names (retail loads the vtable into v0 and the method
   into v1 after the constant load; ours uses v1 and v0). Cause not found. */
extern "C" void f_162870(Replay *self)
{
    self->target->s21((int)(self->owner->m4 * 1000.0f / self->owner->m260));
}

/* @implements 0x1628e0 us ReplayOpPush
   WHAT IT DOES: plays a block of simple value commands: a 16 bit length, then opcode bytes
   up to the end of the block. Each opcode passes one value read from the stream on to the
   target: 0 an int (slot 15), 1 a float widened to double (slot 20), 2 and 3 nothing
   (slots 16 and 17), 4 a byte (slot 18), 5 a byte as a flag (slot 19), 6 a double (slot 20),
   7 an int (slot 21). Other opcodes are skipped.
   HOW: a switch on the opcode below 8.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpPush(Replay *self)
{
    unsigned char **pp = &self->cursor;
    unsigned char *end = self->cursor + ReadReplayShort(pp);
    while (self->cursor < end) {
        unsigned char op = ReadReplayByte(pp);
        switch (op) {
        case 0:
            self->target->s15(ReadReplayInt(pp));
            break;
        case 1: {
            union {
                int i;
                float f;
            } u;
            u.i = ReadReplayInt(pp);
            double d = u.f;
            self->target->s20(d);
            break;
        }
        case 2:
            self->target->s16();
            break;
        case 3:
            self->target->s17();
            break;
        case 4:
            self->target->s18(ReadReplayByte(pp));
            break;
        case 5:
            self->target->s19(ReadReplayByte(pp) != 0);
            break;
        case 6:
            self->target->s20(ReadReplayDouble(pp));
            break;
        case 7:
            self->target->s21(ReadReplayInt(pp));
            break;
        }
    }
}

/* @implements 0x162a64 us ReplayOpJump
   WHAT IT DOES: skips a block: reads a 16 bit length and advances the cursor by it.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpJump(Replay *self)
{
    self->cursor += ReadReplayShort(&self->cursor);
}

/* @implements 0x162ac0 us ReplayOpIf
   WHAT IT DOES: reads a 16 bit length and skips that many bytes when the target (slot 52)
   says so.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpIf(Replay *self)
{
    int n = ReadReplayShort(&self->cursor);
    if (self->target->s52())
        self->cursor += n;
}

/* @draft 0x162b20 us f_162b20
   WHAT IT DOES: reads a mode byte (1 to 3) and, for modes 2 and 3, a 16 bit offset, asks the
   target (slot 72) for a value and, when it is not negative, hands the value plus the offset
   to the handler (MovieControllerGotoFrame); modes 1 and 3 then also call MovieControllerPlay on the handler.
   WAITS: no
   entry: a0 = replayer
   Remaining difference: same code, but retail keeps the offset in s3 and the flag in s2,
   ours has them the other way round. Cause not found. */
extern "C" void f_162b20(Replay *self)
{
    int off = 0;
    int flag = 0;
    switch (ReadReplayByte(&self->cursor)) {
    case 0:
        break;
    case 3:
        off = ReadReplayShort(&self->cursor);
        flag = 1;
        break;
    case 1:
        flag = 1;
        break;
    case 2:
        off = ReadReplayShort(&self->cursor);
        break;
    }
    int r = self->target->s72();
    if (self->handler) {
        if (r >= 0) {
            int v = r + off;
            MovieControllerGotoFrame(self->handler, &v);
        }
        if (flag)
            MovieControllerPlay(self->handler);
    }
}

/* @implements 0x162c80 us ReplayOpCallFunction
   WHAT IT DOES: lets the target (slot 63) consume the stream from the cursor: it gets the
   number of bytes already read from the buffer start and returns how far it got; the
   cursor becomes base + that.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpCallFunction(Replay *self)
{
    self->cursor = (unsigned char *)self->base +
        self->target->s63((char *)self->cursor - self->base);
}

/* @implements 0x162ccc us ReplayOpReturn
   WHAT IT DOES: seeks the target (slot 65, argument 1). A result of -1 clears the cursor,
   else the cursor becomes base + result.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpReturn(Replay *self)
{
    int r = self->target->s65(1);
    if (r == -1)
        self->cursor = 0;
    else
        self->cursor = (unsigned char *)self->base + r;
}

/* @implements 0x162d44 us ReplayOpNewObject
   WHAT IT DOES: as ReplayOpCallFunction with slot 57.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpNewObject(Replay *self)
{
    self->cursor = (unsigned char *)self->base +
        self->target->s57((char *)self->cursor - self->base);
}

/* @implements 0x163038 us ReplayOpCallMethod
   WHAT IT DOES: as ReplayOpCallFunction with slot 64.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpCallMethod(Replay *self)
{
    self->cursor = (unsigned char *)self->base +
        self->target->s64((char *)self->cursor - self->base);
}

/* @implements 0x163084 us ReplayOpNewMethod
   WHAT IT DOES: as ReplayOpCallFunction with slot 58.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpNewMethod(Replay *self)
{
    self->cursor = (unsigned char *)self->base +
        self->target->s58((char *)self->cursor - self->base);
}

/* @implements 0x1631c0 us ReplayOpStoreRegister
   WHAT IT DOES: reads a byte and passes it to the target (slot 14).
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpStoreRegister(Replay *self)
{
    int v = ReadReplayByte(&self->cursor);
    self->target->s14(v);
}

/* @implements 0x163208 us ReplayOpBeginWith
   WHAT IT DOES: takes the target's value from slot 12 as the handler.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpBeginWith(Replay *self)
{
    self->handler = (Node *)self->target->s12();
}

/* @draft 0x163240 us f_163240
   WHAT IT DOES: reads a 32 bit value and a 16 bit count, then skips count 32 bit words:
   hands the target (slot 62) the offset just past the words (plus 2), the value and the
   count, and then skips the 16 bit length that follows.
   WAITS: no
   entry: a0 = replayer
   Remaining difference: same operations; retail holds the old cursor in t0 and loads it
   before the base, ours uses v1 and loads it later. Cause not found. */
extern "C" void f_163240(Replay *self)
{
    int a = ReadReplayInt(&self->cursor);
    int n = ReadReplayShort(&self->cursor);
    self->cursor += n * 4;
    self->target->s62((char *)self->cursor - self->base + 2, a, n);
    self->cursor += ReadReplayShort(&self->cursor);
}

/* @implements 0x163380 us ReplayOpSetRange
   WHAT IT DOES: reads a 32 bit value and calls MovieSetRange with the owner, the value and the
   seed.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpSetRange(Replay *self)
{
    int v = ReadReplayInt(&self->cursor);
    MovieSetRange(self->owner, v, self->seed);
}

/* @implements 0x1633b8 us f_1633b8
   WHAT IT DOES: reads a 32 bit value and calls f_15c104 with the owner, the value, the
   handler and the provider.
   WAITS: no
   entry: a0 = replayer */
extern "C" void f_1633b8(Replay *self)
{
    int v = ReadReplayInt(&self->cursor);
    f_15c104(self->owner, v, self->handler, self->provider);
}

/* @implements 0x1633f4 us f_1633f4
   WHAT IT DOES: reads a 32 bit length, skips that many bytes and calls f_15c13c with the
   owner, the start of the skipped bytes, the handler and the provider.
   WAITS: no
   entry: a0 = replayer */
extern "C" void f_1633f4(Replay *self)
{
    int n = ReadReplayInt(&self->cursor);
    unsigned char *p = self->cursor;
    self->cursor = p + n;
    f_15c13c(self->owner, p, self->handler, self->provider);
}

/* @implements 0x163438 us ReplayOpEndFunction
   WHAT IT DOES: as ReplayOpReturn with argument 0.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpEndFunction(Replay *self)
{
    int r = self->target->s65(0);
    if (r == -1)
        self->cursor = 0;
    else
        self->cursor = (unsigned char *)self->base + r;
}

/* @implements 0x163488 us ReplayOpEndWith
   WHAT IT DOES: takes the target's value from slot 13 as the handler.
   WAITS: no
   entry: a0 = replayer */
extern "C" void ReplayOpEndWith(Replay *self)
{
    self->handler = (Node *)self->target->s13();
}
