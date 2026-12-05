# The writer's page

The standard is [STANDARD.md](STANDARD.md). Compiler findings are in
[HANDBOOK.md](HANDBOOK.md), one rule per finding; the compiler and flags in
[COMPILER.md](COMPILER.md).

## Each function

1. **Check for a filed copy** (identical bytes elsewhere). If one exists, reuse
   its source. Done.
2. **Read it.** `python3 tools/rrdis.py 0xADDR` lists it with its relocations.
   Read the data it reads and its callers. Write down what it does, its
   parameters and its return. `python3 tools/todo.py --tu N` lists what is left
   in object N.
3. **Write the source** in its object's source file, with names: no bare
   address where a name can stand.
4. **Grade it**: `python3 tools/grade.py FILE` (`-v` for word by word). EXACT
   means done. Otherwise name the compiler choice that differs, from the diff
   and if needed the `-da` RTL dumps, before changing the source (handbook). No
   permuting spellings, no flag sweeps.

## Every function's header

```
/* @implements 0xADDR us Name
   WHAT IT DOES: purpose in game terms
   HOW: how it does it
   WAITS: no, or what it waits on
   entry: parameters and globals it reads; exit: return value, globals it writes
   (unreached: say so here when nothing in the static map reaches it) */
```

A function still being worked is tagged `@draft` instead of `@implements`.

## Naming

Name as you go. An address name (`f_06dcb0`, `D_1a5e08`) or an offset field
(`m16`) is a placeholder and does not count for M2. So is any name that only
restates an offset, a slot or an index (`SetM232`, `RendererV7`, `Field24`,
`State12`): keep the address placeholder until the evidence says what it is. The RTTI and vtable tables
(`config/us/rtti.csv`) give most class and method names.

How a name reaches the grader:

- **A function** is named by its own tag. The tag carries the exact symbol: the
  plain C name, or for C++ the full mangled name (`_ZN9CCamShake7Update3Ev`, not
  `CCamShake7Update3Ev`). Every other source can then call it by that name.
- **A global** is named in `config/us/symbols.csv` (`addr,name,evidence`), the
  one symbols list, which has one owner. A writer puts its requested rows in its
  own `config/us/symbols.d/<writer>.csv`, same columns, with the instruction
  that shows what the global holds as evidence. The grader reads them at once;
  the owner folds them into `symbols.csv` when the branch lands.
- Shared headers in `include/` and headers used by more than one source have
  the same one owner. A writer declares what it needs in its own source and
  lists the header change it wants in its handover file.

## Before a push: two commands

```bash
python3 tools/image.py        # rebuilt BOOT.BIN vs retail: must be 0 differing bytes
python3 tools/progress.py     # compiles and grades every source; M1/M2
```

Set up once with `./setup.sh` (reference files) and
`python3 tools/toolchains/cc.py --setup` (compilers; on Linux they run locally,
elsewhere on the compile host given by `RRPSP_CC_HOST`; on a Mac that is a local Lima VM,
see [COMPILER.md](COMPILER.md)).

Nothing else is run.

## Git

- One writer per set of object files, each in its own worktree and branch.
  Two writers never touch the same file.
- Rebase onto main; never merge main into a branch. One merger pushes to main.
- Commit after every batch with explicit paths. Messages say what and why.
  No attribution lines.
- Keep a handover file current (done, next, learned). Stop only for a ruling
  the bytes cannot settle.
