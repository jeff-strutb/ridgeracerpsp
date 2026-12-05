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
