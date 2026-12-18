ENTRY(_start)
SECTIONS {
    . = 0x100000;
    .text : { *(.text.entry) *(.text .text.*) }
    . = ALIGN(16);
    .rodata : { *(.rodata .rodata.*) }
    . = ALIGN(16);
    .data : { *(.data .data.*) }
    . = ALIGN(16);
    .bss : { __bss_start = .; *(.bss .bss.* COMMON) . = ALIGN(4); __bss_end = .; }
    _kend = .;
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
