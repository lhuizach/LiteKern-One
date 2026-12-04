; LiteKern Stage 2 Bootloader (i386)
; Loaded at 0x8000 in real mode by Stage 1.
; Transitions to 32-bit protected mode with paging.
; Assembled as flat binary (-f bin).

[BITS 16]
[ORG 0x8000]

stage2_start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    mov [boot_drive], dl

    ; ----------------------------------------------------------------
    ; 1. Collect E820 memory map at 0x9000, count at 0x8FF0
    ; ----------------------------------------------------------------
    mov di, 0x9000
    xor ebx, ebx
    xor bp, bp

.e820_loop:
    mov eax, 0xE820
    mov edx, 0x534D4150
    mov ecx, 24
    int 0x15
    jc .e820_done
    cmp eax, 0x534D4150
    jne .e820_done
    cmp ecx, 0
    je .e820_skip
    inc bp
    add di, 24
.e820_skip:
    test ebx, ebx
    jnz .e820_loop
.e820_done:
    mov [0x8FF0], bp

    ; ----------------------------------------------------------------
    ; 2. Load kernel from disk to bounce buffer at 0x20000
    ; Read in 63-sector chunks for maximum BIOS compatibility.
    ; Total: 256 sectors (128KB) -> phys 0x20000..0x3FFFF
    ; ----------------------------------------------------------------
    mov byte [kern_dap], 0x10
    mov byte [kern_dap + 1], 0

    ; Chunk 1: LBA 64, 63 sectors -> seg 0x2000 (phys 0x20000)
    mov word [kern_dap + 2], 63
    mov word [kern_dap + 4], 0x0000
    mov word [kern_dap + 6], 0x2000
    mov dword [kern_dap + 8], 64
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Chunk 2: LBA 127, 63 sectors -> phys 0x27E00
    mov word [kern_dap + 2], 63
    mov word [kern_dap + 4], 0x7E00    ; offset within seg 0x2000 = 63*512
    mov word [kern_dap + 6], 0x2000
    mov dword [kern_dap + 8], 127
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Chunk 3: LBA 190, 63 sectors -> phys 0x2FC00
    ; 0x2FC00 = seg 0x2000 offset 0xFC00, or seg 0x2FC0 offset 0
    mov word [kern_dap + 2], 63
    mov word [kern_dap + 4], 0xFC00
    mov word [kern_dap + 6], 0x2000
    mov dword [kern_dap + 8], 190
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Chunk 4: LBA 253, 67 sectors -> phys 0x37A00
    mov word [kern_dap + 2], 67
    mov word [kern_dap + 4], 0x7A00
    mov word [kern_dap + 6], 0x3000
    mov dword [kern_dap + 8], 253
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; ----------------------------------------------------------------
    ; 3. Load FAT32 ramdisk (512 sectors from LBA 2048) -> 0x40000-0x7FFFF
    ; 9 chunks of <=63 sectors for BIOS compatibility
    ; ----------------------------------------------------------------

    ; Chunk 1: LBA 2048, 63 sectors -> phys 0x40000
    mov word [kern_dap + 2], 63
    mov word [kern_dap + 4], 0x0000
    mov word [kern_dap + 6], 0x4000
    mov dword [kern_dap + 8], 2048
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Chunk 2: LBA 2111, 63 sectors -> phys 0x47E00
    mov word [kern_dap + 2], 63
    mov word [kern_dap + 4], 0x7E00
    mov word [kern_dap + 6], 0x4000
    mov dword [kern_dap + 8], 2111
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Chunk 3: LBA 2174, 63 sectors -> phys 0x4FC00
    mov word [kern_dap + 2], 63
    mov word [kern_dap + 4], 0xFC00
    mov word [kern_dap + 6], 0x4000
    mov dword [kern_dap + 8], 2174
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Chunk 4: LBA 2237, 63 sectors -> phys 0x57A00
    mov word [kern_dap + 2], 63
    mov word [kern_dap + 4], 0x7A00
    mov word [kern_dap + 6], 0x5000
    mov dword [kern_dap + 8], 2237
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Chunk 5: LBA 2300, 63 sectors -> phys 0x5F800
    mov word [kern_dap + 2], 63
    mov word [kern_dap + 4], 0xF800
    mov word [kern_dap + 6], 0x5000
    mov dword [kern_dap + 8], 2300
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Chunk 6: LBA 2363, 63 sectors -> phys 0x67600
    mov word [kern_dap + 2], 63
    mov word [kern_dap + 4], 0x7600
    mov word [kern_dap + 6], 0x6000
    mov dword [kern_dap + 8], 2363
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Chunk 7: LBA 2426, 63 sectors -> phys 0x6F400
    mov word [kern_dap + 2], 63
    mov word [kern_dap + 4], 0xF400
    mov word [kern_dap + 6], 0x6000
    mov dword [kern_dap + 8], 2426
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Chunk 8: LBA 2489, 63 sectors -> phys 0x77200
    mov word [kern_dap + 2], 63
    mov word [kern_dap + 4], 0x7200
    mov word [kern_dap + 6], 0x7000
    mov dword [kern_dap + 8], 2489
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Chunk 9: LBA 2552, 8 sectors -> phys 0x7F000
    mov word [kern_dap + 2], 8
    mov word [kern_dap + 4], 0xF000
    mov word [kern_dap + 6], 0x7000
    mov dword [kern_dap + 8], 2552
    mov dword [kern_dap + 12], 0
    mov si, kern_dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; ----------------------------------------------------------------
    ; 4. Enable A20
    ; ----------------------------------------------------------------
    in al, 0x92
    or al, 0x02
    and al, 0xFE
    out 0x92, al

    ; ----------------------------------------------------------------
    ; 4. Load GDT, enter protected mode
    ; ----------------------------------------------------------------
    cli
    lgdt [gdt32_desc]

    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp 0x08:pm_entry

.disk_error:
    mov si, msg_disk_err
    call print16
    cli
    hlt
    jmp $

print16:
    lodsb
    test al, al
    jz .p16done
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp print16
.p16done:
    ret

msg_disk_err: db "S2: disk err", 0

; ----------------------------------------------------------------
; 32-bit protected mode
; ----------------------------------------------------------------
[BITS 32]
pm_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x7C00

    ; Copy kernel from bounce buffer (0x20000) to staging area 0x200000
    mov esi, 0x20000
    mov edi, 0x200000
    mov ecx, (128 * 1024) / 4
    cld
    rep movsd

    ; Copy FAT32 ramdisk from bounce buffer (0x40000) to 0x500000
    mov esi, 0x40000
    mov edi, 0x500000
    mov ecx, (512 * 512) / 4
    cld
    rep movsd

    ; ----------------------------------------------------------------
    ; Fill BootInfo struct at physical 0x500
    ; ----------------------------------------------------------------
    mov dword [0x500], 0xB007B007      ; magic
    movzx eax, word [0x8FF0]
    mov dword [0x504], eax              ; e820_count
    mov dword [0x508], 0x9000          ; e820_addr (32-bit)
    mov al, [boot_drive]
    mov byte [0x50C], al                ; boot_drive
    mov dword [0x510], 0x500000        ; ramdisk_addr (physical)
    mov dword [0x514], 512             ; ramdisk_sectors

    ; ----------------------------------------------------------------
    ; Build page directory at 0x1000 using 4MB PSE pages
    ; Only needs one 4KB page for the directory — no page tables needed.
    ;
    ; Identity map: PD[0..3]     -> phys 0-16MB  (4MB pages)
    ; Higher-half:  PD[768..771] -> phys 0-16MB  (4MB pages)
    ; ----------------------------------------------------------------

    ; Zero out page directory
    mov edi, 0x1000
    xor eax, eax
    mov ecx, 1024
    rep stosd

    ; Identity map first 16MB: PD[0..3] with 4MB PSE pages
    ; Flags: Present(1) + Writable(2) + PageSize4MB(0x80) = 0x83
    mov dword [0x1000 + 0*4], 0x00000083   ; 0-4MB
    mov dword [0x1000 + 1*4], 0x00400083   ; 4-8MB
    mov dword [0x1000 + 2*4], 0x00800083   ; 8-12MB
    mov dword [0x1000 + 3*4], 0x00C00083   ; 12-16MB

    ; Higher-half: PD[768..771] -> same physical 0-16MB
    mov dword [0x1000 + 768*4], 0x00000083
    mov dword [0x1000 + 769*4], 0x00400083
    mov dword [0x1000 + 770*4], 0x00800083
    mov dword [0x1000 + 771*4], 0x00C00083

    ; ----------------------------------------------------------------
    ; Enable PSE, load CR3, enable paging
    ; ----------------------------------------------------------------
    mov eax, cr4
    or eax, 0x10                ; CR4.PSE (bit 4) for 4MB pages
    mov cr4, eax

    mov eax, 0x1000
    mov cr3, eax

    mov eax, cr0
    or eax, 0x80000000
    mov cr0, eax

    ; Now paging is active. Jump to higher-half code.
    lea eax, [higher_half]
    jmp eax

higher_half:
    ; Update ESP to higher-half
    add esp, 0xC0000000

    ; ----------------------------------------------------------------
    ; Parse kernel ELF32 at physical 0x200000 (mapped at 0xC0200000)
    ; ----------------------------------------------------------------
    mov eax, [0xC0200000]
    cmp eax, 0x464C457F         ; "\x7FELF"
    jne .bad_elf

    ; Verify it's 32-bit ELF (e_ident[4] == 1)
    cmp byte [0xC0200004], 1
    jne .bad_elf

    ; Get entry point (offset 24, 4 bytes for ELF32)
    mov ebp, [0xC0200000 + 24]  ; e_entry (virtual address)

    ; Get program header offset and count
    mov ebx, [0xC0200000 + 28]  ; e_phoff
    movzx ecx, word [0xC0200000 + 44] ; e_phnum
    movzx edx, word [0xC0200000 + 42] ; e_phentsize

    ; Load PT_LOAD segments
    lea esi, [0xC0200000 + ebx] ; phdrs base (virtual)
.load_segments:
    test ecx, ecx
    jz .segments_done

    ; Check p_type == PT_LOAD (1)
    cmp dword [esi], 1
    jne .next_phdr

    push ecx
    push esi
    push edx

    ; Elf32_Phdr layout:
    ;   +0  p_type (4)
    ;   +4  p_offset (4)
    ;   +8  p_vaddr (4)
    ;   +12 p_paddr (4)
    ;   +16 p_filesz (4)
    ;   +20 p_memsz (4)
    mov edi, [esi + 12]         ; p_paddr (physical destination)
    add edi, 0xC0000000         ; convert to virtual for memcpy
    mov eax, [esi + 4]          ; p_offset
    lea ebx, [0xC0200000 + eax] ; source = elf_base + p_offset (virtual)
    mov ecx, [esi + 16]         ; p_filesz

    ; Copy file data
    push edi
    mov esi, ebx
    cld
    rep movsb

    ; Zero remaining (memsz - filesz)
    pop edi
    pop edx
    pop esi
    pop ecx
    push ecx
    push esi
    push edx

    mov eax, [esi + 16]        ; p_filesz
    mov ebx, [esi + 20]        ; p_memsz
    add edi, eax               ; dst + filesz
    sub ebx, eax               ; memsz - filesz
    mov ecx, ebx
    xor al, al
    rep stosb

    pop edx
    pop esi
    pop ecx

.next_phdr:
    add esi, edx
    dec ecx
    jmp .load_segments

.segments_done:
    ; Pass BootInfo pointer (physical 0x500, mapped at higher-half)
    ; cdecl: push arg, then return address (dummy since we never return)
    push dword 0xC0000500      ; arg1: BootInfo *info
    push dword 0               ; fake return address
    jmp ebp

.bad_elf:
    mov dword [0xC00B8000], 0x4F4C4F45  ; "EL" white-on-red
    mov dword [0xC00B8004], 0x4F3F4F46  ; "F?" white-on-red
    cli
    hlt
    jmp $

; ----------------------------------------------------------------
; Data
; ----------------------------------------------------------------
boot_drive: db 0

align 4
kern_dap:
    db 0x10, 0
    dw 0, 0, 0
    dd 0, 0

align 16
gdt32:
    dq 0x0000000000000000       ; 0x00: null
    dq 0x00CF9A000000FFFF       ; 0x08: 32-bit code (4GB, ring 0)
    dq 0x00CF92000000FFFF       ; 0x10: 32-bit data (4GB, ring 0)
gdt32_end:

gdt32_desc:
    dw gdt32_end - gdt32 - 1
    dd gdt32
