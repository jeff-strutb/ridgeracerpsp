# Writing a lot

One lot is one listing, `build/lots/LOT.txt`: about 2,000 instructions of neighbouring unfinished
functions of one source, with names, callers and constants worked in, the declarations they use,
and the old draft of each. Its writer writes every function in it, in full, from the listing. The
compiler is GCC 3.3.3 at `-O2`: the source is right when it compiles to retail's words. You know
that from the listing as you write; nothing is graded while you work.

1. Read the whole lot once. See which functions are one shape repeated (template instances,
   siblings) and settle the shape once.
2. Write `build/lots/LOT.cpp`: for each function its header and its definition, in address order.
   Keep each function's name, linkage and signature unless the listing contradicts the signature
   (callers in the same file must still compile). New types and inline helpers go before the first
   header, under names starting with the lot's name. No `#include`, no namespace lines: the text
   goes into the source where the old draft stood.
3. `python3 tools/lots.py check LOT` when the whole lot is written: compile errors only. Fix those.
   Then stop. Do not compile to look at code, grade, or go back and try variants.
4. A name you can prove (for a function, global or field): a row in `build/lots/LOT.csv`,
   `addr,name,evidence`. Do not rename in the code.

All lots are put in and graded together, once. What is EXACT is tagged; an old body that was
nearer is put back. That is not your work.

**The second round.** After the lots are put in, `lots.py diff LOT` writes `build/lots/LOT.diff`: for
each function not yet EXACT, retail against compiled, lined up instruction by instruction (`=` runs
that agree; `r` same instruction, other register or place; `-` only in retail; `+` only in ours).
Whoever corrects a lot reads the whole diff first and names the cause of each difference: a store
or load in another order (statement order, or types that may alias), an address made again or kept
(a pointer local or the field written out), one variable for two or two for one, an operand order, a
missing copy. Then all the functions are corrected in the source file itself, together, and
`lots.py round LOT ...` grades the file once. Put back what it calls WORSE or LOST. A second pass
over the whole diff is allowed; single changes tried one at a time are not.

Header, above each function:

    /* @draft 0xADDR us Name
       WHAT IT DOES: purpose, in the game's terms
       HOW: how it does it
       WAITS: no, or what it waits on
       entry: ...; exit: ... */

Readable C++: classes, named fields, loops, calls. Never one statement per instruction, no `goto`
standing in for a loop, no inline asm.

## From the listing to the source

**Types and memory**
- `lb`/`lh` signed, `lbu`/`lhu` unsigned; `andi 0xff` after a call or compare: the value is a
  `bool` or `unsigned char`. A float field copied by `lwc1/swc1` is a float; by `lw/sw`, an int or
  a struct copy (4 words at a time through v0, v1, a0, a1: a struct assignment).
- A load that moves above a store means the compiler knew they differ: fields of different types,
  or two named fields of one struct. A value loaded again after a store means it could not tell:
  same type through casts, a `char` store, array elements. So use typed structs with real field
  types, not casts, unless retail reloads.
- Memory read again after a call or store is written as the field again, not kept in a local. Read
  once and held in a saved register across calls: a local.
- `addiu rN,obj,OFF` then small offsets off rN: a pointer or reference to a member (`Sub *s = &o->sub;`), an
  inline method's `this`, or a by-address argument.

**Stack slots**: locals get slots in declaration order, lowest first, 16 bytes each for class
objects; a by-value struct argument is copied by the callee into its own frame; unused slots are
objects that lost their use. Block-local objects in sibling blocks share a slot, function-scope
ones do not. A one-field iterator class passed by value or by reference lives in a slot and is
reloaded from it.

**Calls**: arguments with side effects or library conversions go into locals first when retail
finishes them first. Real return types matter: after a call that returns a value the next load
avoids v0. A result unused by retail but kept live (`nop` in the delay slot) means the function is
declared non-void. A virtual call is `lw vt; lw fn,OFF(vt); jalr`: write a real virtual call.

**Branches and layout**
- An arm that retail puts after the function's end is the one GCC thinks unlikely: it holds a call
  or an early `return`, or it is the null side of a pointer test. A test on an int gets no guess.
- `return K;` in each place gives a shared or a separate exit as retail shows: one result variable
  and separate returns differ in whether v0 is set before the branch.
- `sltu/xori/andi` with no branch: a bool expression. `sltiu v0,x,1` is `x == 0`.
- Two arms ending in the same call: write the call in both arms; the compiler joins the tails.
- `switch` tests its cases as a tree (`==1`, `<2`, `==2`): three or more separate cases, not an
  if-chain. A jump table needs each case written on its own.

**Loops**: `while (c)` copies its test to the entry; `bgtz` on a down-counter comes from `for (i = 0; i < n;
i++)` with `i` unused in the body; a counter that counts up is used in the body or by a later loop.
Pointers that step are normally made by the compiler from `a[i]`: write the index. Each loop
has its own counter. A constant or address set before the loop in a saved register is the
compiler's doing: write it in place.

**Floats**: constants are literals. `x - 3.0f` and `x + -3.0f` differ. `sqrt.s` followed by
`c.eq.s f,f` and a call is `sqrtf`; without the test it is `__builtin_allegrex_sqrt_s`. `trunc.w.s` is
`(int)f`; a compare with 2^31 around it is a conversion to unsigned. Operands are evaluated in
source order: `a - b` loads a first.

**C++ library code** (tree, list, vector, string in the player): written as the library writes it.
`if (first != last)` before the work; `iterator` objects by value; `lower_bound` as
`if (!less(key(x), k)) { y = x; x = left(x); } else x = right(x);`; vector insert as
`if (finish != end_of_storage) { construct; copy_backward; } else { allocate; copy; construct;
copy; destroy; deallocate; }`. A landing pad after the epilogue (reached by no branch, ending in
`_Unwind_Resume`, 0x166df8) means a local with a destructor or a `try`/`catch (...) { ...; throw; }`
is live across the call. Placement `operator new` is `throw()`, so its null test is there.
Node = links (color, parent, left, right: 16 bytes) then the value.

More, by subject, is in HANDBOOK.md: search it for the shape in question (`grep -n`), do not read it
through.
