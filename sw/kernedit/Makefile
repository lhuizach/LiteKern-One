# Build KernEdit for QEMU's RISC-V "virt" machine. Run:  make -C sw/kernedit
# Needs riscv64-unknown-elf-gcc (it can build 32-bit code).
CC      = riscv64-unknown-elf-gcc
OBJCOPY = riscv64-unknown-elf-objcopy
OUT     = ../../build/kernedit
# -march=rv32i: base integer instructions only (no multiply/divide, no compressed, no CSR) so it also runs on KernCore
CFLAGS  = -march=rv32i -mabi=ilp32 -mno-relax -O2 -Wall -Wextra -ffreestanding -fno-builtin -nostdlib -fno-pic
LDFLAGS = -nostdlib -nostartfiles -static -T link_qemu_virt.ld -Wl,--no-warn-rwx-segments -Wl,--fatal-warnings
SRCS    = main.c editor.c ui.c term.c keys.c buffer.c fs_ram.c str.c hal_qemu_virt.c

all: $(OUT)/kernedit.elf

$(OUT)/kernedit.elf: $(SRCS) start.S $(wildcard *.h) link_qemu_virt.ld
	mkdir -p $(OUT)
	$(CC) $(CFLAGS) $(LDFLAGS) start.S $(SRCS) -o $@
	$(OBJCOPY) -O binary $@ $(OUT)/kernedit.bin

clean:
	rm -rf $(OUT)
.PHONY: all clean
