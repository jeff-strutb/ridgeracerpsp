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

/* @implements 0x1624f4 us f_1624f4
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 132.
   HOW: loads the target at +12, then its vtable slot 33, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_1624f4(Wrapper *self)
{
    return SLOT(self->target, 132)(self->target);
}

/* @implements 0x16251c us f_16251c
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 136.
   HOW: loads the target at +12, then its vtable slot 34, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_16251c(Wrapper *self)
{
    return SLOT(self->target, 136)(self->target);
}

/* @implements 0x162544 us f_162544
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 140.
   HOW: loads the target at +12, then its vtable slot 35, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162544(Wrapper *self)
{
    return SLOT(self->target, 140)(self->target);
}

/* @implements 0x16257c us f_16257c
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 188.
   HOW: loads the target at +12, then its vtable slot 47, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_16257c(Wrapper *self)
{
    return SLOT(self->target, 188)(self->target);
}

/* @implements 0x1625a4 us f_1625a4
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 192.
   HOW: loads the target at +12, then its vtable slot 48, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_1625a4(Wrapper *self)
{
    return SLOT(self->target, 192)(self->target);
}

/* @implements 0x1625cc us f_1625cc
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 204.
   HOW: loads the target at +12, then its vtable slot 51, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_1625cc(Wrapper *self)
{
    return SLOT(self->target, 204)(self->target);
}

/* @implements 0x1625fc us f_1625fc
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 272.
   HOW: loads the target at +12, then its vtable slot 68, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_1625fc(Wrapper *self)
{
    return SLOT(self->target, 272)(self->target);
}

/* @implements 0x162624 us f_162624
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 276.
   HOW: loads the target at +12, then its vtable slot 69, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162624(Wrapper *self)
{
    return SLOT(self->target, 276)(self->target);
}

/* @implements 0x16264c us f_16264c
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 96.
   HOW: loads the target at +12, then its vtable slot 24, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_16264c(Wrapper *self)
{
    return SLOT(self->target, 96)(self->target);
}

/* @implements 0x162674 us f_162674
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 216.
   HOW: loads the target at +12, then its vtable slot 54, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162674(Wrapper *self)
{
    return SLOT(self->target, 216)(self->target);
}

/* @implements 0x16269c us f_16269c
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 100.
   HOW: loads the target at +12, then its vtable slot 25, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_16269c(Wrapper *self)
{
    return SLOT(self->target, 100)(self->target);
}

/* @implements 0x1626c4 us f_1626c4
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 104.
   HOW: loads the target at +12, then its vtable slot 26, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_1626c4(Wrapper *self)
{
    return SLOT(self->target, 104)(self->target);
}

/* @implements 0x162740 us f_162740
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 28.
   HOW: loads the target at +12, then its vtable slot 7, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162740(Wrapper *self)
{
    return SLOT(self->target, 28)(self->target);
}

/* @implements 0x162768 us f_162768
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 32.
   HOW: loads the target at +12, then its vtable slot 8, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162768(Wrapper *self)
{
    return SLOT(self->target, 32)(self->target);
}

/* @implements 0x162790 us f_162790
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 212.
   HOW: loads the target at +12, then its vtable slot 53, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162790(Wrapper *self)
{
    return SLOT(self->target, 212)(self->target);
}

/* @implements 0x1627b8 us f_1627b8
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 300.
   HOW: loads the target at +12, then its vtable slot 75, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_1627b8(Wrapper *self)
{
    return SLOT(self->target, 300)(self->target);
}

/* @implements 0x1627f0 us f_1627f0
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 292.
   HOW: loads the target at +12, then its vtable slot 73, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_1627f0(Wrapper *self)
{
    return SLOT(self->target, 292)(self->target);
}

/* @implements 0x162820 us f_162820
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 280.
   HOW: loads the target at +12, then its vtable slot 70, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162820(Wrapper *self)
{
    return SLOT(self->target, 280)(self->target);
}

/* @implements 0x162848 us f_162848
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 284.
   HOW: loads the target at +12, then its vtable slot 71, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162848(Wrapper *self)
{
    return SLOT(self->target, 284)(self->target);
}

/* @implements 0x162a98 us f_162a98
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 296.
   HOW: loads the target at +12, then its vtable slot 74, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162a98(Wrapper *self)
{
    return SLOT(self->target, 296)(self->target);
}

/* @implements 0x162c08 us f_162c08
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 236.
   HOW: loads the target at +12, then its vtable slot 59, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162c08(Wrapper *self)
{
    return SLOT(self->target, 236)(self->target);
}

/* @implements 0x162c30 us f_162c30
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 240.
   HOW: loads the target at +12, then its vtable slot 60, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162c30(Wrapper *self)
{
    return SLOT(self->target, 240)(self->target);
}

/* @implements 0x162c58 us f_162c58
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 116.
   HOW: loads the target at +12, then its vtable slot 29, and calls it with the target with the constant 1 as the argument.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162c58(Wrapper *self)
{
    return SLOT1(self->target, 116)(self->target, 1);
}

/* @implements 0x162d1c us f_162d1c
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 144.
   HOW: loads the target at +12, then its vtable slot 36, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162d1c(Wrapper *self)
{
    return SLOT(self->target, 144)(self->target);
}

/* @implements 0x162d90 us f_162d90
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 116.
   HOW: loads the target at +12, then its vtable slot 29, and calls it with the target with the constant 0 as the argument.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162d90(Wrapper *self)
{
    return SLOT1(self->target, 116)(self->target, 0);
}

/* @implements 0x162db8 us f_162db8
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 264.
   HOW: loads the target at +12, then its vtable slot 66, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162db8(Wrapper *self)
{
    return SLOT(self->target, 264)(self->target);
}

/* @implements 0x162de0 us f_162de0
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 268.
   HOW: loads the target at +12, then its vtable slot 67, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162de0(Wrapper *self)
{
    return SLOT(self->target, 268)(self->target);
}

/* @implements 0x162e08 us f_162e08
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 224.
   HOW: loads the target at +12, then its vtable slot 56, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162e08(Wrapper *self)
{
    return SLOT(self->target, 224)(self->target);
}

/* @implements 0x162e30 us f_162e30
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 36.
   HOW: loads the target at +12, then its vtable slot 9, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162e30(Wrapper *self)
{
    return SLOT(self->target, 36)(self->target);
}

/* @implements 0x162e58 us f_162e58
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 120.
   HOW: loads the target at +12, then its vtable slot 30, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162e58(Wrapper *self)
{
    return SLOT(self->target, 120)(self->target);
}

/* @implements 0x162e80 us f_162e80
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 128.
   HOW: loads the target at +12, then its vtable slot 32, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162e80(Wrapper *self)
{
    return SLOT(self->target, 128)(self->target);
}

/* @implements 0x162ea8 us f_162ea8
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 180.
   HOW: loads the target at +12, then its vtable slot 45, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162ea8(Wrapper *self)
{
    return SLOT(self->target, 180)(self->target);
}

/* @implements 0x162ed0 us f_162ed0
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 172.
   HOW: loads the target at +12, then its vtable slot 43, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162ed0(Wrapper *self)
{
    return SLOT(self->target, 172)(self->target);
}

/* @implements 0x162ef8 us f_162ef8
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 216.
   HOW: loads the target at +12, then its vtable slot 54, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162ef8(Wrapper *self)
{
    return SLOT(self->target, 216)(self->target);
}

/* @implements 0x162f20 us f_162f20
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 220.
   HOW: loads the target at +12, then its vtable slot 55, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162f20(Wrapper *self)
{
    return SLOT(self->target, 220)(self->target);
}

/* @implements 0x162f48 us f_162f48
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 88.
   HOW: loads the target at +12, then its vtable slot 22, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162f48(Wrapper *self)
{
    return SLOT(self->target, 88)(self->target);
}

/* @implements 0x162f70 us f_162f70
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 92.
   HOW: loads the target at +12, then its vtable slot 23, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162f70(Wrapper *self)
{
    return SLOT(self->target, 92)(self->target);
}

/* @implements 0x162f98 us f_162f98
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 108.
   HOW: loads the target at +12, then its vtable slot 27, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162f98(Wrapper *self)
{
    return SLOT(self->target, 108)(self->target);
}

/* @implements 0x162fc0 us f_162fc0
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 112.
   HOW: loads the target at +12, then its vtable slot 28, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162fc0(Wrapper *self)
{
    return SLOT(self->target, 112)(self->target);
}

/* @implements 0x162fe8 us f_162fe8
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 196.
   HOW: loads the target at +12, then its vtable slot 49, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_162fe8(Wrapper *self)
{
    return SLOT(self->target, 196)(self->target);
}

/* @implements 0x163010 us f_163010
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 200.
   HOW: loads the target at +12, then its vtable slot 50, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_163010(Wrapper *self)
{
    return SLOT(self->target, 200)(self->target);
}

/* @implements 0x1630d0 us f_1630d0
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 148.
   HOW: loads the target at +12, then its vtable slot 37, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_1630d0(Wrapper *self)
{
    return SLOT(self->target, 148)(self->target);
}

/* @implements 0x1630f8 us f_1630f8
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 152.
   HOW: loads the target at +12, then its vtable slot 38, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_1630f8(Wrapper *self)
{
    return SLOT(self->target, 152)(self->target);
}

/* @implements 0x163120 us f_163120
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 156.
   HOW: loads the target at +12, then its vtable slot 39, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_163120(Wrapper *self)
{
    return SLOT(self->target, 156)(self->target);
}

/* @implements 0x163148 us f_163148
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 160.
   HOW: loads the target at +12, then its vtable slot 40, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_163148(Wrapper *self)
{
    return SLOT(self->target, 160)(self->target);
}

/* @implements 0x163170 us f_163170
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 164.
   HOW: loads the target at +12, then its vtable slot 41, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_163170(Wrapper *self)
{
    return SLOT(self->target, 164)(self->target);
}

/* @implements 0x163198 us f_163198
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 168.
   HOW: loads the target at +12, then its vtable slot 42, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_163198(Wrapper *self)
{
    return SLOT(self->target, 168)(self->target);
}

/* @implements 0x1632d0 us f_1632d0
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 244.
   HOW: loads the target at +12, then its vtable slot 61, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_1632d0(Wrapper *self)
{
    return SLOT(self->target, 244)(self->target);
}

/* @implements 0x1632f8 us f_1632f8
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 124.
   HOW: loads the target at +12, then its vtable slot 31, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_1632f8(Wrapper *self)
{
    return SLOT(self->target, 124)(self->target);
}

/* @implements 0x163320 us f_163320
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 176.
   HOW: loads the target at +12, then its vtable slot 44, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_163320(Wrapper *self)
{
    return SLOT(self->target, 176)(self->target);
}

/* @implements 0x163348 us f_163348
   WHAT IT DOES: forwards the call to the target's virtual method at vtable offset 184.
   HOW: loads the target at +12, then its vtable slot 46, and calls it with the target.
   WAITS: no
   entry: a0 = wrapper; exit: the target method's result */
extern "C" int f_163348(Wrapper *self)
{
    return SLOT(self->target, 184)(self->target);
}

/* The wrapper's slots that do nothing: 22 empty virtual methods of the object, each just a
   return. Their callers are the object's vtable and nothing in code. */

/* @implements 0x1624cc us f_1624cc
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1624cc(Wrapper *)
{
}

/* @implements 0x1624d4 us f_1624d4
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1624d4(Wrapper *)
{
}

/* @implements 0x1624dc us f_1624dc
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1624dc(Wrapper *)
{
}

/* @implements 0x1624e4 us f_1624e4
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1624e4(Wrapper *)
{
}

/* @implements 0x1624ec us f_1624ec
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1624ec(Wrapper *)
{
}

/* @implements 0x16256c us f_16256c
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_16256c(Wrapper *)
{
}

/* @implements 0x162574 us f_162574
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_162574(Wrapper *)
{
}

/* @implements 0x1625f4 us f_1625f4
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1625f4(Wrapper *)
{
}

/* @implements 0x162728 us f_162728
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_162728(Wrapper *)
{
}

/* @implements 0x162730 us f_162730
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_162730(Wrapper *)
{
}

/* @implements 0x162738 us f_162738
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_162738(Wrapper *)
{
}

/* @implements 0x1627e0 us f_1627e0
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1627e0(Wrapper *)
{
}

/* @implements 0x1627e8 us f_1627e8
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1627e8(Wrapper *)
{
}

/* @implements 0x162818 us f_162818
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_162818(Wrapper *)
{
}

/* @implements 0x1628c0 us f_1628c0
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1628c0(Wrapper *)
{
}

/* @implements 0x1628c8 us f_1628c8
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1628c8(Wrapper *)
{
}

/* @implements 0x1628d0 us f_1628d0
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1628d0(Wrapper *)
{
}

/* @implements 0x1628d8 us f_1628d8
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_1628d8(Wrapper *)
{
}

/* @implements 0x162b18 us f_162b18
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_162b18(Wrapper *)
{
}

/* @implements 0x163200 us f_163200
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_163200(Wrapper *)
{
}

/* @implements 0x163370 us f_163370
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_163370(Wrapper *)
{
}

/* @implements 0x163378 us f_163378
   WHAT IT DOES: an empty virtual method of the wrapper; does nothing.
   HOW: returns at once.
   WAITS: no
   entry: a0 = wrapper; exit: nothing
   (unreached: only the object's vtable refers to it) */
extern "C" void f_163378(Wrapper *)
{
}
