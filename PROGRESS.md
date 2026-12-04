# Progress

## Done
- All tests pass in Icarus (run tools/run_tests.sh, about 2.5 minutes): half adder (4), full adder (8), 32-bit adder (10,076), ALU (204,192), register file (102,320), decoder (87,103 vectors), riscv-tests rv32ui 41 of 41 run + my extra test, gap buffer (778,527 checks), KernEdit end to end in QEMU (56 checks), RV32I-only check of the KernEdit binary. Visuals in docs/*_visual.html.
- Repo created; old editor source copied to `old/editor/` (read-only reference).
- Analysis of old editor: written in C (not assembly), ~460 lines for the editor, gap buffer text in memory. Needs only: key input, screen output, file load/save.
- Folder layout created (`rtl/ tb/ sw/ docs/`).

## Next
- Milestones 0-4 complete. 0-3 in simulation (adders, ALU, register file, decoder, KernCore, official rv32ui tests); 4: KernEdit (the editor, in C, RV32I only) runs bare-metal in QEMU (cloud workspace). Next: milestone 5 (blink an LED on the board, then "hello" from KernCore) - needs a fresh go and hardware questions (do you own the Tang Nano 20K? Gowin EDA?).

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

## Autonomy note (2026-12-04)
- Zzamis said "do all the next tasks till the next big thing": decoder, KernCore, and RISC-V instruction tests (milestone 3) go ahead without asking after each step. Stop at milestone 4 (editor port) for a fresh go.
- RISC-V GCC (gcc-riscv64-unknown-elf 13.2.0, apt) installed on the cloud workspace for milestone 3 (covered by the earlier "install on cloud" answer; tell Zzamis if not wanted).

## Notes on the decoder
- ECALL, EBREAK, CSR instructions and FENCE.I are "illegal" (not implemented); FENCE is a no-op. This is deliberate for a bare RV32I core.
- Test vectors are made by tools/gen_decoder_vectors.py from an independent Python model (tools/rvmodel.py); the Python encoder is cross-checked against the real assembler by tools/check_encoder.py.
- tools/run_tests.sh runs every test (about 1 minute, mostly the ALU).

## Notes on KernCore and milestone 3
- KernCore is single-cycle: one instruction per clock tick, with memory outside the core (instruction port + data port with byte strobes). Misaligned accesses, interrupts, CSRs and ECALL/EBREAK are NOT supported (illegal_instr flag only).
- Tests: official riscv-tests (commit 9117a35), rv32ui. Skipped on purpose: fence_i (needs Zifencei) and ma_data (misaligned access). The official environment needs CSRs, so sw/riscv-tests-env/ has a replacement that reports the result by storing to address 0xFFF0 (1 = pass).
- The official suite does not detect jalr failing to clear bit 0 of the target; sw/tests/extra.S does (test 2). Extra test 8 had a wrong expected value in my first version (my arithmetic: the first auipc is 4 bytes before the second); fixed the expectation, the CPU was right.
- The first testbench run skipped instruction 0 because reset was released on the same clock edge (a testbench race, not a CPU bug); reset is now released on the falling edge.
- Test runs need the network once to fetch riscv-tests into build/ (not committed).
- Simulation only. Not checked on the FPGA: speed (the 32-bit ripple adders in series make a long path, so the maximum clock may be low), size, or the 8 MB memory. This is for milestone 5.
- Possible later cleanups: the second ALU copy for branch compares is simple but wasteful; the ripple-carry adders can be swapped for faster ones if the FPGA timing needs it.

## Notes on KernEdit (milestone 4)
- Code in sw/kernedit/ (C, built with riscv64-unknown-elf-gcc -march=rv32i). Run: qemu-system-riscv32 -machine virt -nographic -bios none -kernel build/kernedit/kernedit.elf. See sw/kernedit/README.md.
- Tested only in QEMU in the cloud workspace (QEMU 8.2.2, installed there). Zzamis has not run it on their own PC yet; a built copy is shared in the project files.
- Differences from the old editor: serial terminal instead of VGA memory; in-memory file store (8 files, 32 KB each, lost on reset) instead of FAT32; save asks for a name when there is none; Ctrl+Q / Ctrl+O ask for a second press if there are unsaved changes; long lines scroll sideways; BUFFER_MAX is 32 KB (old: 64 KB).
- Esc alone is detected by a short wait loop (no timer yet); the wait length is counted in loops, so it will need tuning on KernCore.
- All hardware access is in hal.h / hal_qemu_virt.c. Milestone 6 needs a KernCore hal file (serial port) and a linker script for KernCore memory.
- My first versions of seven checks in tests/kernedit_e2e.py had wrong expected values (line-number alignment, byte counts: my counting mistakes, verified by hand); I corrected the expectations, the editor was right. The RV32I-only check had a bug (matched zero instructions and passed); fixed and made to fail if it finds none.
- Memory use: roughly 350 KB of RAM (editor buffer 32 KB, file copy 32 KB, file store 8 x 32 KB, stack 16 KB). On the FPGA this must fit in the 8 MB board RAM: fine.
