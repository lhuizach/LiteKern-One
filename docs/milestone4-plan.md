# Milestone 4 plan: KernEdit (the editor, ported to RV32I, bare-metal in QEMU)

Goal: the old editor's features (type, move with arrows/Home/End/PgUp/PgDn, Backspace/Delete, Enter, Tab, open, save, quit,
line numbers, status bar) running with NO operating system on a RISC-V "virt" machine in QEMU, using the serial port.
Text is kept in memory (a gap buffer, same idea as the old editor).

## What stays, what changes
| Old editor (x86 PC)                    | KernEdit (RISC-V, QEMU)                                              |
|----------------------------------------|-----------------------------------------------------------------------|
| gap buffer (editor/buffer.c)           | same code, small changes (types, no kernel headers)                   |
| editor.c main loop and key handling    | same logic, new key names, "Save as" prompt when the file has no name |
| ui.c draws straight into VGA memory    | draws into a small screen copy; only the changed cells are sent as VT100 text over the serial port |
| PS/2 keyboard driver (scan codes)      | serial input: letters, Ctrl keys and ESC [ ... sequences for arrows   |
| FAT32 file load/save on disk           | a tiny in-memory file store (8 files, lost on reset) behind 2 functions (fs_load/fs_save), so a real filesystem can replace it later |
| kernel, GDT, IDT, PIC, paging, PIT     | not needed: start code sets the stack, then main() runs               |

## Rules to keep it portable to KernCore (milestone 6)
- Only RV32I instructions: no multiply/divide (division by 10 etc. done by subtraction), no CSRs, no interrupts.
- All hardware access in one small file (hal_qemu_virt.c): serial in/out and "exit". KernCore will get its own hal file.

## Pieces (each tested before the next)
1. Gap buffer + host test (native, random operations compared with a simple reference model).
2. Boot code + serial hello in QEMU.
3. Terminal layer (screen copy + VT100 output) and key decoder.
4. Editor loop + UI + RAM file store.
5. End-to-end tests: Python starts QEMU, types keys, reads the serial output through a small terminal emulator and checks the screen.
6. Check the binary contains only RV32I instructions.

## Where it is tested
In the cloud workspace (I install qemu-system-misc there). The person can also run it on their own PC with QEMU:
  qemu-system-riscv32 -machine virt -nographic -bios none -kernel kernedit.elf
(build instructions in sw/kernedit/README.md). Terminal should be at least 80 columns x 25 rows.
