#ifndef MALAHIT_ACTUALIZA_H
#define MALAHIT_ACTUALIZA_H

#include <stdint.h>
#include "carga_mapa.h"
#include "cargador.h"       /* ../../User - carga_r_t, the header's layout */

/*
 * UPDATE.BIN, LOOKED AT BEFORE ANYTHING IS ERASED - step 75, 28/11/2026.
 *
 * Upstream's bootloader copies UPDATE.BIN over the application and only
 * then checks what it wrote (User/cargador.c, cargador_arranca()). There
 * that is safe enough: its USB disk lives in the BOOTLOADER, so a bad
 * file costs a copy of a good one. Here the USB disk is the
 * application's - a file that wiped a working application would leave no
 * way to put the next one on the disk but DFU or SWD. So the FILE is
 * checked first, with upstream's own rules (cargador_imagen_vale():
 * the initial stack, the magic, a sane length, the CRC-32/MPEG-2 with its
 * own field as zero) applied to the bytes on the disk, and nothing is
 * erased for a file that would not boot.
 *
 * The same code in both: the bootloader (cargador/) before it copies,
 * and the application, to say on the settings screen what is waiting on
 * the disk before anybody asks for it.
 *
 * Reads the whole file off the SPI NOR: about 0.4 s for 600 kB in the
 * application, a second or so in the bootloader (HSI, 16 MHz SPI).
 */
typedef struct {
    uint32_t  tam;          /* bytes of UPDATE.BIN; 0 = not on the disk */
    uint32_t  longitud;     /* the header's: the image's bytes */
    uint32_t  crc;          /* the header's CRC-32/MPEG-2 */
    uint32_t  version;      /* the header's: the port's step */
    uint32_t  primer;       /* first cluster */
    carga_r_t r;            /* CARGA_ARRANCA: it would boot; else why not */
} actualiza_t;

void actualiza_examina(actualiza_t *a);

/* The installed application's header, read from flash: 1 if its magic is
 * there (the CRC is not recomputed - the bootloader does that). */
uint8_t actualiza_instalada(uint32_t *longitud, uint32_t *crc, uint32_t *version);

/* The name as upstream's cargador.c has it. */
extern const char k_upd_nombre[8];
extern const char k_upd_ext[3];

#endif /* MALAHIT_ACTUALIZA_H */
