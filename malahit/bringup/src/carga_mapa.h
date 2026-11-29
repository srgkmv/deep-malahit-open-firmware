#ifndef MALAHIT_CARGA_MAPA_H
#define MALAHIT_CARGA_MAPA_H

/*
 * THE FLASH MAP WITH A BOOTLOADER - step 75, 28/11/2026.
 *
 * Upstream's own arrangement (User/cargador.h, "EL MAPA DE LA RAMA
 * reload"): a bootloader at the bottom of the flash, everything else the
 * application's, and an UPDATE.BIN on the disk that the bootloader copies
 * over it. Here on the STM32H743's sectors, which are 128 kB each:
 *
 *   0x08000000  the bootloader          sector 0         128 kB
 *   0x08020000  the application         sectors 1 to 7   896 kB
 *   0x08100000  bank 2                  not ours to plan here
 *
 * The application's header - upstream's 16 bytes, magic "DSDR", length,
 * CRC-32/MPEG-2 with its own field counted as zero, version - goes at
 * 0x400 of the image and not at upstream's 0x200: the H743's vector table
 * is 166 words, 0x298 bytes, and 0x200 would be inside it.
 *
 * Read by the bootloader (cargador/), by upstream's User/cargador.c
 * through its #ifndef macros, and by the application (src/actualiza.c,
 * src/info.c). tools/cabecera_port.py writes the header with the same
 * offset; stm32h743_flash.ld puts the image where these say.
 */

#define CARGA_LOADER_BASE   0x08000000UL
#define CARGA_APP_BASE      0x08020000UL
#define CARGA_BORRA_HASTA   0x08100000UL          /* end of bank 1 */
#define CARGA_CAB_OFF       0x400UL

/* The application's sectors, the way upstream's k_sectores[] lists them:
 * where each starts. Sector 0 - the bootloader - is not in it, so nothing
 * that erases from this list can erase the bootloader. */
#define CARGA_SECTORES      0x08020000UL, 0x08040000UL, 0x08060000UL, \
                            0x08080000UL, 0x080A0000UL, 0x080C0000UL, \
                            0x080E0000UL

/* The application's initial stack is in AXI SRAM (stm32h743_flash.ld:
 * just under the crash record at 0x2407FF00). Upstream asks for the
 * GD32's TCM. */
#define CARGA_PILA_VALE(sp) ((sp) > 0x24000000UL && (sp) <= 0x24080000UL)

/*
 * THE RTC BACKUP REGISTERS BETWEEN THE TWO (registers only: the
 * bootloader and the application do not share RAM). BKP4 is boot.c's
 * one-shot "stay on" mark, and now says who wrote it:
 *
 *   BOOT_DFU_MARCA  "DFU1"  back from ROM DFU (step 72)
 *   CARGA_MARCA_ON  "ENC1"  the bootloader: somebody switched the radio
 *                           on, and the time to check it is past - the
 *                           application must not go back to sleep
 *   CARGA_MARCA_UPD "UPD1"  the application: install UPDATE.BIN now
 *   CARGA_MARCA_FALLO "FLT1" the bootloader, from its fault handler: a
 *                           bus fault reading a flash word a power cut
 *                           left half-programmed (a double ECC error)
 *   CARGA_MARCA_DISCO "DSK1" anyone: start in the bootloader's USB disk,
 *                           as one knob held at power-on does (step 84;
 *                           the bench sets it over SWD)
 *
 * BKP5 is the bootloader's verdict for the application to show: the
 * high half CARGA_RES_MAGIA, the byte under it whether a file was found
 * and copied, the low byte upstream's carga_r_t (or CARGA_R_*). Read once
 * and cleared by the application.
 */
#define CARGA_MARCA_ON      0x31434E45UL          /* "ENC1" */
#define CARGA_MARCA_UPD     0x31445055UL          /* "UPD1" */
#define CARGA_MARCA_FALLO   0x31544C46UL          /* "FLT1": the bootloader
                       faulted - start again without reading the application */
#define CARGA_MARCA_DISCO   0x314B5344UL          /* "DSK1": the recovery disk (step 84) */
#define CARGA_RES_MAGIA     0x4C440000UL          /* "LD" in the high half */
#define CARGA_RES_COPIADO   0x0100U               /* a file was written */
#define CARGA_RES_FICHERO   0x0200U               /* a file was there */

#endif /* MALAHIT_CARGA_MAPA_H */
