/*
 * THE BOOTLOADER'S LINK - step 75, 28/11/2026. Sector 0 of bank 1, and
 * not a byte more: the application starts at the next sector
 * (src/carga_mapa.h), and an image that grew past 128 kB fails to link
 * instead of landing on it.
 *
 * RAM: AXI SRAM, as the application's - .data (with .ramfunc, the flash
 * erase and program that must not run from bank 1), .bss, and the stack
 * under the application's crash record at 0x2407FF00, which this does not
 * touch. Nothing here survives the jump: the application's startup copies
 * and zeroes its own.
 */

ENTRY(Reset_Handler)

MEMORY
{
    FLASH   (rx)  : ORIGIN = 0x08000000, LENGTH = 128K      /* sector 0 */
    AXISRAM (rwx) : ORIGIN = 0x24000000, LENGTH = 512K
    DTCM    (rw)  : ORIGIN = 0x20000000, LENGTH = 128K
}

_estack = ORIGIN(AXISRAM) + LENGTH(AXISRAM) - 256;

SECTIONS
{
    .isr_vector :
    {
        . = ALIGN(512);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } >FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        *(.glue_7)
        *(.glue_7t)
        *(.eh_frame)
        KEEP(*(.init))
        KEEP(*(.fini))
        . = ALIGN(4);
        _etext = .;
    } >FLASH

    .rodata :
    {
        . = ALIGN(4);
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } >FLASH

    .ARM.extab : { *(.ARM.extab* .gnu.linkonce.armextab.*) } >FLASH
    .ARM :
    {
        __exidx_start = .;
        *(.ARM.exidx*)
        __exidx_end = .;
    } >FLASH

    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.ramfunc)
        *(.ramfunc*)
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } >AXISRAM AT> FLASH

    .bss (NOLOAD) :
    {
        . = ALIGN(4);
        _sbss = .;
        __bss_start__ = _sbss;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
        __bss_end__ = _ebss;
    } >AXISRAM

    /* The startup zeroes this range; nothing here uses the DTCM. */
    .tcmram (NOLOAD) :
    {
        . = ALIGN(4);
        _stcmram = .;
        *(.tcmram)
        *(.tcmram*)
        . = ALIGN(4);
        _etcmram = .;
    } >DTCM

    /DISCARD/ : { libc.a(*) libm.a(*) libgcc.a(*) }

    .ARM.attributes 0 : { *(.ARM.attributes) }
}
