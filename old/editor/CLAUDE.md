# LiteKern

Custom x86-64 operating system built from scratch.

## Build requirements (WSL2 Ubuntu)

```bash
sudo apt install -y nasm gcc binutils make qemu-system-x86 dosfstools mtools parted
```

## Build

```bash
make -f tools/Makefile
```

## Run in QEMU

```bash
make -f tools/Makefile run
```

## Run in VirtualBox

```bash
make -f tools/Makefile image
VBoxManage convertfromraw build/disk.img build/disk.vdi --format VDI
```

Create VM: Type "Other", Version "Other/Unknown (64-bit)", 256MB RAM, IDE controller, attach disk.vdi, disable EFI.

## Clean

```bash
make -f tools/Makefile clean
```

## Architecture

- Bootloader: two-stage MBR boot (ASM + C), transitions real mode -> protected mode -> long mode
- Kernel: monolithic, higher-half at 0xFFFFFFFF80100000
- VGA text mode 80x25
- PS/2 keyboard via IRQ1
- ATA PIO disk I/O
- FAT32 filesystem (partition at LBA 2048)
- Built-in text editor with gap buffer

## Shell commands

`edit [file]`, `ls`, `mem`, `cls`, `help`, `halt`
