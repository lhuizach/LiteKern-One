[BITS 32]

extern isr_handler

%macro ISR_NOERR 1
isr_stub_%1:
    push dword 0              ; dummy error code
    push dword %1             ; vector number
    jmp isr_common
%endmacro

%macro ISR_ERR 1
isr_stub_%1:
    push dword %1             ; vector number (error code already on stack)
    jmp isr_common
%endmacro

; Exceptions 0-31
ISR_NOERR 0
ISR_NOERR 1
ISR_NOERR 2
ISR_NOERR 3
ISR_NOERR 4
ISR_NOERR 5
ISR_NOERR 6
ISR_NOERR 7
ISR_ERR   8
ISR_NOERR 9
ISR_ERR   10
ISR_ERR   11
ISR_ERR   12
ISR_ERR   13
ISR_ERR   14
ISR_NOERR 15
ISR_NOERR 16
ISR_ERR   17
ISR_NOERR 18
ISR_NOERR 19
ISR_NOERR 20
ISR_ERR   21
ISR_NOERR 22
ISR_NOERR 23
ISR_NOERR 24
ISR_NOERR 25
ISR_NOERR 26
ISR_NOERR 27
ISR_NOERR 28
ISR_ERR   29
ISR_ERR   30
ISR_NOERR 31

; IRQs 0-15 mapped to vectors 32-47
%assign i 32
%rep 16
ISR_NOERR i
%assign i i+1
%endrep

; Remaining vectors 48-255
%assign i 48
%rep 208
ISR_NOERR i
%assign i i+1
%endrep

; Common handler: save all registers, call C handler, restore, iret
; Stack after pushad (from ESP):
;   [+0..+28]  EDI,ESI,EBP,_,EBX,EDX,ECX,EAX  (pushad)
;   [+32]      vector
;   [+36]      error_code
;   [+40]      EIP   <- interrupt frame starts here
;   [+44]      CS
;   [+48]      EFLAGS
isr_common:
    pushad

    lea eax, [esp + 40]       ; pointer to interrupt frame
    push eax                   ; arg3: InterruptFrame *frame
    push dword [esp + 40]      ; arg2: error_code (at esp+36 before this push, now esp+40)
    push dword [esp + 40]      ; arg1: vector (at esp+32 before two pushes, now esp+40)

    cld
    call isr_handler
    add esp, 12

    popad
    add esp, 8                 ; remove vector + error code
    iret

; ISR stub table — 256 pointers
section .data
global isr_stub_table
isr_stub_table:
%assign i 0
%rep 256
    dd isr_stub_%+i
%assign i i+1
%endrep
