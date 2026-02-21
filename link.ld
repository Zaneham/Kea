/* ---- Kea RTOS Linker Script ---- */
/*  QEMU virt machine loads at 0x80000000.                    */
/*  8MB RAM, stack grows down from the top.                   */
/*  If you need more than 8MB for an RTOS, reconsider.        */

OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
    RAM (rwx) : ORIGIN = 0x80000000, LENGTH = 8M
}

SECTIONS
{
    .text : {
        *(.text.entry)
        *(.text .text.*)
    } > RAM

    .rodata : {
        *(.rodata .rodata.*)
    } > RAM

    .data : {
        *(.data .data.*)
    } > RAM

    .bss (NOLOAD) : {
        __bss_start = .;
        *(.bss .bss.*)
        *(COMMON)
        __bss_end = .;
    } > RAM

    . = ALIGN(16);
    __stack_bottom = .;
    . = ORIGIN(RAM) + LENGTH(RAM);
    __stack_top = .;
}
