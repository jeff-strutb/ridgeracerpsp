/* ReplayStream.h: the opcodes of a movie's scripts. (ReplayStream.cpp and ProxyForward.cpp; the
 * player itself, Replay, and the functions a movie calls are in swg/Swg.h.)
 *
 * Most opcodes only call the script machine's function of the same name (swg/SwgContext.h). */
#ifndef SYSTEM_REPLAYSTREAM_H
#define SYSTEM_REPLAYSTREAM_H

#include "swg/Swg.h"

typedef void (*ReplayOp)(Replay *self);
enum { REPLAY_OPS = 100 };
extern const ReplayOp g_replayOps[REPLAY_OPS];  /* written out in ReplayStream.c, from the table at
                                                   0x1d8510; entry 0 is NULL */

void RunReplayOps(Replay *self);
void RunReplayFrom(Replay *self, int start);
double  ReadReplayDouble(const uint8_t **pp);
int32_t ReadReplayInt(const uint8_t **pp);
int16_t ReadReplayShort(const uint8_t **pp);
int8_t  ReadReplayByte(const uint8_t **pp);

/* ReplayStream.c */
void ReplayOpPlay(Replay *self);
void ReplayOpStop(Replay *self);
void ReplayOpNextFrame(Replay *self);
void ReplayOpPrevFrame(Replay *self);
void ReplayOpGotoFrame(Replay *self);
void ReplayOpGotoLabel(Replay *self);
void ReplayOpSetTarget(Replay *self);
void ReplayOpSetTargetByName(Replay *self);
void ReplayOpGetTime(Replay *self);
void ReplayOpPush(Replay *self);
void ReplayOpJump(Replay *self);
void ReplayOpIf(Replay *self);
void ReplayOpGotoFrame2(Replay *self);
void ReplayOpCallFunction(Replay *self);
void ReplayOpReturn(Replay *self);
void ReplayOpNewObject(Replay *self);
void ReplayOpCallMethod(Replay *self);
void ReplayOpNewMethod(Replay *self);
void ReplayOpStoreRegister(Replay *self);
void ReplayOpBeginWith(Replay *self);
void ReplayOpDefineFunction(Replay *self);
void ReplayOpSetRange(Replay *self);
void ReplayOpMovieCallFunction(Replay *self);
void ReplayOpMovieActionData(Replay *self);
void ReplayOpEndFunction(Replay *self);
void ReplayOpEndWith(Replay *self);

/* ProxyForward.c */
void ReplayOpSubtract(Replay *self);
void ReplayOpMultiply(Replay *self);
void ReplayOpDivide(Replay *self);
void ReplayOpAnd(Replay *self);
void ReplayOpOr(Replay *self);
void ReplayOpNot(Replay *self);
void ReplayOpStringLength(Replay *self);
void ReplayOpStringExtract(Replay *self);
void ReplayOpPop(Replay *self);
void ReplayOpToInteger(Replay *self);
void ReplayOpGetVariable(Replay *self);
void ReplayOpSetVariable(Replay *self);
void ReplayOpCloneSprite(Replay *self);
void ReplayOpRemoveSprite(Replay *self);
void ReplayOpTrace(Replay *self);
void ReplayOpStartDrag(Replay *self);
void ReplayOpRandomNumber(Replay *self);
void ReplayOpCharToAscii(Replay *self);
void ReplayOpAsciiToChar(Replay *self);
void ReplayOpGetURL2(Replay *self);
void ReplayOpDelete(Replay *self);
void ReplayOpDelete2(Replay *self);
void ReplayOpDefineLocal(Replay *self);
void ReplayOpModulo(Replay *self);
void ReplayOpDefineLocal2(Replay *self);
void ReplayOpInitArray(Replay *self);
void ReplayOpInitObject(Replay *self);
void ReplayOpTypeOf(Replay *self);
void ReplayOpTargetPath(Replay *self);
void ReplayOpEnumerate(Replay *self);
void ReplayOpAdd2(Replay *self);
void ReplayOpLess2(Replay *self);
void ReplayOpEquals2(Replay *self);
void ReplayOpToNumber(Replay *self);
void ReplayOpToString(Replay *self);
void ReplayOpPushDuplicate(Replay *self);
void ReplayOpStackSwap(Replay *self);
void ReplayOpGetMember(Replay *self);
void ReplayOpSetMember(Replay *self);
void ReplayOpIncrement(Replay *self);
void ReplayOpDecrement(Replay *self);
void ReplayOpBitAnd(Replay *self);
void ReplayOpBitOr(Replay *self);
void ReplayOpBitXor(Replay *self);
void ReplayOpBitLShift(Replay *self);
void ReplayOpBitRShift(Replay *self);
void ReplayOpBitURShift(Replay *self);
void ReplayOpInstanceOf(Replay *self);
void ReplayOpEnumerate2(Replay *self);
void ReplayOpStrictEquals(Replay *self);
void ReplayOpGreater(Replay *self);
void ReplayOpEmpty0b(Replay *self);
void ReplayOpEmpty0c(Replay *self);
void ReplayOpEmpty0d(Replay *self);
void ReplayOpEmpty0e(Replay *self);
void ReplayOpAdd(Replay *self);
void ReplayOpEquals(Replay *self);
void ReplayOpLess(Replay *self);
void ReplayOpStringEquals(Replay *self);
void ReplayOpStringAdd(Replay *self);
void ReplayOpGetProperty(Replay *self);
void ReplayOpSetProperty(Replay *self);
void ReplayOpEndDrag(Replay *self);
void ReplayOpStringLess(Replay *self);
void ReplayOpMBStringLength(Replay *self);
void ReplayOpMBStringExtract(Replay *self);
void ReplayOpMBCharToAscii(Replay *self);
void ReplayOpMBAsciiToChar(Replay *self);
void ReplayOpEmpty31(Replay *self);
void ReplayOpCall(Replay *self);
void ReplayOpConstantPool(Replay *self);
void ReplayOpStringGreater(Replay *self);
void ReplayOpExtends(Replay *self);

#endif
