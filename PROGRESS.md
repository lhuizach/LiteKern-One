# Progress

## Done
- Milestone 0 complete. Half adder (4/4) and full adder (8/8) pass in Icarus. Visuals in docs/*_visual.html.
- Repo created; old editor source copied to `old/editor/` (read-only reference).
- Analysis of old editor: written in C (not assembly), ~460 lines for the editor, gap buffer text in memory. Needs only: key input, screen output, file load/save.
- Folder layout created (`rtl/ tb/ sw/ docs/`).

## Next
- Milestone 1: half adder and full adder done (simulation tests pass). Next: 32-bit adder (needs approval).

## Known problems / open questions
- No `old/os`: the Eee PC OS ran from USB sticks and has no version number. Milestone 7 will need that code or a rewrite.
- Old editor folder mixes i386 and x86_64 code.
- Cloud workspace tools installed 2026-12-04: Icarus Verilog 12.0, GTKWave (view waveforms on your own PC; cloud has no screen). Still missing: RISC-V GCC (install at milestone 3/4). Gowin EDA not checked. QEMU: Zzamis says it is already installed on their PC (version not checked).

## Decisions
- KernEdit will be written in C first (easier to test, can be moved to assembly later). Not yet confirmed whether any part must be hand-written assembly.

## Time spent
- Milestone 0 so far: about 10 minutes of Claude work.
