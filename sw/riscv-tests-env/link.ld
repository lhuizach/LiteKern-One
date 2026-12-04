/* Flat 64 KB memory starting at address 0. Code first, then data. 0xFFF0 is the "tohost" result address. */
OUTPUT_ARCH(riscv)
ENTRY(_start)
SECTIONS
{
  . = 0x0;
  .text : { *(.text.init) *(.text .text.*) }
  . = ALIGN(16);
  .data : { *(.data .data.*) *(.rodata .rodata.*) *(.sdata .sdata.*) }
  .bss  : { *(.bss .bss.*) *(.sbss .sbss.*) }
  _end = .;
}
