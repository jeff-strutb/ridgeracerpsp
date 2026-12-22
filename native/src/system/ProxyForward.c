/* The opcodes of a movie's scripts that only call the script machine's function of the same name, and
   those that do nothing: the machine's compiler never writes them. */
#include "swg/SwgContext.h"
#include "system/ReplayStream.h"

/* @from 0x1624f4 */
void ReplayOpSubtract(Replay *self)
{
    ASContextSubtract(self->target);
}

/* @from 0x16251c */
void ReplayOpMultiply(Replay *self)
{
    ASContextMultiply(self->target);
}

/* @from 0x162544 */
void ReplayOpDivide(Replay *self)
{
    ASContextDivide(self->target);
}

/* @from 0x16257c */
void ReplayOpAnd(Replay *self)
{
    ASContextAnd(self->target);
}

/* @from 0x1625a4 */
void ReplayOpOr(Replay *self)
{
    ASContextOr(self->target);
}

/* @from 0x1625cc */
void ReplayOpNot(Replay *self)
{
    ASContextNot(self->target);
}

/* @from 0x1625fc */
void ReplayOpStringLength(Replay *self)
{
    ASContextStringLength(self->target);
}

/* @from 0x162624 */
void ReplayOpStringExtract(Replay *self)
{
    ASContextStringExtract(self->target);
}

/* @from 0x16264c */
void ReplayOpPop(Replay *self)
{
    ASContextPop(self->target);
}

/* @from 0x162674 */
void ReplayOpToInteger(Replay *self)
{
    ASContextToInteger(self->target);
}

/* @from 0x16269c */
void ReplayOpGetVariable(Replay *self)
{
    ASContextGetVariable(self->target);
}

/* @from 0x1626c4 */
void ReplayOpSetVariable(Replay *self)
{
    ASContextSetVariable(self->target);
}

/* @from 0x162740 */
void ReplayOpCloneSprite(Replay *self)
{
    ASContextCloneSprite(self->target);
}

/* @from 0x162768 */
void ReplayOpRemoveSprite(Replay *self)
{
    ASContextRemoveSprite(self->target);
}

/* @from 0x162790 */
void ReplayOpTrace(Replay *self)
{
    ASContextTrace(self->target);
}

/* @from 0x1627b8 */
void ReplayOpStartDrag(Replay *self)
{
    ASContextStartDrag(self->target);
}

/* @from 0x1627f0 */
void ReplayOpRandomNumber(Replay *self)
{
    ASContextRandomNumber(self->target);
}

/* @from 0x162820 */
void ReplayOpCharToAscii(Replay *self)
{
    ASContextCharToAscii(self->target);
}

/* @from 0x162848 */
void ReplayOpAsciiToChar(Replay *self)
{
    ASContextAsciiToChar(self->target);
}

/* @from 0x162a98 */
void ReplayOpGetURL2(Replay *self)
{
    ASContextGetURL2(self->target);
}

/* @from 0x162c08 */
void ReplayOpDelete(Replay *self)
{
    ASContextDelete(self->target);
}

/* @from 0x162c30 */
void ReplayOpDelete2(Replay *self)
{
    ASContextDelete2(self->target);
}

/* @from 0x162c58
   With a value. */
void ReplayOpDefineLocal(Replay *self)
{
    ASContextDefineLocal(self->target, 1);
}

/* @from 0x162d1c */
void ReplayOpModulo(Replay *self)
{
    ASContextModulo(self->target);
}

/* @from 0x162d90
   Without one. */
void ReplayOpDefineLocal2(Replay *self)
{
    ASContextDefineLocal(self->target, 0);
}

/* @from 0x162db8 */
void ReplayOpInitArray(Replay *self)
{
    ASContextInitArray(self->target);
}

/* @from 0x162de0 */
void ReplayOpInitObject(Replay *self)
{
    ASContextInitObject(self->target);
}

/* @from 0x162e08 */
void ReplayOpTypeOf(Replay *self)
{
    ASContextTypeOf(self->target);
}

/* @from 0x162e30 */
void ReplayOpTargetPath(Replay *self)
{
    ASContextTargetPath(self->target);
}

/* @from 0x162e58 */
void ReplayOpEnumerate(Replay *self)
{
    ASContextEnumerate(self->target);
}

/* @from 0x162e80 */
void ReplayOpAdd2(Replay *self)
{
    ASContextAdd2(self->target);
}

/* @from 0x162ea8 */
void ReplayOpLess2(Replay *self)
{
    ASContextLess2(self->target);
}

/* @from 0x162ed0 */
void ReplayOpEquals2(Replay *self)
{
    ASContextEquals2(self->target);
}

/* @from 0x162ef8
   The machine has one function for both kinds of number. */
void ReplayOpToNumber(Replay *self)
{
    ASContextToInteger(self->target);
}

/* @from 0x162f20 */
void ReplayOpToString(Replay *self)
{
    ASContextToString(self->target);
}

/* @from 0x162f48 */
void ReplayOpPushDuplicate(Replay *self)
{
    ASContextPushDuplicate(self->target);
}

/* @from 0x162f70 */
void ReplayOpStackSwap(Replay *self)
{
    ASContextStackSwap(self->target);
}

/* @from 0x162f98 */
void ReplayOpGetMember(Replay *self)
{
    ASContextGetMember(self->target);
}

/* @from 0x162fc0 */
void ReplayOpSetMember(Replay *self)
{
    ASContextSetMember(self->target);
}

/* @from 0x162fe8 */
void ReplayOpIncrement(Replay *self)
{
    ASContextIncrement(self->target);
}

/* @from 0x163010 */
void ReplayOpDecrement(Replay *self)
{
    ASContextDecrement(self->target);
}

/* @from 0x1630d0 */
void ReplayOpBitAnd(Replay *self)
{
    ASContextBitAnd(self->target);
}

/* @from 0x1630f8 */
void ReplayOpBitOr(Replay *self)
{
    ASContextBitOr(self->target);
}

/* @from 0x163120 */
void ReplayOpBitXor(Replay *self)
{
    ASContextBitXor(self->target);
}

/* @from 0x163148 */
void ReplayOpBitLShift(Replay *self)
{
    ASContextBitLShift(self->target);
}

/* @from 0x163170 */
void ReplayOpBitRShift(Replay *self)
{
    ASContextBitRShift(self->target);
}

/* @from 0x163198 */
void ReplayOpBitURShift(Replay *self)
{
    ASContextBitURShift(self->target);
}

/* @from 0x1632d0 */
void ReplayOpInstanceOf(Replay *self)
{
    ASContextInstanceOf(self->target);
}

/* @from 0x1632f8 */
void ReplayOpEnumerate2(Replay *self)
{
    ASContextEnumerate2(self->target);
}

/* @from 0x163320 */
void ReplayOpStrictEquals(Replay *self)
{
    ASContextStrictEquals(self->target);
}

/* @from 0x163348 */
void ReplayOpGreater(Replay *self)
{
    ASContextGreater(self->target);
}

/* ---- the opcodes that do nothing ---- */

/* @from 0x1624cc */
void ReplayOpEmpty0b(Replay *self)
{
    (void)self;
}

/* @from 0x1624d4 */
void ReplayOpEmpty0c(Replay *self)
{
    (void)self;
}

/* @from 0x1624dc */
void ReplayOpEmpty0d(Replay *self)
{
    (void)self;
}

/* @from 0x1624e4 */
void ReplayOpEmpty0e(Replay *self)
{
    (void)self;
}

/* @from 0x1624ec */
void ReplayOpAdd(Replay *self)
{
    (void)self;
}

/* @from 0x16256c */
void ReplayOpEquals(Replay *self)
{
    (void)self;
}

/* @from 0x162574 */
void ReplayOpLess(Replay *self)
{
    (void)self;
}

/* @from 0x1625f4 */
void ReplayOpStringEquals(Replay *self)
{
    (void)self;
}

/* @from 0x162728 */
void ReplayOpStringAdd(Replay *self)
{
    (void)self;
}

/* @from 0x162730 */
void ReplayOpGetProperty(Replay *self)
{
    (void)self;
}

/* @from 0x162738 */
void ReplayOpSetProperty(Replay *self)
{
    (void)self;
}

/* @from 0x1627e0 */
void ReplayOpEndDrag(Replay *self)
{
    (void)self;
}

/* @from 0x1627e8 */
void ReplayOpStringLess(Replay *self)
{
    (void)self;
}

/* @from 0x162818 */
void ReplayOpMBStringLength(Replay *self)
{
    (void)self;
}

/* @from 0x1628c0 */
void ReplayOpMBStringExtract(Replay *self)
{
    (void)self;
}

/* @from 0x1628c8 */
void ReplayOpMBCharToAscii(Replay *self)
{
    (void)self;
}

/* @from 0x1628d0 */
void ReplayOpMBAsciiToChar(Replay *self)
{
    (void)self;
}

/* @from 0x1628d8 */
void ReplayOpEmpty31(Replay *self)
{
    (void)self;
}

/* @from 0x162b18 */
void ReplayOpCall(Replay *self)
{
    (void)self;
}

/* @from 0x163200 */
void ReplayOpConstantPool(Replay *self)
{
    (void)self;
}

/* @from 0x163370 */
void ReplayOpStringGreater(Replay *self)
{
    (void)self;
}

/* @from 0x163378 */
void ReplayOpExtends(Replay *self)
{
    (void)self;
}
