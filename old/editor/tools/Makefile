# LiteKern Build System (i386)
# Run from project root: make -f tools/Makefile

CC      = gcc
AS      = nasm
LD      = ld
OBJCOPY = objcopy

CFLAGS  = -ffreestanding -fno-stack-protector -fno-pic \
          -mno-mmx -mno-sse -mno-sse2 -O2 -m32 \
          -Wall -Wextra -Wno-unused-parameter -I.

LDFLAGS = -n -nostdlib -z max-page-size=0x1000 -melf_i386

# Kernel C objects
KERNEL_C_OBJS = \
    build/kernel/kmain.o \
    build/kernel/arch/i386/gdt.o \
    build/kernel/arch/i386/idt.o \
    build/kernel/arch/i386/pic.o \
    build/kernel/mm/pmm.o \
    build/kernel/mm/vmm.o \
    build/drivers/vga.o \
    build/drivers/keyboard.o \
    build/drivers/mouse.o \
    build/drivers/pit.o \
    build/drivers/ata.o \
    build/drivers/ramdisk.o \
    build/fs/fat32.o \
    build/fs/fat32_dir.o \
    build/fs/fat32_read.o \
    build/fs/fat32_write.o \
    build/editor/editor.o \
    build/editor/buffer.o \
    build/editor/ui.o \
    build/lib/string.o \
    build/lib/kprintf.o

# Kernel ASM objects
KERNEL_ASM_OBJS = \
    build/kernel/arch/i386/gdt_asm.o \
    build/kernel/arch/i386/idt_asm.o

ALL_KERNEL_OBJS = $(KERNEL_C_OBJS) $(KERNEL_ASM_OBJS)

.PHONY: all clean dirs image run vbox

all: dirs image

dirs:
	@mkdir -p build/boot/stage1 build/boot/stage2
	@mkdir -p build/kernel/arch/i386 build/kernel/mm
	@mkdir -p build/drivers build/fs build/editor build/lib

# ---- Boot Stage 1 (flat binary) ----
build/boot/stage1/boot.bin: boot/stage1/boot.asm
	$(AS) -f bin -o $@ $<

# ---- Boot Stage 2 (flat binary, self-contained) ----
build/boot/stage2/stage2.bin: boot/stage2/stage2.asm
	$(AS) -f bin -o $@ $<

# ---- Kernel C compilation ----
build/%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

# ---- Kernel ASM compilation ----
build/kernel/arch/i386/gdt_asm.o: kernel/arch/i386/gdt.asm
	$(AS) -f elf32 -o $@ $<

build/kernel/arch/i386/idt_asm.o: kernel/arch/i386/idt.asm
	$(AS) -f elf32 -o $@ $<

# ---- Link kernel ELF ----
build/kernel.elf: $(ALL_KERNEL_OBJS)
	$(LD) $(LDFLAGS) -T linker.ld -o $@ $^

# ---- Disk image ----
image: build/boot/stage1/boot.bin build/boot/stage2/stage2.bin build/kernel.elf
	bash tools/mkimage.sh

# ---- VirtualBox ----
vbox: image
	@if command -v VBoxManage >/dev/null 2>&1; then \
	    rm -f build/disk.vdi; \
	    VBoxManage convertfromraw build/disk.img build/disk.vdi --format VDI; \
	    echo "VDI created: build/disk.vdi"; \
	    echo ""; \
	    echo "VirtualBox VM settings:"; \
	    echo "  Type: Other, Version: Other/Unknown (64-bit)"; \
	    echo "  RAM: 256 MB"; \
	    echo "  System > uncheck 'Enable EFI'"; \
	    echo "  Storage: IDE controller, attach build/disk.vdi"; \
	else \
	    echo "VBoxManage not found in PATH."; \
	    echo "Install VirtualBox or add it to PATH:"; \
	    echo '  export PATH=$$PATH:"/mnt/c/Program Files/Oracle/VirtualBox"'; \
	fi

# ---- QEMU ----
run: image
	qemu-system-i386 \
	    -drive file=build/disk.img,format=raw,if=ide \
	    -m 256M \
	    -serial stdio \
	    -no-reboot \
	    -d int,cpu_reset 2>build/qemu_log.txt

debug: image
	qemu-system-i386 \
	    -drive file=build/disk.img,format=raw,if=ide \
	    -m 256M \
	    -serial stdio \
	    -no-reboot \
	    -debugcon stdio \
	    -s -S

clean:
	rm -rf build/
