OUTPUT_FORMAT(elf32-i386)
ENTRY(kmain)

KERNEL_VBASE = 0xC0000000;

SECTIONS {
    . = KERNEL_VBASE + 0x100000;

    .text ALIGN(4K) : AT(ADDR(.text) - KERNEL_VBASE) {
        *(.text*)
    }

    .rodata ALIGN(4K) : AT(ADDR(.rodata) - KERNEL_VBASE) {
        *(.rodata*)
    }

    .data ALIGN(4K) : AT(ADDR(.data) - KERNEL_VBASE) {
        *(.data*)
    }

    .bss ALIGN(4K) : AT(ADDR(.bss) - KERNEL_VBASE) {
        *(COMMON)
        *(.bss*)
    }

    /DISCARD/ : {
        *(.eh_frame)
        *(.comment)
        *(.note*)
    }
}
