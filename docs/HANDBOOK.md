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
