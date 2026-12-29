SECTIONS { .text 0x80100000 : { *(.text.0) *(.text*) } .rodata : { *(.rodata*) } .data : { *(.data*) *(.bss*) } /DISCARD/ : { *(*) } }
