/* Forwarding methods of the object at retail 0x161df8 to 0x1634c0 (object 447): a wrapper that
   holds a target object at offset 12 and passes each virtual call on to the same numbered
   virtual method of that target. Each forwarder loads the target, loads the target's vtable
   and calls the slot at the byte offset given in its header; the arguments are not touched,
   so whatever the caller passed in a1 to a3 and the stack reaches the target unchanged, and
   the target's result is returned as is. */

/* The wrapper: the target pointer sits at +12. */
struct Wrapper {
    int m0;
    int m4;
    int m8;
    struct Target *target;
};

/* The target's vtable is read directly: slot(off) is the function pointer at byte off. */
struct Target {
    char **vptr;
};

typedef int (*SlotFn)(Target *);
typedef int (*SlotFn1)(Target *, int);

#define SLOT(t, off) ((SlotFn)*(char **)((char *)(t)->vptr + (off)))
#define SLOT1(t, off) ((SlotFn1)*(char **)((char *)(t)->vptr + (off)))

/* @implements 0x1624f4 us ReplayOpSubtract
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 132.
   HOW: loads the target at +12, then its vtable slot 33, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpSubtract(Wrapper *self)
{
    return SLOT(self->target, 132)(self->target);
}

/* @implements 0x16251c us ReplayOpMultiply
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 136.
   HOW: loads the target at +12, then its vtable slot 34, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpMultiply(Wrapper *self)
{
    return SLOT(self->target, 136)(self->target);
}

/* @implements 0x162544 us ReplayOpDivide
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 140.
   HOW: loads the target at +12, then its vtable slot 35, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpDivide(Wrapper *self)
{
    return SLOT(self->target, 140)(self->target);
}

/* @implements 0x16257c us ReplayOpAnd
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 188.
   HOW: loads the target at +12, then its vtable slot 47, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpAnd(Wrapper *self)
{
    return SLOT(self->target, 188)(self->target);
}

/* @implements 0x1625a4 us ReplayOpOr
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 192.
   HOW: loads the target at +12, then its vtable slot 48, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpOr(Wrapper *self)
{
    return SLOT(self->target, 192)(self->target);
}

/* @implements 0x1625cc us ReplayOpNot
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 204.
   HOW: loads the target at +12, then its vtable slot 51, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpNot(Wrapper *self)
{
    return SLOT(self->target, 204)(self->target);
}

/* @implements 0x1625fc us ReplayOpStringLength
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 272.
   HOW: loads the target at +12, then its vtable slot 68, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpStringLength(Wrapper *self)
{
    return SLOT(self->target, 272)(self->target);
}

/* @implements 0x162624 us ReplayOpStringExtract
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 276.
   HOW: loads the target at +12, then its vtable slot 69, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpStringExtract(Wrapper *self)
{
    return SLOT(self->target, 276)(self->target);
}

/* @implements 0x16264c us ReplayOpPop
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 96.
   HOW: loads the target at +12, then its vtable slot 24, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpPop(Wrapper *self)
{
    return SLOT(self->target, 96)(self->target);
}

/* @implements 0x162674 us ReplayOpToInteger
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 216.
   HOW: loads the target at +12, then its vtable slot 54, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpToInteger(Wrapper *self)
{
    return SLOT(self->target, 216)(self->target);
}

/* @implements 0x16269c us ReplayOpGetVariable
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 100.
   HOW: loads the target at +12, then its vtable slot 25, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpGetVariable(Wrapper *self)
{
    return SLOT(self->target, 100)(self->target);
}

/* @implements 0x1626c4 us ReplayOpSetVariable
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 104.
   HOW: loads the target at +12, then its vtable slot 26, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpSetVariable(Wrapper *self)
{
    return SLOT(self->target, 104)(self->target);
}

/* @implements 0x162740 us ReplayOpCloneSprite
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 28.
   HOW: loads the target at +12, then its vtable slot 7, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpCloneSprite(Wrapper *self)
{
    return SLOT(self->target, 28)(self->target);
}

/* @implements 0x162768 us ReplayOpRemoveSprite
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 32.
   HOW: loads the target at +12, then its vtable slot 8, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpRemoveSprite(Wrapper *self)
{
    return SLOT(self->target, 32)(self->target);
}

/* @implements 0x162790 us ReplayOpTrace
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 212.
   HOW: loads the target at +12, then its vtable slot 53, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpTrace(Wrapper *self)
{
    return SLOT(self->target, 212)(self->target);
}

/* @implements 0x1627b8 us ReplayOpStartDrag
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 300.
   HOW: loads the target at +12, then its vtable slot 75, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpStartDrag(Wrapper *self)
{
    return SLOT(self->target, 300)(self->target);
}

/* @implements 0x1627f0 us ReplayOpRandomNumber
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 292.
   HOW: loads the target at +12, then its vtable slot 73, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpRandomNumber(Wrapper *self)
{
    return SLOT(self->target, 292)(self->target);
}

/* @implements 0x162820 us ReplayOpCharToAscii
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 280.
   HOW: loads the target at +12, then its vtable slot 70, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpCharToAscii(Wrapper *self)
{
    return SLOT(self->target, 280)(self->target);
}

/* @implements 0x162848 us ReplayOpAsciiToChar
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 284.
   HOW: loads the target at +12, then its vtable slot 71, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpAsciiToChar(Wrapper *self)
{
    return SLOT(self->target, 284)(self->target);
}

/* @implements 0x162a98 us ReplayOpGetURL2
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 296.
   HOW: loads the target at +12, then its vtable slot 74, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpGetURL2(Wrapper *self)
{
    return SLOT(self->target, 296)(self->target);
}

/* @implements 0x162c08 us ReplayOpDelete
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 236.
   HOW: loads the target at +12, then its vtable slot 59, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpDelete(Wrapper *self)
{
    return SLOT(self->target, 236)(self->target);
}

/* @implements 0x162c30 us ReplayOpDelete2
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 240.
   HOW: loads the target at +12, then its vtable slot 60, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpDelete2(Wrapper *self)
{
    return SLOT(self->target, 240)(self->target);
}

/* @implements 0x162c58 us ReplayOpDefineLocal
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 116.
   HOW: loads the target at +12, then its vtable slot 29, and calls it with the target with the constant 1 as the argument.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpDefineLocal(Wrapper *self)
{
    return SLOT1(self->target, 116)(self->target, 1);
}

/* @implements 0x162d1c us ReplayOpModulo
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 144.
   HOW: loads the target at +12, then its vtable slot 36, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpModulo(Wrapper *self)
{
    return SLOT(self->target, 144)(self->target);
}

/* @implements 0x162d90 us ReplayOpDefineLocal2
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 116.
   HOW: loads the target at +12, then its vtable slot 29, and calls it with the target with the constant 0 as the argument.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpDefineLocal2(Wrapper *self)
{
    return SLOT1(self->target, 116)(self->target, 0);
}

/* @implements 0x162db8 us ReplayOpInitArray
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 264.
   HOW: loads the target at +12, then its vtable slot 66, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpInitArray(Wrapper *self)
{
    return SLOT(self->target, 264)(self->target);
}

/* @implements 0x162de0 us ReplayOpInitObject
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 268.
   HOW: loads the target at +12, then its vtable slot 67, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpInitObject(Wrapper *self)
{
    return SLOT(self->target, 268)(self->target);
}

/* @implements 0x162e08 us ReplayOpTypeOf
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 224.
   HOW: loads the target at +12, then its vtable slot 56, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpTypeOf(Wrapper *self)
{
    return SLOT(self->target, 224)(self->target);
}

/* @implements 0x162e30 us ReplayOpTargetPath
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 36.
   HOW: loads the target at +12, then its vtable slot 9, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpTargetPath(Wrapper *self)
{
    return SLOT(self->target, 36)(self->target);
}

/* @implements 0x162e58 us ReplayOpEnumerate
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 120.
   HOW: loads the target at +12, then its vtable slot 30, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpEnumerate(Wrapper *self)
{
    return SLOT(self->target, 120)(self->target);
}

/* @implements 0x162e80 us ReplayOpAdd2
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 128.
   HOW: loads the target at +12, then its vtable slot 32, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpAdd2(Wrapper *self)
{
    return SLOT(self->target, 128)(self->target);
}

/* @implements 0x162ea8 us ReplayOpLess2
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 180.
   HOW: loads the target at +12, then its vtable slot 45, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpLess2(Wrapper *self)
{
    return SLOT(self->target, 180)(self->target);
}

/* @implements 0x162ed0 us ReplayOpEquals2
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 172.
   HOW: loads the target at +12, then its vtable slot 43, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpEquals2(Wrapper *self)
{
    return SLOT(self->target, 172)(self->target);
}

/* @implements 0x162ef8 us ReplayOpToNumber
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 216.
   HOW: loads the target at +12, then its vtable slot 54, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpToNumber(Wrapper *self)
{
    return SLOT(self->target, 216)(self->target);
}

/* @implements 0x162f20 us ReplayOpToString
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 220.
   HOW: loads the target at +12, then its vtable slot 55, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpToString(Wrapper *self)
{
    return SLOT(self->target, 220)(self->target);
}

/* @implements 0x162f48 us ReplayOpPushDuplicate
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 88.
   HOW: loads the target at +12, then its vtable slot 22, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpPushDuplicate(Wrapper *self)
{
    return SLOT(self->target, 88)(self->target);
}

/* @implements 0x162f70 us ReplayOpStackSwap
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 92.
   HOW: loads the target at +12, then its vtable slot 23, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpStackSwap(Wrapper *self)
{
    return SLOT(self->target, 92)(self->target);
}

/* @implements 0x162f98 us ReplayOpGetMember
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 108.
   HOW: loads the target at +12, then its vtable slot 27, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpGetMember(Wrapper *self)
{
    return SLOT(self->target, 108)(self->target);
}

/* @implements 0x162fc0 us ReplayOpSetMember
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 112.
   HOW: loads the target at +12, then its vtable slot 28, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpSetMember(Wrapper *self)
{
    return SLOT(self->target, 112)(self->target);
}

/* @implements 0x162fe8 us ReplayOpIncrement
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 196.
   HOW: loads the target at +12, then its vtable slot 49, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpIncrement(Wrapper *self)
{
    return SLOT(self->target, 196)(self->target);
}

/* @implements 0x163010 us ReplayOpDecrement
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 200.
   HOW: loads the target at +12, then its vtable slot 50, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpDecrement(Wrapper *self)
{
    return SLOT(self->target, 200)(self->target);
}

/* @implements 0x1630d0 us ReplayOpBitAnd
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 148.
   HOW: loads the target at +12, then its vtable slot 37, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpBitAnd(Wrapper *self)
{
    return SLOT(self->target, 148)(self->target);
}

/* @implements 0x1630f8 us ReplayOpBitOr
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 152.
   HOW: loads the target at +12, then its vtable slot 38, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpBitOr(Wrapper *self)
{
    return SLOT(self->target, 152)(self->target);
}

/* @implements 0x163120 us ReplayOpBitXor
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 156.
   HOW: loads the target at +12, then its vtable slot 39, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpBitXor(Wrapper *self)
{
    return SLOT(self->target, 156)(self->target);
}

/* @implements 0x163148 us ReplayOpBitLShift
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 160.
   HOW: loads the target at +12, then its vtable slot 40, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpBitLShift(Wrapper *self)
{
    return SLOT(self->target, 160)(self->target);
}

/* @implements 0x163170 us ReplayOpBitRShift
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 164.
   HOW: loads the target at +12, then its vtable slot 41, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpBitRShift(Wrapper *self)
{
    return SLOT(self->target, 164)(self->target);
}

/* @implements 0x163198 us ReplayOpBitURShift
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 168.
   HOW: loads the target at +12, then its vtable slot 42, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpBitURShift(Wrapper *self)
{
    return SLOT(self->target, 168)(self->target);
}

/* @implements 0x1632d0 us ReplayOpInstanceOf
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 244.
   HOW: loads the target at +12, then its vtable slot 61, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpInstanceOf(Wrapper *self)
{
    return SLOT(self->target, 244)(self->target);
}

/* @implements 0x1632f8 us ReplayOpEnumerate2
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 124.
   HOW: loads the target at +12, then its vtable slot 31, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpEnumerate2(Wrapper *self)
{
    return SLOT(self->target, 124)(self->target);
}

/* @implements 0x163320 us ReplayOpStrictEquals
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 176.
   HOW: loads the target at +12, then its vtable slot 44, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpStrictEquals(Wrapper *self)
{
    return SLOT(self->target, 176)(self->target);
}

/* @implements 0x163348 us ReplayOpGreater
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 184.
   HOW: loads the target at +12, then its vtable slot 46, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int ReplayOpGreater(Wrapper *self)
{
    return SLOT(self->target, 184)(self->target);
}

/* The wrapper's slots that do nothing: 22 empty virtual methods of the object, each just a
   return. Their callers are the object's vtable and nothing in code. */

/* @implements 0x1624cc us ReplayOpEmpty0b
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpEmpty0b(Wrapper *)
{
}

/* @implements 0x1624d4 us ReplayOpEmpty0c
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpEmpty0c(Wrapper *)
{
}

/* @implements 0x1624dc us ReplayOpEmpty0d
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpEmpty0d(Wrapper *)
{
}

/* @implements 0x1624e4 us ReplayOpEmpty0e
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpEmpty0e(Wrapper *)
{
}

/* @implements 0x1624ec us ReplayOpAdd
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpAdd(Wrapper *)
{
}

/* @implements 0x16256c us ReplayOpEquals
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpEquals(Wrapper *)
{
}

/* @implements 0x162574 us ReplayOpLess
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpLess(Wrapper *)
{
}

/* @implements 0x1625f4 us ReplayOpStringEquals
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpStringEquals(Wrapper *)
{
}

/* @implements 0x162728 us ReplayOpStringAdd
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpStringAdd(Wrapper *)
{
}

/* @implements 0x162730 us ReplayOpGetProperty
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpGetProperty(Wrapper *)
{
}

/* @implements 0x162738 us ReplayOpSetProperty
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpSetProperty(Wrapper *)
{
}

/* @implements 0x1627e0 us ReplayOpEndDrag
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpEndDrag(Wrapper *)
{
}

/* @implements 0x1627e8 us ReplayOpStringLess
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpStringLess(Wrapper *)
{
}

/* @implements 0x162818 us ReplayOpMBStringLength
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpMBStringLength(Wrapper *)
{
}

/* @implements 0x1628c0 us ReplayOpMBStringExtract
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpMBStringExtract(Wrapper *)
{
}

/* @implements 0x1628c8 us ReplayOpMBCharToAscii
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpMBCharToAscii(Wrapper *)
{
}

/* @implements 0x1628d0 us ReplayOpMBAsciiToChar
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpMBAsciiToChar(Wrapper *)
{
}

/* @implements 0x1628d8 us ReplayOpEmpty31
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpEmpty31(Wrapper *)
{
}

/* @implements 0x162b18 us ReplayOpCall
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpCall(Wrapper *)
{
}

/* @implements 0x163200 us ReplayOpConstantPool
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpConstantPool(Wrapper *)
{
}

/* @implements 0x163370 us ReplayOpStringGreater
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpStringGreater(Wrapper *)
{
}

/* @implements 0x163378 us ReplayOpExtends
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void ReplayOpExtends(Wrapper *)
{
}
