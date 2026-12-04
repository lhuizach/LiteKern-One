; LiteKern Stage 1 Bootloader (MBR)
; Loaded by BIOS at 0x7C00, runs in 16-bit real mode.
; Job: load Stage 2 from LBA 1 (sectors 1-63) into 0x8000, jump to it.

[BITS 16]
[ORG 0x7C00]

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    mov [boot_drive], dl

    ; Verify INT 13h LBA extensions are available
    mov ah, 0x41
    mov bx, 0x55AA
    int 0x13
    jc .no_lba
    cmp bx, 0xAA55
    jne .no_lba

    ; Load stage2 via LBA extended read
    mov si, dap
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc .disk_error

    ; Pass boot drive in DL and jump to stage2
    mov dl, [boot_drive]
    jmp 0x0000:0x8000

.no_lba:
    mov si, msg_no_lba
    call print
    jmp .halt

.disk_error:
    mov si, msg_disk_err
    call print

.halt:
    cli
    hlt
    jmp .halt

; Print null-terminated string at SI
print:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp print
.done:
    ret

boot_drive: db 0

; Disk Address Packet for INT 13h AH=42h
align 4
dap:
    db 0x10             ; DAP size
    db 0                ; reserved
    dw 63               ; sector count (stage2 occupies sectors 1-63)
    dw 0x8000           ; destination offset
    dw 0x0000           ; destination segment
    dd 1                ; LBA low (start at sector 1)
    dd 0                ; LBA high

msg_no_lba:  db "No LBA", 0
msg_disk_err: db "Disk err", 0

; Pad to 510 bytes, add boot signature
times 510 - ($ - $$) db 0
dw 0xAA55
