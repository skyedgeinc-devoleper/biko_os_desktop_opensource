ENTRY(bkap_main)
SECTIONS {
    . = 0;
    .text : { *(.text .text.*) }
    . = ALIGN(16);
    .rodata : { *(.rodata .rodata.*) }
    . = ALIGN(16);
    .data : { *(.data .data.*) . = ALIGN(4); }
    __bss_start = .;
    .bss : { *(.bss .bss.* COMMON) . = ALIGN(4); }
    __bss_end = .;
    /DISCARD/ : { *(.comment) *(.note*) *(.eh_frame*) }
}
