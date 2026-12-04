# Boot code: runs first at 0x80000000 on QEMU virt. Sets the stack, clears .bss, calls kmain.
    .section .text.init
    .globl _start
_start:
    la   sp, _stack_top
    la   t0, _bss_start
    la   t1, _bss_end
1:  bgeu t0, t1, 2f
    sw   zero, 0(t0)
    addi t0, t0, 4
    j    1b
2:  call kmain
3:  j    3b
