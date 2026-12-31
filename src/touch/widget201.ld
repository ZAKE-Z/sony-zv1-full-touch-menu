/* Continue libObj's zero-initialised data, then start a separate RX segment. */
SECTIONS {
    . = 0x1498700;
    .bss (NOLOAD) : { *(.bss*) *(COMMON) }
    ASSERT(. <= 0x1499000, "widget state too large")
    . = 0x14a0000;
    .text : {
        widget_start = .;
        KEEP(*(.text.widget_press .text.widget_move .text.widget_release .text.mt_input))
        *(.text*) *(.rodata*)
        . = ALIGN(4);
    }
    .data : { *(.data*) *(.got*) }
    ASSERT(SIZEOF(.data) == 0, "unexpected widget data")
    /DISCARD/ : { *(.ARM.exidx*) *(.ARM.extab*) *(.comment*) *(.note*) }
}
