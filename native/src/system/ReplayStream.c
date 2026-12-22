/* The player of a movie's scripts. A script is a run of opcodes, each with its operands, ended by a
   0; most opcodes only call the script machine (ProxyForward.c), those here read operands, act on
   the clips, or move the place in the code. A script's address is its position in the movie's code. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "swg/SwgContext.h"
#include "system/ReplayStream.h"

/* By opcode; the table at 0x1d8510. */
const ReplayOp g_replayOps[REPLAY_OPS] = {
    NULL,
    ReplayOpPlay, ReplayOpStop, ReplayOpNextFrame, ReplayOpPrevFrame, ReplayOpGotoFrame, ReplayOpGotoLabel,
    ReplayOpSetTarget, ReplayOpSetRange, ReplayOpMovieCallFunction, ReplayOpMovieActionData,
    ReplayOpEmpty0b, ReplayOpEmpty0c, ReplayOpEmpty0d, ReplayOpEmpty0e, ReplayOpAdd, ReplayOpSubtract,
    ReplayOpMultiply, ReplayOpDivide, ReplayOpEquals, ReplayOpLess, ReplayOpAnd, ReplayOpOr, ReplayOpNot,
    ReplayOpStringEquals, ReplayOpStringLength, ReplayOpStringExtract, ReplayOpPop, ReplayOpToInteger,
    ReplayOpGetVariable, ReplayOpSetVariable, ReplayOpSetTargetByName, ReplayOpStringAdd,
    ReplayOpGetProperty, ReplayOpSetProperty, ReplayOpCloneSprite, ReplayOpRemoveSprite, ReplayOpTrace,
    ReplayOpStartDrag, ReplayOpEndDrag, ReplayOpStringLess, ReplayOpRandomNumber, ReplayOpMBStringLength,
    ReplayOpCharToAscii, ReplayOpAsciiToChar, ReplayOpGetTime, ReplayOpMBStringExtract,
    ReplayOpMBCharToAscii, ReplayOpMBAsciiToChar, ReplayOpEmpty31, ReplayOpPush, ReplayOpJump,
    ReplayOpGetURL2, ReplayOpIf, ReplayOpCall, ReplayOpGotoFrame2, ReplayOpDelete, ReplayOpDelete2,
    ReplayOpDefineLocal, ReplayOpCallFunction, ReplayOpReturn, ReplayOpModulo, ReplayOpNewObject,
    ReplayOpDefineLocal2, ReplayOpInitArray, ReplayOpInitObject, ReplayOpTypeOf, ReplayOpTargetPath,
    ReplayOpEnumerate, ReplayOpAdd2, ReplayOpLess2, ReplayOpEquals2, ReplayOpToNumber, ReplayOpToString,
    ReplayOpPushDuplicate, ReplayOpStackSwap, ReplayOpGetMember, ReplayOpSetMember, ReplayOpIncrement,
    ReplayOpDecrement, ReplayOpCallMethod, ReplayOpNewMethod, ReplayOpBitAnd, ReplayOpBitOr, ReplayOpBitXor,
    ReplayOpBitLShift, ReplayOpBitRShift, ReplayOpBitURShift, ReplayOpStoreRegister, ReplayOpConstantPool,
    ReplayOpBeginWith, ReplayOpDefineFunction, ReplayOpInstanceOf, ReplayOpEnumerate2, ReplayOpStrictEquals,
    ReplayOpGreater, ReplayOpStringGreater, ReplayOpExtends, ReplayOpEndFunction, ReplayOpEndWith,
};

/* @from 0x161df8
   Gives the player its movie, and the movie's script machine when it has scripts. */
void ReplayAttach(Replay *self, Movie *owner)
{
    self->owner = owner;
    self->target = owner->data->flags & SWG_HAS_SCRIPTS ? owner->context : NULL;
    if (self->target)
        ASContextStartMovie(self->target, owner);
}

/* @from 0x161e48
   Runs the script at start for a clip. */
void RunReplayScript(Replay *self, int start, MovieController *seed)
{
    self->seed = seed;
    self->provider = NULL;
    RunReplayFrom(self, start);
}

/* @from 0x161e6c
   Runs a button's script, for the clip the button is in. */
void RunReplayProviderScript(Replay *self, int start, ButtonController *button)
{
    self->seed = button->parent;
    self->provider = button;
    RunReplayFrom(self, start);
}

/* @from 0x161e94
   Calls a function of a clip by its name with one text, and writes its answer, at most size
   characters, to out. 0, or -1 when the clip has no such function. */
int PlayReplayStream(Replay *self, MovieController *seed, const char *name, const char *arg, char *out, int size)
{
    char *text;
    int start;

    self->seed = seed;
    self->handler = seed;
    self->provider = NULL;
    ASContextBeginActions(self->target, seed);
    start = ASContextEnterClipFunction(self->target, seed, name, arg);
    if (start < 0) {
        ASContextEndActions(self->target);
        return -1;
    }
    self->base = self->owner->data->code;
    self->cursor = self->base + start;
    RunReplayOps(self);
    text = ASContextGetTopText(self->target);
    strncpy(out, text ? text : "", (size_t)size);
    SwgHeapFree(text);
    ASContextEndActions(self->target);
    return 0;
}

/* @from 0x161fbc
   A key was let go: tells the scripts that listen. */
void ReplayKeyUp(Replay *self)
{
    if (self->target)
        ASContextKeyUp(self->target, self);
}

/* @from 0x161ff8
   A key was pressed. */
void ReplayKeyDown(Replay *self)
{
    if (self->target)
        ASContextKeyDown(self->target, self);
}

/* @from 0x162034
   Runs opcodes until the 0 that ends the script, or until one leaves the script. */
void RunReplayOps(Replay *self)
{
    while (self->cursor && *self->cursor) {
        uint8_t op = *self->cursor++;

        if (op >= REPLAY_OPS)           /* no opcode: the code is damaged, and there is no going on */
            break;
        g_replayOps[op](self);
    }
}

/* @from 0x1620ec
   Runs the script at start with the machine set to the clip. */
void RunReplayFrom(Replay *self, int start)
{
    if ((self->owner->data->flags & SWG_HAS_SCRIPTS) && !self->target)
        return;
    self->handler = self->seed;
    self->base = self->owner->data->code;
    self->cursor = self->base + start;
    if (self->target)
        ASContextBeginActions(self->target, self->seed);
    RunReplayOps(self);
    if (self->target)
        ASContextEndActions(self->target);
}

/* @from 0x162194
   Skips a number of 64 bits. The original answered with whatever its stack held; here it is 0. */
double ReadReplayDouble(const uint8_t **pp)
{
    *pp += 8;
    return 0.0;
}

/* @from 0x1621b4
   32 bits, the low byte first. */
int32_t ReadReplayInt(const uint8_t **pp)
{
    const uint8_t *p = *pp;

    *pp = p + 4;
    return (int32_t)(p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24);
}

/* @from 0x1621ec
   16 bits with a sign. */
int16_t ReadReplayShort(const uint8_t **pp)
{
    const uint8_t *p = *pp;

    *pp = p + 2;
    return (int16_t)(p[0] | p[1] << 8);
}

/* @from 0x162210
   8 bits with a sign. */
int8_t ReadReplayByte(const uint8_t **pp)
{
    return (int8_t)*(*pp)++;
}

/* ---- the clip ---- */

/* @from 0x162224 */
void ReplayOpPlay(Replay *self)
{
    if (self->handler)
        MovieController_Play(self->handler);
}

/* @from 0x162254 */
void ReplayOpStop(Replay *self)
{
    if (self->handler)
        MovieController_Stop(self->handler);
}

/* @from 0x162284 */
void ReplayOpNextFrame(Replay *self)
{
    if (self->handler)
        MovieController_NextFrame(self->handler);
}

/* @from 0x1622b4 */
void ReplayOpPrevFrame(Replay *self)
{
    if (self->handler)
        MovieController_PrevFrame(self->handler);
}

/* @from 0x1622e4 */
void ReplayOpGotoFrame(Replay *self)
{
    int v = ReadReplayInt(&self->cursor);

    if (self->handler)
        MovieController_GotoFrame(self->handler, v);
}

/* @from 0x162330 */
void ReplayOpGotoLabel(Replay *self)
{
    int v = ReadReplayInt(&self->cursor);

    if (self->handler)
        MovieController_GotoLabel(self->handler, v);
}

/* @from 0x16237c
   Goes to another clip along a path from the script's own: -2 is the parent, -1 the root, any
   other number a clip of that name, below the current one or, failing that, anywhere. A path that
   leads nowhere ends at the script's own clip. */
void ReplayOpSetTarget(Replay *self)
{
    enum { PATH_PARENT = -2, PATH_ROOT = -1 };
    int i, count = *self->cursor++;

    self->handler = self->seed;
    for (i = 0; i < count; i++) {
        int v = ReadReplayInt(&self->cursor);

        if (v == PATH_PARENT) {
            if (self->handler)
                self->handler = self->handler->parentClip;
        } else if (v == PATH_ROOT) {
            self->handler = self->owner->root;
        } else {
            if (self->handler)
                self->handler = MovieController_FindChild(self->handler, v, 1);
            if (!self->handler)
                self->handler = Movie_FindController(self->owner, v);
        }
    }
    if (!self->handler)
        self->handler = self->seed;
    if (self->target) {
        if (self->handler == self->seed)
            ASContextLeaveScope(self->target);
        else
            ASContextEnterClip(self->target, self->handler);
    }
}

/* @from 0x1626ec
   Goes to the clip whose name is on the stack, if there is one. */
void ReplayOpSetTargetByName(Replay *self)
{
    MovieController *clip = ASContextSetTarget2(self->target);

    if (clip)
        self->handler = clip;
}

/* @from 0x162870
   Pushes the movie's time in thousandths. */
void ReplayOpGetTime(Replay *self)
{
    ASContextPushInteger(self->target,
                         rr_f2i(self->owner->elapsed * 1000.0f / (float)self->owner->frameLength));
}

/* @from 0x1628e0
   Pushes values: a length in bytes, then each value after a byte that says what it is. */
void ReplayOpPush(Replay *self)
{
    const uint8_t **pp = &self->cursor;
    int length = ReadReplayShort(pp);
    const uint8_t *end = self->cursor + length;

    while (self->cursor < end) {
        switch ((uint8_t)ReadReplayByte(pp)) {
        case 0:
            ASContextPushConstant(self->target, ReadReplayInt(pp));
            break;
        case 1: {
            int32_t bits = ReadReplayInt(pp);
            float f;

            memcpy(&f, &bits, sizeof f);
            ASContextPushNumber(self->target, f);
            break;
        }
        case 2:
            ASContextPushNull(self->target);
            break;
        case 3:
            ASContextPushUndefined(self->target);
            break;
        case 4:
            ASContextPushRegister(self->target, ReadReplayByte(pp));
            break;
        case 5:
            ASContextPushBoolean(self->target, ReadReplayByte(pp) != 0);
            break;
        case 6:
            ASContextPushNumber(self->target, ReadReplayDouble(pp));
            break;
        case 7:
            ASContextPushInteger(self->target, ReadReplayInt(pp));
            break;
        }
    }
}

/* ---- the place in the code ---- */

/* @from 0x162a64
   Skips so many bytes, or goes back. */
void ReplayOpJump(Replay *self)
{
    int n = ReadReplayShort(&self->cursor);

    self->cursor += n;
}

/* @from 0x162ac0
   The same when what is on the stack is true. */
void ReplayOpIf(Replay *self)
{
    int n = ReadReplayShort(&self->cursor);

    if (ASContextPopBoolean(self->target))
        self->cursor += n;
}

/* @from 0x162b20
   Goes to the frame on the stack, plus an offset in modes 2 and 3, and plays on in modes 1 and 3. */
void ReplayOpGotoFrame2(Replay *self)
{
    int mode = ReadReplayByte(&self->cursor);
    int offset = mode == 2 || mode == 3 ? ReadReplayShort(&self->cursor) : 0;
    int frame = ASContextGotoFrame2(self->target);

    if (!self->handler)
        return;
    if (frame >= 0)
        MovieController_GotoFrame(self->handler, frame + offset);
    if (mode == 1 || mode == 3)
        MovieController_Play(self->handler);
}

static int Here(const Replay *self)
{
    return (int)(self->cursor - self->base);
}

/* @from 0x162c80
   Calls a function: the machine answers where the code goes on. */
void ReplayOpCallFunction(Replay *self)
{
    self->cursor = self->base + ASContextCallFunction(self->target, Here(self));
}

/* Goes back to the caller; without one the script ends. */
static void ReturnTo(Replay *self, int to)
{
    self->cursor = to == -1 ? NULL : self->base + to;
}

/* @from 0x162ccc
   Returns with the value on the stack. */
void ReplayOpReturn(Replay *self)
{
    ReturnTo(self, ASContextReturn(self->target, 1));
}

/* @from 0x162d44 */
void ReplayOpNewObject(Replay *self)
{
    self->cursor = self->base + ASContextNewObject(self->target, Here(self));
}

/* @from 0x163038 */
void ReplayOpCallMethod(Replay *self)
{
    self->cursor = self->base + ASContextCallMethod(self->target, Here(self));
}

/* @from 0x163084 */
void ReplayOpNewMethod(Replay *self)
{
    self->cursor = self->base + ASContextNewMethod(self->target, Here(self));
}

/* @from 0x1631c0
   Keeps what is on the stack in a register. */
void ReplayOpStoreRegister(Replay *self)
{
    ASContextStoreRegister(self->target, ReadReplayByte(&self->cursor));
}

/* @from 0x163208
   What is on the stack becomes the scope; the actions go to its clip. */
void ReplayOpBeginWith(Replay *self)
{
    self->handler = ASContextWith(self->target);
}

/* @from 0x163240
   Makes a function of the code behind this: its name, its parameters' names, and its length, which
   is skipped here. */
void ReplayOpDefineFunction(Replay *self)
{
    int name = ReadReplayInt(&self->cursor);
    int n = ReadReplayShort(&self->cursor);
    const uint8_t *params = self->cursor;

    self->cursor = params + n * 4;
    ASContextDefineFunction(self->target, Here(self) + 2, name, n, params);
    n = ReadReplayShort(&self->cursor);
    self->cursor += n;
}

/* ---- the movie ---- */

/* @from 0x163380
   This frame wants the item selector of that number. */
void ReplayOpSetRange(Replay *self)
{
    int id = ReadReplayInt(&self->cursor);

    Movie_SetSelector(self->owner, id, self->seed);
}

/* @from 0x1633b8
   Gives the game a command by its name. */
void ReplayOpMovieCallFunction(Replay *self)
{
    int name = ReadReplayInt(&self->cursor);

    Movie_CallFunction(self->owner, name, self->handler, self->provider);
}

/* @from 0x1633f4
   Hands the game a block of data. */
void ReplayOpMovieActionData(Replay *self)
{
    int n = ReadReplayInt(&self->cursor);
    const uint8_t *data = self->cursor;

    self->cursor += n;
    Movie_PassActionData(self->owner, data, self->handler, self->provider);
}

/* @from 0x163438
   The end of a function: returns without a value. */
void ReplayOpEndFunction(Replay *self)
{
    ReturnTo(self, ASContextReturn(self->target, 0));
}

/* @from 0x163488
   Leaves the scope; the actions go to the clip outside it. */
void ReplayOpEndWith(Replay *self)
{
    self->handler = ASContextLeaveScope(self->target);
}
