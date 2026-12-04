/*
 * LiteKern Stage 2 C Loader
 * Runs in 64-bit long mode after stage2.asm sets up paging.
 * Parses the kernel ELF at physical 0x100000, loads PT_LOAD segments,
 * fills BootInfo, and jumps to the kernel entry point.
 */

typedef unsigned char      u8;
typedef unsigned short     u16;
typedef unsigned int       u32;
typedef unsigned long long u64;

/* BootInfo passed to the kernel at a fixed physical address */
#define BOOT_INFO_ADDR 0x500

typedef struct {
    u32 magic;          /* 0xB007B007 */
    u32 e820_count;
    u64 e820_addr;
    u8  boot_drive;
    u8  _pad[7];
} __attribute__((packed)) BootInfo;

/* ELF64 header (only the fields we need) */
#define ELF_MAGIC 0x464C457F

typedef struct {
    u32 e_magic;
    u8  e_ident[12];
    u16 e_type;
    u16 e_machine;
    u32 e_version;
    u64 e_entry;
    u64 e_phoff;
    u64 e_shoff;
    u32 e_flags;
    u16 e_ehsize;
    u16 e_phentsize;
    u16 e_phnum;
    u16 e_shentsize;
    u16 e_shnum;
    u16 e_shstrndx;
} __attribute__((packed)) Elf64Hdr;

typedef struct {
    u32 p_type;
    u32 p_flags;
    u64 p_offset;
    u64 p_vaddr;
    u64 p_paddr;
    u64 p_filesz;
    u64 p_memsz;
    u64 p_align;
} __attribute__((packed)) Elf64Phdr;

#define PT_LOAD 1

static void *memcpy_b(void *dst, const void *src, u64 n) {
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;
    for (u64 i = 0; i < n; i++)
        d[i] = s[i];
    return dst;
}

static void *memset_b(void *dst, u8 val, u64 n) {
    u8 *d = (u8 *)dst;
    for (u64 i = 0; i < n; i++)
        d[i] = val;
    return dst;
}

static void panic(const char *msg) {
    volatile u16 *vga = (volatile u16 *)0xB8000;
    /* Red-on-black error prefix */
    vga[0] = 0x0C4C; /* L */
    vga[1] = 0x0C44; /* D */
    vga[2] = 0x0C52; /* R */
    vga[3] = 0x0C3A; /* : */
    vga[4] = 0x0C20; /*   */
    int i = 5;
    while (*msg && i < 80) {
        vga[i] = 0x0C00 | (u8)*msg;
        msg++;
        i++;
    }
    for (;;)
        __asm__ volatile("hlt");
}

/*
 * loader_main — called from stage2.asm in 64-bit mode.
 * rdi = e820_count, rsi = e820_addr, rdx = boot_drive
 */
void loader_main(u64 e820_count, u64 e820_addr, u64 boot_drive) {
    /* Fill BootInfo struct at fixed physical address */
    BootInfo *info = (BootInfo *)BOOT_INFO_ADDR;
    info->magic      = 0xB007B007;
    info->e820_count = (u32)e820_count;
    info->e820_addr  = e820_addr;
    info->boot_drive = (u8)boot_drive;

    /* Kernel ELF was copied to physical 0x100000 by stage2.asm */
    Elf64Hdr *elf = (Elf64Hdr *)0x100000ULL;

    if (elf->e_magic != ELF_MAGIC)
        panic("Bad ELF magic");

    if (elf->e_phnum == 0)
        panic("No program headers");

    /* Load all PT_LOAD segments to their physical addresses */
    u8 *elf_base = (u8 *)0x100000ULL;
    Elf64Phdr *phdrs = (Elf64Phdr *)(elf_base + elf->e_phoff);

    for (u16 i = 0; i < elf->e_phnum; i++) {
        Elf64Phdr *ph = &phdrs[i];
        if (ph->p_type != PT_LOAD)
            continue;

        u8 *dst = (u8 *)ph->p_paddr;
        u8 *src = elf_base + ph->p_offset;

        memcpy_b(dst, src, ph->p_filesz);

        if (ph->p_memsz > ph->p_filesz)
            memset_b(dst + ph->p_filesz, 0, ph->p_memsz - ph->p_filesz);
    }

    /* Jump to kernel entry (virtual address in higher half) */
    typedef void (*KernelEntry)(BootInfo *);
    KernelEntry entry = (KernelEntry)elf->e_entry;
    entry(info);

    panic("Kernel returned");
}
