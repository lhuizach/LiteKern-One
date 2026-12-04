# LiteKern Change Request

Use this file as the source of truth for the next round of edits to this repository.

## Objective

Make LiteKern:

1. boot from a USB stick on as many real PCs as reasonably possible
2. testable in VirtualBox with a repeatable documented workflow

Do not treat this as a greenfield rewrite. Build on the current architecture and keep the system bootable at each stage.

## Current Repo State

The repo already has:

- BIOS MBR stage 1 bootloader in `boot/stage1/boot.asm`
- BIOS stage 2 loader in `boot/stage2/stage2.asm` and `boot/stage2/loader.c`
- higher-half x86_64 kernel
- VGA text mode UI
- PS/2 keyboard support
- ATA PIO disk driver in `drivers/ata.c`
- FAT32 support in `fs/`
- basic shell in `kernel/kmain.c`
- built-in text editor in `editor/`
- image build flow in `tools/Makefile` and `tools/mkimage.sh`

The repo does not currently have broad hardware compatibility. Right now it is strongly tuned for QEMU-like legacy IDE assumptions.

## High-Priority Gaps To Fix

### 1. Real USB Boot On More Machines

Current blockers:

- boot path is BIOS/MBR only
- no UEFI boot path
- kernel storage access assumes legacy ATA PIO primary bus ports
- boot medium is not abstracted from runtime storage
- no USB mass-storage support
- no AHCI support
- no safe fallback if the booted device is not exposed as legacy ATA

Required outcome:

- system should boot on BIOS machines from a USB stick
- system should also boot on UEFI machines where possible
- kernel must be able to continue accessing its files after firmware handoff
- avoid assuming the boot medium is always an IDE disk

### 2. VirtualBox Testing

Current blockers:

- there is documentation for VirtualBox conversion, but no first-class automated workflow
- runtime storage assumptions may fail unless VirtualBox is configured exactly right
- no checked-in setup instructions for known-good controller type and VM settings

Required outcome:

- one documented VirtualBox path that works reliably
- build target or script that produces a bootable VirtualBox disk image
- README/CLAUDE docs updated with exact tested steps

## Implementation Plan

Work through these phases in order. Keep changes incremental and verify after each phase.

### Phase 1: Make VirtualBox A First-Class Test Target

Do this first because it is the shortest path to broader testing.

Tasks:

- add a `make -f tools/Makefile vbox` target or equivalent
- convert `build/disk.img` to `build/disk.vdi` automatically if `VBoxManage` is available
- if `VBoxManage` is not available, print a clear message instead of failing unclearly
- document exact VirtualBox settings:
  - BIOS mode, not EFI, for the legacy boot path
  - IDE controller for the current ATA driver
  - 256MB RAM or another tested minimum
  - x86_64 guest type recommendation
- add a short troubleshooting section for common boot failures

Deliverables:

- updated `tools/Makefile`
- possibly a helper script in `tools/`
- updated `CLAUDE.md`

### Phase 2: Decouple Boot Loading From Runtime Disk Assumptions

The current bootloader loads fixed sectors and the kernel later re-discovers the disk through ATA PIO. That is too fragile for USB boot.

Tasks:

- stop relying on fixed sector placement for the kernel if possible
- introduce a bootloader-to-kernel handoff structure that includes:
  - boot mode: BIOS or UEFI
  - boot drive or boot device identifier
  - filesystem/partition metadata
  - loaded modules or ramdisk location if used
- strongly consider loading the kernel and an initial filesystem payload fully into memory before entering the kernel
- make the kernel capable of using an in-memory initramfs/initrd as its initial root/filesystem instead of requiring immediate ATA access

Recommended direction:

- for the BIOS path, keep stage1/stage2 if desired, but have stage2 load:
  - kernel
  - optional initramfs containing starter files
- then let the kernel boot from memory first
- treat direct disk access as a later capability, not a hard boot requirement

Why:

- this is the simplest way to get USB boot working on more machines without first writing a USB storage stack

Deliverables:

- updated boot info structure
- loader changes
- kernel boot path that can mount or read an in-memory filesystem payload

### Phase 3: Add UEFI Boot Support

This is required for “most PCs”.

Tasks:

- add a UEFI x86_64 boot path
- produce a valid EFI executable, typically `BOOTX64.EFI`
- create a FAT-formatted EFI System Partition layout in the disk image
- preserve the existing BIOS path if practical, so the image can boot on both BIOS and UEFI systems

Recommended approach:

- add a separate UEFI loader rather than forcing the BIOS loader to do everything
- use UEFI boot services to load the kernel and initramfs into memory
- pass memory map and framebuffer/text output metadata to the kernel

Constraints:

- keep the kernel entry contract clean
- do not break existing BIOS/QEMU flow while adding UEFI

Deliverables:

- new UEFI bootloader source files
- build changes
- dual-bootable image layout if feasible

### Phase 4: Add Better Runtime Storage Support

After the system can boot from memory reliably, improve real hardware support for persistent storage.

Tasks:

- add AHCI support for SATA controllers
- detect whether a compatible AHCI controller exists before falling back to ATA PIO
- keep ATA PIO as a compatibility fallback for VirtualBox and older machines

Optional later work:

- USB mass-storage support
- NVMe support

Minimum expectation for this phase:

- runtime storage should work on substantially more hardware than legacy IDE-only systems

### Phase 5: Improve Image Layout And Flashability

Tasks:

- make the produced image suitable for writing directly to a USB stick
- document flashing steps for Windows and Linux
- ensure partitioning is sane and aligned
- support both BIOS boot and UEFI boot in the final image if possible

Recommended deliverables:

- one raw disk image intended for `dd`/Rufus/Win32DiskImager-style flashing
- one VirtualBox-friendly artifact

## Specific Problems In The Current Code To Review

Please inspect and fix these areas as part of the work:

- `boot/stage1/boot.asm`
  - BIOS-only path
  - fixed sector assumptions
- `boot/stage2/stage2.asm`
  - fixed-size kernel loading
  - no abstraction for boot device/runtime handoff
- `boot/stage2/loader.c`
  - current handoff is minimal
- `drivers/ata.c`
  - hard-coded legacy ATA PIO only
- `kernel/kmain.c`
  - immediately depends on ATA + FAT32 at fixed partition LBA
- `tools/mkimage.sh`
  - current image generation is aimed at a small BIOS image, not broad USB/UEFI compatibility
- `CLAUDE.md`
  - update build/run/test instructions after changes

## Acceptance Criteria

The work is done when all of the following are true:

1. A documented VirtualBox flow works from a fresh build.
2. The image can be flashed to a USB stick and is intended to boot directly.
3. BIOS boot from USB works on legacy-compatible machines.
4. UEFI boot support exists for modern PCs, or if not fully complete, the repo clearly contains the scaffolding and documented status.
5. The kernel no longer hard-requires legacy ATA PIO access to the boot medium just to start up.
6. The repo documentation clearly explains:
   - how to build
   - how to test in QEMU
   - how to test in VirtualBox
   - how to flash to USB
   - current hardware support limits

## Engineering Constraints

- keep the code freestanding and low-level
- do not remove the existing editor, shell, or FAT32 support unless replacing them with a better path
- preserve current behavior in QEMU where possible
- prefer incremental, reviewable commits in code structure even if you are editing locally
- add comments only where low-level logic is non-obvious
- avoid unnecessary rewrites of unrelated code

## If Full Support Is Too Large For One Pass

Prioritize in this order:

1. VirtualBox workflow
2. booting with kernel + initramfs loaded entirely from the bootloader
3. UEFI boot path
4. AHCI runtime storage
5. USB mass storage

## What To Output After Editing

After making changes, summarize:

- what was implemented
- what still does not work
- exact commands to build and test
- exact VM settings for VirtualBox
- whether the produced image is BIOS-only or BIOS+UEFI
