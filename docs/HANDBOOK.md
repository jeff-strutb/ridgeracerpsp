# Handbook

What matching this compiler has taught, one rule per finding, each with its evidence
(addresses, the words that differ, the pass that makes the choice). Compiler identity and
flags are in [COMPILER.md](COMPILER.md). Writers send findings in their handover files; the
owner adds them here.

## Rules

1. **EABI hard-float passes int and float arguments in separate register sequences**, so a
   wrong parameter order can still use the right registers while emitting the moves in the
   wrong order. Take the real order from how the callee stores its arguments. Evidence:
   0x10ddac stores the float at +4 and the short at +8, so it takes (index, volume, pan); with
   that declaration 0x10bf78 (NuSoundSetMasterVolume) is EXACT.

2. **A callee defined earlier in the same file is taken as pure**, and a pure call's memory use
   makes sched2 issue `sw ra` before the argument moves. Retail stores ra after them, which is
   what a callee not known to be pure gives. Declaring the callee `__attribute__((weak))` keeps
   it impure without changing its bytes. Evidence: 0x09dd08 (Mat33 inverse, callee 0x09dc9c)
   and 0x0a01ac (Mat34 inverse, callee 0x0a0140) go from 4 differing words to EXACT. Not
   known: whether the original declared it weak, or had some other non-local binding the same
   compiler treats alike (one-only).

C++ library-style code (from w1, SwgPlayer.cpp; each rule made the named function EXACT):

3. **An iterator class passed by value and advanced through inline operators is address-taken**:
   its cursor lives in a stack slot, stored at entry and again at loop exit (0x06544c, 0x059848).
4. **`if (p) call(p);` on a pointer keeps the call inline** (predicted likely); the same test on
   an int-typed field moves the call block out of line (0x04d648).
5. **A `nop` delay slot in a function that looks void means it is declared non-void and falls off
   its end**, so v0 stays live (0x04d1cc).
6. **Placement `operator new` must be declared `throw()`** for the null test on the address to be
   emitted (0x065a5c, 0x065008). `try { for (; n > 0; --n, ++cur) new (cur) T(*x); return cur; }
   catch (...) { throw; }` is uninitialized_fill_n; a rethrow-only handler leaves no code.
7. **A node factory with cleanup**: `char* n = alloc(); try { if (p) construct(n + 16, a1); }
   catch (...) { free(n); throw; }` gives the catch, rethrow and `_Unwind_Resume` pads (0x066e94).
8. **An empty-destructor base of a tree-header class puts the allocation inside its cleanup
   region** (the lone `_Unwind_Resume` pad); as a member it only guards later code (0x04ea4c,
   0x05f4d0). An empty-destructor local gives a 32-byte frame and the pad (0x04ed28).
9. **Map lower_bound**: `bool lt = Less()(x->key, *k); if (!lt) { y = x; x = x->left; } else x =
   x->right;` with an iterator class that has a copy constructor (result through a0).
   `if (!Less()(...))` adds an `xori` and the other arm layout (0x05f1f4). find() adds
   address-taken iterator temporaries (0x05f56c).
10. **Link fields in a base struct** (`struct Node : Links`) with a `Node*` header field: stores
    through `Links*` do not force a reload of the header pointer (0x04eda0).
11. **list erase(iterator) takes the iterator by reference in a2, result through a0**; copy the
    node pointer out first, or it is re-read around the calls (0x05f64c).
12. **Tag tests written as separate re-reading steps** reproduce an unsimplified branch tree
    (0x05df80); reading the element pointer once before a loop while re-reading the bound each
    pass matches retail (0x04d2c0).
13. **`throw()` on a function gives the `__cxa_call_unexpected` landing pad** (0x04fd68).

From the swg movie objects (w11; each rule made the named functions EXACT):

14. **A pointer-to-member passed by value goes as the address of an 8-byte .rodata constant**
    (`lui/addiu a3,&const`) and the callee copies {ptr, adj} from it; declare the parameter
    `void (C::*fn)(...)`, not `const &` (0x15c83c–0x15d2e4). A call through one: ptr at +0, adj
    at +4, virtual flag in bit 0 of adj (`lbu; xori 1; andi 1`), `this += adj >> 1`
    (MovieCommand*::Execute, 0x15d59c–0x15d934).
15. **A non-POD base's tail padding is reused**: a 9-byte base puts the derived member at +9
    (MovieCommand1<bool>, 0x15d740: `addiu a1,a2,9`).
16. **An inline empty virtual destructor gives a 16-byte D1 and a 40-byte D0** (vptr store, then
    operator delete 0x1521a8), emitted for each class (0x15d564 and the MovieCommand family).
17. **"Return base + offset if the type matches, else 0"**: `char *p = 0; if (e->type == k) {
    int off = e->offset; p = base + off; } return p;` (0x15c3d8–0x15c4e8); an early `return 0`
    gives another shape.
18. **Inline methods on a sub-object** (`xf.Translate(...)`) give `addiu a0,a0,64` first and the
    accesses off the new pointer (0x15d3e8, 0x15d4bc, 0x15d51c).
19. **libstdc++ names without the SDK headers**: a minimal local std::basic_ostream in namespace
    std mangles identically, and callees resolve by name (0x14a490, 0x14b728, 0x14b744).

From the stream replayer and libstdc++ fstream code (w14; each rule made the named functions EXACT):

20. **Call through a vtable as a real virtual call**, not a cast of the vtable slot: declare the
    target class with enough virtual methods and write `if (self->target)
    self->target->s77(self);` (0x161fbc, 0x161ff8). Re-reading the field keeps retail's
    out-of-line call block; a local copy keeps it inline.
    Dummy virtual functions in a class fix slot numbers (0x06b624: slots 6, 21, 23; w60).
21. **A table of pointer-to-member functions** run as `while (self->cursor && *self->cursor) { Op
    f = tbl[*self->cursor++]; (self->*f)(); }` is EXACT for 0x162034 (see rule 14 for the pair).
22. **An argument that needs a library conversion goes into a local first** (`double d = u.f;
    t->s20(d);`); written inline, the target is loaded first and held in an extra saved register
    (0x1628e0). Doubles are soft float: returned in v0:v1, passed as a2:a3 pairs.
23. **`switch` starting `case 0: break;`** gives retail's compare chain ==1, <2, ==2, ==3
    (0x162b20).
24. **`priority == 0xffff && initialize_p == 1`, priority first**, gives retail's `and` operand
    order in `__static_initialization_and_destruction_0` (0x154df0).
25. **Thunks and names C++ can't spell**: an `extern "C"` function with an `__asm__("_ZThn8_...")`
    or `__asm__("_ZTv0_n12_...")` label; a virtual thunk's body is `f(self + (*(int
    **)self)[-3])` (0x1574e0-0x158bdc, and fstream open/close 0x158190, 0x158a0c).

26. **A returned-by-value object with a destructor**: `L l = f(d, e, Tmp16b());`, with the
    destructor on L and a temporary type with an empty constructor (so it is not zeroed), puts l
    at sp+0 through the hidden pointer in a0 and the temporary at sp+16, and registers the
    destructor only after the call returns (0x062108, w17).
27. **Stack slots are handed out in declaration order, lowest address first**: `Pr t; G g;` with
    an empty-destructor G gives frame 48 with t at sp+0 (0x04f7ec, w17).

Library code (w15, w16; each rule made the named functions EXACT):

28. **Library objects are written from the library's own source, through the toolchain's own
    headers**, and usually match on the first compile: newlib (fclose, _strtoul_r, __sccl,
    0x169a84 ...), libsupc++ (<typeinfo>, <cxxabi.h>, 0x1535c0-0x154448), libgcc
    unwind-dw2-fde (0x1677fc-0x16890c). Identify the library from rtti.csv vtables and strings
    first.
    `psp-nm -S` on build/rrpsp/tc/1.3.1/psp/lib/libc.a and libm.a finds which library object a size
    belongs to; sizes agree to within a few bytes (w10).
29. **A template class instantiated as a whole**: `template class std::basic_string<char>;` with
    members tagged by mangled name. One member instantiated alone compiles differently (callees
    not yet emitted get inlined: _M_mutate 428 bytes alone, 420 whole-class) (0x14d554).
    `#define _IN_GCC_LIB` before `#include <string>` supplies what gthr-default.h needs.
30. **Pointer signedness decides lb or lbu**: `char *` gives lb (__sccl 0x16d840), `const
    unsigned char *` gives lbu (_mbrtowc_r 0x16da00).
31. **`x == 0 || x == -1` folds into one unsigned range test**; written as `if (x == 0) A; else if
    (x == -1) A;` the compares stay separate (0x152090).
32. **`(double)FLT_MAX` written through `static inline float Max() { return __FLT_MAX__; }`**
    stays a run-time __extendsfdf2 of a .rodata float; the bare constant folds (0x151e00).
33. **PSP syscall glue**: `switch (fd) { case 0: h = sceKernelStdin(); ... default: h = fd; }`
    into a separate `h`, then `r = -9; if (h >= 0) r = sceIoX(h, ...); return r;` (0x1694ac,
    0x169550, 0x1696ac, 0x1697c8). Assigning back into fd changes the allocation.
34. **Matching a library template object**: include the toolchain's header (`#define
    _IN_GCC_LIB` first), write the explicit instantiations, compile to .s, align the compiler's
    function order against retail's by size, tag each retail address with the aligned mangled
    name, then name external callees and data from the grader's BADREF messages. The order of
    explicit instantiations fixes the .bss id layout and the use_facet/has_facet order (tu 387,
    w12).
    Retail emits implicit instantiations in use order and explicit ones in class order: numpunct's
    falsename, truename, grouping come out reversed (0x13b6f4-0x13b7fc); use_facet order is codecvt,
    collate, numpunct, num_put, num_get, moneypunct<true>, moneypunct<false>, money_put, money_get,
    __timepunct, time_put, time_get, messages; has_facet is ctype first, then the same list without
    moneypunct<true> (w12).
35. **An `extern "C"` callee not declared `throw()` adds an unwind landing pad** (0x1319f0 with
    strncpy, w12).
36. **Floats passed to a call by address are separate scalar locals**, `float a, b; f(&a, &b);`,
    not `float fa[2]; f(fa, &fa[1]);`: `&fa[1]` is a two-instruction chain that sched1 ranks
    higher, so a1 is set before a0 (0x0fcd88, w23).
37. **Raw static storage for an object built by placement new**: `template<class T> struct Raw {
    union { char b[sizeof(T)]; double d; }; };` plus a `throw()` placement new keeps retail's
    null test (locale::_Impl classic constructor 0x148a80, w24).
38. **`extern template class X<...>;` stops a template member being emitted into the object**,
    so the call resolves to its retail address instead of a local copy (0x13c068 from 0x148a80,
    w24).
39. **A container destructor that loops directly stops being inlined after a few instances**;
    `~Vec() { T *last = e; destroy(b, last); }` with a separate inline `destroy` template keeps
    every instance inlined, and reading `e` first gives retail's end-before-begin order
    (Movie::~Movie 0x15b3b4, 0x15b670, w19).
40. **`unsigned m = 1 << n; return (w & m) != 0;`** keeps `li/sllv/and/sltu`, not `srlv/andi 1`
    (0x15c278, w19). `if (m == 0) a->f = c; else a->f = m;` gives `bnezl m; sw m` (0x15c2a4).
41. **A byte stack argument must be `unsigned char` for `lbu`**; `char` gives `lb` (w19).

From swg::MovieController and libstdc++/libgcc (w13; each rule made the named functions EXACT):

42. **A recursive member that returns a value compiles to `jal self` only when it is `const`**;
    non-const gives `j`, a tail call (0x15e044, 0x15e0f4, 0x15e128).
43. **A pointer-to-member table call `(this->*tbl[k])(r)` needs `int k = r->w[0];` first**;
    indexing inline copies r to a temporary (0x15f82c, 0x15f94c).
44. **Loop shapes**: `for (int n = 5; n--;) *p++ = -1;` tests `bne n,-1`, the `k < 5` form tests
    `bgez`; a top-tested loop with a `j` back and no rotation is `for (;;) { if (!c->child)
    break; c = ...; }`, while `while (c->child)` is rotated (0x15f714–0x15f7dc).
    `for (;;) { if (!*q) break; q++; } q++;` gives the unrotated top-tested skip loop with the load
    on the loop's own pointer; `for (;;) { c = *q; q++; if (!c) break; }` gets rotated (22 words)
    (0x0d8020, w57; w31).
45. **`Type *p = base + i; *p = v;` gives `addu a0,a0,a1` with the base first** (0x15f10c,
    0x15f11c, 0x15f12c).
46. **libgcc fp-bit**: `fp_number_type` and `FLO_union_type` are 32 and 16 bytes on this target,
    declare both `__attribute__((aligned(16)))`; `iszero` and `isinf` are `static inline`
    functions, `isnan` stays a macro (0x164a28–0x164f7c).
47. **Without the PSP libstdc++ headers, declare the classes in the source** and write the
    interrupt-safe atomic add by hand (`sceKernelCpuSuspendIntr`, re-read the volatile,
    `sceKernelCpuResumeIntr`); a `throw()` caller gets an unexpected-exception pad (locale::facet,
    0x1376f8).
48. **sched1 issues first the store that is the last use of its register** (REG_DEAD); the other
    tied stores follow in source order. To put a store first, make its statement the last user
    of that register in the source (0x0740ec; tail stores of 0x0759f0, 0x076778; the stores
    before the call in 0x0760fc; w22).
49. **Two stores through the same pointer type are kept 2 cycles apart by sched1**, so loop
    setup fills the gap and the second store lands late; typing the first as a store of a
    different pointer type, and the link as a member of a typed sub-object, removes the
    dependence and stops CSE folding `sub+28` into `self+32` (0x076328, 0x0759f0, 0x0760fc,
    0x076778; w22).
50. **libgcc unwind-dw2.c compiles exact as published, with `-fexceptions`** (0x165068–0x167128):
    `static inline` helpers stay inlined (without `inline`, extract_cie_info keeps a call); an
    index-parameter inline like `_Unwind_GetGR(context, i)` keeps `(op - 0x50) * 4` unfolded;
    `__builtin_unwind_init()` gives the all-registers prologue and `__builtin_eh_return` the
    epilogue; an inner switch needs its own `default: abort();` (w20).
    Evidence for `-fexceptions`: the FDE-less functions in the middle of the object (0x1663d8,
    0x16622c) are the ones the compiler proves cannot throw (w20).
51. **A parameter whose address is taken is spilled at entry**; where retail spills at the point
    of use, the source copies it to a local first (`cfa_slot = outer_cfa; reg[29] = &cfa_slot`,
    0x1663d8 family, w20).
52. **A callee retail defines earlier in the same object is seen as pure**, so its call arm stays
    in line; declare it `__attribute__((pure))` and write one `return` per arm (0x068808 calling
    the map find f_05f0b8, w21). Compare rule 2, where an earlier callee had to be kept impure.
53. **A tree walk calling an out-of-line comparison**: `unsigned char lt = cmp(...); if (!lt) { y =
    x; x = x->left; } else x = x->right;` with cmp declared returning `int`, so the `andi 0xff`
    appears (0x05dff0, w21).
54. **An inlined constructor's zero-store order comes from sched2's store dependences**: a store
    through `this` and a store into a sub-object through another register can't be proved
    disjoint when both are `int`, so they chain and the chained ones overtake an unchained store.
    Typing one field differently (`void *m4` in the base, `long count` in the derived class)
    removes the chain (WallHit static init 0x0c5dc4, w31). To see the priorities, compile with
    `-da -fsched-verbose=7`: the dump lists every insn's dependants, priority and ready list.
    The chain is typed per field: `int`, `long`, `void *`, `T *` and `T **` are all different alias
    sets (w74, w31, w55); a `char` dying and different pointer types did not change 0x15d9d4, still
    open (w37). Read field types from the owning file (rule 128, 0x03200c).
55. **`int n = e->b; for (int i = 0; i < n; i++)` becomes a down-counter** (`bnez` on the
    decremented count); `for (n = e->b; n > 0; n--)` keeps `bgtz` (0x160a88, w30).
56. **A pointer-to-member call with a null test indexes the table twice**: `if (T[op])
    (this->*T[op])();`; a local copy of the pointer-to-member spills it and gives a 32-byte frame
    (0x160a88; in 0x160d64 the stack copy is retail's, w30).
57. **Write the remainder before the quotient**: `r = n % 10; q = n / 10;` lets the % expansion's
    quotient pseudo be copied for q and its register reused for r (`move t0,a3; subu a3,a0,v0`)
    (0x0e82c4, 0x0e8344, w27).
58. **A member holding two empty loops is not inlined**; split into two inline members (Release and
    Init) and it is; class templates are instantiated too late to inline (SwgIndex, 0x15adc0, w27).
    A rb-tree decrement written with its loops inside the class stays out of line; write the body in
    the function (0x064c6c, w45).
59. **sched1's tie-break order is priority, then register weight, then dependant count, then the
    lower luid (emission order)**; weight is +1 for a register born and -1 for each REG_DEAD or
    REG_UNUSED, so a store that kills its source goes before a load that defines a register,
    whatever the source order (rule 48 is this weight). Argument moves tie and keep emission
    order unless one has an extra dependant (0x0e4128, 0x031c40, w36).
    Output/anti dependences on hard registers add a dependant: a move that is the first writer of a
    hard register another insn writes later (`a0 = sp` before the next call's `a0 = s7`) is issued
    first, and two stores of the same alias set chain. Ties go to the insn with more dependants,
    then to the original stream order; the Clone 0x15fa60 loop pointer add `p = this+312` (one
    dependence, on the copy of `this`) is issued before the independent `i = 0` (both priority 1,
    w64). sched2 ranks equal-priority insns the same way (w50). The `-fsched-verbose=7` dump prints,
    per block, each insn's `prio` and dependants list: compare it with retail's issue order (used on
    0x03200c and 0x1415a0, w74 item 79).

From swg::MovieController's drawing code (w37; each rule made the named functions EXACT):

60. **Matrices and colour transforms are structs of named float fields, not `float f[N]`**: GCC
    3.3's alias analysis tells named fields apart but not array elements, so with an array every
    operand reloads after every store, while retail reloads only the field just stored
    (0x1610c0, 0x16122c, 0x160dec, 0x16137c, 0x1616d8, 0x161950).
    Loads do not hoist above a store of the same alias class when both go through casts or array
    elements (retail shows `ld, st, ld, st`); with typed fields of one struct type they hoist. A
    header copy `out->f = in->w[1]; out->pos.x = *(float *)&in->w[4]; out->type = *(unsigned short
    *)&in->w[0]` reproduces retail's interleaved order and low register use (0x0da8a0, 0x0da780,
    w49); a char-offset float array `((float *)((char *)p + 352))[i]` conflicts with every float
    load, named fields do not, and the load with more dependants goes first among equal priorities
    (0x0af064: q+352's load 3 dependants against p+352's 2, w70); `((V4f *)(c + 9728))->x`, not
    `FLT(c, 9728)` (0x0b9644, 12 -> 6 of 225 words, w50); `float pos[3]` makes the copy alternate
    load/store (0x08ea3c, w72); `float posv[4]` conflicts and reproduces retail's
    one-component-at-a-time add (0x0f4444, w34).
61. **Branch probabilities decide block layout; the `-da` dump `14.bp` shows them**. A pointer
    test is a heuristic only on a pointer-typed variable; a block holding a call is predicted
    unlikely; `Loader *l = owner->loader; if (!l) return;` keeps the body in line where the bare
    field test moves it behind the epilogue (0x161950, 0x161cdc).
62. **A parameter copied to a local after an early branch** (`k = cur; if (!k) k = cmd;`) stays in
    its argument register until the branch; assigning the parameter itself copies it at entry
    (0x1616d8, 0x161950). `Placed *pp = &p;` keeps the frame address in one saved register from
    entry (0x160dec).
    Struct-typed pointer locals make retail's hoisted base register: `int *blk = D_2828a0;`
    (GuClear, f_115aac), and `e = D_282944[ctx].chars; e += n;` gives separate ctx<<14 and n<<4
    terms (f_118f8c; w59).
63. **A copy through an inline method with reference parameters** (`xf.Set(world, worldCx)`) gives
    pointer-based copies through shared base registers; a direct member assignment gives constant
    offsets (0x15e2e0).
64. **A `new` whose placement argument can throw, inside one full expression**
    (`r->Submit(new (r->Alloc(20)) T(...))`), gives retail's unwind pad that re-evaluates the
    placement call; two statements give no pad. Read the renderer into a local first, and use a
    `throw()` placement new with an inline empty placement delete (the ApplyAndQueue templates
    0x15c520, 0x15cac8, 0x15cce0, 0x15cf1c, 0x15d154, w34).
65. **Explicit instantiations of a class whose constructors should inline go after the code that
    constructs it**; placed first, the constructor stays a call (0x15c8a4 family, w34).
66. **Alias sets decide what sched1 hoists above a store**: pointer-typed fields don't conflict with
    int stores, distinct fields of one struct never conflict, array elements do; a `bool` flag
    doesn't act as alias set 0 the way a `char` does (CCamOnBoard 0x0f4330, Movie 0x15ba88). Two
    products passed as setter arguments load both operands first (Scale 0x15d494, w34). When
    retail loads both values before either store, it is an inline setter whose arguments are
    evaluated before its body (`car->SetListValues(a, b)`; BuildCircuitCars 0x03bc38 45 -> 33
    words, w80).
    Check a field's real type before reordering source: CCamTV::Set 0x07f600 hoists the car+84
    int load above the store to `shotData` only once that field is typed `TVCameraData *` (6 -> 0
    words, w83).
    An enum-typed field is not aliased by int stores, a char store aliases everything, and a `bool`
    assigned a byte becomes `!= 0`, so use `signed char` for a raw byte: with `enum EventType type`
    the second read of e->type is not reloaded after an int store (type 6 path) and is reloaded
    after a byte store (type 5 path) (0x15bbac, w57); the mode word at +308 is an enum, a plain int
    field forces a reload of item244 after the store (0x15bee8, w19); a byte field read/written as
    `bool` has its own alias set, so sched moves a global's load above a store to it, as `char` it
    has set 0 and the order reverses (0x0736f0 +36, CBaseMenu::Step +36, 74 -> 14 words, w76); with
    m328 as signed char sched1 issues the byte store first (24 words, was 15 with bool, 0x15ba88,
    w57).
67. **Double comparisons are soft-float libcalls and take their natural spelling**: `x < c` calls
    `__ltdf2` (0x164c48) and `x >= c` calls `__gedf2` (0x164bc0). Those two addresses had their
    names swapped until 2026-12-04 (fixed from their NaN results, w13/w33), and earlier sources
    written with negated tests to fit the wrong names were corrected then. Float comparisons are
    inline (`c.lt.s`). (libm e_exp, w_pow, k_rem_pio2 ..., w29)
68. **newlib 1.12 / fdlibm details**: the toolchain's libc.a and libm.a carry `-g` debug info
    from newlib-1.12.0, so `psp-readelf --debug-dump=info` on a member gives its source file,
    variable names and lines, and shows which members are PSP-specific (memcpy, memset, memmove,
    memchr). `_LIB_VERSION` is a const `__fdlib_version`; `HUGE_VAL` is `__infinity[0].d`; libm
    files that call `fabs` need `-fno-builtin` (w29).
69. **A function that returns 0 after a store behind a call**: write the failure arm as `else {
    print; return -1; }` and let the success arm fall to a shared `return 0;`, so the zero stays
    after the store (0x10b65c, SetMaxNodes 0x0f7f8c; same shape as StreamPreLoad::SetHeader
    0x095d8c; w38).
70. **global-alloc ranks pseudos by floor_log2(refs) × weighted refs ÷ live length, ties to the
    lower pseudo number**, so the order of two final stores can decide which saved register each
    value gets (`s->last = n; s->subLast = m;` gives retail's s3/s4 in StartSlot 0x005320, w38).
71. **Reading sched1's ready list**: the printed list is sorted ascending and its last entry is
    issued. A register's REG_DEAD falls on its source-last user, so the source-last store or load
    through a shared base is issued first: `m332 = 0; child = 0; dying = 0;` gives stores 340,
    332, 336 (MovieController constructors 0x15d9d4/0x15db40); `int n = e->b; int a = e->a;
    cursor = base + a;` puts the e->a load first (Draw 0x160a88, w44).
72. **Keep functions in address order in the source**: a callee defined later is not taken as
    pure, as in retail, and .rodata (strings, jump tables) follows source order; forward callees
    get a plain prototype (0x0b9d28's jump table, w44).
    A jump table's data neighbours are compared by content: define the const array that follows the
    table in retail (`extern const int D_1b17f8[25] = {...};` after the function, before the next
    function) so the following string/array matches (0x109af8, w57). A string literal of a later
    function otherwise lands after an earlier function's jump table and image.py reports BADREF
    (w41).
73. **A 12-byte copy through a three-float struct is a block move** (`*(V3f *)(p + 128) = o;`):
    loads come 8, 4, 0 and float negations stay behind their stores (0x0b9b8c, w44).
74. **Register allocation is predictable from the dumps** (w75, from GCC 3.3.3's global.c,
    local-alloc.c and flow.c; full text in docs/handover/w75.md). local-alloc first takes block-local
    pseudos by `floor_log2(refs) * freq * size / span * 10` (ties: earlier born), each the lowest free
    register; global-alloc then ranks the rest by `(int)(floor_log2(refs) * freq / live_length * 10 *
    size)` (ties: lower pseudo number). `freq` sums each reference's block frequency (from the
    branch probabilities); `floor_log2(refs)` steps at 4 and 8 references; a pseudo whose first set
    is an invariant (constant, pool load, frame+const) has its live length doubled. Run
    `tools/allocdump.sh ABS_SRC OUTDIR` and `python3 tools/allocpri.py OUTDIR FUNC` to get the figures
    and predicted order, then state in numbers which term must move before changing source.
    More figures: local-alloc priority is floor_log2(refs) * refs / (death - birth); the quantity
    with the higher priority gets the lower free register (0x15e2e0: p.a pseudo 418 at 0.21 beats
    q.ty pseudo 436 at 0.19, which would need a live length below 14.3, w50). Pass 0 only registers
    already used (`regs_used_so_far`) and not wanted by a lower-priority conflicting allocno
    (`regs_someone_prefers`); pass 1 any; callee-saved registers only for pseudos that cross a call.
    A float that dies at the insn defining another does not conflict with it (global_conflicts
    removes REG_DEAD inputs before marking the output), so `mul.s f0,f1,f0` can reuse the constant's
    register (w75 item 7). Integer truncation of the priority and the lower-number tie-break matter
    when two figures differ by under 1 (BuildMatricesFromKeys: 46.6 and 46.9 both truncate to 46,
    w75). In w70's loop function the five early exits are `goto none` (30 percent goto heuristic
    each, 14.bp) and the loop exits 3.3 percent each, so the loop is 13 times the entry and takes
    10000; a diagnostic `__builtin_expect` on both loop exits (not source-legal) gives p s0, ptr s1,
    ret a0, rec/i swapped, the retail shape, so the loop weight is the term (w70).
75. **A while loop written as a guarded do-while lowers its body's weight**: the `while (c)` entry
    test is predicted 64 percent into the loop, an explicit `if (c) do .. while (c)` guard 50/50, so
    every pseudo used in the body ranks lower (0x0e3b3c GetRingDistance: half 2644 -> 2333 below -half's
    2400, retail's registers, w75). A block holding a call is predicted 30 percent; a float compare 50/50.
76. **An invariant-first initialisation halves a pseudo's priority** (`x = 0` before a loop doubles
    its live length): a counter then ranks below a pointer made from another pseudo (0x098ff0, w75).
    Second proving case: GetTableSubHeader 0x10b8f4 EXACT (120 bytes). The result pseudo 181 had
    1804 raw, but its first set in stream order was the invariant `return 0` of the missing-data arm
    (live length doubled, 902), below the count's 1190; writing the loop first and the error arm
    last makes the first set the loop's `r = s` (w74).
77. **A weak reference the linker resolved to 0** is `lui/addiu` of 0 with no relocation in retail:
    declare it `void hook(void) __asm__("(0)") __attribute__((weak));` and test `if (&hook)`
    (0x1698a4 `_exit`, w65).
78. **Declare a pointer into a global where retail forms it, not at the top**: when retail builds
    a pointer into a global struct after an intervening call, only the shared `%hi` is hoisted
    above the call (kept in a callee-saved register and reused). Write the declaration after the
    call (`CCamProto::Set(cp); Areas *areas = ...;`). Likewise, when retail computes both operands
    of two calls before the first call (`pos - 1000`, `pos + 1000`, then `WrapIndex` twice), write
    both computations first. Evidence: CCamTV::Set 0x07f600, 104 -> 6 words (w83).
79. **A tag's mangle fixes the callee's parameter types; a caller needing another spelling gets a
    second name**: when a function's tag mangles pointer parameters (`EPKfS2_`) but callers pass it
    as a pointer-to-member with const references, do not retag it; add the reference mangle for the
    same address as a row in `symbols.d` (`_ZN3swg15MovieController11SetPositionERKfS2_`, and
    `...9GotoFrameERKi`, `...9GotoLabelERKi` for 0x15f1bc, 0x15f714, 0x15f7dc; w83). For a callee
    whose tag says `Ev` but whose callers pass arguments (CSeBank StopChannel, SetChannelVolume,
    IsChannelFree), callers use an asm-labelled declaration that follows the tag (RallyX.cpp, w83).

80. **The operand order of an element address shows how it was written**: `p[i].f` used in place
    as a memory operand is expanded with EXPAND_SUM, the multiply sorts first, and retail gets
    `addu off,base`; an element pointer used as a value (a local `T *it = p + i;`, a call argument
    `&p[i]`, an inline setter's `this`) goes through expand_binop and gets `addu base,off`.
    `&it->arr[k]` (offset_address) gives `(it + k*size) + fieldoff`. Read retail's addu operand
    order and pick the form. Evidence: SetHotItem 0x15feb4 45 of 56 words -> EXACT (the expand
    RTL had (plus off base) where retail has base first); all item adds in 0x160000; one word of
    BuildCircuitCars 0x03bc38 +0x55c through an inline setter (w80).
    Loops too: indexed `w->wheel[i]` puts loop.c's hoisted invariants before the giv and reversed
    counter inits; an explicit pointer and counter put the hoisted invariant last (0x0bcc4c loop 1,
    retail s6=&l before s1/s3). CSE does not match the index-first (MEM) and base-first
    (address-of) orders (w79).
81. **Fetch into a local before copying**: `memcpy(dst, db.Get(...), size)` makes expand_call
    precompute dst and size into pseudos live across the inner call. Retail fetches the record
    into a local first, then copies (BuildCircuitCars 0x03bc38 420 -> 143 words, w80).
82. **Each loop gets its own counter**: declare `int i` per loop, not one shared counter; retail
    gives each loop its own register (BuildCircuitCars 87 -> 45 words, w80).
83. **A store in both arms gives two stores**: `if (x == i) { m = j + 1; break; } else m = 0;`
    gives retail's two stores; a store placed before the test gives one (w80).
84. **Newlib/libm/libc objects are built with `-fno-builtin`**; put `/* @cflags: -fno-builtin */`
    first in every such file, holding only the flags. Without it GCC expands `memset(&ps, 0, 8)` and
    `strcmp(x, "")` inline where retail keeps a call. Extends rule 68, which names only libm files
    that call `fabs`. Evidence: retail calls memset(&ps, 0, 8) (0x1309f8) where builtins clear the 8
    bytes inline (NewlibVfiprintf.c, NewlibVfprintf.c, NewlibDtoa.c, NewlibStrtod.c, w33); locale.c
    `strcmp (locale, "")` (w29); e_sqrt.c and e_powf.c with `f`-suffixed constants (w41). The line
    is now on 42 files in src.
85. **`src/lib/SceAudio.c` (the sceAudio/sceSas wrappers, 0x119130-0x11b4ec) needs
    `-frename-registers`; the GU code does not.** Retail keeps the %hi parts of addresses and of the
    0x8044xxxx/0x8042xxxx error constants in registers of their own. f_11b1fc compiled with the flag
    gives retail's `lui v1; lw a1; lui v0; subu sp; addiu a0,v0` word for word; the same file
    without it, and Gu.c with it, do not (w41). The file was split out of Gu.c and carries `/*
    @cflags: -frename-registers */`. Possibly the same cause as the unexplained GU/SDK drafts
    0x115984, 0x11954c, 0x119ea0, 0x119cfc (retail spreads temporaries over distinct registers, ours
    reuses them densely, w26, w33); w41 did not test the flag on them.
86. **`memmove.c` needs `-falign-loops=64`** (retail .text for it is aligned 64). Rewritten from the
    line table of libc.a memmove.o; size exact (992), 125 of 248 words still differ from one
    allocation choice (wsrc a2 / wdst a3 in retail, swapped here) (w58). The flag is not in
    COMPILER.md.
87. **A tag name must be unique, and no name may be a substring of another name in the same
    source**: the grader matches by substring of the mangled symbol. Two names where one contains
    the other give MISSING 'ambiguous substring match' and BADREFs on every caller (State1Advance
    and a longer sibling, w7; `GetScript` matching GetScript and GetScriptCount, w5;
    `Mat33LookDirection` inside `Mat33LookDirectionUp`, w52). Use a full mangled tag for methods; it
    is exact. A tag that opens a comment (`/* @implements ...` without `*/`) swallows the next line,
    so check generated tag blocks (w28).
88. **Tooling facts for matching.** (a) `psp-objdump -l -d` on libc.a members gives statement order
    and labels (memmove has `copy_with_byte`, w58). (b) A callee the grader cannot find by `_Z...`
    name is C-named: declare it `extern "C"` (GuFog, w49); a method of another file called from C is
    declared with `__asm__("_ZN...")` (w32) or `extern "C"` under its mangled name (w53, w66, w71).
    (c) A global in a namespace needs `extern "C"` to resolve to a plain row name (w53, w66). (d) A
    duplicate copy of code at another address still needs the mangled name in symbols.d so callers'
    relocations resolve: 0x14d330 _M_ibegin, 0x14d768 _Alloc_hider ctor, 0x14d464 _S_copy_chars
    variants, 0x14f900 C1 ctors (w16). (e) rtti.csv vtable rows for classes with a virtual base are
    +4 off: `_ZTVSt14basic_ifstream...` is listed at 0x1b7664 but the vtable starts at 0x1b7660
    (vbase offset 0xac, offset to top 0, typeinfo 0x1b770c, then D1 0x15741c); with that fixed the
    12 fstream ctors/dtors would be exact (w28).
89. **A by-value struct parameter (16-byte Vec4, Vec2) arrives as a pointer and the callee copies it
    into its own frame** (FUNCTION_ARG_CALLEE_COPIES). Declare it by value, not `const T *` plus a
    local copy, when retail copies at entry. Evidence: 0x0a7118 has `lw x4, sw x4` before the first
    call (w3); `Mat33 *f(Mat33 *out, Vec4 dir, Vec4 up)` gives retail's copy of both vectors
    (0x09e164, 0x0a05f8), while `const Vec4 *` plus a local copy gives the same code but the copies'
    frame addresses are not hoisted to the entry (w52); `Dot(Vec2 a, const Vec2 &b)` with the first
    argument by value reproduces the copy at 16 and the register use (w5). Compare rule 1 and rule
    26.
90. **Vec2/Vec4 helper frames: every by-value temporary a wrapper creates takes a 16-byte-aligned
    slot, handed out in creation order, and unused slots stay in the frame.** Two temporaries retail
    puts in one slot are one local assigned twice (`tmp = o; Call(&tmp); tmp = o; use(tmp)`),
    declared with the others in order (v, w, tmp, o gives 0, 16, 32, 48); a second named local or a
    nested scope gives a fifth slot or another order (0x0fe064, w69). Named Vec4 locals are handed
    out first, operator results after them; an operator result assigned with `=` into a declared
    Vec4 (not an initialisation) costs the temporary plus a four-word copy through integer registers
    (w38). f_0b1400 has 7 slots in retail (used: parameter copy 16, difference 64, product 80;
    unused 0, 32, 48, 96); a wrapper returning `*a - *b` adds one slot, as in the EXACT
    TriangleCross2D (w5, w49). Not settled: why the product slot comes after the difference slot,
    and which wrapper layers give the other four slots of f_0b1400. In the 0x09df38 family the Vec4
    holding the scaled projection `d * f` is reused for the cross product, then copied into `t`
    (slots in order t, up, f, p, m, w52). Extends rule 27.
91. **An old-style (K&R) definition lets a wrapper take three arguments while its caller passes two
    without setting a2**: `int f(a, b, c) T a; ...` (0x1695f4 and `_open`, w16).
92. **A static byte flag in crtstuff-style code must be `unsigned char` for `lbu/sb`**; `char` gives
    `lb`. `static func_ptr *p = __DTOR_LIST__ + 1;` (.data+4) and `static unsigned char completed;`
    (.bss+0) with `if (__deregister_frame_info)` on a weak extern give retail's 0x000040 exactly
    (w40). Static data counterpart of rules 30 and 41.
93. **`if (x == 1) return 1; return 0;` as the tail of a function with an early `return 1` makes
    if-conversion build the flag in a temporary and copy it** (`xori; sltiu v0; move v1,v0`);
    `return x == 1` stores it straight into the result (0x10bc58, w55). Different mechanism from
    rule 69.
94. **A void debug-print call followed by `move v0,zero` gets the move into the jal delay slot;
    declaring the print `int` makes the call set v0**, so retail's `jal; nop; move v0,zero` appears.
    A shared result variable (`r = 0` in the print arm) instead of `return 0` removes the
    null-return prediction that sent the print block behind the epilogue (0x10af20, w55). The
    callee's return type decides the delay slot; compare rules 61 and 69.
95. **Two returns keep the compare constant out of the result register and number the registers as
    retail**: `if (a && b) return 1; return 0;` and `if (n != 31) {...; return n;} return -1;`
    (0x0f6468, 0x0f62e4, w55). int and long fields are separate alias sets: an int store no longer
    orders an int load of another struct (0x092d40, `long last`, w55). Adds int versus long to rule
    66.
96. **Placement of a constructor's allocation: a call inside a cleanup region ends a basic block for
    sched2; a call outside every region does not.** Do the allocation in the caller, before `new
    (self) T(n)`, and keep only the empty-destructor member's region (the constructor body) around
    the rest. Then sched2 sees the prologue stores and the first call as one block, the memory unit
    they leave busy delays the loads, and retail's vtable `lui` comes first (the six-word Math
    family 0x06a534 and seven siblings, 0x069ce0; w45). This resolves the open problem recorded in
    w1, w17, w21, w77 for that family. Scheduling consequence of rule 8.
97. **A constructor of a class with an empty-destructor member gives retail's second (outer, empty)
    landing pad without a stack slot**; a local guard costs a 16-byte slot; an empty-destructor base
    on the class that owns a tree header gives the bare `j resume` stub around the free of the
    header (0x05fbdc, 0x05fc60, w45; 0x04e6d0, 0x06357c, w60). A function-scope empty-destructor
    local declared before the allocation reproduces the pad order of 0x05fbdc but costs a 16-byte
    slot at sp+0 (frame 80 against retail's 64, w17); this form answers w17's "not found what it
    is". The no-slot form of rule 8's local.
98. **Free a tree header through an inline wrapper** (`static inline void Free(void *p) {
    SwgHeapFree(p); }` in the destructor): the argument is then a pseudo, sched1 issues its load
    before the copy of the exception pointer, and the pad reads `lw v0,4(s0); move s0,a0; jal free;
    move a0,v0` as retail; a direct call puts the load straight into a0 behind the copy (w60). See
    rule 97.
99. **Source written at two call sites changes allocator reference counts, because cross-jumping
    merges them only after allocation**: write the node insert twice in insert_unique, not a `goto`;
    write two separate `return Str(...)` statements for two copy constructions at path ends
    (0x0617f4, 0x061910, w45; 0x061528, 0x0616fc, w60). Cross-jumping after allocation gives
    retail's `a1 = item+28` in the delay slot of the jump to the shared call and reuses a1 for the
    source pointer; a joined `src` pointer gets the addiu hoisted to the top (0x064454, w60). Same
    idea for arms ending in one call: rule 112 (w61). Rules 70 and 74 say ref counts drive
    allocation; this says how to write it.
100. **Key compares through an inline `bool` functor give `andi 0xff` after every `sltu`, including
    the first operand of `&&`** (0x05f238, 0x05dcb8, w45; w21). The inline-functor case of rule 53.
101. **A hint iterator parameter is read through the parameter each time (`pos->p`), not cached.**
    The cached local goes to a saved register and shifts the whole allocation. Two 16-byte iterator
    slots declared at function scope (result first, then before) give sp+0 and sp+16; `if (c) {
    return A; } else { fallback; return out; }` in the end() arm gives retail's arm order (0x05f238,
    0x05f998, w45). Compare rules 11 and 27.
102. **`FindIter(tree->header)` in the return (a fresh iterator from the re-read header) gives
    retail's form rather than copying the end temporary; a hint-by-value insertion wrapper builds
    value temporaries first, then the hint copy, when the by-value parameter is the last parameter**
    (0x05dd24; 0x05f0b8, 12 words left; w45). SwgPlayer tree code; extends rule 9.
103. **`update_equiv_regs` sinks the hi/lo of a constant address to its single use before local
    allocation**, so the vtable address register does not overlap earlier loads (0x06396c, 0x063e28,
    w45). 0x06396c itself is still open (see Not yet explained).
104. **Reading the second word of a returned pair before the null test** (`void *a = t.a; char *b =
    t.b; if (a) ...`) lets dbr fill the branch slot with that load (0x04f7ec, w17). Compare rule 26.
105. **Runtime-library definitions of `__cxa_allocate_exception`, `__cxa_free_exception` and
    `__cxa_begin_catch` are exact only when defined WITHOUT `throw()`** (retail has no pad);
    `std::terminate` is called inside and is not pruned as noreturn (w28). The opposite requirement
    from rules 13, 35 and 47, where `throw()` adds a pad.
106. **A 64-bit compare on a field must stay in place**: `header->unwindHeader.exception_class ==
    __gxx_exception_class` gives retail's two lazy word loads; passing the class by value to an
    inline predicate loads both words first (eh_catch 0x1523e8, w28). In the personality, the
    `exception_class != __gxx_exception_class` test is recomputed at every use: write the
    expression, not a bool variable (a variable is spilled to the stack); `(actions &
    _UA_FORCE_UNWIND) || foreign` in that order gives the non-short-circuit `or` (w42). Compare rule
    31.
107. **An explicit specialization declared in a library header and defined in the .cc is written
    `template <> ...` in the object's own file**; the mangled name carries the specialization's
    length (19 for `_M_underflow_common`, 0x15a4a0, w42).
108. **Library instantiation housekeeping.** (a) Instantiate one class per object:
    `stdio_filebuf<char>` (object 426) alone gives retail's 156-byte destructors (the basic_filebuf
    destructor inlined); with `basic_filebuf<char>` instantiated in the same file it calls out and
    is 40 bytes (w35). This is a counter-example to the whole-class scope of rule 29. (b) A hand
    explicit instantiation of a member template also emits the member-template overloads it names
    (`_M_convert_int<long>` x4 types and the `__convert_from_v<T>` it calls, w35). (c) A second file
    with the same whole-class instantiation compiles identically, so members can be tagged from
    either (w28). (d) Static helpers in C++ get `_Z<len><name><args>` names without `L` (tag
    `_Z12read_uleb128PKhPj`, not `_ZL...`); `static inline read_encoded_value` is inlined while
    plain static unwind-pe helpers keep out-of-line copies (w35). (e) In an address-ordered C2/C1
    pair, C2 is first (w35). (f) `__static_initialization_and_destruction_0` in locale-inst matches
    once the twelve `_ZGV...2idE` 64-bit guards are named (w28). (g) Iterator-range template
    families come in the order iterator, const_iterator, char*, const char* for `_M_replace`,
    `_M_replace_safe`, `_S_construct`; the range constructors iterator, char*, const char*,
    const_iterator, each C2 then a C1 copy (w16). (h) The tail of a `static ios_base::Init
    __ioinit;` object gets compiler names containing the source path, so tags use address-free hand
    names (w35). See rules 29, 34, 38, 65.
109. **`numeric_limits<int>::max()` versus the literal**: `ix < numeric_limits<int>::max()` keeps
    retail's run-time `slt` with the constant built in a register; `ix < 0x7fffffff` or `ix >=
    0x7fffffff` folds to an equality compare (0x131f80, w35). Compare rules 31 and 32.
110. **Library `std::min(a,b)` is `b < a ? b : a`**: with const-reference arguments the first sits
    at sp+0 (codecvt do_length 0x1546bc, w27; the string compare of 0x0650fc has both sizes at sp+0
    and sp+4, w60); with the arguments the other way round the compare and stores swap (w60).
111. **`c_str()` writes `_Rep::_S_terminal` through `traits::assign(a, b)`; the arguments of that
    call are evaluated address-first, which gives retail's lui order** (a plain assignment loads the
    terminal first; libstdc++ 3.3.3 string, w12).
112. **Two arms ending in the same call: write two calls, with the arm retail hoists argument moves
    from LAST in the source**; cross-jumping then merges them. `if (id != 0xffff) { *n =
    GetNormal(&road..) } else { id = Find(&runOff..); *n = GetNormal(&runOff..) }` gives retail's s1
    = this+16, s3 = this+112 and the `j` back to the jal; the `if (id == 0xffff) {runOff} else
    {road}` order hoists the wrong arm (248 bytes), and one call through a switched pointer keeps
    the wrong registers (204 bytes) (0x0e286c, 0x0e2a54, w61). Same shape 0x0e3a9c, 15 -> 2 words
    (w49, w61). Separate calls per arm rather than one call with a selected string give retail's
    per-arm lui and the cross-jumped tail (0x08ea3c KeyOff, w72). Three call sites for a shared tail
    call give retail's single shared `jal` (w48). See rule 99.
113. **A pointer variable assigned twice (`p = d + 4; ... p = d + 8;`)**: cse folds both to base `d`
    while the pseudo stays one register; the second assignment waits (WAR) for the last read through
    the first. Stepping `d` itself puts d in v0 and clobbers the base; an inline helper's parameter
    gives a fresh pseudo per call (both pointers formed together) (0x0dffd8 BuildKeysFromSplines,
    EXACT, w68). Compare rule 45.
114. **A chained assignment `i = cnt = 0` keeps the copy** (`move v1,a2`): the value of the inner
    assignment is its register, so cse does not fold it. It does not survive for a pointer copy (`p
    = first` folds) (0x04d224, w60; tried and failed on 0x065aa0, 0x046894). Resolves the open
    problem recorded in w1, w17, w21, w45.
115. **A by-value result with a hidden pointer returns the hidden pointer in v0**: `R f(Obj*, int,
    int*)` with `return (o->*pm)(x)` gives the dispatch of 0x065d94, 0x0663f0, 0x066728; a local
    copy of the pointer-to-member spills it (32-byte frame) (w60). Those three functions still
    differ in a register swap (see Not yet explained). Compare rules 26 and 56.
116. **An argument that loads through a pointer also passed as an earlier argument** (`f(o, x,
    o->m244, 0)`): CSE rewrites the load through a0 and sched1 keeps the a0 copy first; read it into
    a local first (`int h = o->m244;`) (0x1602ec, 0x1603a0, w48). Compare rule 22, a different
    cause.
117. **w48 call and member shapes (each with its function).** `int id = h == -1 ? -1 : items[h].id;`
    puts the compare constant in its own register after the index*36 chain; `int id = -1; if (h !=
    -1) ...` shares one register; `Item36 *p = items + h; p->id` gives `addu items,off` (0x1602ec).
    `if (!bit)` on a bitfield tests with `andi`; a `bool Audible() const { return !b; }` used as `if
    (t->Audible())` gives retail's `srl; xori 1; andi 1; beqz` (0x1602ec). An item array as a plain
    struct with inline `begin()`/`end()` returning pointers, not std::vector, gives retail's mix:
    the vector iterator folds `this+12+4` into `16(this)`, plain accessors keep `4(s1)` with s1 =
    this+12 for end() while begin() folds to `12(this)` (0x15fe3c, 0x1601c4, 0x160250; w27 sees the
    same mix of `lw a0,20(a0)` and `lw a1,4(s0)` through Begin()/End(), 0x15adc0). A predicate
    passed by value is built in place only when it is a temporary: `find_if(b, e, HitTest(owner,
    q))` with an inline constructor gives a 32-byte frame with the object at sp+0, a named local is
    copied again (48 bytes) (0x160250); a comparator built in the call expression puts the literal's
    slot store last (0x15ab74, w27). A lookup with a different compare per arm, `if (kind != 2) { if
    (e->id != D) return 0; } else { if (e->id + 1 != D) return 0; } return e;`, gives retail's
    shared success exit with branch-likely delay slots; the `r = e` variable form gave bne/j
    (0x0e7718; compare rule 69). A float computed by a library conversion, written inside the call's
    argument list instead of a local before the call, makes the other arguments' address setup
    follow the conversion in retail's order (0x08d484; the same call as DjCheck f_08e160 where the
    local form was exact): the opposite of rule 22 for a different call, so keep both with the
    addresses. `x - 3.0f` is not `x + -3.0f` for the constant pool: retail's `add.s` with a -3.0
    constant needs the source `x + -3.0f` (0x0aedb0). Struct fields p4/p8 typed as pointers let the
    loads from the record argument move above those stores; typed as int they are pinned behind them
    (0x15fc18). A `bool` flag field, not `unsigned char`, loaded after an int store is not ordered
    behind the store (SetHotItem tail). See rules 22, 66, 69.
118. **w19 shapes.** (a) A local pointer to a member, `MovieData *d = &data;`, used across a call
    keeps retail's separate callee-saved register for `this + 8` (`addiu s0,a0,8` before the call,
    `lw v1,4(s0)` after; 0x15b950); compare rule 62. (b) An inline helper on the sub-object
    (`data.StringOf(k, i)`) reproduces retail's separate `this + 8` pseudo; a reference local to the
    element (`Vec &l = lists[k]`) materialises the element address and is wrong (0x15c098; compare
    rule 18). (c) A function whose result is either the object it loaded or the callee's result, `if
    (p->k == id) return p; return f(p, id, 1);`, keeps `li a2,1` before the load and the call delay
    slot empty (0x15bfe4). (d) `base == 8 ? 64 : base == 10 ? 2 : base == 16 ? 8 : 0` gives the
    xori/sltiu inner test hoisted before the branches (0x14bbfc); the offset sum `off + 4` must be a
    separate int before the pointer add to keep `addiu v1,v1,4; addu a3,v0,v1`; likewise a constant
    added to a virtual base offset stays a separate `addiu` before the `addu` when held in an int
    (`int o = vptr[-3] + 4; (int)&os + o`), and `off + (int)&os` against `(int)&os + off` decides
    which register receives the sum (0x1358cc, 0x135814, w15).
119. **w37/w44 loop and call shapes.** (a) A member call `worldCx.Compose(GetCxform(k), &p.cxform)`
    in one expression computes `this+276` before the call (kept in a callee-saved register); a
    separate `c = GetCxform(); worldCx.Compose(c, ..)` computes it after (0x16137c, 0x160dec). (b)
    The release loop `for (c = list; c; c = c->next) host->Release(c);` or the destructor's form
    `for (n = list; n;) { cur = n; n = n->next; host->Release(cur); }` gives retail's `move a1,s0`
    then the next-link load in the call's delay slot (Update 0x15e2e0); the explicit next-first form
    allocates `c` in a1 (w37, w44); reading the next link before releasing the node needs `cur = n;
    n = n->next; release(cur)` (w13). Compare rules 39 and 44. (c) A float-typed trailing word:
    `Transform::m96` as `float` (it follows the colour transform) puts the constructor's `sw
    zero,96(t1)` where retail has it (0x15d9d4, 11 words differ down to 3, w37). (d) A matrix
    product written as a member `Mul(const Matrix *a, const Matrix *b)` through `this` makes the
    operand loads reload after every store; a free function on references does not for the local
    result (w30; compare rules 60, 63).
120. **A base constructor taking the common fields**: `MovieCommandBase(int id, bool imm) { m4 = id;
    m8 = imm; }` with derived `: MovieCommandBase(id, imm), arg(a), fn(f)` puts the base's stores
    before the derived vtable store (retail order m4, m8, vptr, arg, fn) (0x15c520, 0x15cac8,
    0x15cce0, 0x15cf1c, 0x15d154, w34). Same functions as rules 64 and 65.
121. **w10 call-argument shapes.** (a) A value used twice (stored through `sh` and passed on) must
    be one local (`int v = id & 0xffff`), or the store narrows first and the call gets a second andi
    (0x1158d8). (b) Two shifted arguments computed before the first call (`int ox = x << 4, oy = y
    << 4;`) give retail's order; computing `y << 4` in the second call's argument keeps y in a
    callee-saved register and shifts later (0x1180c8). (c) For an if/else where retail branches to
    the out-of-line block with `bnez`, put retail's fall-through arm in the `if (!x)` arm
    (0x116a74). (d) `if ((y = word1(d)))` with &y taken stores y before the test; retail stores it
    after, inside the arm: write `if (word1(d)) { y = word1(d); ...` (d2b 0x12f054). Same family
    (w41): float conversions that retail does all before the first call are written as locals first
    (f_117f20); arguments re-read from a global block after a call, instead of kept in saved
    registers, are written as the global (f_117d74). Compare rule 22.
122. **Arm layout follows how the condition is written.** `c ? small : large` puts the true arm in
    line; retail's SwgHeapFree has the large case in line, written `sz >= D ? large : small` and `if
    (sz >= D) {list} else {table}` (0x04e4b4, 50 -> 17 words, not yet EXACT, w21). `if (c == 0) A
    else B` puts A in line and B behind the epilogue, `if (c != 0) B else A` the reverse, since the
    opcode heuristic predicts `== 0` not taken (29 percent; 0x0fdee0, retail's layout with the 0.2
    arm last needs `!= 0`, w69). A switch of two cases tests the lower case value first and emits
    arms in source order: `switch (st) { case 1: ... case 0: ... }` gives retail's `beqz st; li 1;
    beql` chain with the st==1 body next and the st==0 body out of line (0x0fc4a8, w63). Names the
    spelling lever behind rule 61.
123. **Early-return form versus result variable for error constants**: `if (!ready) return ERR;
    return call(...)` gives retail's layout; `ret = ERR; if (ready) ret = call()` lays the call out
    of line (negative-constant return heuristic) (SceAudio, w41). Retail's GU error-code functions
    keep the constant in a register built before the branch; the `int ret = CONST; if (ok) ret =
    call(); return ret;` form gave 68 bytes instead of 60 for 0x119ea0 (w26). w33 (not finished):
    `int ret = 0x80420100; if (core ready) ret = sceSasCore(...)` shapes, where retail spreads the
    lui/ori pair over two registers. Compare rules 61 and 69.
124. **A switch's cases decide jump table against chain.** (a) `case 2: case 3: case 4:` written
    together compiles to a compare chain; written as three separate cases with the same body it
    keeps retail's five-entry jump table (0x0da8a0, 0x0da780, w49). (b) A three-case switch 0, 1
    shared, 2: write cases 0 and 1 separately to get `==1, <2, ==2`; merged `case 0: case 1:` gives
    a bltz test (0x073c88, w76). (c) A switch with the empty cases 1 and 2 (`case 1: case 2:
    break;`) between cases 0, 3, 4 gives the five-entry jump table (f_1165dc, w41). (d) A switch
    over 0, 1, 2 compiled `==1`, `<2` then `==0`, `==2` needs `base` to be an `int`; an enum switch
    is a linear chain (w33). (e) See rule 23 (`case 0: break;`). `_open` wants `==1, ==0, ==2` and
    is still open (see Not yet explained).
125. **Operand order of an `or` of a bit and a comparison**: the destination ties the or's first
    operand; to have the bit computed first but the comparison as first operand, pass both through
    an inline `Pressed(bit, stick) { return stick | bit; }` (arguments evaluate in order) (0x109af8,
    w57). Operand order of a commutative `|` also changes allocation (f_116410: `(b & 0xffff) | ((a
    & 0xff) << 16)`, w41). Compare rules 45 and 57.
126. **Float and constant shapes (w52, w56, w63, w69).** (a) A constant that retail loads before a
    sqrt's NaN branch is a local: `float one = 1.0f;` passed to the normalising helper puts the
    constant's lui/lwc1 in the block before the branch; with the literal inside the helper, `1.0f /
    sqrt` expands its constant operand after the sqrt (expand_operands leaves a CONST_DOUBLE until
    the divide is emitted). Where `float one = 1.0f;` is declared decides when its load issues:
    declared first, sched1 issues it early as a filler; declared after the negations (0x09e164) its
    load is the last insn before the branch and lands in the delay slot (0x09ff78, 0x09dabc,
    0x09e164, w52). (b) gcse hoists a frame address that every successor needs: the up vector's
    `addiu s,sp,16` sits in the entry block when two calls after the first sqrt branch use its
    address (w52). (c) A min against 1.0 written `if (x < f2) f2 = x;` on the variable (`float f2 =
    1.0f;`), not against the literal again, compares through the variable's own register; with the
    literal twice, cse makes a separate constant pseudo that stays live across a later call in a
    call-saved FPR (0x0fe674, w69). A float variable reused for two unrelated values is one pseudo
    set twice and is not tied to the load it was computed from; separate variables give retail's
    in-place `sub.s f0,f0,f2` (w69). (d) Source-last store goes first (rule 71) also for float
    stores of constants kept in registers; a pair whose constants stay live afterwards keeps source
    order (w69). (e) The operand evaluation order of a float subtraction follows the source: `a->x -
    b->y` loads a's field first; read the second into a local first (`float hi = b->m104; r = a->m72
    - hi;`) (0x0fafe8, w63). With a literal 0.0f instead of a `zero` variable the compiler reloads
    the zero from the word it just stored (`lwc1 +12`), so the variable is needed (0x0fc4a8, w63).
    (f) A flag kept in a local and set to a constant is threaded away; the member read back after
    the store is not (0x0fc1fc, w63). Constant-pool order is creation order: the two arms of `c ?
    0.9f : -0.9f` create 0.9 first; retail has -0.9 first and the plain ternary does not give it
    (unresolved, w63). (g) `int s = a1; if (c) s = 0;` gives retail's `sltu; subu; and` mask (ifcvt
    store-flag mask); `c ? a1 : 0` and `a1 & -(c)` gave a branch (0x0bc240, w56). An integer store
    of zero (`.i = 0`) in an arm stops cse1 replacing the constant with the live 0.0 register
    (0x0bc138, w56). A decremented count written as a new local (`int n = v - 1;`) makes it a
    block-local pseudo, so local-alloc gives the andi result v1 and the loaded count v0 as retail
    (0x0bc138); `blez` on `(n & 7)` needs the source compare `<= 0`. Reading `c->w31 * span` before
    the gate (retail hoists the load and mul into the first block) took one function from 62 to 23
    words (w56). (h) A float vector copy that must stay `lwc1/swc1` is three float statements
    through `float *`, not a `Vec3` struct copy (integer words) and not `Vec3` field copies (hoist);
    the source pointer is written `(float *)&((Vec3 *)base)[k]`, repeated in each statement
    (0x0da8a0, w49). A call whose last-use argument load is a float would be issued first by
    sched1's register weight; reading the float arguments into locals first leaves the integer
    argument load as the last use (0x0eba3c, w49). See rules 59, 66, 71.
127. **sched1 interblock motion lifts an address computed in a later block above an earlier `r = 0`
    move**: declare the pointer to the sub-object AFTER `r = 0` in the source (0x05a30c: priority 12
    against 0; retail has the move first and the addiu in the branch's delay slot, w60). Compare
    rules 48 and 71.
128. **An inlined constructor's zero-store order is decided by sched2 over alias-set chains, then by
    the pre-sched2 stream order, where the source-last store through a shared base register is
    issued first; read field types from the object file that owns the struct, not `int`
    placeholders.** For two stores sharing a base, retail order [first, second] means the source
    stored the second first (`{ buf = 0; cars = 0; }` for fields at 48 and 44). Proving function
    0x03200c, 12 words differing -> exact, with sparks/leaf buffer/skid buf as pointers and then the
    body order (w74). Also used on 0x1415a0 (w74). See rules 54 and 71; the dump-reading method is
    under rule 59.
129. **Residual sched1 and allocation shapes (w64, w68).** A union live from function entry (read
    before written) conflicts with everything; the 18 such unions in f_0de508 are why retail uses
    t3-t9 saved around the calls (w68). A block-move copy's last store carries REG_DEAD of the base
    register and sched1 issues it first (rule 71 applied to a struct copy): `e->prev = e->cur; e->id
    = n;` gives retail's x, y, z, w order (0x0e767c, w64). Statement order decides which insn fills
    a call's delay slot, because dbr takes the last insn before the call: `value = value / 10;`
    written before the draw call puts the quotient copy there (retail's 188 bytes), written after
    the call it gave 184 bytes (0x0e7cf4, w64). A float-typed local compare loop `while ((float)m260
    <= m264) { ...; m264 -= (float)m260; }` gives the bottom-tested rotated loop with `c.le.s; bc1t`
    (w64). A struct built with a default constructor that copies a 64-byte matrix and a 32-byte
    colour transform from .data (`Identity t;`) gives the 16-byte-per-iteration copy loop for the
    matrix, eight scheduled loads/stores for the transform, and the zero tail (w64). See rules 44,
    71.
130. **dlmalloc 2.6 `binblocks` is `bin_at(0)->size` (a chunk field), not `av_[1]`**: `#define
    binblocks (bin_at(0)->size)` and `binblocks &= ~block;` make sched1 order frontlink's loads
    before the store. This alone makes `_malloc_r` (NewlibMallocr.c) EXACT (checked on a scratch
    copy, w46), answering w26's open problem on 0x126090 (135 of 350 words, victim_size a1 in retail
    and t0 in ours) and its malloc_extend_top note (0x125e60: retail stores `top = brk` before
    `brk->size`; w58 still lists 2 words open). Also: `request2size` is an unsigned compare (`req +
    19 < 31`), not `(long)` casts; MALLOC_COPY / MALLOC_ZERO are dlmalloc's 2n+1 unrolled macros
    whose tests are on bytes (<=36, >=20, >=28, >=36) (w46); `_memalign_r` uses `(long)brk-p <
    (long)MINSIZE` signed (w59); small requests have no next-bin scan, there is an extra
    `chunksize(top) < nb ||` test, and the small bins are stepped two at a time (`if (idx < 63) {
    bin = next_bin(bin); ++idx; }`) (w26). Library-source rule 28 in a specific case.
131. **libgcc fp-bit `_fpmul_parts`/`_fpdiv_parts` are inlined at retail but exceed the 3.3 inline
    limit (`-Winline: inlining failed`), so the source needs `always_inline`**; libgcc2.c
    `__udivmoddi4` is likewise an inline function (`always_inline`, `rp = 0` in `__udivdi3`).
    pack_d/pack_f use the bitfield union (`dst.bits.fraction/exp/sign`), float QUIET_NAN is
    0x100000. Real library source beats a reshaped one: gcc 3.3 fp-bit.c's `ps_hh__` multiply took
    __muldf3 from 212 to 6 differing words (w46, w42, w58). See rules 28 and 46.
132. **PSP memcpy/memmove/memset/memchr/strcmp are PSP-written versions**: pointer name `iter`,
    `unaligned`; `while (unaligned++ < 4)` for the alignment loop; the unaligned copy in inline asm
    using `$at` and `rotr`; memchr builds its mask with a loop; strcmp loads c1b before the second
    compare (w46, w29). Source shapes behind rule 68's "PSP-specific" members.
133. **`fseek`/`__sflags`/`fopen_mode` shapes.** A string read by `*mode++` then `mode[0]` compiled
    with the increment kept; retail reads mode[1]/mode[2] without advancing (__sflags, w46). `return
    fseek(f, off, way) ? -1 : ftell(f);` keeps the -1 in a delay slot and the ftell block inline
    (0x15a3f8, 0x15a438); `streamoff r = -1; if (!fseek) r = ftell` parks -1 in a saved register (80
    bytes); if/else assignment moves the block out of line (w28). A switch's string-constant order
    in .rodata is the order of first use in source; retail's fopen_mode has twelve cases (no
    append-only or input-append modes) written in an order that gives `a r rb ab r+ r+b w wb w+
    w+b`, and cases that return a constant already seen add no new string (0x15a024, w28). Compare
    rules 69 and 72.
134. **newlib/BSD stdio and printf shapes (w33 unless named).** (a) BSD vfprintf: the `case` order
    in the switch decides reload's register rotation; the original order (L h l q c D(d i) [e E f g
    G] n O(o) p S(s) U(u) X(x), default) makes 6000 bytes match; writing the cases in the retail
    layout gave 123 differing words and the source order gave 0, because the retail layout is
    bbro's, not the source's. (b) `register` on the BSD locals (fmt, ch, n, m, cp, iovp, flags)
    fixes which of them get s0..s8. (c) `for (cp = fmt; *fmt != '\0' && *fmt != '%'; fmt++)` (no
    assignment in the test) gives retail's non-short-circuit `sltu/and`; `(ch = *fmt) != 0 && ch !=
    '%'` gives branches; `&&` of two comparisons becomes flags (sltu/and) at tree level, `&&`
    involving a field read through a reference does not (w15). (d) A `double` kept in registers
    while its words are read/written must be a local `union double_union` used as `d.i[1]`;
    `((__ULong *)&d)[1]` forces the double to memory. With a union member as the left operand of
    `<`, GCC 3.3 swaps the operands (`d.d < -eps.d` becomes `-eps > d`, a `__gtdf2` call), a plain
    double does not; this showed that d and eps are unions in retail's dtoa. (e) dtoa: `ilim = ilim1
    = -1;` before the switch; `mlo = 0` at declaration; declaration order decides the spill slot
    order: ints, then `union double_union d2, eps; double ds;`, then `denorm`, `x`, `L`, then the
    Bigints (mlo, mhi, S), then s, s0. (f) `if (s == NULL) r = f(buf, ...); else r = f(s, ...);`
    (two calls) matches where `s = buf;` first does not (wcrtomb 0x12b3d8, mbrtowc 0x16d950): retail
    keeps the result in two registers (w29). (g) CHECK_INIT in this build has no null test: `if
    (!_REENT->__sdidinit) __sinit (_REENT);`, and several stdio routines take the reent from
    `_REENT` (the global) rather than the FILE or the parameter (__sread, __sseek, __smakebuf uses
    _REENT for malloc/fstat; __submore takes only the FILE) (w29). (h) `static const double zero`
    folds (log, w_*), `static double zero` does not; k_tan is the old fdlibm with separate
    one/pio4/pio4lo and `return (iy == 1) ? x : -one / x;` for tiny x (the xxx[] array form compiles
    to 1928 bytes); e_asin has the braces round the small-x polynomial (w29). (i) newlib time code:
    `isleap(y)` is `((y%4==0 && y%100!=0) || y%400==0)`; the month-length test after the rule loop
    reads `ip[j]`; the day rollover is `mday >= ip[mon]` with `mday -= ip[mon] - 1`; the
    previous-year yday is `365 + isleap(tm_year)` without the 1900 (w42); `_tzset_r` skips the comma
    only once before the rule loop, so the second rule always takes the default US dates (w46). (j)
    strftime: cases in alphabetical source order, tables _DAYS/_MONTHS with length tables, `%y` is
    `(year % 100 + 100) % 100`, `%c` and `%x` copy names inline then one sprintf (w42). (k)
    Generic-locale members: the PSP port's time table uses 'July' (not 'Jul') for the abbreviated
    seventh month, and `moneypunct`/`numpunct` destructors are empty, the c-locale handle is not
    destroyed (0x1518e8, 0x1516c4, w28). (l) strncpy's 16-byte zero-store loop is `count -= 16; dst
    += 16; ((long*)dst)[-4..-1] = 0`; `__submore` writes its closing stores _p, _ub._base, _ub._size
    (an instance of rule 48) (w58). Library-specific shapes beside rules 28, 30, 31, 68.
135. **A throw() placement new of a one-word struct at node+8 keeps the null test; returning the
    node keeps it in v0** (0x0655a4). Two double words at +8 are a double literal: a literal pool
    load (`lw a2,LC / lw a3,LC+4`, which gas expands to lui/lw pairs), as in the Math.E ... SQRT2
    constructors (w45). Compare rule 6.

136. **A GU vertex written as four byte stores per word is a store to a packed struct**
    (`struct { unsigned color, x, y, z; } __attribute__((packed))`): GCC splits each unaligned word
    store into srl 24/8/16 plus sb, and sched gives retail's order; explicit byte statements cannot
    (0x0459d0, 0x045c14 EXACT, 580 B each, w78).
137. **Float constants are literals, not globals**: retail .rodata has a per-function pool (255.0f,
    then 2^31 for the unsigned conversion). Spelled `extern float D_...` the load is not hoisted out
    of a loop with byte stores (they may alias it); as a literal loop.c hoists it (w78).
138. **A colour packed in one expression gets a fresh pseudo per `|`** (`(r&0xff)|(g&0xff)<<8|...`,
    retail a0, a0, v1, v0); a `c |=` accumulator keeps one register (w78).
139. **Let loop.c make the induction pointer**: its init is placed after the hoisted invariants; an
    explicit cursor written before the loop is issued first by sched1 (0x0459d0, w78).
140. **Read an entry pointer, then advance it in its own statement** (`char *e = *(char **)(s + 36);
    e += a1 * 172;`): the load writes e's own register; the one-line form loads into a temporary
    local-alloc cannot tie. 0x04c668, 0x04c0a8 EXACT; 0x04c3c8 38 -> 22 words, 0x04c278 40 -> 22,
    0x04bf6c 56 -> 50; 0x04c910 and 0x04ca04 got worse with it, so check per function (w78).
141. **A dead iterator store retail keeps**: a 16-byte local whose int node word is written twice and
    never read, with the load between the two stores also typed int (it may read the slot), so flow
    keeps both stores; retail's frame has the 16 bytes at sp+0 (0x052788 EXACT, 132 B, w78).
142. **A raw call result kept in s0 across a destructor, with 1/0 made by branches**: close the
    local's scope before the test, `{ Pr tmp(..); r = call(..); } if (r) return 1; ... return 0;`.
    The shared false block's two predecessors stop if-conversion making an sltu (0x05de94 EXACT,
    w78).
143. **No landing pad in retail means the local has no destructor**: use a POD and reset it
    explicitly on each path (0x05dbf4 EXACT, w78).
144. **Keep a byte unsigned all the way to a byte-field store**: a `char` constructor parameter
    sign-extends the promoted argument and combine folds that into lb where retail has lbu
    (0x0692fc, w78). Compare rules 30, 41 and 92.

145. **Declare callees with their real return type: a load right after a call that returns a value
    takes v1, not v0.** With sched2 on, local-alloc widens a block-local pseudo's life by one insn on
    each side, so it conflicts with the call's v0 set even when the result is unused. CarWheelsSetLoad
    0x0bcc4c 2 of 262 words -> EXACT once WrapAngleSplitTurn is declared `float *` (it returns its
    argument), giving the reload `lw v1,32(sp)`; CarBlockApplySteering 0x0bc954 25 -> 23 (w79). May
    explain the 0x065d94 family's "v1 although v0 free" (w77, Not yet explained).
146. **Typed fields and pointer helpers set the order of two objects' accesses**: GCC's MEM_EXPR
    check (two different fields of one struct type cannot overlap) lets typed field accesses pass
    each other in sched1; accesses through a pointer helper (an inline taking `float *`) carry no
    field and stay ordered against every possibly aliasing store. When retail lets some of q's loads
    pass p's stores but not others, write the free parts as typed fields and the rest through
    pointer helpers. CarPhysics blend twins 0x0aeacc/0x0aedb0: all casts 21 words each, all typed 33,
    typed plus `AngleBlend(float *, const float *, t)` and `CourseBlend(const float *to, const float
    *from, t)` returning the value stored as a typed field: both EXACT, 740 and 692 B (w79).
147. **A fresh local per repeated block, not one reused variable**: `share = b / (a + b)` in a reused
    variable is one global pseudo that local-alloc cannot tie to the sum it divides by; as locals,
    sum and share tie into one register as retail (0x0bcc4c 37 of 263 words -> 7 of 262 from that
    alone: the f0/f1 swaps in both weight pairs, w79).

148. **The struct layout decides how a field address is split**: a char array field at an offset
    not a multiple of 16 expands as (base+i)+off16 then +rest (get_inner_reference); combine folds it
    back unless a call sits between the address and its use, and in loops each field becomes its own
    giv. Type the record with its real layout (0x078f20 EXACT; 0x076f98 `addiu v0,s0,2000; sb
    v1,5(v0)`, w81).
149. **A size loaded once across many calls was a variable**: cse does not reuse a const array
    element across calls, so retail's single load over many memcpy calls means a local (0x076f98,
    0x0b90ec, w81).
150. **Separate stack slots for the locals of sibling loops mean function-scope declarations**:
    block-scope locals in sibling loops share a slot (0x076f98, w81).
151. **`int n = db.rows; s->count = 0;` puts the store in the bound test's blez delay slot**
    (0x076f98, w81).
152. **A separate `move` for an if/else result means both arms assign**: cse make_regs_eqv makes the
    longer-lived of two equal registers canonical, so `x = base; if (c) x = f(base);` shares one
    register; retail's separate `move v0,v1` is `if (c) x = f(base); else x = base;` (0x0afebc 15 of
    48 -> 1 word, 0x0b07d4, w81).
153. **`addu v0,elem,base` with the element first means the add was done in int**: an unsigned short
    assigned from a sum is narrowed by convert_to_integer to a HImode add whose forced operand is a
    SUBREG, which commutative_operand_precedence puts second. Write an int variable and `& 0xffff`
    (0x0afebc's last word -> EXACT, w81).
154. **No early `if (n <= 0) return K;` before a counted loop when retail branches to the loop's own
    return block**: the early return sets K before the entry branch and dbr fills the delay slot
    with it (0x0afebc 196 -> 192 B, 0x0b07d4 320 -> 316 B, w81).
155. **An in-line zero arm shows an int result**: ce2 IF-CASE-1 hoists an if/else's fall-through arm
    above the test, then bbro lays the arms out by the branch guess; a pointer compared with 0 is
    guessed non-null at 81 percent, which moves the zero arm out of line, while an int compared with 0
    gets no guess and stays in line (0x0160fc GetRulesResult 3 of 15 -> EXACT as int, which its
    callers compare with 2 and 3, w81).

156. **A loop counter reused by a later loop is never reversed**: loop.c check_dbra_loop reverses only
    when the biv has no givs and its last use lies inside the loop. 0x0fb680 counts up in s0 because
    the same `i` serves the sort loop after it; a separate counter counts down (w82).
157. **`c->m68 = n + 1; n++;` differs from `n++; c->m68 = n;`**: the first gives a separate sum pseudo
    that sched1 can hoist speculatively above a guard (retail 0x0fb680 +0x278 `addiu t0,a0,1` before
    `bnez`); `++n` or `n++` on a register adds into n itself (expand_increment's single-insn path).
    78 -> 59 words (w82).
158. **Indexing a field array off the struct pointer keeps the pointer in the loop**: `(&c->m56)[j]`
    gives `sll; addu v0,v0,s3; lwc1 56(v0)` and adds loop-weighted refs to that pointer's
    global-alloc priority; a hoisted `float *s = &c->m56` does not (0x0fb680 s3/s4/s5 ranking, 96 ->
    78 words, w82).
159. **`n - 1` written in both loop heads** (`for (i = 0; i < n - 1; i++) for (j = n - 1; ...)`) gives
    retail's `move a1,v0; move a0,v0` and the latch copy `move a0,a1`: GCSE gives the inner start a
    reaching register, while `m = n - 1` once gives one shared register (0x0fb680 904 -> 912 B, 59 ->
    26 words). `j > i` and `i < j` compile the same (canonical compare) (w82).
160. **Retail re-reads memory where drafts hold locals**: the vtable, fields a call may change, list
    entries after calls, a global record's field after each store. Spell those as reads (0x0fbbe8,
    0x0fadd4 EXACT, w82).

From matching the last tenth of the game, in the order found (the addresses are the evidence; "near" and "not exact yet" mark what no match has proven):

161. `a == 4 || b == 5` before a block: put it in a bool, then `if (flag)`. In the bare `if`, cse
     carries addresses from the test into the block; retail forms its own there. (0x03c8c8)
162. Column names: `const char *key = "..."; db.Get(key, ...)` gives retail's key-before-table
     address order. (0x03c8c8)
163. A pointer field guarding an arm with calls: test it through its own local each time. That keeps
     the arm in line; one shared local changes registers. (0x03c340)
164. Two fields that retail stores and loads strictly in turn have the same type. (0x03c340)
165. VFPU statements whose addresses retail forms again after each one: `__asm__ volatile` with
     inputs only, no outputs and no clobbers. (0x01e14c)
166. Some argument addresses set up before lower-numbered ones: the early ones came from inline
     accessors (`Part(5)`, `s->WheelPos(1)`), the late ones are plain `&member`. (0x01e14c)
167. Display lists: an inline call inside `*dl++ = ...` makes the pointer step early through a copy;
     `*(unsigned int *)&f` in place keeps retail's `sw; addiu`.
168. `if (!x) continue;` puts a loop's body out of line. `if (n >= cap) return n - cap; return n;`
     gives `beqz; subu; move` and still reloads cap. (0x033918)
169. `Vec4 v = { 0, 0, 0, 0 };` stores integer zeros, so a later `+ 0.0f` gets its own `mtc1 zero`.
     (0x033918)
170. Matrix products: a row * width + column accessor for both operands. (0x09eb40, 0x0a12ac,
     0x0a3938)
171. `iz * 4 + ix`, not `ix + iz * 4`: the operand order of an addu is the source's. (0x0af788)
172. Vectors in the car code: `struct { float v[4]; } __attribute__((aligned(16)))`, not named x, y,
     z, w. That gives retail's x, w, y, z store order, the reloads after a store to another vector,
     and the `+1824` then `12(v0)` address split. (0x0b73b4, 0x0ba4a4)
173. `v.SetYZ1(-c->pos.v[1], -c->pos.v[2])` written at the call site, not a helper taking the vector
     by reference: retail loads off the car and stores off the vector. (0x0ba4a4)
174. Among equal stores or multiplies, the one where the value, constant or base register dies (last
     in source) is issued first and the rest keep source order; read the source order back from
     that. (0x0b73b4)
175. A down-counter beside a stepped pointer in a loop without calls is an explicit `p++`.
     (0x0ba4a4)
176. A by-value class argument loaded before the callee's loop came from an inline `operator-`
     result, not from a constructor call `Angle(-x)`. An inline `f(const V &hub, float travel)`
     loads travel before hub.
177. Copies of 8-byte rows: a copy between two different struct types, or a plain struct assignment,
     gives retail's lw,sw,lw,sw; a same-type copy constructor `{a=o.a; b=o.b;}` lets both loads go
     first. A type with a user copy constructor is returned in place, with no extra stack slots.
     (0x0f0aa8)
178. A pointer field of another class than its neighbours lets later loads move above its store; the
     same type, or int, holds them back. Give each pointer its real class. (0x0f0aa8)
179. A store that fills a load's delay slot comes after that load in the source. More than 32 memory
     references pending in one block also shift the order, so extra copies matter. (0x0f0aa8)
180. `x->arr[j] = Inline(...)`, the calls inside the inline, keeps j*4 in a saved register. `a[n] =
     v; n++;` differs from `a[n++] = v`. (0x0f178c)
181. Byte tables in an owner: struct array fields, `o->arr[i]`, not `at(o, i + OFF)`. Two tables at
     one index then share `owner + i`, in loops too. (0x06e8c8)
182. `int r = x % 1000;` as a named variable gives `subu v1,a3,v0; move a3,v1`; `x % 1000` written
     in the call does not. (0x06e8c8)
183. Text drawing prototypes have the floats before the ids: DrawKanaProportionalNoAlign(w, x, y, f,
     f, f, f, align, s), SwgDrawTextScaled(h, x, y, sx, sy, f, f, f, f, id, width, tex). (0x06e8c8)
184. The last statement that uses a base or value register is stored first, so write parameter
     blocks in field order. `x & -(x != 3)` is `if (x == 3) x = 0;`. (0x0722bc, 0x073840)
185. A load into v1 right after a call means the callee returns a value. (0x073c88)
186. `a && b` on int locals merges into one test; a `bool` local keeps the two branches. (0x0722bc)
187. `text = ..; f(text); text = ..; f(text);` (one variable set twice in a block) stops its
     operands being tied to the argument register. Two spill slots swapped: swap the declaration
     order. (0x0702cc)
188. A float declared at function scope and set again in several blocks keeps one register;
     block-local ones give another. `end -= at;` as its own statement keeps the result in end's
     register. (0x0bb480 family)
189. `continue;` after each append keeps that block inline and puts the last arm at the loop's end.
     (0x0bbcb0)
190. `share = 1.0f; if (pull > share) ...` keeps the constant in the register of a variable reused
     later. An inline FAbs keeps the abs value; a ternary is split into two compares. (0x0bb840)
191. Zero stores issued too early: the field is float, not int. For `a = b = f()`, the store whose
     base dies last goes first. (0x0c3e34)
192. Stores ahead of a member's constructor call are member initialisers (`: flag0(false), ...`),
     not body statements. (0x15af2c)
193. A run of zero words beside a `char` store is `memset(arr, 0, sizeof arr)`; the char store then
     keeps its source place. `v[i].f` through an inline `T &operator[]` gives `addu base,off`.
     (0x15ba88)
194. In a constructor, one table's +8 stores alternating with other stores: the third word is an
     `int` count in every table, and each table has its own element type. (0x15d318)
195. `if (a) { if (b) { fail; return 1; } }` and then the next test with its own copy of the fail
     block, not `(a && b) || (...)`; an `||` arm has its own `return 1;` even when the same return
     follows. (0x087f34)
196. Nested ifs with the same call in every else, in place of `a && b && c`, give the this-based
     loop pointer and its s0 copy. (0x0878b4)
197. `addiu -1; bnez` with a count that is not constant is `for (left = n; left; left--)`.
     (0x086d0c)
198. `if (w == NONE) x = 0; else switch (w & 15) { ... case NONE: x = 0; }` gives retail's direct
     branch into the NONE case and one shared 255; an inline returning NONE or w & 15 does not.
     (0x037f48)
199. A store of 0 in the delay slot of a warning's Printf: `x = 0;` comes before the Printf.
     (0x037f48)
200. `int s = 3; if (v >= 0) s = v;` gives `bltz; li a0,3; move a0,v0`; `v < 0 ? 3 : v` puts the 3
     out of line. (0x037f48)
201. Long runs of clears are plain field order; a constant's last use is stored first, so 1764,
     1744, 1748, 1756, 1772, 1768 is `m1764 = m1768 = m1772 = K;` after m1760. (0x0ed314)
202. Colour and alpha packed into a vertex by `srl` 24/8/16 and `sb` is one word store, `v.colour =
     c | alpha << 24;`, into a packed struct. (0x026ffc)
203. Two saved registers swapped (s2/s3): their priority is uses against length of life, so a
     `continue;` after an arm, which moves a block's copy, can lower one below the other. (0x0c40b4)
204. Compiler-written copies: scalars and plain arrays of one class never wait for each other. A
     struct or class member is copied through a reference, so it waits for every member whose type
     it contains; one holding a `char` waits for everything. Floats finished before a vector copy
     starts: the vector holds floats. `lwc1/swc1` strictly in turn: one-float class objects
     (angles). A class with a constructor is copied without its tail padding. (0x03cf94, 0x03d528)
205. src/race/CarCopy.cpp has the race car's member list with types proven by both copies: +88 is a
     one-int object with a constructor; +1896, +1960, +1980 are angles, each followed by a plain
     float. (0x03d528)
206. Swg containers: tree node colour is an enum, not int; the word at +4 of a script value is a
     pointer, not int; leave iterator operator= implicit. A template body with try/catch goes out of
     line, so write it in the tagged function. (0x068588, 0x0698e4)
207. Vector `[n]` is `*(begin() + n)` and a full push_back passes `end()`, with an iterator
     constructor taking `T *const &` (retail's reload off the object, `lw v0,36(s1)`). (0x06b4a4)
208. For `if (old)` keep the call in line with an inline that sets one pointer local in both arms.
     For a failed cast sharing the null arm: `if (v == 0 || (f = cast) == 0)`. (0x068e6c)
209. Splitting `Handle object(new X)` into two statements loses retail's cleanup flag; keep it
     joined.
210. Retail loads .y before .x, or waits for both stores, after stores to a local Vec2: the loaded
     point is another struct type (GCC treats .x and .y of one struct as independent). A separate
     type plus `Set(x, y)`. (0x0b1ccc, 0x0b1e9c)
211. A constant loaded before a sqrt inside a loop is an inline's argument (`WithLength(v, 1.0f)`).
     A pointer used in a loop and again after it is one function-scope variable. (0x0b1e9c)
212. Course row copy before Find, `lw a1; lw v0; sw; sw; lw a2,24(a0); lw a3,8(a0)`: call
     `CourseIndex(ChosenCourse(g_sequenceRaceRow))` with no named Rec, and inside CourseIndex read
     the table through a local pointer (`CTable *t = &g_courseDataBase; t->index, t->count`),
     `index` declared int. (0x010378)
213. `base[i].field` gives `addu off,base`; `T *p = &base[i]` gives `addu base,off`. Take the base
     pointer before the loop; give each loop its own counter. (0x010378)
214. A flag typed `bool` instead of `char` lets int loads pass its store; a function returning bool
     needs no `andi` at the caller. (0x010378)
215. Guarded tables: a function-local `static T t[] __asm__("D_...") = { T(...), ... }` with an
     inline constructor, returned; the compiler makes the guard byte. (0x065f60)
216. std::min is `if (b < a) return b; return a;`, not a ternary. String `=` and `+=` are inline
     functions that call out-of-line assign/append, so `this` is evaluated first. (0x0668f4)
217. A new object in an argument: plain `Handle(new T)`, no extra allocator base; the empty
     resume-only landing pads come from `new` itself. (0x0646c0)
218. Temporary text from a `?:` or a call: an inline by-value helper with the allocator as a default
     argument (`make(const char *s, const Alloc &a = Alloc())`). (0x0668f4)
219. Vector erase: `last - (l - f)`, with the iterators' own operator- returning a count, keeps `sra
     3; sll 3`. (0x062bd4)
220. Two unrelated values in one register, one after the other: reuse one variable. (0x0fe2a8,
     0x0fe064)
221. A ratio-or-zero tail as `if (x != 0.0f) {ratio} else {0}` keeps the main arm in line.
     (0x0fdee0)
222. Assigning a struct returned by value to a local, or copying it through one, adds a stack slot;
     pass it straight as the argument. (0x10156c)
223. A global int that retail loads only after a store through `this` is a struct field; a plain int
     is loaded ahead. No "memory" clobber on VFPU asm where retail keeps a float across it.
     (RaceSound)
224. `lui r; addiu r,r` of one global at every use, even after calls: one local pointer to it, set
     at the function's start. (RenderInit)
225. Vertex copies that strictly alternate lw/sw are array elements (`w[i] = o.w[i]`); named fields
     let the loads move up. Closing `*pa = a; *pb = b` with all loads before the stores: both
     cursors have one pointer type. A `return x` that costs a `move v0`: the function is void.
     (RenderInit)
226. `if (p)` on a pointer kept as `unsigned` goes out of line. `T *c = m->c; delete c;` stays in
     line, `delete m->c` goes out of line. (0x04b724)
227. Temporaries of different empty allocator types with destructors each take their own 16-byte
     stack slot: give each container its own allocator type. Two separate `if (..) return 0;` give
     `move v0,v1`, one `||` does not. (SwgPlayer, not exact yet)
228. Scale and raise a coordinate in its own variable (`x *= 1 - d; x += ...`). Write the whole term
     in both arms when retail has block-local chains with joined tails. One `from` variable for two
     lerps makes the second wait for the first. (0x0e2b38)
229. Name a quotient's numerator (`num = ...; t = num / t;`): 68 words to 4 in 0x0b1084.
230. A union member set in place, against one set through an inline by address, swaps their stack
     slots. (0x0e2d10)
231. A store issued before the argument moves of a call to a function defined earlier in the same
     object: that callee is declared pure. (0x0dc0d0, 0x0dcc00)
232. Floats that two switch cases both use are function-scope variables; byte unions are per case.
     (0x0dcc00)
233. A pointer held as an `int` loses the "probably not null" weight, which changes the register
     order. `else r = 0` instead of a start value gives `move a0,zero` in the branch slot.
     (0x0dfca4)
234. Extra narrowing steps in an inline (int to unsigned short to short) lengthen the loop as the
     loop pass counts it, so constants stay inside the loop. v0/v1 swapped round a halfword store:
     `rx = u.v; k->r[n] = rx;` with a function-scope `unsigned short rx`. (0x0dedd0)
235. `subu v0,1,cur; subu v1,1,v0; move cur,v0`: `cnt[1 - cur] = m; cur = 1 - cur; cnt[1 - cur] =
     0;`. A named `other` set before the stores keeps cur*4 in a saved register. (PolygonClip, not
     exact yet)
236. Vector asm operands: "m"(p[i].x) gives `addu off,base`, "r"(&p[i]) gives `addu base,off`. As
     "=m" outputs with a char field they force other fields to be read again; as inputs they do not.
     (PolygonClip)
237. `if (x >= 25) return x - 24; return x;` gives beqz with the subtraction in the slot. x and y
     swapped in f20/f21: convert y in its own local before the call. `if (flag) { draw; return 1; }
     break;` gives `beqzl; move rr,zero`; `if (!flag) return 0;` does not. (0x07659c)
238. Do not add const arrays that retail does not have to move strings about: they break the data
     check of earlier tables in the file, and they are not the game's code.
239. Car and rival loops: `Slot &car = arr[i]; const char *name = (const char *)car.a; if (name)
     ...` keeps the body in the loop with 0/4 offsets on a global record; on a stack record index
     the array directly. (0x016348)
240. `li v0,1; bnez v0` left over from an "all ready" flag: `int ok = 1;` before the loop, `if
     (!used) continue; if (bad) { ok = 0; break; }`. One variable per Get: a `void *rec` reused for
     two moves `move a1,v0` early. `*total = x` written in both arms raises that pointer's register
     priority. (0x016348)
241. `T &r = arr[i];` taken before the calls fixes a late address and a swapped a/b copy. An
     argument address set before a0 came from an inline returning `const int &`. `state != 6 &&
     state != 5` stays two compares through an int accessor. (RaceSetup)
242. Vector `_M_deallocate` as an inline with a pointer parameter, so `if (p) free(p)` stays in
     line. Hold the old end in a new local (`T *end = v->last; destroy(v->first, end);`), not a
     reused `last`. A try/catch around a throw() copy leaves no code but stops motion between
     blocks. (0x05e404, 0x05b780)
243. Hinted tree insert: each arm has its own copy of the plain insert call. An 8-byte functor
     passed by value is copied by the callee. (0x05cc58, 0x05c698)
244. A callee declared `int` that returns nothing changes the order of the stores before it: Printf
     (0x00d354) is an empty `void` function. The same word tested twice and reloaded: read it as
     `int` once and as a pointer once. (0x004198)
245. `s_cellSize[1]`, not `s_cellSizeByte`, gives `lui v1; lw a2` after Get. A global's address kept
     as `s1-276`: name the global directly each time, no pointer local. (0x03de58)
246. `if (x == -1) continue;` for the first test only, then a plain `if (...) return`, gives an
     out-of-line body with retail's registers. An early `return 0;` plus `return &p->recs[idx]`
     inside the loop fixes the register order. (0x005c34, 0x034cfc)
247. `mov.s f20,f0; div.s f20,f20`: both calls first, then a separate variable for each quotient.
     (0x035aa0)
248. A `case` that seems to fall through into the next: write the shared statements in both; the
     compiler joins them after register allocation. (0x0c21b8, 0x0c1860, 0x0c0edc)
249. Clears that stay behind a float store are floats; a pointer load that stays ahead of float
     stores can be a union member. (0x0c0984, 0x0c0270)
250. Declare a local after the statement whose temporary has the lower stack slot. `T *row =
     &member; *row = p;` keeps the member's address in a register. (0x0bef6c)
251. Display list commands: `Put(p++, 0x8006)` with `inline void Put(short *w, int c) { *w = c; }`
     gives the pointer copy plus `ori 0x8006`; `0x8000 | c` inside the helper cuts it to `li
     -32762`. (0x0d55ec)
252. `T *s = &o->member;` gives x as `OFF(o)` and the rest as `4(s)`. An inline helper's copy of a
     stepped pointer changes registers: store the fields directly. `*p++ = n; n++;` differs from
     `*p++ = n++`.
253. sceKernelDcacheWritebackRange returns void; declare it so. (0x0e5394)
254. Clamps: when retail keeps the value and its MAX in two registers with two plain moves, write `v
     = MAX(v, 0.0f); t = MIN(v, 1.0f);` on one variable; a later use of v gives it retail's
     register. (0x108c54, 0x1094f8)
255. Two-way values: `f = a; if (c) f = b;`, not if/else, lets constants and loads carry over to the
     code after it. A store written in both arms keeps an earlier stored value usable afterwards.
     (CamShake)
256. A member inline reading its own fields avoids the `addiu` that a const & parameter makes. A
     field read through an inline `const float &` stays behind earlier stores to the same struct
     type. (0x084ffc)
257. `p = head;` before `if (n > 0) {...} else r = 0;` keeps r apart from p and both zeros
     (0x0f7c5c). One result variable plus a direct `return -1` lets that return jump past the final
     `move v0,v1` (0x0f9e04).
258. A second copy of `this` used only for the last store is a loop over a one-element array, `for
     (i = 0; i < 1; i++) x[i]` (0x10b7f0). One function-scope pointer shared by two loops stops a
     load moving above a stack store (0x0f80c8). Give a struct its real int fields: 2- against
     4-byte alignment can decide whether `a->file[i]` is stepped (0x10b6f0).
259. `% 2` pick: `if (k == 0) r = 3; else r = 7;` with one `k` shared by all the draws gives `sltu
     v0; sll a2,v0,2; addiu a2,a2,3`. (0x0f9f88)
260. Output block: a count read from an array after the first two `*dl++` lines, not before them,
     when retail loads it between them. (PolygonClip, not exact yet)
261. Swg script values (many drafts from 0x0502bc to 0x05b964 show this store order): the word at +4
     is `void *`, like the vtable word, not int. A handle's constructor writes `refs = (int
     *)HeapAlloc(4); *refs = 1;` without a local. Models in SwgPlayer.cpp: swg04ValueBase,
     swg04NewHandle. (0x04e74c)
262. Declare SwgHeapFreeNoThrow throw() in string destructors (gives the blezl/bgtzl shapes). `if
     (found) return value; return Handle(0);` with the empty return last. (0x04ef20, 0x04f070)
263. List constructor: the head typed as the node, the links as the base type, prev stored last. An
     address kept in a saved register for both a string's constructor and destructor needs a pointer
     parameter of an inline, taken before the interrupt calls. (0x0529a4, 0x04fddc)
264. Equal constant stores put the constant's last source use first: write done, time, time2 to get
     time2, done, time. (0x0edf18)
265. An if-arm placed before the branch is the else arm: `if (det != 0) {...} else dst = p;`.
     (0x15f238)
266. A `bool` array store lets int loads and `j++` pass it, `unsigned char` does not. `if (a != 1 &&
     a != K)` on an int local merges into flag arithmetic; nested ifs keep both branches. An inline
     returning the word `c0[i].w`, not the struct, keeps `base + i*4` as its own hoisted register.
     (not exact yet)
267. A field set through an inline `Set(int &x, int v)` is stored before the next field's load
     (0x0ce7e4). A `float v[4]` point keeps its first store ahead of a constant's load; give it an
     empty constructor or the owner's constructor disappears (0x01d4b8).
268. `T *d = call(); arr[i] = d + i;` counts down as retail does; `arr[i] = call() + i` does not.
     One function-scope counter for all loops when retail has them in one register. (0x01d17c)
269. `if (!x) continue;` in the outer loop, in place of a nested `if`, fixed s6/s7. A bound loaded
     before the branch ahead of the loop is a local. (0x0cf1c0) Two values swapped in a0/a1: declare
     the a0 one first.
270. Declare a callee as returning int, even if the result is ignored, when the next load avoids v0.
     (0x0e5760)
271. Of two like statements, the scheduler puts first the one that uses a register for the last
     time, so swapping them in the source can swap retail's order. (0x0e9820)
272. `if (c) x++;` stays a branch when it is the inner if of the first arm of an if/else. (0x0e8ac8)
     `const float k = ...;` declared early sets the constant pool order without moving the load.
273. Mode jobs: a cell size shared by several checks is read once after the first Get into a local
     and passed to the inlines; `bool f = A || B; if (f)` instead of the bare `if` (273 words to 46
     in 0x00b100). ScreenReq's m8, m17, m18 and customTour are bool, m16 is unsigned char. SelectNum
     search: take the output row's address before reading the number. (0x009c30)
274. Name a key or point struct's fields (tx, ty, tz) instead of an array: a load of one field is
     then independent of a store to another through any pointer. (0x0e0778, BlendAllKeys, BlendKey)
275. In a loop over two arrays of keys, `sets[0].keys[i].f` written out gives `addu off,base`; a
     named pointer gives `addu base,off`. (BlendTwoSets)
276. `mtc1; swc1` beside `sw` stores: one float variable declared outside the switch, set in several
     cases, each with its own store. (0x0dedd0, 0x0df538)
277. A zero word stored too late but copied on as a plain zero: `union { int; float; }` set to int 0
     (0x10156c). `x = f; x = x * a; x = x * b;` in one local keeps one register (0x0fd6f8). A load
     after the loop's slti, before it in retail: read the value after the `if`, at the head of the
     last block (0x032918).
278. A variable set twice in a block is left to the global allocator: that stops a constant tying to
     its product and puts a list cursor in a0. Where retail uses two registers, write two variables.
     (0x0c5b04)
279. `switch (code[pc++]) { case 0xf0: ..}`, not `op -= 240` first (0x099948). Fix-up fields have
     their real pointer types (0x0d5d80). Repeat shared tail stores in each arm with early returns:
     the scheduler only moves code between blocks in regions of at most 10 blocks (0x0f9444). `short
     j = field;` above the test, `j = j + 1;` in the arm (0x0f966c).
280. `if (!x) { print; return -1; }` lets the arm's setup move above the branch; an else arm at the
     end does not (0x0f7860). `dst[i] = (f = Get(..), memcpy(..), value);` forms the destination
     first (0x097cbc).
281. Zeros stored z,y,x are `x = y = z = v`. `addiu s,X,192; 12(s)`: the class holds a 16-byte
     aligned Vec4. Limits and scale constants are function-top locals (0x091d9c). A one-char struct
     keeps a character an unpromoted byte (0x08a488).
282. Vector `+=`/`-=` through `float *to = &x; to[0] += ...` stores x, then loads y and z. By-value
     float arguments make all the sums or loads before any store. Take an address where it is first
     used. The view's axis order word is an enum, not int (0x0f3bb0, 0x0c453c).
283. A load ahead of a clamp with its scaling and store behind it is a named local. (0x0e3bb0)
284. Swg text drawers: `current = number;` then `int offset = number * 10;`, both before
     SwgEndGlyphRun; `rec = records; rec += slot`; stores in the order key, width, pages; plain
     px[0], px[1], py[0], py[1]. A null test on a pointer gives beqz, on an unsigned beqzl.
     (0x047b84, 0x048410, 0x045f8c)
285. An array loop that retail keeps (not unrolled, a -1 set inside it) has an exception handler in
     it: give the element's base class a destructor, even an empty one (0x029824). If only the -1 is
     not hoisted, the loop was larger when loop.c ran: look for a setter called twice (0x0392b0).
286. Float constants are hoisted in order of first use: work out `w * 0.5f`, `h * 0.5f` into locals
     before the stores (0x0392b0). Of two equal-length float chains the one written first is issued
     first.
287. Declare a callee's real return type even if unused: it moves the next load to v1. A loop test
     is copied ahead of the loop only when short: `(t = p[i+1].time) >= 0 && t < x`. An unsigned
     local keeps `sra; srl` apart where int merges them. A call in each arm (`if (a) f(x); else
     f(y);`) gives the joined `move a0,v0` at one jal.
288. Same odd register (a2, t2, a3) in several arms: one function-level variable set in each arm
     (0x0daf64, 0x0db0d0). `w &= m; w += x;` ties the mask to w's register, `w = (w & m) + x` does
     not.
289. Constructor stores: write the fields in address order and put last the one retail issues right
     after the constants' last users (0x02c650).
290. Step a loop pointer last, after the `if`, to swap the v0/a0 of a pointer copy and a flag
     (0x0d55ec).
291. `(pal + i)->to.x` in place for x, then `T *to = &(pal + i)->to` for y and z: `addu off,sp` plus
     the second pointer (0x0e486c).
292. Table copy after other stores: `T *to = table; for (i = 0; i < 3; i++, to++) *to = src[i][k];`
     (0x00b100). A count loaded before a struct copy is read into a local before the copy
     (0x00c0c4).
293. Switches: store the global in each arm, not through a variable stored after. Reuse the outer
     switch's variable for the inner value (0x00bbc0). `Param again; bool f = A || (again = row,
     Is(again, 5, n));` keeps the second row's stack slot apart (0x00b100).
294. Handles: `Handle value(new X)` with the address formed after the `new` needs a constructor
     declared, not defined (0x0602c0). Member pointer calls: `(value.get()->*op)(right.get())` with
     inline accessors (0x060d18).
295. A library copy loop in `try { } catch (...) { throw; }` leaves no code but stops motion between
     blocks. `if (void *o = h.object)` marks the test as a pointer, so the null arm counts as
     unlikely.
296. `unsigned c; if (p != 0 && (c = cast(p)) != 0) f(c);` with a throw() cast puts the call out of
     line. A key compare declared int drops the `andi`. `const Key &k = f();` loads through a saved
     register.
297. Const scalar members set in a command class's init list let the argument store move above the
     pointer-to-member temp's stores (0x15c698).
298. Tables that reload `first`: pointer and count into locals, then two inline calls, Attach (first
     = last = p, n) and Resize (last = first + n) (0x15a7b0). With no reload one Set does it:
     Release, first, last, n (0x15fc18).
299. "Add or return 0" is an inline Insert member of the list; the caller clears under `if (p) { ..;
     return p; } return 0;` (0x0234a4). Write level 0 of a mipmap or command loop with the loop's
     own expressions and `lv = 0` (0x0235ac). Write a global's address in place, one variable per
     icon (0x01b4e8).
300. A float multiplied in place (`b = x * b; g = b + half;`) keeps two equal constants in two
     registers. `lhu; seh` with the lhu value reused: an `unsigned short` local cast to short at
     each test. The variable read last from a pointer is loaded first: swap the two reads. `ay - py
     > 0` instead of a local dy keeps `a && b` as two branches. (0x0e98e8, 0x103ea4)
301. In a vector sum write the operands and the result all as `float v[4]` vectors: every load then
     comes before the adds and the w store (0x0b9644, 0x0c1e54). The orientation quaternion is a
     class of its own, not the vector type (0x0b9e1c). Two bit field masks swapped, one copied from
     the other: swap the arms of the if (0x0bfe38). A constant that loses its saved register:
     shorten its life by storing it later.
302. A callee's return type can be the last few words even when unused: 0x06dcb0 (4 words),
     0x074430, 0x07659c matched once the callee was declared int.
303. Flag fields are `bool`: `unsigned char` aliases everything and reorders stores. With a local
     that has a destructor in scope, a leaf callee defined earlier in the file is nothrow and does
     not end the block: keep retail's address order. Take a fraction before the index sums if retail
     issues the later sum first. `v.Set(v.x, -v.y, -v.z, 1.0f)` keeps x in its own register before a
     call. `step = next; k = next;` in that order keeps `next` a register of its own. A pointer-copy
     helper puts the load first. (0x0a7118 ... 0x0be470)
304. A texture matrix written through a plain `float *`, not a union member, puts the stores around
     it close to retail's order (0x02bdcc).
305. Virtual calls: an ignored result whose slot is declared void gives vtable v0 / method v1,
     declared int the reverse (0x162870, 0x161e94). An argument register loaded before the call is a
     parameter the declaration lacks (0x16237c).
306. `*d++ = value` in every arm, not a shared d++ after them, raises the value's priority
     (0x07d89c). The arm in line in retail is the `if` body: invert the test (0x086bec). One `return
     -1` after a positive joined test goes out of line and fills the slots (0x08b910, size right).
307. Order of blocks: a switch block that ends in `j` is the case written first (0x0c8360). `if (ok)
     {..} else {print}` puts the shared print last with its text set above the branch (0x09590c);
     early returns do it for 0x095f08. `a || b` before one return splits or moves blocks (0x115068,
     0x115180). One nested `if (a && b ..)` instead of `continue`s changes the s-register order
     (0x10b0f8).
308. A table address formed again after a loop, or `move s0,v0` of it: `for (i = 0; i < 1; i++)`
     over a table of one (0x1131dc, 0x113328). A pointer set inside the loop gives `move s1,a0`
     before it (0x112c98).
309. sceIoLseek returns long long, so the next load takes a0 (0x112c98). A one-float angle struct
     loads clear of a vector copy (0x0c9d2c). A bool inline for the second test fixes the branch
     (0x092d40). An inline that supplies the constant sets it last (0x0929b4).
310. A callee declared void or returning a value changes the order of the stores before its call.
     Stores to `p->x` and `q->z` of one struct type may be reordered; through a float pointer they
     stay in source order.
311. Scratch variables shared by several loops belong at function level: higher register priority,
     and they stop sharing a register with a dying operand. Of several differences the one written
     last kills the shared operand and is scheduled first. (all in 0x0c67e8, 1072 words to 4)
312. A bitfield in a struct with char members conflicts with spill stores: make the padding int. A
     plain `if (x != y) {...}` carries the address register over the block, an inline returning bool
     does not (0x010b4c).
313. Argument order in a prototype shows in the moves before the call (0x0bbc1c is (Engine *,
     float)). One variable shared by both arms gives retail's register priority. An asm with two
     outputs in one array wants one "=m"(array) and 16+%0. `continue` arms in a loop put the big
     body behind the loop end. A block-local `Vec4 off = {...}` lets its loads pass an earlier
     store, a static const copy does not. Separate r, g, b variables plus a result variable of its
     own (0x0cb358).
314. gcse numbers the values it keeps by the hash of the symbol's NAME (gcse.c hash_expr_1: h = h *
     129 + letter, then modulo a table size that follows the function's insn count). So where two
     globals' upper halves have each other's saved register, or retail keeps one global's `lui` and
     not the other's, the stand-in NAME is the cause and no change of the code will help. Do not
     rename: write in the draft's header which global must come first, and report it. (0x03e51c,
     0x0eefd8: g_cellValue against g_raceInfoOwner)
315. Single-use `lui` halves alternate v0/v1 store by store: read retail's source order back from
     them (0x02e264, 0x02ec38). The last field store in the source is scheduled first, since the
     base register dies there; `j = i` ahead of the loads moves its copy up (0x0ee3cc). `m508 = h`
     before `h * half` keeps that store last (0x0ea8b4). A one-element array gives the longer static
     init (0x040f54).
316. A flag stored among a new object's fields must be `bool`: as `char` its store waits for all the
     others (0x071510). An array at a multiple of 16 in a flat struct gets no stepped pointer in a
     short loop, inside its real nested record it does (0x06cfec). Fewer `return X` arms (break to a
     shared `return 0`) lower the answer's priority (0x06dac0). Inner switch arms that `return 1`
     themselves, outer arms breaking, give retail's order before a shared call tail (0x07251c).
317. Of two arms with a common tail the earlier block gets the jump, and its a0 move goes ahead of
     the store: put the plain arm first. A name typed `const char *` with an int row makes the row
     word load first (0x0170a8).
318. loop.c charges a copy for an address held in a user variable (an inline operator='s `this`)
     when it cannot be replaced: write e[i].a / e[i].b directly. A reference declared after an inner
     loop is not hoisted. Stack slots are shared only between objects of the same type. A `static
     inline` template is not inlined in functions placed before its instantiation: use plain
     overloads (0x015204).
319. Member pointers: pass the literal `&Class::slot`, not an extern constant, and reach object and
     argument through inline accessors (0x054358, 0x0547d0, 0x0549ec). A string free declared
     throw() gives `blezl` on the unwinding path; one that can throw swaps block and count there.
     The size word worked out before the heap call is stored ahead of the vtable; a `void *` word
     after the vtable puts the vtable store first. A base destructor declared but not defined runs
     once in the unwinding path. `if (empty) return X; return f();` keeps the result in v1 with a
     final move to v0 (0x05977c).
320. A statement between two calls (`float z = 0;` after the base call) lets the next call's floats
     go before `this`. A `void *` member does not share its type with a `char *` stream position, so
     the later load goes ahead of the store. `Group *g = group;` first lengthens the life of `this`
     and lowers its priority. Int accessors on short fields give `lh`. Work a value out after the
     early return or the divisions if retail does. A bool field with `!(x & 8)` and globals read in
     place made 0x106bdc exact.
321. For `a = b = r` the last store in the source is issued first. An early `textures` local moves
     the scheduler's 32-access barrier (0x049fcc). A string and `const CharAllocator &a` named first
     put their addresses after the call, in that order (0x04f940). A count written through `refs` in
     a VarHandle constructor keeps the stack slot shared (0x053e2c). Use the machine's own map and
     push_back (0x05099c).
322. A virtual slot whose result is ignored: declaring it int instead of void removed the v0/v1 swap
     at setMember(vm->keyProto, ...) (0x0678b0, 0x06b0f0). A tree node's colour is an enum, so its
     store does not conflict with the int count. A hint insert whose result is ignored is declared
     void. Map operator[] uses an iterator class with one node pointer, not a pointer to the local
     iterator. Two landing pads merge only when both frees use the same symbol spelling. `new` plus
     its handle in one full expression gives retail's landing pads; a map constructor takes the
     allocator and makes its comparison itself (0x05e980). A null test that takes null as likely:
     the null arm first and apart, not `if (p) {...}` (0x067024).
323. A union member read waits for stores of every type; read through an inline `const float
     &Value()` it waits only for floats. Give words that must not wait for each other unrelated
     types: an order word an enum, a count an int, a pointer global a pointer, not an int (0x0b7ff4,
     0x0c078c). When an exact sibling has the same tail, copy its statement order (0x0c0b3c).
324. Fields of one struct type never hold each other back; the same scalar in two struct types does;
     a store through a union member holds back every later load it could overlap. Step a value in
     place in one variable (`f = a; f /= b; f = 1.0f - f;`) to keep its register, and test against
     the variable when a constant shares its register. Argument moves follow declaration order, so
     floats may need declaring before pointers. `(b - a) * t + a` loads b first. A load that starts
     both arms ends up in the branch's delay slot. A non-null pointer test keeps its arm in line, an
     integer test moves it after the return. (cameras, 0x080f90 ...)
325. A wrap helper taking a plain int freed the map manager's base register (0x0ae24c). A void
     prototype for a normalizer whose result is unused fixed the x/y copy order (0x0ad82c). Nested
     by-value results moved the lui of 1.0 (0x0ae674). Two equal loads can leave sched2 in the
     reverse of source order (0x0aaf68).
326. A matrix product whose rows keep their own counters goes through a flat accessor At(r, c) =
     m[0][r * 4 + c] on all three matrices (0x09bb28). Test a global pointer directly, not through a
     local copy, when registers rotate. `x >>= 1; x = (x + n - 1) / n * n;` as two statements gives
     the temporaries their registers. A memmove count built in a reused variable (`n = total - i; n
     *= sizeof(T);`) goes straight to a2. (0x024b34, 0x02463c)
327. `if (a) goto x; if (b) goto x;` instead of `||` changes the branch guess and so the saved
     registers (0x1011fc). A forwarder must return its callee's value (0x01f264). A byte read that
     passes float stores is an `int :8` bit field (0x0c2908). `u1 = u + k` worked out before the
     vertex writes makes u die there and fixes the byte order; the packet address is taken at the
     end from a pointer copy (0x033e40, 0x034448). `mov f3,f0; swc1 f0` means the field is read from
     memory each time, no local (0x0fd80c). A limit held in a variable, with the value beside it,
     keeps bc1f out of line (0x01eee4).
328. Scheduling: a constant put in a variable 6 or more insns before its store is hoisted and stored
     last. The statement where a value dies issues first. Float zeros must be typed float: float and
     int stores do not depend on each other.
329. Registers: one variable reused in two blocks is a global pseudo; two flag sets need two
     variables (0x0841e0). `length -= time` reuses length's register (0x0fc4a8). A struct aligned 16
     keeps the split address, aligned 4 folds it (0x07ea64). One `return 0` at the end of nested ifs
     stays unhoisted (0x07e73c). A checksum helper taking the size in bytes puts `p = in + 24` ahead
     of the counters (0x084580).
330. A `= 0` local set inside the `if`, just before the call, puts an instruction between two loads
     and lengthens the first value's life (0x06b0f0). `__dynamic_cast` declared without pure or
     throw() counts as a call for the branch guesses (0x0678b0). A vtable stored after the first
     fields means those fields are in the base class (0x05c2b0).
331. A condition joined into a `bool` before the `if` stops the global's address being kept across
     it (0x08b910). One shared `else n = 0`, plus the difference in its own local with MIN(avail,
     left), gives retail's `min` operands (0x08d190).
332. The store that is the last use of both `this` and an argument goes first. The prototype's
     parameter order sets the argument moves (0x0c84a4). A table entry read into a local first makes
     the other load go first (0x0c801c). Write each arm out in full, call and error check included:
     cross jumping merges them (StreamBase). Values and stores of one branch go inside it
     (0x112aa8). An index worked out again from the counter at the loop's end gives the stepped copy
     (0x0ca0bc). One shared `li v0,1` before a store at the end means the function is void, not
     `return 1` (0x095f9c).
333. An angle class whose default constructor sets 0 through an inline setter's parameter keeps a
     float zero in a register across the array's clearing loop. Saved registers of equal priority go
     by pseudo number: a size read into a local before the first memcpy takes the first one
     (0x0897ec). A pointer read from a typed member but held as unsigned does not wait for int
     stores, and its test is not taken as likely (0x0f3634).
334. setMember `virtual int` gives vtable v1. A pointer held in a variable makes three quantities in
     the block, so the scaled index gets v0; `quad = quads; quad += index;` frees a1 for the loop; a
     throw() lookup does not end the block. An object part built by placement new, with ~T calling
     the real destructor, drops the extra base destructor from the landing pad; `if (h.get())` is
     predicted as a pointer test, `!h.isNull()` is not. (SwgPlayer 0x04c7b8 to 0x0539dc)
335. A variable used by two loops belongs at function scope (0x0c67e8). The switch arm written last
     falls into the shared tail and is scheduled differently (0x010b4c). Declare a callee's real
     return type even when it is ignored: it keeps v0 busy after the call. `f = Get(..); memcpy(dst,
     f, n);` as two statements in a loop gives that loop its own upper half of `dst`. The arm
     written first gets the shared address register. `if (!ready) break; Finish(); break;` adds a
     use to each local object and raises its priority; `if (!x) continue;` for `if (x) {..}` changes
     the branch guess.
336. One variable shared by two like results gives retail's register (0x0f1fdc, 0x0f013c, 0x03f61c).
     Point values given at the declaration put the zero stores in retail's order, and a scissor
     macro on two corners, stepping the pointer itself, forms the full screen words again
     (0x0eb440). `try { memcpy } catch (...) { throw; }` stops motion between blocks (0x0eaca0).
     Rectangles in one function must be one type to share a stack slot (0x0702cc).
337. A bool inline around `x < 0` removes the 79/21 prediction and so raises the loop's frequency.
     Wrapping an index as a plain int (`CourseWrapInt(n + 1)`) frees a slot at the entry. An
     inline's result assigned straight to `p->arr[i]` gives product + element. With two equal
     counters, the one copied first is read by the loop test, and the one named in the loop
     condition by the guard. (CarPhysics 0x0a7eac, 0x0af140, 0x0ad084)
338. A const table in the file's own rodata must be defined there as `extern const` and read by
     name: its loads wait for no store (Race2DPieces). In a switch, retail lays the first source
     case right after the dispatch; the last case has no jump at sched1, so two cases that share a
     tail must not include the last one. A statement after a block's last call changes the dependent
     counts, and so the order of the argument moves. `bool in = x < 32; if (x >= 0 && in)` puts the
     later test ahead of the branch. Clearing the result in both halves of a test keeps later tests
     out of the block before it. One list pointer variable over the function keeps its last value
     out of a0, if assigned directly and not through an inline. Colour and direction fields as Vec4,
     not float[3] (0x0e5a60).
339. Large functions (0x0b2f18): points of one kind are their own struct; an angle passed by value
     and wrapped in a member gives the loop's store order; a vector used by several loops is two
     function-level floats; the slope is one variable a loop; `v.Set(..); v -= a;` for a difference;
     a vertex helper adds the centre by field and returns the point by value.
340. `return <constant>;` (not 0 or 1), or a `goto`, makes gcc guess that branch not taken; `r =
     constant` in an if/else gives no guess (0x0d2790). A double argument computed into its own
     local first puts the other argument addresses after the conversion (0x08f988). A value loaded
     into a0 and stored in the call's delay slot can mean the callee takes no argument.
341. One .eh_frame CIE per object: different CIEs in one source mean several original files.
     Splitting changes what a caller knows of its callees (a callee compiled earlier in the same
     file and unable to throw ends no block and needs no landing pad). By this test Model.cpp,
     Huffman.cpp, MapLight.cpp, PolygonClip.cpp, MapReflect.cpp and MoviePlayer.cpp (the constructor
     of CMovieHardSub, 0x08a3c0 to 0x08a71c) each hold several files.
342. Containers: a container base whose allocator member has a destructor gives each inlined copy
     its own cleanup. An empty allocator of the same type shares its stack slot.
     `vm->stack.pop_back()` beside a `stack` reference makes the list head load again. Branches: `if
     (Get(handle))` through an inline accessor is guessed as a pointer test; a bool inline around a
     cast removes that guess. if/else with one return at the end, not an early return, puts the
     landing pads in retail's order. A repeated tail call plus return in one arm adds two uses to a
     value. `extern const` member pointers defined in the file load ahead of stores. Write a
     handle's count through the field (`refs = alloc; *refs = 1`). `start = fn ? fn->entry : ret`
     keeps the second `if (fn)` test. (SwgPlayer 0x054574 to 0x05aaf8)
343. A ring's Next is `int n = i + 1; if (n >= size) return n - size; return n;`, not `i++`
     (0x032298). `T q = {x, y, z}` counts as one extra memory insn in sched1 only, which moves the
     32-insn barrier (LightCar). Reading a global matrix through a reference stops two identical
     uploads from being merged.
344. Loops that never run (a local count that is always 0) are dropped late: they leave a loop
     boundary where they stood, keep loads below the last store in front of them, and leave the
     stack slots of their by-value temporaries unused. A `do { } while (0)` with a literal 0 leaves
     NO boundary in GCC 3.3.3 (this corrects the earlier line on macros). Where such a loop is the
     only fit, the header must say that it never runs, which traces prove it and that its body is
     our reading (0x0b2f18).
345. The order in which the entry saves the parameters is their order in the declaration, floats and
     pointers mixed. A `T *const p` parameter (as `this`) lets a branch skip the reload of p.
     `SetCoord(&v.y, Smaller(v.y, limit))` gives the scaled value f1.
346. A database getter (Get, Find) written as an inline that takes the record as a parameter adds
     one move of the record: it fixes the argument order at the calls (0x0b90ec, 0x0b94b0,
     0x0ed58c). Keep the cut whole number in the index variable: `at = (int)f; at = Wrap(at);`
     (0x0b708c, 0x0fcc08). One variable reused for an unrelated value settles register conflicts
     (0x0c4df4: the scaled speed in the variable of the later angles). An address passed directly,
     not through an inline's reference parameter, is not moved above the branch (0x0aa204).
347. Only brought drafts closer: a vector class holding `float v[4]` with a Set() gives retail's
     store order (0x0804bc); a field read into a local before the type test fixes loop registers
     (0x0c38f8).
348. An error constant loaded before the parameter copies means an early `if (!ok) return ERR;`, not
     a preset result. Swapped s registers can mean that each case returns itself (GamePacketProc) or
     nested ifs with the work inside and the plain return last (0x085f90, 0x086c50).
349. A matrix struct with 16 named floats instead of m[16] fixed the load and store order in
     ViewProjection. Matrix44 takes the pivot by value (Get, Set), the rest through At. `for (int i
     = 0; i < n; i++)` over e[i] becomes the down-counter by itself (0x086d0c). `int m = 8; m = n <
     m ? n : m;` gives min with the 8 loaded inside the loop.
350. Text drawers take the colour floats before align and string (FontText). The sound code's square
     root is `sqrt.s` as inline asm: no NaN test (Sound3D). Splitting a source that holds several
     retail objects made two channel coders exact.
351. A float's bits read through a `const volatile unsigned int *` macro keep a load after a call
     from sharing v0 with the result (Model.cpp F24). `if (!pl) goto none; switch ... case 2: none:`
     gives one shared block, ?: does not. An inline accessor returning &objs[i] gives retail's
     element address. Every colour command through PutCommand(p++, ...).
352. Sprite vertices by macro, not inline, or loop.c hoists the constants. A node loop body that
     ends in `continue;` with the restart code after it, not an else, fixes parameter priority ties
     (RecordTable, GeModelDisplayList).
353. A class whose constructor is in another object file gets a landing pad: its `new` arm stays in
     line and the global is read again (MoviePlayer 0x08a9cc). One variable for two successive
     handles ranks it above an address's high part. Two floats instead of float m[2] delay the next
     global load. A loop test that works out `len <= 0` and inverts it keeps the xori. `x1 = px +
     x1` swaps the operands; a separate result variable keeps px first. Plain float locals and
     `const float` ones load their constants in a different order. (0x102730, 0x102aa0, 0x074240)
354. A constant pointer parameter (`T *const p`, or `this`) that is spilled reloads from an
     unchanging slot, so stores do not wait on it (0x033e40, 0x034448). `total = a;` placed after a
     is computed, then `total += b;`, gives the total 4 uses and its saved register ahead of loop
     constants (0x032e14). The arm written last keeps the shared tail and the other jumps to it:
     retail showing mode == 0 first can come from `if (mode != 0) {...} else {...}` (0x0d7568).
355. A value read through an inline accessor goes through its own pseudo, so its load is scheduled
     later. A setter taking an index leaves its stores not known apart. A table that first releases
     its (empty) old entries leaves a block boundary without any instruction. A callee declared void
     instead of int changes the register picked after the call.
356. A loop copying from a pointer index into a member array is not reversed (0x0c9bd8). In `new
     T[1]`, a nested member object whose constructor writes at a non-zero offset makes the address
     form before the constructor call (0x039480). An empty out-of-line constructor and destructor
     above the global keeps the initialiser's call arms in line (0x0bf190). Variables set to 0 plus
     one shared `goto error` exit gave LoadModule's registers (0x0004a4).
357. Give each skipping test of a search loop its own `continue;`, with the step in the for clause:
     gcc then leaves out its loop-exit guess for that test, which puts the step behind the calls
     (0x160000). `if (!u || flags == 8) continue;` covers only the first test. `for (int i = 0, k =
     0; k < n;) { ... int next = i + 1; i = next; k = next; }` keeps next in its own register; the
     565 colour written as one expression gives retail's registers (0x0156d4).
358. A vector type decides the load and store order: `float v[4]` members conflict with each other,
     named x, y, z only with the same field. The array was right in CamTV and CarPhysUpdate, named
     floats in CamOnBoard's table entries; it breaks exact functions in CarPhysics, so test it for
     each file.
359. A const table defined with its values in the same file is read-only, so stores do not order its
     loads; an extern const does not get that (0x082984). Declare an address local (`float *q =
     &p->x`) where it is first used. An address taken through a reference after a join is made ahead
     by PRE; reusing one float variable instead of a second one picks f2 or f3.
360. A written `return -1` makes gcc guess the test not taken and hoist later code; a variable
     holding -1 avoids it. One variable for each role across two like blocks fixes register priority
     (TextureLists). An inline int predicate with an early `return 0` puts the flag in its own
     register (0x087b68). The refusal first (`if (!p) refuse; else accept`) drops the leftover
     shared address set (0x0878b4). One variable for a byte offset and a later block number gives
     retail's registers (0x044294). Setting j before i in both arms fixes the pan table order
     (0x110664).
361. Allocate and free through a temporary allocator, `Allocator().allocate(n)` and
     `Allocator().deallocate(p)`, also inside placement new and base destructors: it gives retail's
     landing pads and saved registers (0x04a648, 0x04b9c4, 0x04e1a0). Set the vtable in the
     constructor body, not through a constructor argument. Constant tables `extern const`, the
     stored pointer with its real type instead of `void *`, and `if (x) use; else make` (0x04a648).
362. A script value's second word passed as a pointer (0x05b964); one variable for block address and
     spare size (0x04dfa0); a named reference to a local taken just before the next local is
     constructed (0x050754); `append(first, last)` with `last - first` as the count (0x05a44c).
363. Before anything else on a draft with floats among its parameters: compare its parameter order
     with the declarations in the sources that call it (`git grep 'Name('`). Exact callers often
     declare the true order. The colours of the text drawers stand right after x and y, not at the
     end; putting them there made SwgDrawText and SwgDrawTextCentred exact at once.
364. A constant kept in a variable ahead of a loop with no saved register left is rebuilt at its
     use: the words look the same but the loop is shorter for the allocator, which can fix an s7/s8
     swap (0x0362a8). Zero stores that sink below neighbouring int stores belong to pointer members
     (0x089644). Two loads in the wrong order before two ordered stores: read into named locals, the
     one retail loads second first (0x0070ec). A default string's address allocated too early: set
     it in the else arm, not ahead of the test, and keep the offset in its own local (0x15c098).
365. Checked for every draft and settled: parameter order against the callers' declarations (all
     agree now) and the declared return types of the functions a draft calls (correcting them
     changed nothing in 0x0fe674, 0x0f7da8, 0x114184, 0x033034, 0x0be874). Do not repeat.
366. Vector asm that names its vertices as "m"/"=m" operands, not volatile with a "memory" clobber,
     lets a counter's decrement cross it; the masked count is its own value, copied into the loop
     counter (0x02c984). A struct copied beside others with a type of its own (Colour4, not Vec4)
     changes the scheduler's order of the copies (0x02d420, 19 to 4 words). Picking the frame's
     buffer (`buf[frame++ & 1]`) before the first store ends the counter's life early (0x0e6b88). An
     address set in the enclosing block and used in one switch case is not hoisted by loop.c; write
     the arm that does nothing last (0x0d71f8). A second `T *p = &global` inside a loop shares only
     the high half; a mode variable set to a constant in two arms before the varying set loses
     priority and goes to the stack (0x0d6280).
367. From the scheduler's dumps: a step whose only dependents are in other blocks has priority 0 and
     goes last; a test in the same block keeps the written order. After reload the base of a pointer
     in a hard register is unknown, so its stores conflict with stack loads unless both references
     carry a name; a plain scalar on the stack has none, an array element does. A load written after
     a division waits for its trap. A volume that is multiplied later is a float from the start
     (0x111be0).
368. A `count = 0` loop can be folded before the first schedule. It then acts only as a barrier, not
     as a block boundary, so it does not prove "one more block" (0x0be874).
369. Constants loaded "too early" come from code written after the next `if`. A field's type sets
     its alias set and so the store and load order (bool against unsigned char, void* against
     unsigned char*). A value worked out before an initialiser puts that initialiser's stores in
     field order. A global's address taken inside the inner loop is lifted out of both loops; taken
     before it, it stays in (0x0eaeb0). `(p->a + k)->w` against `p->a[k].w` sets the order of the
     loop pointers' first moves.
370. A loop as the last arm of an if chain gets its own exit block, which changes its counter's
     register (0x001c24). Results in a fresh pair of locals, not the parameters (0x101f7c). `bool b
     = true; if (x == K) b = false;` keeps K in a register; `b = x != K` makes it an immediate.
371. Which arm comes last: an arm that ends in a jump when the scheduler runs ranks register moves
     above stores; the arm that falls through does not. If a store and a move are swapped before a
     join, invert the condition (0x047f7c, 0x047248, 0x048838, 0x04f248, 0x0525f4; `if (last == cap)
     grow(...); else ...` in push_back gave most of 0x059cd4).
372. `if (a) continue; if (b) continue;` is not `if (a || b) continue;`: block frequencies change,
     and with them the float registers.
373. One local reused in turn (the glyph's place, then its width) settles the scrolling drawers.
     `width *= sx;` as a statement after the negations is not the product inside the first
     expression (0x04ce2c).
374. Words that are also accessed as bytes are a union, and their clears then wait for float stores
     (0x0ecc4c, 118 to 2 words). A two-call if/else goes in the `found != -1` arm, with the plain
     store in the else (0x0a9330, 136 to 13). Setting a vector through an inline Set(x, y, z) works
     out all three values before storing any (0x0e3bb0, 0x084cf4).
375. A 0.0 used after a division must be written after it, or it shares the quotient's register
     (0x0e3bb0). The order of the constant pool in retail shows the statement order; the grade does
     not check it.
376. A call result stored through an inline's pointer parameter forms the global's address before
     the call; a reference parameter does not (0x035ef0). A shared `fail: return r;` reached by fall
     through keeps the store ahead of the result move (0x0886c0). Loads of equal rank issue in
     source order: working a value out early in a named local and storing it later moves the load
     and leaves the stores in order (0x02d420).
377. Table cells: `inline int CellSize(int type) { return s_cellSize[type]; }` makes the table
     address live long enough for loop.c to move it out of the loop; a plain s_cellSize[1] does not.
     Reading the size inside memcpy's last argument puts it after the g_cellCopy address. Through an
     inline function (db, col, row, size) the row name gets a register of its own, so its load comes
     after the `lui`s; the macro loads it first. A second lookup needs its own cell and size
     variables (0x03fe80, 0x076f98).
378. A local table with an initializer is read-only to the compiler, so later stores do not wait for
     its loads; memcpy from an extern does not do this. A value used directly in the expression
     loads straight into the argument register; a named local loads one place earlier.
379. The source order of a switch's cases is not the layout order: register preferences pass on in
     source order, so an earlier case steers a later one (0x06cfec, 0x06e8c8).
380. Copying a member struct {float x, y} keeps a store to one field from holding back a load of
     another. `bool` arrays have an alias set of their own. The arm that sets a variable to a
     constant, written first, halves that variable's priority.
381. Send every float component through one variable set in many cases. A case put after `return`
     and reached by goto keeps both copies of a value; a goto also lowers its target block's
     frequency, so use `(a && x) || y` instead. Read `*s` each time rather than a copy, and test `<
     0` with the glyph arm as the last else (0x07dacc).
382. A 2D array `arg[i][k]` gives index+base add order; a union member through a pointer gives
     base+index (0x0de508). Stores by array name don't conflict after reload; stores through a
     pointer do, and that sets how early the first store goes (0x0e7254).
383. Values worked out before a long run of stores get their `or`s first. A constant in a local,
     stored after the next four words, keeps its register number but dies later (0x0e7254).
384. Register priority (global pass), as fitted to the dumps: int(log2(refs) * F / live length *
     10), F = 2 x the frequency at the life pass + the frequency after sched1. Equal integers go to
     the lower pseudo. Work out what is missing from it before writing.
385. Frequency: a bool inline drops the pointer guess on a null test; `continue` instead of an
     enclosing `if` makes the body rarer.
386. Live length: a pointer local (`T *p = &x; F(p)`) adds one copy that vanishes at allocation, +1
     for all values live there. For block-local values, shifting before the call and reading fields
     in struct order changes sched1's load order.
387. Loop pass: a constant used twice in the loop (`&cars[i]` again) is moved out in the first pass
     and can leave a weaker one to the second (0x0c38f8). A size read into a local after the first
     lookup is served before the address formed after it (0x0c32f0).
388. WHEN ALL ELSE TIES, CHECK WHETHER THE BLOCK ENDS IN A JUMP. The jump counts as one more
     dependent for some steps, such as arguments taken from the stack frame, and the step with more
     dependents goes first. `break` to one shared `return 0` against a `return 0` in the case
     decides this (0x06e8c8, 6,660 bytes from 2 words; exact 0x109f04 shows the same).
389. A trailing `return;` in a scope holding an object with a destructor is not a no-op: the
     destructor runs, then a jump passes over the unwind code, and the block ends in a jump
     (0x00e334, 6,452 bytes from 2 words). Look for it where the last block's order is off.
390. Local copy propagation forgets registers at a label, so swapping if/else arms can lose a shared
     address register. An arm that returns first keeps the label.
391. `-fsched-verbose=6` prints the lists of dependents; 3
     gives only the ready lists.
392. The return type a callee is declared with matters in both directions: a call that sets v0 cuts
     the chain of output dependences and changes ties in the second scheduling pass (0x0ecc4c). Vec4
     as float v[4] moved the y/z loads ahead of the flag stores (0x084cf4). sched1 adds the
     dependence on the next call only for steps that use a value crossing no call, and that decides
     ties.
393. Tested over every file with an open draft: turning all 41 `void` declarations of value
     returning callees into their real type brings no draft closer and breaks 12 exact functions
     (CamTV, RidgeCarBase, CourseRoadLine, RidgeMycar, CarDriveStep, Sound3D). Retail's callers
     there saw `void` (Vec3TransformBankE100, Vec3SubInl, WrapAngleSplitTurn and others). So do not
     change a declaration in a file with exact callers for the sake of the definition; only where
     the dump asks for it (0x0ecc4c did).
394. An address named before a call and used once after it (`const Vec4 *second = q + 1;`) is one
     more step in sched1 and is folded into the call by local-alloc: it fills a missing slot
     (0x0b0d98). A helper taking a class (RingIndex) in place of a plain int adds 2 to the live
     length of values that cross the loop (0x0a9330).
395. Reading a global struct through a pointer drops its name, so after reload its loads conflict by
     alias set and gain dependents (0x111f98). One variable set in several places goes to the global
     allocator, which changes who gets v0 or $f0 (0x110a04, 0x0dd880).
396. A 4 byte local forced to memory by an "m" operand has no name for the scheduler, even with its
     address taken; `volatile` gives it one, so array loads pass its store (0x029b58).
397. (From dumps and arithmetic, not yet confirmed by a match.) gcse has (instructions / 4) | 1
     buckets, and PRE numbers its new values in bucket order, so the function's instruction count
     before gcse decides ties between addresses of stack objects (0x051ecc needs 472 to 479 against
     our 466). The live length used by the global pass is measured before combine and doubled for
     constant and address values, so steps that vanish later still move priorities.
398. An opacity or flag set in each arm of a test is hoisted above both branches before the first
     schedule and keeps the block count (0x0cac88). A matrix seen only as raw words must not share a
     union with floats (0x02bdcc). A field read into a local once for two tests takes one step out
     of a loop that sits on the size limit for moving constants out (0x102ec4). A float constant
     used by two calls as a local set at the top frees the argument register (0x109134).
399. An address kept in an int field gets an anti dependence on a load of another int, so in sched2
     an unrelated store goes ahead of it; written last, it is still issued before the store that
     uses the sum (0x10d4d4).
400. (Fits the dump, not proven by a match.) Each `r = constant` ahead of a variable's other sets
     doubles its live length for the allocator (0x044644: 50 steps with two `r = 0` count as 200).
401. One variable for two unrelated floats lowers its priority and moves it to a higher f register.
     Of equal loads through one pointer, the one last in the source ends the pointer's life and
     issues first, so read r, g, b in reverse to get r before b (both from 0x0d9f8c, 39 to 34 words,
     still a draft).
402. (Seen in dumps only.) `if (x) return 0;` ahead of the main arm lets the second if-conversion
     move the 0 above the branch.
403. PROVEN by 0x0c8bf4: each `x = 0` (or other constant) ahead of a variable's other sets doubles
     its live length for the allocator, so write the constant arm first or last according to the
     priority retail shows (confirms the 0x044644 note). A `goto` past a quiet case makes the
     skipped block 70% likely instead of 50% and raises the priority of the values in it.
404. (From dumps only.) Uses in bodies that are merged after allocation count separately, so 8 or
     more uses raise a value's rank; a `return` in an inline gives no goto prediction; a call to a
     function found pure earlier in the same file gives no call prediction.
405. PROVEN by 0x0aa748: two or three loop counters of equal value are one counter passed by `const
     int &` to an inline helper; cse and gcse share its load while it is still memory, which leaves
     the copies. A loop's first test with a constant register of its own means the start value is a
     local set once before the if and used by both loops (`int first = 1;`).
406. PROVEN by 0x0e2f9c: an inline helper taking the address of a local adds one live insn per call
     before allocation, which can settle ties between s registers and sched1's order; it adds none
     where the address is a field behind a pointer.
407. PROVEN by 0x0c61fc and 0x0c644c: an index clamped as `i = i < 0 ? 0 : i` takes its zero from a
     variable known to be 0; of several, cse picks the one used furthest down the function, so a
     result cleared in the branch and used to the end gives retail's own zero register.
408. PROVEN by 0x0fc4a8: a zero tested at the top and a value loaded later need separate variables;
     sharing one lowers its priority and swaps the float registers.
409. PROVEN by 0x0ffb1c: an address taken before a call lets another ready insn fill the slot after
     the call in sched1.
410. PROVEN by 0x084cf4: a value picked by an if and then overridden is two variables (the share,
     then the factor); that moves the float registers.
411. PROVEN by 0x033034: a constant's high half leaves a loop only if it is formed on every round. A
     branch folded away in cse1 still ends cse's path, so a literal after it is loaded again (there:
     an inline helper's optional clamp, switched off by its caller).
412. PROVEN by 0x0e8a24: of two speculative steps of equal priority, sched1 takes the one that adds
     fewer live registers, so declare a value inside the arm that uses it to let the other go first.
413. PROVEN by 0x031094: a separate call in each arm, with the loop step in the for clause, keeps
     the step out of sched1's idle cycles; delay slot filling then makes both copies.
414. PROVEN by the channel codec (0x0443e0, 0x044644, 0x04506c): only `if (n >= K) m = K; else m =
     n;` becomes a min after the loop pass, so K keeps its register inside the loop. `unsigned char
     r;` unset plus `default: r = 0; break;` lowers r's allocation priority. A plain load used once
     moves down to its use, one that zero-extends into an int variable does not.
415. PROVEN by 0x0fa7f0: `*(int *)&f` on the variables, with the result in a second float, keeps the
     bits and the sum in separate registers. A const scalar read counts as a constant and doubles
     its live length (halves its priority); `table[1]` read into a local does not.
416. PROVEN by 0x0f7da8: a second array indexed as `[i * 4 + k]` shares i*4 with the pointer array,
     so neither address is stepped and both are formed anew each pass.
417. PROVEN by 0x04d8a4: the same trailing statement written in both arms of an if is merged only
     after register allocation, so it lengthens lives. By 0x059cd4: no landing pad round a
     constructor call in retail's exception table means a real C++ constructor made the local. By
     0x08bb10: a thin inline wrapper round a library call can turn a near tie in register priority.
418. PROVEN by 0x02822c and 0x02832c: naming all products and diagonal terms before the stores gives
     retail's order in axis matrices. By 0x09b4dc: one variable reused for the y and z differences
     gives the load order. By 0x07d948: `while (*s) { c = *s; ...` with unsigned char c and unsigned
     short code puts the copy in the branch slot. By 0x022c30: the first global stored right after
     the base address is fetched sets the registers.
419. PROVEN by 0x0e29b8: an inline accessor with a constant choice (GroundSet(0/1)) delays jump
     threading past the branch guesses, which gives retail's block order. By 0x0bdbdc: a register
     saved but never used can be a loop constant whose only use was the clamp of an unused result
     (`if (p < k) p = k`); k must be loaded before the loop's first jump. By 0x0bdcb0: the angle
     class's own unary minus adds 4 insns per use before gcse and none to the output; three uses
     moved the hash table size and settled a tie between s registers.
420. PROVEN by 0x160a30, 0x161df8 and 0x163240: when retail's early loads skip an argument register
     (a1, a2, t0), look for a following call that passes a value still live there and add it as an
     argument. By 0x1620ec: field stores written in the order handler, base, cursor, the cursor
     worked out from the stored base (`self->base + len`), not from a local.
421. PROVEN by 0x003404: a callee that only reads and is defined earlier in retail's file may need
     `__attribute__((pure))`, which puts the saves and kept addresses before the first call. By
     0x0cee28: a heap sort is the textbook `while ((j = 2 * i) <= n)`. By 0x08de54: an address
     stepped through a copy (`move v1,s1; addiu s1,v1,N`) is an indexed array in a while test, used
     again after the loop.
422. (Seen once, 0x0d9f8c, still a draft.) Float bits through `*(unsigned int *)&local` leave the
     float in its own f register; the union inline takes another one.
423. PROVEN by 0x0408b8: write a walking pointer as `e = host + i` inside the loop; `e = &entry[1]`
     with e++ has a known constant start, which doubles its live length and halves its priority. By
     0x0eaca0: a block that ends in an unconditional jump at sched1 (an inline with an early return)
     stops the join behind it from moving up, with no try block. By 0x0a9330: a local holding 1, set
     before the loops and used in the loop test, gets no register; reload forms it at the test,
     which flips the later v0/v1 turn.
424. PROVEN by 0x0424a4: when each branch has its own full copy of the tail, the compiler joins them
     only after register allocation; until then the boundary holds the order. By 0x0cc438: members
     read into locals first (height before width) fix the load order apart from the order of the
     arithmetic. By 0x114184: a second pointer copied after the call gives a reload that becomes a
     `move`.
425. PROVEN by 0x1147dc and 0x1113e4: set fields through the full path (`v[ch].pos.y`), or embed the
     caller's own struct as first member, so that the stores count as independent. (StreamChannels.c
     looked built with -fno-strict-aliasing until its struct was right; it is not.)
426. PROVEN by 0x15261c: define library functions without throw(), even if the header declares it.
427. PROVEN by 0x0d9f8c: sched1 adds up the pending memory accesses at every join. Past 32, the next
     store flushes them all, and every later load waits for that store (even a constant like 1.0),
     so the store's inputs are issued early. If retail works out a stored value late, put the later
     load (there `rate = 1.0f / k`) before the store in the source. Of loads through one pointer
     with equal priority the last in the source is issued early, because it ends the pointer's life:
     reading red, green, blue gave retail's f0/f2/f1.
428. PROVEN by 0x015204: globals typed `long` where the record's fields are int: after reload the
     stores to the record do not wait for the loads of those globals, so they issue earlier.
429. (One test, 0x0a737c.) A union member adds no dependence between stores at known, different
     offsets from the same base register. There a union cast on the lap store alone brings 18 words
     to 2 without being believable source; it was left out.
430. PROVEN by 0x05c2b0: a member copy inside a rethrowing try, with the position passed as a class
     iterator, makes the copied object's fields be read again afterwards.
431. (From dumps, 0x02e8e8, still a draft.) Address halves that PRE puts on an empty edge join the
     block in front at ce2, ahead of sched1, and then rank above a plain `= 0`. Retail's order there
     (the clear first) fits their joining at ce3, after register allocation: the edge held something
     more at ce2 that was gone by then.
432. (Measured on 0x0804bc, still a draft.) An arm after a block makes the block end in a jump; its
     stores drop to priority 0 in sched1, and the load before the branch then goes first.
     local-alloc moves a single-use load next to its use, so who gets v0, v1 or a0 depends on where
     the copy to v0 stands (0x09c720).
433. PROVEN by 0x0e428c: on equal priority sched1 issues the insn with more dependents first, and a
     load's declared type sets that number: read as an int, not a pointer, it gets an anti
     dependence from every later int store and moves ahead. (See 0x015204 for `long`.)
434. (Measured, no exact function yet.) A memory constant used once but set in an earlier block
     moves to its use after sched1, so its two insns still lengthen the lives there. An
     unconditional jump inside a loop region stops sched1 lifting anything from below it.
435. PROVEN by 0x09c43c: a constant used once and set in a local before a branch counts in the
     earlier block at sched1, then local-alloc puts it back beside its use. Try this first when a
     move or a register looks as if there were one more block.
436. PROVEN by 0x024d24: a dead division still leaves its zero trap. Next to an identical trap it
     vanishes only at the very end, but it moves the schedule before that. Look for a dead rounding
     that a sibling function has.
437. (Measured on 36 small shapes.) These leave no block boundary at sched1, all are one block by
     cse or ce1: try/rethrow around code that cannot throw, a local with an empty destructor, an
     inline early return switched off by a constant, do {} while (0), an empty if, a constant
     switch, a loop over one element. A loop left by an unconditional break leaves a barrier, but
     its notes are still there at sched2.
438. PROVEN by 0x03bc38: a table row held as an int and cast to `char *` at each use is really a
     pointer. Its load then does not wait for int stores, which changes the order of the stores and
     argument addresses before the next call.
439. (Measured on 0x0eefd8, still a draft.) Before register allocation sched1 prefers the insn that
     ends a register's life.
440. (Measured on 0x0fd80c.) The early constant of 0x09c43c needs its `lui` to have no other use; if
     another use shares it, the load stays where it was set. An int constant set early is propagated
     away before sched1, so only float and memory constants work.
441. PROVEN by 0x0e7114: a redundant mask on a shifted float's bits, `(bits >> 8) & 0x00ffffff` as
     the matrix writers have it, vanishes in combine, but cse shares its constant with a later `&
     0x00ffffff`; the constant is then made earlier, which settles a sched1 tie.
442. PROVEN by 0x051ecc: a map lookup that keeps `end()` in a local (`iterator last = end(); if (i
     == last || ...)`) has 5 instructions fewer ahead of gcse than one that compares with the call.
     That settles gcse's hash table size, and with it which of two equal values takes s7 or s8.
443. PROVEN by 0x05a01c: `Alloc().allocate(n)` and `Alloc().deallocate(p)` in a class's new and
     delete, plus a temporary allocator in the base's destructor, keep the second base pointer for
     unwinding. An inline constructor that takes the owner and reads the field inside the call loads
     it straight into the argument register.
444. PROVEN by 0x02a910, 0x029b58: an index worked out twice in place (`&buf[cur][(i + 1) %
     cnt[cur]]`, then `dist[(i + 1) % cnt[cur]]`) loses its second division, but the zero trap still
     counts at register allocation. No named `j` or shared count.
445. PROVEN by 0x029b58: floats that sit on the stack beside vector asm are plain locals that the
     asm takes as "m" operands, never `volatile`.
446. PROVEN by 0x02b854: vector asm that names its vertices as operands ("=m"(out[i]), "m"(src[i]))
     and is not volatile lets sched2 rank steps that do not depend on it ahead of those that do.
     Where a `volatile` asm with a "memory" clobber is followed by steps in the wrong order, name
     its operands first.
447. PROVEN by 0x02e8e8: `return 0;` in the failing arm and `return 1;` after it, not a flag cleared
     at the top: the arm ends in a jump, and sched1 lifts its 0 to the top of the function, ahead of
     the globals' addresses.
448. PROVEN by 0x0fe674: one variable that holds several limits in turn (1000, then 2000, then 1)
     lives longer and is used more than three constants; that settles their rank against the values
     they are compared with.
449. PROVEN by 0x09c720: a callee whose result is not used may be declared void; a declared result
     sets v0 and moves the copies after the call.
450. PROVEN by 0x0e1e34: unaligned halfwords read through one byte union and one variable, the same
     for all of them (as in RecordTable.cpp).
451. PROVEN by 0x060f8c: an old block is destroyed through the vector's own iterators
     (`destroy(begin(), end())`, then deallocate) and an inner range by a plain walk that calls the
     element's destructor. A private copy of the element type with hand-written walks never matched.
452. PROVEN by 0x0ee7a4: a sum used for two purposes is worked out at each use (`clock + best`,
     `clock + r`), not kept in a local: the shared local made the store last before its branch and
     let the loop's step rise over it.
453. MEASURED on 0x0804bc: an arm followed by another block ends in a jump, and its last stores then
     count one less in sched1's priorities; the arguments of its call are lifted later over the test
     ahead of it.
454. PROVEN by 0x0fc6e8: results are stored in the order of the structure's fields. The last one
     stored keeps its variable in use to the end, which lowers its rank for a saved register. When
     two saved registers are swapped, try the closing stores in field order first.
455. PROVEN by 0x0e4a9c: fields at a large offset set through an inline setter (`SetCurve(m, k, f)`)
     form the object's address anew at each call. The object then has more uses and gets its saved
     register; a spilled constant is rebuilt in place.
456. PROVEN by 0x0fe674: a value avoids a register that a lower ranked value living at the same time
     prefers (global.c, regs_someone_prefers), so one variable used again can move another's
     register.
457. MEASURED on 0x04cb48: reference counts are taken again after sched1, so for values local to a
     block only instructions still present count.
458. MEASURED on 0x0eefd8: loop.c's second pass allows far fewer instructions (259 down to 185), so
     upper halves it refused in the first are moved then.
459. MEASURED on the dumps of exact 0x0702cc: a local struct or array filled with braces (`T x = {a,
     b, c};`, not mostly zeros, every member given) emits a CLOBBER of it first. The CLOBBER counts
     as an insn in sched1 and in local-alloc's lives, orders the stores and loads of that memory,
     and makes the compiler forget what the memory held; reload deletes it, so nothing shows in the
     listing.
460. PROVEN by 0x089cd4: a body written out in each arm of a test chain is merged into one late
     (cross jumping), but until then each copy counts: an address used in it has nine uses, not
     five, and gets its saved register. Which arm comes first (`i >= 28` before the rest, not `i <
     28`) decides whether all copies merge. A form that has the right register and is some words too
     long may only need its arms in the other order.
461. PROVEN by 0x0be874: `x = Vec4(0, 0, 0, 0);` for each member makes a new zero vector
     each time, all in one stack slot, so parts of it are cleared and read back again.
462. PROVEN by 0x0eefd8: globals and what hangs on them are named at every use (`g_raceInfoOwner->`,
     `s->m24->`), with no local pointers. A local pointer changes uses and lives in blocks far from
     where it is set; drop ALL such locals of a block together, one alone may show nothing.
463. REG_FREQ is not reset between life_analysis and recompute_reg_usage, so local-alloc's priority
     still counts uses that combine has removed.
464. MEASURED on 0x0502bc: a single-set constant that finds no saved register is formed again at
     each use and shows nowhere, yet counts as an insn of the block it is set in at sched1. It must
     be nonzero and stored or compared; constant arguments and zeros are propagated before that.
     Inline accessors' `this` for a local (class, reference or setter) leaves nothing at sched1.
465. MEASURED on 0x04cb48: `x0 = m = expr`, or x0 read back after the store, makes a register copy,
     but gcse's copy propagation removes it when x0 is set once. Copies survive to local-alloc only
     into variables set more than once and live after the block.
466. PROVEN by 0x0be874: a class with a constructor for the angle (`CarAngle(0.0f)`), used for the
     fields AND the locals, so its copies do not conflict with another record type's copies (alias
     sets); both arms set the fields in one order; the callee's parameters grouped by kind
     (positions, then angles), which a definition that inlines nothing cannot show, only its caller.
     The "vanished accesses" theory was wrong: nothing was missing, the order was.
467. **A register that looks one use short** (the last seven functions): local-alloc ranks a value by uses over life, and
    some instructions are there when it runs and gone at the end. So retail can rank a value higher than its listing
    explains. Rules 468 to 474 are the ordinary sources that did it.
468. **Uses that combine removes still count** (0x0fd80c): REG_FREQ is not reset between the first life pass and
    local-alloc. `v = load; <another statement>; w = v`, with w living longer, passes cse, and combine then removes v's
    copy. The two uses still raise v in its other block. With the two statements side by side cse swaps them first and
    nothing is counted.
469. **A local with several jobs** (0x0fd80c, 40 words to 0): a variable set in several blocks is a value of the whole
    function, served by global.c and not by local-alloc. A push angle, a limit or a share that serves again
    later in the function changes the registers of every block it touches.
470. **A float set more than once keeps its copy** (0x0c5728): `float angle = at.X().f; v->angleX = angle; angle = at.Y().f;`
    with a value held as an integer (a union member). The copy counts at local-alloc and both sides end in one register.
471. **An argument named before it is changed** (0x04cb48): `float pointX = cx; cx = cx + startX; ... pointX * sx`. The copy
    lasts through sched1 and local-alloc, and hard register copy propagation removes it after reload.
472. **A store of what memory holds already** lives until combine (0x02e704) or postreload (0x0a737c, 0x0804bc) and until then
    is a use of the pointer or value stored. Seen where a helper gets a field's own value: `SetLap(p, -1, p->lapStep)`,
    `TakeShot(shot)`. Retail shows no trace, so the header names it under `INFERRED LINE:`.
473. **A constant without a register** (0x0502bc): a named nonzero integer that finds no saved register is formed again at
    each use and shows nowhere, but its set is an instruction of its block in the first schedule. Zeros and plain constant
    arguments go into their uses before that.
474. **A function declared to return a value that falls off its end** (0x04d1cc) leaves `(clobber (reg))` in its last block
    after the first schedule. An inline helper that does so leaves none.

## Shared facts

Layouts, globals and callees that several files use. Name them the same way everywhere.

- **Race car** (w83): +76 active (CarBuffer.cpp); +128 hidden (CarModel.cpp returns early when
  set); +1836 float[3] boostGauge (0..100; the net packet stores 100 or 0; RidgeNetcar reads it as
  the received boost level); +2108 boostState (copied from car +10044 at 0x0ba0ec; 0 idle, 1 rising,
  2 holding, 3 falling, w53); +1888 wallHit, +1896 wallHitAngle, +1900 wallHitDamage, +1952 carHit,
  +1960 carHitAngle, +1964 carHitDamage (DjCheck's "WallHitDamage"/"CarHitDamage" strings); +2120 is
  copied from the follower (+7816)+164 at 0x0b9f24 and set from the net packet's sixth flag (not
  named). +1796 is not named. Older comments calling fields siren or horn have no evidence.
- **g_raceInfo** 0x2407fc (w83): +16 mode, +20 replay (DjCheck plays 3D sounds at volume 1.0 and
  skips the boost and final-lap checks when set), +56 phase, +196 player, +204 cars, +216 count.
- **g_debugText** 0x24517c: the CDebugText object (Pad.cpp); every DebugPrint call passes it (w83).
- **DjIsSoundPlaying** 0x08f54c returns `SoundHasEnded() != 0`, the reverse of its name (w83).
- **Sound3DKeyOn / Sound3DMove / Sound3DKeyOff**: 0x1137cc, 0x113ff8, 0x1140f4 (w83).

- **g_netSession** (CNetSession, w80): member table ent[8] at +168, 40 bytes each: number +11,
  mac[6] +12, present +18. FindMemberByNumber(int) 0x085a1c returns the entry or 0. Net races give
  a car its colour bytes (CCarBufferPSP::SetColourBytes) from the member's mac; with no member, the
  6 bytes at 0x241808.
- **CarList** (w80): +24 the player's member number, +204 int[13] the other cars' member numbers,
  +376 char[13][20] names (index 0 serves the player and other car 0).
- **CCar** (w80): +100 member number (linkId), +110 char[14] name, +10116 input record (computer
  car line).
- **PSP libstdc++ `__gthread_mutex_t` is one int** (the saved interrupt state), not the 16-byte
  semaphore struct of the 1.3.1 header (w28, w35). The mutex type is `struct __gthread_mutex`
  (mangled `P15__gthread_mutex`). With it, basic_filebuf has its file at +100 not +112, and
  `__default_alloc_template` locks and eh_alloc match, but only with `src/lib/gthr-psp151.h`
  included first (it takes the header guard `_GLIBCPP_GCC_GTHR_PSP_H`): `#define
  _GLIBCPP_GCC_GTHR_PSP_H`, declare sceKernelCpuSuspendIntr/ResumeIntr and `#include
  <bits/gthr-single.h>` before <fstream>, and 13 of the filebuf members are exact at once. Rules 29,
  34 and 47 do not state the size.
- **ios_base has no vptr** (w13): precision at +0, width +4, flags +8, exception +12, state +16,
  callbacks +20, word_zero +24, local words +32, word count +96, word array +100, locale +104; only
  D2/D1 destructors.
- **newlib `struct _reent` offsets** (w10): _errno 0, _stdout 8, _p5s 72, _freelist 76, __sdidinit
  56, _atexit 328.
- **libgcc/libsupc++ unwinder structs**: `__cxa_exception` is 80 bytes (`src/lib/unwind-cxx.h`,
  w28); `struct fde_vector` has an 8-byte header (`array[0]`, w15); `struct dwarf_fde` needs a
  flexible `pc_begin[]` so sizeof is 8, a `[1]` pads to 12 (w20). Pointer-to-member constants,
  vtable slots and class sizes of swg classes are rule 14.
- **Callee signatures where a missing or extra argument shows as a dead `li aN` or an untouched aN**
  (rules 1 and 20): `CarListAllocate(list, count)` is called with 1 (retail's `li a1,1` kept live
  over a long stretch was its count, 0x071510, 101 -> 13 words, w76); `Movie::SetRange(this, a1,
  a2)` takes two arguments (retail leaves a3 alone in 0x15bd20, w64); a renderer slot called without
  arguments is declared without parameters, `v12()` (w57), and slot 8 is called with no argument by
  0x15c03c and with one by 0x15c200, so the source declares it `v8(...)` (w11); a method of a global
  object takes the object in a0, so declare it with the pointer argument and pass the loaded pointer
  (f_088bc8, f_088bd4, w76).

- **WrapAngleSplitTurn** 0x099b98 returns its argument (w79).
- **CarPhys** (CarPhysics.cpp, w79): +44, +48, +80 are floats (blended as floats).
- **g_bodyRecord** (written by CarWheelsSetLoad, w79): +16 Vec4 weight vector, +48 scratch Vec4,
  +304 Mat34 attitude, +496..+508 spans, +512..+524 axle and side weights, +528..+540 per-wheel
  weights, +560 y/z length.
- **Wheel record** (368 bytes, the car's +8064 block, w79): +16 mount Vec4, +32 pos, +80/+96/+112
  load vectors, +128 int contact, +136 radius, +224 3x4 matrix.

- **GetRulesResult** 0x0160fc returns int; the rules object's slot +12 returns int (w81).
- **MapLight** (w81): +0 shadow set, +24 light set, +48 hasShadow, +49 hasLight.
- **g_reflectEye** 0x23ffb0, **g_reflectTurn** 0x23ffbc (its w), **g_dispNameReady** 0x27e888 (w81).

## Contradictions to settle

Handovers that disagree. Both sides are kept with their addresses until the owner decides.

- **Double comparison spelling: rule 67 against w29 and w72.** w29 finding 1 says write the test
  negated (`if (!(x >= c))` for a retail __gedf2, `if (!(z < c))` for a retail __ltdf2; e_exp 0x11f0e0,
  w_exp, w_pow, k_rem_pio2, __fixunsdfsi). w13 and w33 say the NAMES of 0x164bc0 (`__gedf2`) and 0x164c48
  (`__ltdf2`) were swapped; w13 left neutral names for the owner, and w33 says `_dtoa_r` becomes EXACT
  after the rename and that `_vfprintf_r`'s `__gedf2(_double, 0.0) < 0` hack (to hit 0x164c48 under the old
  names) must be undone. Rule 67 sides with w13/w33 and says negated sources were corrected on 2026-12-04.
  w72 (finding 5) still has `Fabs` written `if (!(x >= 0.0)) x = -x` calling __gedf2 then `bltz`
  (0x0e6b88, 23 -> 21 words). If rule 67 is right, that lever and w29 #1 are symptoms of the swapped names,
  not source rules; confirm 0x0e6b88 after the swap.
- **fp-bit struct sizes: rule 46 against w29.** Rule 46 (w13): `fp_number_type` and `FLO_union_type` are
  32 and 16 bytes, both `aligned(16)` (a.fraction at +16, second number at +32). w29 #6: fp_number_type is
  24 bytes with an 8-aligned fraction at +16 (double) or 16 bytes with a 32-bit fraction (float);
  FLO_union_type must be 16 bytes (words[4]) for the __adddf3/__subdf3 frames (a@0, b@32, tmp@64, au@96,
  bu@112). Both put the second operand at +32 in a frame, but the stated sizes (32 against 24) differ; it
  is unresolved which is the source fact. w46 #3 and w42 #1 add `always_inline` and the bitfield union
  (rule 131).
- **Pointer test and call layout: rules 4 and 61 against w37, w64, w10.** Rules 4 and 61 (w1 #2, w14 #2,
  w41 #3, w76 #1): a pointer-typed test keeps the call inline, an int-typed field moves it out. w37: it
  is a heuristic only on a pointer-typed variable; a field loaded straight into a temporary is not
  flagged. w64 #3: `if (sound) sound->v5();` as the first statement after a flag test is laid out out of
  line, exactly as an int-typed field test, and the pointer field gave retail's layout with no trick
  (0x15bd20). w10: a callback pointer tested with `if (p)` and called is predicted likely, so bbro keeps
  the call inline where retail put it out of line; declaring the field `int` and calling through a cast
  removes the pointer heuristic and gives retail's layout (0x1158d8). They agree only if "pointer
  variable against field" and the combined call-heuristic percentages (w37: 19, 35, 70 percent) are
  applied; the handbook states rules 4 and 61 separately.
- **Loop bound read once or re-read: rule 12 against w12 and w50.** Rule 12 (w1 #14, 0x04d2c0): reading
  the element pointer once before a loop while re-reading the bound each pass matches retail. w12
  (0x16091c): a bound read once before the loop (`end = t->end`) gives retail's callee-saved end
  register, and reading `t->end` in the condition reloads it every pass and makes a smaller function.
  w50: the ButtonController empty loop must be tested against a parameter or local, not a member
  (cse_around_loop adds a copy). Different functions, opposite levers; keep both with the addresses.
- **Weak symbol resolved to 0: rule 77 against w16, w40, w42, w62.** w16, w40, w62 (0x0000c8 frame_dummy,
  "grader limit, as for crt0") and w42 (`_exit`, "ours has HI16/LO16, grader compares relocation
  presence") record it as unfixable; w65 fixed `_exit` 0x1698a4 with the `__asm__("(0)")` label (rule 77).
  w62 still calls frame_dummy a grader limit though the same label would apply (`_Jv_RegisterClasses`),
  untested; frame_dummy also needs `jal 0` unrelocated (w40).

## Not yet explained

Narrowed causes. A writer who hits the same symptom adds to the entry instead of starting over.

- **sched1 hoists a symbol-address pair (`lui`/`addiu`) from a successor block into the entry
  block; retail does not** (0x02e380 RallyXNewGame, 0x081b10 CCamTV::PlaceFixedShot; w83). Ruled
  out: the 22.sched dump has one region of 5 blocks with bb_prob 50 (>= MIN_PROBABILITY 40), so the
  move is legal (sched-rgn.c compute_trg_info); not the region caps (MAX_RGN_BLOCKS 10,
  MAX_RGN_INSNS 100); not is_cfg_nonregular (no handlers, jump tables or forced labels). Retail does
  speculate other instructions of PlaceFixedShot into its entry block, so it has multi-block
  regions there. What keeps the address chain out in retail is unknown. Same family (w80):
  EmitSmoke 0x0321ec, 9 of 40 words: sched1 moves constant sets (li 1, li -1 for byte fields) from
  a store block into the first block of a 7-block region; they then cross blocks, get no register,
  and reload rebuilds each at its use. Retail keeps the 0xff local to the store block.
  Third case (w81): 0x0234a4, sched1 hoists a return-value set into the entry block where v0 is
  still live from a call, so the result lands in a2 (.22.sched dump, insn 131).
- **sched2 issues a load before a higher-priority chain** (GetRoadSlope 0x0e229c, 2 words; w80):
  both are ready at the same cycle, the mul heading the sqrt chain priority 44, the y0 load 13.
  Retail issues the load first, which this dependence graph cannot produce, so retail's graph
  differs.
- **A ternary in a call argument** (`f(&arr[i], m ? m->mac : dflt)`; BuildNetRaceCars 0x03c8c8,
  w80): retail loads `arr` before the test and adds the offset after the join; ours adds before
  the test. Putting the ternary in a local first moves both after the test.
- **A product whose two inputs both cross calls issues last** (ProjectOnRoad 0x0e2f9c, 9 words;
  w80): it gets no sched_before_next_call anti-dependence, so it has one fewer dependant.
- **Delay-slot fill: plain `blez`/`bltz` where retail has `blezl`/`beql` (slot from the target
  thread), or the reverse.** 0x0552c4, 0x058a44, 0x05db84, 0x04ec74 (shape): retail dbr takes the
  string-destructor test as `blezl` with slot `move a0,s3` from the target, ours is plain `blez`; a0
  is dead on the other path, jump probability 10.2 percent; ruled out: spelling variants (w1, w17,
  w21, w45). 0x0698e4: a branch on a null cast target predicted 19 percent taken, yet ours fills
  from the target (`beql`) where retail fills from the fall-through; marking the cast helper pure
  changed nothing (w21). 0x04f7ec: retail shares only the `jal SwgHandleReset` between the two arms
  (its else arm has its own `move a0,sp`), ours merges `move a0,sp; jal` and fills the slot; the
  early-return form gives separate copies but hoists the move (w17). 0x0e842c, 0x0e8470
  (RallyXMaze): retail `li v0,19; bltz a0; slti(delay)`, ours `slti; bltz; li(delay)`; sched1
  interblock hoists the slt (w65: region 0 has six blocks, bb_prob 50/25/12, the slt of block 1 at
  priority 1 is above `li` at priority 0 and moves speculatively into block 0);
  `-fno-sched-interblock` makes every function in the file worse; a local with destructor, `throw()`
  and `||` spelling change nothing (w5, w27, w38, w65); 0x0e821c, 0x0e84fc (832 against 836 bytes,
  173 words hidden) in the same file (w27, w74).
- **Final virtual call / PMF dispatch with v0 and v1 swapped.** 0x052720, 0x0540a0, 0x05414c: v0/v1
  of the vtable and function-pointer pseudos; a real virtual class gives the same as the cast form;
  retail needs the `a0 = obj` move between the two loads, ours has the stack store before the load
  occupying the memory unit so the move goes first (w1, w45, w77). 0x065d94, 0x0663f0, 0x066728: the
  lbu/xori/andi chain gets v1 and the function pointer v0, retail the reverse; pseudos 196/197 with
  priority 20000/15000 get v1 although v0 looks free, and why the local allocator skips v0 there is
  not found (w60, w77; rule 115 gets the dispatch itself right). 0x162870 f_162870: vtable pointer
  and method pointer take v1/v0 where retail has v0/v1 (w52). 0x05e4a8, 0x04fd68 draft: retail's
  throw() pad does `li v0,-1; beq a1,v0,unexpected; move v1,a0` (the exception pointer copied to v1
  in the delay slot), ours does not (w77).
- **Global-alloc rank and saved-register swaps; no source lever found, figures in w75.** 0x098ff0
  ShuffleDjList/AvPlayerManager: counter against list pointer in s0/s1 (counter 183 priority 2975
  after doubling against pointer 224 at 4870); no source form keeps `track = 0` and the code without
  the doubling (rule 76; w4, w36, w65, w75). 0x0fb534: s 182 (1118) against out 183 (1090), retail
  needs 183 first, a 2.5 percent gap, the freq estimate misses one accumulation (w23, w63, w75).
  0x0bc240 f_0bc240: o 181 (3964) against count 183 (4000), margin 36 points; any of these flips it:
  o's length <= 92, count's frequency <= 4950; no form found (w56, w75). 0x0e0efc
  BuildMatricesFromKeys: out/keys 46.6/46.9 integer tie, mirror/mode (w6, w75). 0x0fe674 f_0fe674:
  the 2000.0 constant in f1 and the difference in f2, retail the reverse; local-alloc span of the
  block-11 tail (w69, w75). 0x15af2c Movie ctor: retail spills file (a2 to sp+0) and keeps the byte
  arg in s8, pseudos 183/189 both "31 insns", `this`/data pointer s1/s2 swapped (w19; w57: 0x15b170
  C1 is a copy). 0x15e2e0 Update, 0x15d318 MovieData ctor (31 words), 0x15f238 ToLocal (52 words),
  0x15f3bc ToPlaced (804 against 800), 0x15fa60 Clone, 0x15faf0 CreateNested: f1/f2 swap of world.a
  / q.ty (global-alloc or local-alloc 28 against 27); Clone: `p = this+312` is placed before the
  call by the loop pass where retail has i = 0 first, and `int i = 0` and `slots[i]` change nothing;
  CreateNested `li t0,-1` / `li t1,1` emission order; ToLocal `move a3,sp` / `addiu t0,this,276` in
  the first block above the determinant test, gcse hoisting does not explain it (w13, w30, w37, w44,
  w50, w57, w64, w75). 0x0af788 PolySetQuery walk family and five siblings: ret/a1/base/flag in
  a0/a1/a2/a3, p s0, ptr s1, rec s2; rec's loop weight is far smaller, the block frequency would be
  about 700 to 1900 instead of 10000; early exits as `goto none` give 30 percent each; tried: all
  exits `return 0xffff`, static inline walk with out-parameters, typed PolySet, int/unsigned
  short/separate base temps (w56, w70). 0x0e49dc CurveValueAt (a3/a2 against t0/a3), 0x1198d0
  f_1198d0 (base against constant 1), 0x117920 GuClear (s0/s1, v 424 against color 326), 0x0b0910
  (retail loads vert[i].z after the store of w.x), 0x0bbc1c (constant 500.0 and `a` rank above `t`),
  0x0c801c (t[i] in $f4 where retail reuses lo's $f3) (w21, w75, w59, w70). 0x10b0f8 SelectScript
  (return pseudo against Sub pointer `s`; IsAgainTimeOk result s5, total s6), 0x10b7f0 Update
  (second copy of `this` in s1), 0x0f9444 StepAdvance, 0x0f966c GetNextChannel (`short j =
  scriptIndex` loaded early by sched1), 0x0929b4 MenuVoice::PlayEvent (rodata `high` priority 5
  against bss 4; why the float argument is one insn shorter in retail is not named) (w74; also w55,
  w5). 0x07c344 DrawAsciiProportional (index/align s2, x s3 reversed), 0x162b20 (offset 7 refs over
  44 insns outranks flag 5 over 58), 0x083110/0x08321c GamePacketProc (`ret`/`id` s1/s2) (w52).
  0x0e2b38 CourseAreas (98 of 118 words: `this` s3 and `&v` s2 reversed), 0x0e2d10 (676 against 652:
  `road` load order and index in v0 against a2) (w20). Menu ctors 0x071510/0x07183c (two block-local
  float pseudos, span 30 against 31), 0x073840 (`in` before `d`, priorities 3962 against 1849),
  0x06c61c CBaseMenu::Step (hi/lo in one register, delay-slot lbu, vtable slot 9 v0/v1), 0x07659c,
  0x073c88 (544 against 536) (w76). 0x0fc4a8 f_0fc4a8 (zero f2 / rate f3 against f3/f2), 0x0fb534
  (w63). 0x0aaf68 f_0aaf68 (tail FP temps f2/f0/f1 against f1/f2/f0), 0x0af140 (operand order of
  sums: retail i*4 in s0, p's element as i4+p) (w70). 0x0dedd0/0x0de508 f_0dedd0: retail gives the
  key pointer s2, data s3, second animation s1, unions s5-s7 (last); ours gives the unions lower
  registers than the key (union 170 uses in 355 insns); 0x0e01a8 SplitTime (17 words:
  `trunc.w.s/mfc1` before the `blez` guard in retail; first frame in t0) (w52, w68). Return-pseudo
  register: setvbuf 0x16aaa0 (retail a1, ours v1; `beqz` with `move a1,zero` slot against `beqzl`),
  fgetc 0x16a60c (a0/v1), fread 0x169e94 (v1 against v0), fflush 0x12d160 (v1 against a0),
  `_reclaim_reent` 0x12f8c8 (w42, w58, w74); 0x10bf1c f_10bf1c (retail copies a0 to v0 before seh;
  the argument pseudo is not coalesced with a0) (w4, w36); 0x114184 (retail `move a3,s1`; n in v1
  then `move a1,v1`), 0x113328 (address in v0 then `move s0,v0`) (w36, w52).
- **sched1/sched2 order of independent stores, loads and moves (ties; lever not found).** 0x0451b4
  f_0451b4: seven final global stores; ours [B,C,E,D,A,F,G], retail A..G in source order with each
  `lui` next to its store; swapping source lines made it worse (11 words) (w21; the callee is
  SwgHeapInit, w51). 0x002e64 LoadJob static init: retail order ring tail, flag, queue head, tail,
  vptr, busy, ring head; sched1 hoists the vtable address pair (w31). 0x0070ec TitleState0OpenLayer:
  retail stores +0 (via the hi register) before the call and +4 in the slot, ours +4 first; swapping
  the source statements does not change it; sched2 priority 7 against 4 from an anti-dependence (w7,
  w22, w31, w63). 0x0c078c/0x0c07e0: the vtable hi/lo chain (9 against 8) is picked before the
  global's `lui`; `extern char *D_245ecc` changes nothing (w31). 0x0d4ac4 CLeafWork::Stop (+4 bytes)
  and 0x0d4980: `sw ra,0(sp)` -> `lw v1,12(a0)` is a memory dependence; a C function and a virtual
  member in a mini test also keep the prologue first (w31, w63). 0x0e7114 f_0e7114 (compare chain
  priority 8 against 5), 0x022c30 (store order 204[2], 210[2], 1f8[2], 1f8[1], 204[1], 210[1]),
  0x0424a4 (slt priority 2 against sh 1), 0x092d40 (tail loads; bbro inverts the repeat test, 29
  percent), 0x09590c/0x095f08 (lui/addiu of error messages hoisted two levels not three) (w36, w55,
  w65). 0x15c8a4, 0x15c698 ApplyAndQueue<float>(<float,float>): the float store `swc1 12(a0)` is
  issued after the vptr store; the pointer-to-member temp has alias set 0, and a one-function test
  with a complete class gives the same set 0, so the class is not the cause (w34, w50, w64).
  0x0b90ec (2 words: reload's `lui v0` follows `lw a2`), 0x0b9644 (6 of 225 after w50), 0x0b9d28 (1
  word: copyprop_hardreg_forward carries s1==a1 into the dispatch block), 0x0b6e44, 0x0b8884,
  0x0f4444 (35 words, `cur` v0/v1) (w34, w44, w50); w20's untested hypothesis is a compile without
  the hard-register copy propagation pass (`-fno-cprop-registers`, which cc1 here accepts; f_161df8
  retail `sw a1,0(a3)` after `move a3,a0`; 0x0b9d28), needing evidence from a whole file. 0x15ba88
  Movie::f_15ba88 (15 words; retail stores the +248 result before the next call's argument loads),
  0x15c098, 0x15c0f0 (addu base register first) (w19, w34, w50, w57). 0x0a8a60 (2 words: sched1
  interblock hoists `s -= n`), 0x0a6fb4, 0x0a737c (retail `sw 84` outranks float stores; no field
  type found that gives the dependence), 0x0ee3cc, 0x0aaf68 (w56, w70). 0x02e664/0x02e6ac (sched1
  hoists `list` hi/lo above the stores and takes a1), 0x01f264 (two `lui`), 0x0daf64/0x0db0d0
  (retail reloads header flags in the join block; gcse removes the second load here) (w49).
  0x0f7c5c, 0x0f7cc4, 0x0f7d40 CQue GetNode*: r in a3 with the constant before the queued load, ours
  r in v1 shared with the walked pointer; cse deletes the post-print `r = 0` (09.cse: EBB through
  the unique-pred print block) where retail keeps both; with `return 0` in the print arm v0 instead
  of a3; same family: EngineSound 0x0c8618 (`li a3,-1` in the delay slot), DjDetect 0x091d9c,
  0x09196c, 0x091714, CMoviePlayer 0x08b910 (ce2 hoists `ret = -1`; `goto fail` gives both slots `li
  v0,-1` but the second slot takes a D_242b84 reload) (w38, w49, w61, w64, w69, w72). 0x0160fc (3
  words): retail `x = r; if (!r) x = 0` as a real branch; every plain pointer spelling folds to the
  identity, and `return r ? r : 0` folds to `return r` (44 bytes) (w8, w40, w57, w72). 0x0e7858
  RallyXSetup (cursor in a0 needs p, not a plain copy of the call result), 0x0e8a24 CanEnterCell
  (168 against 164 with a result variable) (w64, w69). 0x07f564 CamProto::Set: the copy uses
  v0,v1,a2,a3 with loads 0,16,8 / 12,20,4, not a block move (w21, w34, w44, w50). GU 0x115984
  GuPutCommand (a2/v1/a0 against a3/v0/v1 for list/shift/mask), GuPutFloatCommand, 0x11839c,
  0x1183f0, 0x1190f4, 0x11954c, 0x11b4ec, 0x115aac, 0x118f8c (w10, w26, w33, w41, w59; see rule 85).
- **Block layout and branch prediction (bbro).** 0x05e2c4: retail lays the stepping loop out of
  line, bp gives loop entry 65 percent (w17); 0x05e068: the first `&&` operand branches the other
  way (w45). 0x060ac4: retail puts the call out of line behind `bgtz`, ours in line (opcode-positive
  79 percent plus call 70 percent gives 38 percent) (w1, w45). 0x064f10 tree range erase: retail has
  the clear arm in line, loop after; an early `return` in the clear arm did not change it (bp 71/81
  percent) (w21; w60 got 57 to 30 words). 0x0e8c58 TurnBlockedCar: the first test's 70 percent call
  prediction puts the return block inline; nested or early-return forms give identical RTL (w61).
  0x0ff81c (retail state bodies in order 3,2,1,0 out of line after the epilogue), 0x111228 (opcode
  heuristic EQ 29 percent puts the state-3 store block out of line for every spelling) (w52).
  0x160a30 SameOwnerIdle/SameOwnerCheck: ce1 `noce_process_if_block` turns `r = 1; if (m8) r = 0`
  into sltiu where retail kept the branch and `li v1,1`/`move v1,zero`; every spelling converts
  (w15, w36, w52). 0x128318 _strtod_r (4180 against 4196; epilogue block placement), 0x120150
  __ieee754_pow (4792 against 4724; shared `s*huge*huge` return block), 0x12200c powf (1916 of 1920)
  (w33, w41); 0x12bdc8 _dtoa_r: every word matches and only 7 call relocations differ, the
  `__ltdf2`/`__gedf2` names (see Contradictions to settle). 0x0fc1fc f_0fc1fc: retail -0.9 before
  0.9 in the pool with the nonzero arm in line; the ternary flips the layout (w63).
- **Loop optimiser: strength reduction, giv, counter direction.** MulMat family 0x09eb40, 0x09ec14,
  0x0a12ac, 0x0a1380, 0x09f158, 0x0a1794: retail keeps an up-counting i (slti 3), pointer t0 = d+4i,
  a3 = a+4i, and two giv registers t1 = 4i+12, t2 = 4i+24 added to the base each pass; tree fold and
  cse always reassociate `a + (4i+12)` to `(a+4i)+12`; explicit pointer/offset bivs give a
  down-counting dbra loop; retail 212/260 bytes, ours 184/232 (w8, w52). 0x10b6f0 IsEqualFileNo:
  retail pointers set up after the loop guard (givs of the index); loop.c says "giv of insn N not
  worth while, 0 vs 11" (w55, w74). 0x026f70 f_026f70 CarPalette/FadeLights: retail reduces the
  `done[i]` pointer but recomputes the lamp column address, ours reduces both (64+16 split);
  0x026ab0 SetupPalettes: retail keeps counting up, ours reversed (check_dbra_loop) (w36, w65).
  0x12805c strlen (retail hoists `str + 1` before an unrotated do-while), 0x167dd8 frame_heapsort
  (460 against 624 bytes: retail keeps ob and the comparison in stack slots, `i*8+4`),
  0x065aa0/0x061c7c (retail's second register for the source element via a loop.c giv) (w1, w15,
  w46, w58, w60). 0x0fea50 WriteWorldMatrix and the GE list writers 0x0fed54, 0x0ff0ec, 0x0ff388,
  0x0249a0 WriteTextureSelect: retail `addiu s2,s2,4` after every store, ours folds into offsets;
  cse expresses a copy `q = p` chain relative to the untouched `p`; `*p++` on the parameter stops
  the fold but code grows (812 against 716) (w62). 0x0e1e34 UnpackAngles: retail keeps copies of p,
  x, y (move t1/t2/t3 at entry), locals `q = p` are copy-propagated away at once (w52).
  0x09c0c4/0x09c158 AxisAngleToQuat(Dup): mult tied to the constant, retail's to the angle; a union
  parameter/local/two products did not change it (w52).
- **Exception/landing pad structure.** 0x0529a4, 0x052a5c, 0x052b54, 0x052c1c, 0x052cf4 (Pair/Ob
  ctors): the first landing pad of retail is a separate stub (`move s0,a0; j resume; move a0,s0`),
  ours merges into the resume block; retail computes `q = s+328` before `li a0,12`; an extra `move
  v0,a0` in the prologue (w17, w45, w60); 0x04ef20 (25 to 4 words: one extra plain pad stub) (w60).
  0x15261c (EhFlagGuard): retail has a loop with a back branch to the die block and builds &D_290bc0
  before each flag test and again after the call; an if-shaped source duplicates the terminate block
  (116/100 bytes) (w14, w20, w40). 0x1664d4 uw_install_context_1 (908): retail computes the table
  address twice, target CFA in a0 not a1, and calls init_dwarf_reg_size_table 0x1672a8 first;
  0x16537c extract_cie_info (13 of 119 words in the first 12: prologue move order) (w20, w35, w42).
  0x152344 __cxa_begin_catch, 0x1523e8 __cxa_end_catch (3 words): sched1 priority store 4 against
  addiu 3, combine folds `move s0,a0; addiu s0,s0,-48` into one; source spelling (`ue` local,
  address inside the call) does not change it (w28, w42, w65); 0x152c5c __gxx_personality_v0 (10
  words: five phase-1 header stores), 0x153138 __cxa_call_unexpected (5 words) (w42). 0x1415a0,
  0x141928 num_put::_M_convert_float<double/long double> (14 of 226 words): argument moves before
  `__convert_from_v` (retail moves a0 last; the move `a0 = sp` has one more dependant); retail's
  call-site table is one range 0x90..0x270, exactly as ours (w12, w35, w42, w74). 0x135b1c, 0x1362f8
  locale::locale(const char*) (120 of 503 words): the getenv result is in s3 in ours, s0 in retail;
  the global allocator reports a hard-register-16 conflict (w35, w42).
- **Library drafts with named but unsolved differences.** 0x169610 `_open`: switch on `flags & 3`,
  retail compare chain `==1, ==0, ==2`, ours `==1, <2, ==2` (172 against 156 bytes; if-chain 164)
  (w16, w42, w65). 0x1691f8 `__fpcmp_parts_d` (336 against 324): retail one exit with the value in
  a0 and a copy of a in a3 (w16, w42). 0x163544 `__udivdi3` (1328 against 1360), 0x163a94
  `__umoddi3` (1392 against 1416): retail's first udiv_qrnnd copies the divisor halves (`move t3,t0;
  move s1,s0`) and saves s0/s1; "gcse keeping two copies" not named (w35, w42). 0x16448c `__muldf3`
  (6 of 222: carry reg v1/a1; hoisted FRACHIGH constant s2:s3 against t8:t9), 0x126800 memmove (125
  of 248, rule 86), 0x16bfd8 `_tzset_r` (8 of 326, two sched1 ties),
  `fgetc`/`fread`/`fflush`/`_reclaim_reent`, `_findenv_r` (retail reloads `environ` after the length
  loop), `__sfvwrite` (retail hoists the lui of `_impure_ptr`), `malloc_extend_top` 0x125e60 (2
  words), exit 0x125b5c (14 of 60: retail `move s3,zero` when the entry count is 0; `for (n = ind, i
  = 1 << (n-1); --n >= 0; i >>= 1)` is closest), 0x151e00 ConvertFloat (4 words, post-call copy
  order), 0x12b478 `_wcsrtombs_r` (348 against 336), 0x11c448/0x11c590 acos/asin (retail shares one
  errno=EDOM store, 328 bytes; ours three `__errno` call sites, 360; w29 suggests trying w_sqrt.c's
  form), 0x153c30 vmi `__do_dyncast` (flags against short-circuit), 0x16c830 `__svfscanf_r` (not
  attempted), 0x146f60/0x147064 (the grader sees a different neighbouring `.rdata` string order),
  0x13b82c/0x140610 (inliner state when each body was expanded; retail emits `_S_pad` 0x13fb84 and
  `__use_cache` 0x140504 right before their first user, and the emission order that reproduces this
  is not named), 0x159760 basic_iostream C1 (the grader cannot recover the VTT reference) (w10, w12,
  w15, w26, w28, w29, w35, w42, w46, w58). Grader or tool limits recorded as the cause: 0x168774
  `_Unwind_Find_FDE` (all 102 words equal; BADREF from a LO16 target through a `move v1,s3`,
  tools/analysis/hilo.py does not follow the move; w15), 0x16519c needs the `_Unwind_GetCFA` map
  split 392+8 (w20, w42), 0x0000c8 frame_dummy and crt0 0x000128-0x0003f0 (see Contradictions to
  settle), the 12 fstream ctors/dtors (rtti.csv +4, rule 88e).
- **SwgPlayer tree/handle code and node constructors.** 0x066fe0, 0x066f5c: retail keeps the join's
  `lw ra` (the slot has a copy); q in v0 so the node copy cannot fill the slot; 0x066f04, 0x066e1c:
  which stores keep the placement address q as base, q/node a3 against t1 (w1, w45). 0x05f0b8:
  retail keeps &T0 in s2, ours recomputes sp+112 (12 words) (w45). 0x06396c (5 words): a1/a2 against
  a0/a1 and store order (w77; rule 103 for what is known); 0x04dfa0 SwgHeapAlloc (512): `nop; move
  v0,zero` after the shared iprintf, and `li v0,-16` before `addiu v1,s0,15` (sched1 ties, priority
  2, lower luid) (w34, w77); 0x04e4b4 SwgHeapFree (17 words): size in a0 and total in a1 reversed
  (global-alloc priority order of the two pseudos), the table index in a fresh register after
  loading the base (w21). 0x04d82c SwgHeapSizeClass (7 words left of 16), 0x04c0a8 (or-ed flag
  allocation v1/a0 swapped), 0x046894 (retail copies a0 to a3 and loads the row into a0), 0x046c8c
  (an argument evaluated after an earlier argument's register is overwritten reads the parameter's
  saved copy, `move a3,s2` after `move a2,s1`; ours uses `move a3,a2` first, so the emission order
  of the moves differs; no source lever, w60) (w1, w45, w60). 0x05f524/0x05f6a8 resize (loads and
  sra as retail after w60; 96 against 104 bytes earlier), 0x061da4 (w1, w60).
- **Static-initialiser flag conflict.** 0x0bf190 CarEventDispatch
  `__static_initialization_and_destruction_0` (108 B) is EXACT with `-fno-reorder-blocks` alone, but
  its two wrappers 0x0bf1fc, 0x0bf21c then differ (retail stores ra before loading a0; 1.3.1 with
  scheduling loads a0 first); with `-fno-schedule-insns2` the wrappers are EXACT and the init
  function differs in scheduling (11 of 27 words). One TU cannot have both; the wrapper's `sw ra`
  has priority 6 against 7 for the `li` that feeds the call. The source file carries
  `-fno-schedule-insns2` only. The symbols of the ctor/dtor 0x0be85c/0x0be86c must be named before
  the initialiser can grade (w4, w49, w56). Also static init 0x089644 Race2DBase (sched1 ready-list
  order of 24 stores, not analysed further, w31) and 0x0451b4.
- **Other single-function items with a named but unsolved cause.** 0x0004a4 LoadModule f_0004a4
  (`move s0,v0` before bltz; store order of the option words 12 then 8), CLoadJob::Step 0x001c24
  (epilogue delay-slot sharing), f_002734 (w2). 0x0ed58c CarBuffer (sched2 order of three arg loads
  at the second f_036a3c call), 0x0c0edc (gcse const-prop of the zero store), 0x098ff0 (w4).
  0x0f7f8c, 0x0ee1d8, 0x0c5b04, 0x0e14d8/0x0e17d8, 0x0929b4 (w5: previous notes stand). 0x099948
  ModeJobScript interpreter (18 of 148 words: retail ranks the byte first, and retail's byte must
  not share a0 with the position, which is live across its `lbu`; no source shape found) (w7).
  0x03f61c / 0x0f1fdc / 0x0f013c (2 words: sector-end tracker result in a3 in retail, t0 here; a
  separate local for it gives a1, not a3) (w2, w7, w23); 0x03f5b8, 0x102190, 0x0967c4, 0x0fb534,
  0x0c0b3c (saved-register swap by global-alloc priority) (w23, w63). 0x102e34 (retail sets floats
  before `this` for the first call only), 0x106bdc, 0x01f264, 0x099c30, 0x104620, 0x00c0c4 (retail
  loads the car table's count before the course copy's first store, w63), 0x0070ec (w7, w23, w63).
  0x0160fc RaceSetup (w8, w40, w57, w72). 0x0d55ec MapClip::Build (retail recomputes
  ev->groups[ev->group] after the `if (shade)` join and keeps p in s3; ours folds p = this+20 into
  offsets through cse's skip-block path), 0x0d71f8 RenderInit f_0d71f8 (u 254 / v 262, lengths 22
  and 20; retail's second mfc1 sits 4 insns after), 0x10a504 / 0x10a77c (group load issued last; 14
  dependants against 15) (w57, w72), 0x0e6b88 CDispName (prologue v0/v1; address 1875 against frame
  counter 1388), 0x08b910 Ready (6 of 32) (w72). 0x0e229c GetRoadSlope (same RTL; sched2 `lwc1 y0`
  priority 13 issued after `mul.s x` priority 44; the retail state differs earlier), 0x0e274c
  GetBounds (gcse PRE copies the p->x load onto the `i == 0` edge; `-fno-gcse` breaks 18 other
  CourseAreas functions), 0x029040 MapManager::Allocate (11 -> 8 words), 0x032918 BuildLooks (a load
  whose consumers sit in the next block has priority 0 in sched1, so the interblock-hoisted `slti`
  goes before the `lbu` of alpha where retail has the load first), 0x0bc714 / 0x0bc7cc (the last
  tail load keeps a REG_EQUIV to its store destination) (w3, w49); 0x0e842c, 0x0e8470 (w65): region
  0 holds all six blocks and sched1 moves the block 1 slt speculatively into block 0, and
  `-fno-sched-interblock` worsens the whole file. 0x0df538 WriteKeyFromRecord/0x0dedd0/0x0de508:
  `mtc1+swc1` for the third component (offsets 8 and 20) in cases 2, 3, 10, 11 and no-data kind 7
  but plain `sw` in cases 0, 1, 8, 9 and the kind-7 translation; ours merges everywhere and the
  cause of the non-merge is not found (w52, w68). 0x0f4ac4 / 0x0f4c7c CamScenery (not touched);
  0x0dc0d0, 0x0dcc00, 0x0dd880 (not attempted). 0x037108 LoadCarTextures: temp-slot reuse in the
  second loop hands p the slot at 16 (newest freed), retail keeps p at 0 (w22, w63). 0x15feb4
  SetHotItem (224 against 220): the first call loads its argument before the vtable's second load,
  retail issues it last; 0x15fc18 ItemSelector ctor (18 of 64 words; retail issues the offset load
  before the count load, sched1 ranks count first, 9 against 7); 0x160000 navigation (456 against
  452; retail keeps `li s1,-1` at entry) (w48). 0x0aedb0 f_0aedb0 (21 of 173 words, load/store
  order) (w48). 0x1607cc/0x160834 ButtonController ctor (16 of 26 after w50): sched1 order of the
  first insns; a real class needs the vtable symbol _ZTVN3swg16ButtonControllerE (0x1a4860) resolved
  by the grader; a real virtual destructor gave 23 words (w11, w19, w34, w50, w64). 0x084cf4 /
  0x084ffc CarStateFollow (772 against 776; 808 against 804: one extra `addiu v1,s0,64` binding
  operator*'s reference; retail keeps the constant 1.0 in $f23 across the sqrt NaN check) (w38).
  0x0a7118 f_0a7118 (604 of 612 bytes: hoisted load of p+72 for the wheel quaternions; copy-load
  order of the by-value Vec4) (w3); 0x0a737c f_0a737c (21 of 44 words; `li -1; addiu v1; sw 84`
  before `li 1`), 0x0bf23c CarRotationSetup (50 of 94 words, 372 against 376) (w56). 0x0fe064
  f_0fe064 (retail builds the first sum in f0 and moves it to f12 in the call's delay slot; combine
  merges), 0x0fdee0 f_0fdee0, 0x1010e4, 0x0eaca0, EmitSmoke 0x0321ec (Vec4 copy takes v1,v0,v1,a0 in
  retail) (w69). 0x0e3a9c FindGroundPolygon (2 words: hoisted `move a1,s1` (run-off arm, insn 77)
  before `move a0,s0` (road arm, insn 63)), 0x0e29b8 (7 of 39 words), 0x02e8e8, 0x0e428c (9 words),
  0x0e5460/0x0e55c0 RcoViewer (FPR assignment of four constants) (w61).
- **A call arm laid out of line in retail** (0x060ac4, w78): retail's branch estimate was below 50;
  ours is 61.7, the bp dump's Dempster-Shafer combination of the opcode-positive heuristic (21) and
  the call heuristic (70). Retail's signed compare with 0 somehow escaped the opcode heuristic.
- **Copy-construct into node+16** (0x066f5c, 0x066e1c, w78): retail writes the words off the node
  pointer; ours writes through the constructor's `this`, which is cse's canonical register for
  node+16. The pair case 0x066fe0 matches.
- **Combine distributes `(hi + 1.0f) * (1/64)` where retail keeps the add** (the min/max tail family,
  0x04c3c8 and siblings, w78). Writing `/ 64.0f` gives the same bytes.
- **0x061c7c uninitialized_copy** (w78): retail keeps an extra pointer copy of `first`.
- **0x0af140: p's element must be i4+p (the MEM-context form)**; written as an address-of it comes
  out p+i4 (w79, see rule 80).
- **0x0bc954 switch arm layout** (case 1/3 tails, bc1fl against bc1f) is open (w79).
- **loop.c hoists addresses retail rematerialises** (WirelessState4Lobby 0x00e334, w81): ours hoists
  `&g_netSession.racers` and the "%s" address out of the racer loops; retail rebuilds them, so ours
  costs a caller-save slot (+16 frame) and shifts every saved register by one.
- **A second `jr ra` stub** (0x0fc4a8 +0xa4, 8 B; w82): thread_prologue_and_epilogue_insns makes a
  stub only from the empty block before the exit or a block holding just a jump to it, so retail
  still had a jump-only block on those exits at flow2. A block emptied late (a copy reload deletes
  when both sides share a hard register) would explain it.
- **A %hi re-formed after a join** (C2DCourseMapNormal::StepPiece 0x102730; w82): cse1's path ends at
  a label with two or more uses, so the block after it forms its own %hi; GCSE PRE finds it
  redundant, then CPROP pass 2 const-props PRE's copy back to the %hi because the reaching register
  is a known constant. Retail shares one %hi in s2.
- **PRE store copies and FPR ties** (0x0fb680 best[] init; w82): a partially redundant load gets a
  reaching register; local copy-prop then rewrites the init store to the constant's own register,
  which stays live past the copy and cannot share the reaching register's FPR. Retail has one f2.
- **Count and cse flag swapped** (0x0c40b4, 0x0c3e34, the same split loop; w82): global-alloc
  priorities 185 for the count, 179 for the `0 < na` flag; retail has the flag first with the same
  ref counts. Possibly a shared inline helper (0x0c40b4 fills b[] without reading nb); untested.
- **Block order after a 50 percent branch** (0x0fbe28; w82): both arms hold a guarded call, so bbro
  keeps the set-bit arm as the fall-through where retail keeps the clear-bit arm. `!(flags & 1)`
  adds an xori and is not the fix.
