OUTPUT_FORMAT(elf64-x86-64)
ENTRY(stage2_start)

SECTIONS {
    . = 0x8000;

    .text : { *(.text*) }
    .data : { *(.data*) }
    .bss  : { *(.bss*) }

    /DISCARD/ : {
        *(.eh_frame)
        *(.comment)
        *(.note*)
    }
}
