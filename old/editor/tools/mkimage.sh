#!/bin/bash
set -e

IMAGE="build/disk.img"
SIZE_MB=64

echo "=== Building LiteKern disk image ==="

# Create blank image
dd if=/dev/zero of=$IMAGE bs=1M count=$SIZE_MB status=none
echo "  Created ${SIZE_MB}MB disk image"

# Write MBR Stage 1 (first 446 bytes only — preserve partition table area)
dd if=build/boot/stage1/boot.bin of=$IMAGE bs=446 count=1 conv=notrunc status=none

# Write boot signature (already in boot.bin, but make sure)
dd if=build/boot/stage1/boot.bin of=$IMAGE bs=1 count=512 conv=notrunc status=none
echo "  Wrote Stage 1 to MBR"

# Create partition table: one FAT32 partition starting at sector 2048
# Using sfdisk for non-interactive partitioning
echo "2048,$(( SIZE_MB * 2048 - 2048 )),0c" | sfdisk --no-reread $IMAGE > /dev/null 2>&1
echo "  Created partition table"

# Write Stage 2 at sector 1 (right after MBR, before partition)
dd if=build/boot/stage2/stage2.bin of=$IMAGE bs=512 seek=1 conv=notrunc status=none
echo "  Wrote Stage 2 at LBA 1"

# Write kernel ELF at sector 64
dd if=build/kernel.elf of=$IMAGE bs=512 seek=64 conv=notrunc status=none
echo "  Wrote kernel at LBA 64"

# Format the FAT32 partition using mtools (avoids needing losetup/root)
# Calculate partition offset in bytes: 2048 * 512 = 1048576
PART_OFFSET=$((2048 * 512))
PART_SECTORS=$((SIZE_MB * 2048 - 2048))

# Create a temporary mtools config
MTOOLSRC=$(mktemp)
echo "drive c: file=\"$IMAGE\" partition=1" > "$MTOOLSRC"
export MTOOLSRC

# Format with mformat (part of mtools)
mformat -F -i "$IMAGE@@${PART_OFFSET}" :: 2>/dev/null || {
    echo "  mformat failed, trying mkfs.fat with loop device..."
    LOOP=$(sudo losetup --find --show --offset $PART_OFFSET --sizelimit $((PART_SECTORS * 512)) $IMAGE)
    sudo mkfs.fat -F 32 -s 4 "$LOOP" > /dev/null
    sudo losetup -d "$LOOP"
}
echo "  Formatted FAT32 partition"

# Create a welcome file on the disk
echo "Welcome to LiteKern!" | mcopy -i "$IMAGE@@${PART_OFFSET}" - ::WELCOME.TXT 2>/dev/null && \
    echo "  Wrote WELCOME.TXT" || true

rm -f "$MTOOLSRC"

echo "=== Done: $IMAGE ==="
echo ""
echo "To test with QEMU:  make -f tools/Makefile run"
echo "To test in VirtualBox:"
echo "  VBoxManage convertfromraw $IMAGE build/disk.vdi --format VDI"
