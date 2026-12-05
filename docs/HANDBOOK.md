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
59. **sched1's tie-break order is priority, then register weight, then dependant count, then the
    lower luid (emission order)**; weight is +1 for a register born and -1 for each REG_DEAD or
    REG_UNUSED, so a store that kills its source goes before a load that defines a register,
    whatever the source order (rule 48 is this weight). Argument moves tie and keep emission
    order unless one has an extra dependant (0x0e4128, 0x031c40, w36).

From swg::MovieController's drawing code (w37; each rule made the named functions EXACT):

60. **Matrices and colour transforms are structs of named float fields, not `float f[N]`**: GCC
    3.3's alias analysis tells named fields apart but not array elements, so with an array every
    operand reloads after every store, while retail reloads only the field just stored
    (0x1610c0, 0x16122c, 0x160dec, 0x16137c, 0x1616d8, 0x161950).
61. **Branch probabilities decide block layout; the `-da` dump `14.bp` shows them**. A pointer
    test is a heuristic only on a pointer-typed variable; a block holding a call is predicted
    unlikely; `Loader *l = owner->loader; if (!l) return;` keeps the body in line where the bare
    field test moves it behind the epilogue (0x161950, 0x161cdc).
62. **A parameter copied to a local after an early branch** (`k = cur; if (!k) k = cmd;`) stays in
    its argument register until the branch; assigning the parameter itself copies it at entry
    (0x1616d8, 0x161950). `Placed *pp = &p;` keeps the frame address in one saved register from
    entry (0x160dec).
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
75. **A while loop written as a guarded do-while lowers its body's weight**: the `while (c)` entry
    test is predicted 64 percent into the loop, an explicit `if (c) do .. while (c)` guard 50/50, so
    every pseudo used in the body ranks lower (0x0e3b3c GetRingDistance: half 2644 -> 2333 below -half's
    2400, retail's registers, w75). A block holding a call is predicted 30 percent; a float compare 50/50.
76. **An invariant-first initialisation halves a pseudo's priority** (`x = 0` before a loop doubles
    its live length): a counter then ranks below a pointer made from another pseudo (0x098ff0, w75).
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
81. **Fetch into a local before copying**: `memcpy(dst, db.Get(...), size)` makes expand_call
    precompute dst and size into pseudos live across the inner call. Retail fetches the record
    into a local first, then copies (BuildCircuitCars 0x03bc38 420 -> 143 words, w80).
82. **Each loop gets its own counter**: declare `int i` per loop, not one shared counter; retail
    gives each loop its own register (BuildCircuitCars 87 -> 45 words, w80).
83. **A store in both arms gives two stores**: `if (x == i) { m = j + 1; break; } else m = 0;`
    gives retail's two stores; a store placed before the test gives one (w80).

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
- **sched2 issues a load before a higher-priority chain** (GetRoadSlope 0x0e229c, 2 words; w80):
  both are ready at the same cycle, the mul heading the sqrt chain priority 44, the y0 load 13.
  Retail issues the load first, which this dependence graph cannot produce, so retail's graph
  differs.
- **A ternary in a call argument** (`f(&arr[i], m ? m->mac : dflt)`; BuildNetRaceCars 0x03c8c8,
  w80): retail loads `arr` before the test and adds the offset after the join; ours adds before
  the test. Putting the ternary in a local first moves both after the test.
- **A product whose two inputs both cross calls issues last** (ProjectOnRoad 0x0e2f9c, 9 words;
  w80): it gets no sched_before_next_call anti-dependence, so it has one fewer dependant.
