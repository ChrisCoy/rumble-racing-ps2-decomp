OUTPUT_FORMAT("elf32-littlemips")
ENTRY(mod_frontend_screen100_hook)

SECTIONS
{
    . = 0x01F40000;
    .text : {
        *(.text*)
    }
    .rodata : ALIGN(16) {
        *(.rodata*)
    }
    .data : ALIGN(16) {
        *(.data*)
    }
    .bss : ALIGN(16) {
        *(.bss*)
        *(COMMON)
    }
}
