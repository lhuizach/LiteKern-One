# Progress

## Done
- Milestone 0 complete. Half adder (4/4), full adder (8/8), 32-bit adder (10,076), ALU (204,192), register file (102,320 checks) all pass in Icarus. Visuals in docs/*_visual.html.
- Repo created; old editor source copied to `old/editor/` (read-only reference).
- Analysis of old editor: written in C (not assembly), ~460 lines for the editor, gap buffer text in memory. Needs only: key input, screen output, file load/save.
- Folder layout created (`rtl/ tb/ sw/ docs/`).

## Next
- Milestone 1 complete (adders). Milestone 2: ALU and register file done (simulation). Next: instruction decoder, then KernCore (each needs approval).

## Known problems / open questions
- No `old/os`: the Eee PC OS ran from USB sticks and has no version number. Milestone 7 will need that code or a rewrite.
- Old editor folder mixes i386 and x86_64 code.
- Cloud workspace tools installed 2026-12-04: Icarus Verilog 12.0, GTKWave (view waveforms on your own PC; cloud has no screen). Still missing: RISC-V GCC (install at milestone 3/4). Gowin EDA not checked. QEMU: Zzamis says it is already installed on their PC (version not checked).

## Decisions
- KernEdit will be written in C first (easier to test, can be moved to assembly later). Not yet confirmed whether any part must be hand-written assembly.

## Time spent
- Milestone 0 so far: about 10 minutes of Claude work.

## Notes on the 32-bit adder
- Ripple-carry design (simple, slow in real hardware because the carry travels through all 32 stages). Fine for now; a faster adder can come later if timing on the FPGA needs it. Not yet checked on any FPGA.

## Notes on the ALU
- op code = {funct7[5], funct3} like RISC-V. Unused codes return 0. The ALU test takes about 55 seconds to run (204,192 checks).
- ALU has no zero/flag outputs yet; branch compare logic will be decided with the decoder.
- Plan file renamed to docs/plan.md (covers milestone 1 and the ALU).

## Notes on the register file
- Reads are instant (combinational); writing happens on the rising clock edge. Reading a register in the same cycle it is written gives the OLD value (no bypass). KernCore must be built with that in mind.
- Registers start at 0 via an `initial` block; whether the FPGA keeps that at power-up is not checked yet.
- On the FPGA the 32x32 register array may be built from flip-flops or block RAM; the Gowin tool decides, not checked yet.
