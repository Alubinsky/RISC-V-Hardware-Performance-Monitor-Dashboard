/**
 * Linker script for RISC-V bare-metal application
 * Adjust memory regions based on your target platform
 */

OUTPUT_ARCH("riscv")
ENTRY(_start)

MEMORY
{
    /* Adjust these memory regions for your specific platform */
    /* Example for VisionFive 2 / SiFive U74 */
    RAM (rwx) : ORIGIN = 0x80000000, LENGTH = 256M
}

SECTIONS
{
    . = ORIGIN(RAM);

    .text : {
        KEEP(*(.text.init))
        *(.text*)
        *(.rodata*)
        . = ALIGN(8);
    } > RAM

    .data : {
        *(.data*)
        *(.sdata*)
        . = ALIGN(8);
    } > RAM

    .bss : {
        __bss_start = .;
        *(.bss*)
        *(.sbss*)
        *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } > RAM

    /* Stack (grows downward) */
    . = ALIGN(16);
    __stack_bottom = .;
    . = . + 0x10000; /* 64KB stack */
    __stack_top = .;

    /* Heap */
    __heap_start = .;
    . = ORIGIN(RAM) + LENGTH(RAM);
    __heap_end = .;

    /* Discard debug info in minimal builds */
    /DISCARD/ : {
        *(.comment)
    }
}
