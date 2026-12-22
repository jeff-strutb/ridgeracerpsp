# The standard

Settled 2026-12-04 and not changed after. Compiler and flags: [COMPILER.md](COMPILER.md).
The static map and its classes: [DENOMINATOR.md](DENOMINATOR.md).

## What exact means

Ridge Racer was compiled from C++ and C by SCE's GCC 3.3.3 allegrex 1.5.1,
reproduced here as `psp-gcc-1.3.1-nocmov`. The right source fed to that
compiler gives back the original bytes, so **one source carries both proofs**:

| | Exact when |
|---|---|
| **Byte exact** | the function's source, compiled with `psp-gcc-1.3.1-nocmov` and its object file's flags, gives retail's words, and every relocation has the same type and resolves to the same target |
| **Done** | every game function of the static map is byte exact, filed in its object file, fully symbolic |

Nothing else. No gates, runners, oracles, emulator runs, traces, tiers, ledgers,
claims, hooks or certification.

`python3 tools/grade.py FILE` is how a function is graded: every word, every relocation type,
and every relocation target (code by place, globals by name, data by content). It replaces
ctlscore.py, which checks no targets.

**The writer knows it is right as it writes.** Matching is how the source is
written: the writer reads the retail listing, writes the source, and grades it
against the original. A function that is not byte exact is not done. It stays
an `@draft` until it is.

The only mechanical checks before a push are the two in
[WRITER.md](WRITER.md): the image rebuilds with **0 differing bytes**, and
**every source compiles**. Nothing is run.

## Rulings

1. **The standard above, word for word.** A function is done only when byte
   exact. There is no behaviour-exact tier for code that does not match.
2. **The source is readable C++ or C** as it was written: classes, named fields,
   loops and calls, never instruction-by-instruction code.
3. **No timing, no running.** Nothing about a function's status depends on
   anything outside the function and its object file.
4. **Unreached code is decompiled anyway**, and its header says so. There is no
   excluded category.
5. **Libraries are their own project.** Code that `config/us/fence.csv` classes
   as library (libstdc++, libsupc++, newlib, libgcc, libm, the CRT, import stubs)
   is never counted in the game's progress. Library code identified by evidence
   (`config/us/classified.csv`) and decompiled lives in `src/lib/`.
6. **Unknown code is decompiled, tracked, and not counted.** Code the fence
   classes as unknown (proven neither game nor library) is decompiled to the
   same standard and tracked as its own class with its own M1/M2, outside the
   official count until it is identified. Whoever finds evidence of what an
   unknown function is (game: RTTI, a vtable reference, its object; library: a
   fingerprint) writes it in their handover file with that evidence; the owner
   reclassifies it in `config/us/classified.csv` (span, class, evidence), and game code then
   joins the official count.
7. **Functions are named by retail address and filed by object file.** The tag
   is `@implements 0xADDR us Name`; the file is the translation unit the
   function was linked from (`config/us/tus.csv`), never an address range.
8. **Copies count once.** Game functions with identical bytes are one routine.
   Search for a finished copy before writing any function.
9. **M1 and M2**, both in code bytes over the game class of the fence (the
   official count), copies once; the same two numbers are kept separately for
   the unknown class:
   - **M1**: functions filed byte exact.
     A byte exact function may rest on one line that retail shows no trace of. It counts only
     when its header names that line under `INFERRED LINE:` and says what differs without it;
     `tools/progress.py` counts these and the README gives their number.
   - **M2**: M1 functions that are fully symbolic: no address-named placeholder
     (`f_XXXXXX`, `D_XXXXXX`) and no offset-named field (`mN`) in the
     function's name or body.

`python3 tools/progress.py` gives both numbers for the game class and, apart,
for the unknown class; `python3 tools/todo.py` lists what is left by object,
with each object's class.
