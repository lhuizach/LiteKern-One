# KernEdit

The LiteKern text editor, ported from the old x86 editor (`old/editor/`) to RISC-V (RV32I).
It runs with **no operating system** and talks over a serial port using terminal (VT100) codes.
Text is kept in memory in a gap buffer. Files live in a tiny in-memory store (8 files, gone after a reset).

## Keys
Arrows, Home, End, PgUp, PgDn, Delete, Backspace, Enter, Tab (4 spaces), `Ctrl+S` save (asks for a name if the text has none),
`Ctrl+O` open (or create) a file by name, `Ctrl+Q` quit (press twice if there are unsaved changes). `Esc` cancels a prompt.
A file called `readme.txt` exists at start.

## Build (needs the RISC-V GCC: `riscv64-unknown-elf-gcc`)
    make -C sw/kernedit            # makes build/kernedit/kernedit.elf

## Run in QEMU (any computer with qemu-system-riscv32)
    qemu-system-riscv32 -machine virt -nographic -bios none -kernel build/kernedit/kernedit.elf

Use a terminal at least 80 columns x 25 rows (Windows Terminal, or any Linux/macOS terminal).
`-nographic` connects QEMU's serial port to your terminal. QEMU uses `Ctrl+A` as its own prefix key
(`Ctrl+A` then `X` stops QEMU), so KernEdit never uses Ctrl+A. Quitting KernEdit powers the virtual machine off.
A lone `Esc` press takes a moment to register (the editor waits to see if an arrow-key sequence follows).

## Tests
    tools/run_tests.sh             # runs everything, including:
    gcc -o build/buffer_test tests/buffer_test.c sw/kernedit/buffer.c && build/buffer_test
    python3 tests/kernedit_e2e.py  # types keys into the real program in QEMU and checks the screen
    python3 tests/check_rv32i_only.py build/kernedit/kernedit.elf    # only base RV32I instructions?

## Files
| file | what |
|---|---|
| `buffer.c/.h` | gap buffer (same code as the old editor) |
| `editor.c` | main loop: keys, open, save, quit |
| `ui.c/.h` | draws the screen, the prompt line |
| `term.c/.h` | screen copy and VT100 output (only changed cells are sent) |
| `keys.c/.h` | decodes serial input into keys |
| `fs_ram.c/.h` | in-memory file store (replaces FAT32) |
| `str.c/.h` | tiny C library parts (no multiply/divide) |
| `hal.h`, `hal_qemu_virt.c` | all hardware access (serial port, power off) for QEMU "virt" |
| `start.S`, `link_qemu_virt.ld` | boot code and memory layout (RAM at 0x80000000) |
