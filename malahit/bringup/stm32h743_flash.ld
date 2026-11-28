/*
 * The same image, linked to run from flash - at 0x08020000 since step 75,
 * behind the bootloader in sector 0 (src/carga_mapa.h).
 *
 * REWRITTEN 20/11/2026, before the first flash write, from
 * stm32h743_ram.ld - the script every test on the radio has actually
 * run - and on purpose it differs from it in ONE way: code, constants
 * and the vector table live in flash, and .data's initial values are
 * copied out of flash by the startup code. Everything that runs in RAM
 * is in the same REGION as in the RAM image - AXI SRAM, never DTCM - so
 * the image that was tested and the image that is flashed differ as
 * little as a flash image can. Not at the same addresses: with the code
 * gone to flash, .data and .bss start at 0x24000000. The crash record
 * at 0x2407FF00 and the stack below it do not move.
 *
 * The previous version of this file dated from the first blink and put
 * .data, .bss and the stack in DTCM: 128 kB, against a .bss of 315 kB
 * today, and a region NO DMA controller can reach - while the SAI's DMA
 * rings are in .bss. It would have failed to link, or, worse, linked
 * with buffers the DMA cannot see. It also said the way back was jumper
 * JP1, which is not fitted on this unit (BOARD.md section 4).
 *
 * THE WAY BACK, which this file cannot provide and must not be written
 * without: src/boot.c, the encoder buttons at power-on into ROM DFU, the
 * very first code of every reset. And the factory image, backed up
 * outside the repository (WORKING.md, "No way back").
 *
 * WHERE IT GOES. Bank 1 from sector 0; the image is ~150 kB, two of
 * bank 1's 128 kB sectors. BANK 2 HOLDS THIS UNIT'S OWN DATA - about
 * 790 kB the factory firmware keeps there, not in its code image - and
 * nothing here may ever reach it. The FLASH region is therefore declared
 * as bank 1 only: an image that grew past 1 MB fails to link instead of
 * landing on top of it.
 */

ENTRY(Reset_Handler)

MEMORY
{
    /* Since step 75 sector 0 is the bootloader's (src/carga_mapa.h):
     * the application is sectors 1-7, still bank 1 only. */
    FLASH   (rx)  : ORIGIN = 0x08020000, LENGTH = 896K      /* bank 1, sectors 1-7 */
    AXISRAM (rwx) : ORIGIN = 0x24000000, LENGTH = 512K
    DTCM    (rw)  : ORIGIN = 0x20000000, LENGTH = 128K
    D2SRAM  (rw)  : ORIGIN = 0x30000000, LENGTH = 288K    /* SRAM1-3 */
}

/*
 * Exactly as in the RAM image: the top 256 bytes of AXI SRAM are the
 * crash record src/fault.h pins at 0x2407FF00, and the stack starts
 * below it.
 */
_estack = ORIGIN(AXISRAM) + LENGTH(AXISRAM) - 256;

_Min_Heap_Size  = 0;
_Min_Stack_Size = 0x2000;   /* 8 kB */

SECTIONS
{
    /* First in flash, where the boot address points; 512-aligned for
     * VTOR, which Reset_Handler sets to this table. */
    .isr_vector :
    {
        . = ALIGN(512);
        KEEP(*(.isr_vector))
        /* The bootloader's header (step 75): upstream's 16 bytes
         * (User/cabecera_app.c) at 0x400 - past the H743's 0x298-byte
         * table - filled by tools/cabecera_port.py after the link. */
        ASSERT(. <= 0x400, "the vector table runs into the image header");
        . = 0x400;
        KEEP(*(.cabecera))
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

    /* Initial values in flash, copied to AXI SRAM by Reset_Handler. */
    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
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

    /*
     * .tcmram IN THE DTCM, exactly as in the RAM image - the reasoning is
     * in stm32h743_ram.ld. It used to go inside .bss here, because an
     * orphan would have booted full of whatever the RAM held: the startup
     * only copied .data. It now zeroes _stcmram.._etcmram as well, so the
     * section can live where upstream meant it to, in CPU-only RAM.
     */
    .tcmram (NOLOAD) :
    {
        . = ALIGN(4);
        _stcmram = .;
        *(.tcmram)
        *(.tcmram*)
        . = ALIGN(4);
        _etcmram = .;
    } >DTCM

    /*
     * THE SAI RINGS IN D2 SRAM - 21/11/2026. 128 kB that DMA1 has to
     * reach and nothing else needs to be fast, which is exactly what
     * SRAM1-3 are for: in the DMA's own domain, and outside the 512 kB
     * of AXI SRAM that the RAM image (code included) has to fit in.
     * NOLOAD and not zeroed by the startup: sai1_dma_start() zeroes the
     * rings itself, after switching the SRAMs' clocks on (they reset
     * off). Same address in the RAM and the flash image, so a stream an
     * old image left running writes into rings, not into the new image.
     */
    .d2sram (NOLOAD) :
    {
        . = ALIGN(32);
        _sd2sram = .;       /* step 72: the Information screen's "TCM and D2" */
        *(.d2sram)
        *(.d2sram*)
        . = ALIGN(4);
        _ed2sram = .;
    } >D2SRAM

    ._user_heap_stack (NOLOAD) :
    {
        . = ALIGN(8);
        PROVIDE(end = .);
        PROVIDE(_end = .);
        . = . + _Min_Heap_Size;
        . = . + _Min_Stack_Size;
        . = ALIGN(8);
    } >AXISRAM

    /DISCARD/ : { libc.a(*) libm.a(*) libgcc.a(*) }

    .ARM.attributes 0 : { *(.ARM.attributes) }
}
