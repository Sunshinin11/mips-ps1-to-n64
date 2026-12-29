SECTIONS { .text 0x80010000 : { *(.text*) *(.rodata*) *(.data*) *(.sdata*) *(.bss*) *(.sbss*) *(COMMON) . = ALIGN(16); BYTE(0) . = ALIGN(16); } /DISCARD/ : { *(*) } }
