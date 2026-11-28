#include <string.h>
#include "actualiza.h"
#include "spi_flash.h"      /* ../../User */

/*
 * UPDATE.BIN, checked on the disk - see actualiza.h. Upstream's rules,
 * upstream's CRC (cargador_crc32()), upstream's FAT12 walk (the root's 32
 * sectors, 0x00 ends it, 0xE5 and long-name and label entries skipped; a
 * cluster is spc sectors; the chain bounded by the volume's clusters) -
 * written out again here because upstream's lives in static functions
 * behind a cache of the volume's geometry read once per boot, and the
 * application's disk changes under it whenever the PC writes.
 */

const char k_upd_nombre[8] = { 'U','P','D','A','T','E',' ',' ' };
const char k_upd_ext[3]    = { 'B','I','N' };

#define SECTOR   512U

static uint32_t le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8)
         | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t fat_siguiente(uint32_t fat1, uint32_t c)
{
    uint8_t  par[2];
    uint16_t v;

    spi_flash_read(fat1 * SECTOR + c + (c >> 1), par, 2U);
    v = (uint16_t)((uint16_t)par[0] | ((uint16_t)par[1] << 8));
    return (c & 1U) ? (uint16_t)(v >> 4) : (uint16_t)(v & 0x0FFFU);
}

void actualiza_examina(actualiza_t *a)
{
    static uint8_t buf[SECTOR];
    static const uint8_t k_ceros[4] = { 0U, 0U, 0U, 0U };
    uint32_t fat1, raiz, datos, nclus, s, i;
    uint32_t c, pos = 0U, limite, crc = 0xFFFFFFFFU, vueltas = 0U;
    uint8_t  spc, cab = 0U;

    memset(a, 0, sizeof *a);
    a->r = CARGA_NO_HAY_VOLUMEN;
    if (!spi_flash_geometria_lectura(&fat1, &raiz, &datos, &nclus)) { return; }
    spc = spi_flash_spc();
    if (spc == 0U) { return; }

    /* the root directory */
    for (s = 0U; s < datos - raiz && a->tam == 0U; s++) {
        spi_flash_read((raiz + s) * SECTOR, buf, SECTOR);
        for (i = 0U; i < SECTOR; i += 32U) {
            const uint8_t *e = &buf[i];

            if (e[0] == 0x00U) { s = datos - raiz; break; }     /* the end */
            if (e[0] == 0xE5U || (e[11] & 0x0FU) == 0x0FU || (e[11] & 0x08U)) { continue; }
            if (memcmp(e, k_upd_nombre, 8) != 0 || memcmp(e + 8, k_upd_ext, 3) != 0) { continue; }
            a->primer = (uint32_t)e[26] | ((uint32_t)e[27] << 8);
            a->tam    = le32(e + 28);
            break;
        }
    }
    a->r = CARGA_ARRANCA;
    if (a->tam == 0U) { return; }               /* none: nothing to say */
    if (a->tam > CARGA_BORRA_HASTA - CARGA_APP_BASE) { a->r = CARGA_FICHERO_GRANDE; return; }

    /* The whole file once: the CRC up to the header's length, with the
     * header's CRC field as zeros - upstream's cargador_imagen_vale() on
     * the disk's bytes instead of the flash's. The header is at 0x400, so
     * it has been read before the length it gives is needed. */
    limite = a->tam;
    c = a->primer;
    while (pos < limite) {
        uint32_t base, h;

        if (c < 2U || c >= nclus + 2U || ++vueltas > nclus) { a->r = CARGA_FICHERO_ROTO; return; }
        base = (datos + (c - 2U) * spc) * SECTOR;
        for (h = 0U; h < (uint32_t)spc * SECTOR && pos < limite; h += SECTOR) {
            uint32_t n = limite - pos;

            if (n > SECTOR) { n = SECTOR; }
            spi_flash_read(base + h, buf, SECTOR);
            if (pos == 0U && !CARGA_PILA_VALE(le32(buf))) { a->r = CARGA_SIN_APP; return; }
            if (pos <= CARGA_CAB_OFF && CARGA_CAB_OFF + CARGA_CAB_BYTES <= pos + SECTOR) {
                const uint8_t *v = buf + (CARGA_CAB_OFF - pos);
                uint32_t k = CARGA_CAB_OFF - pos;       /* where the CRC field starts */

                if (le32(v) != CARGA_CAB_MAGIA) { a->r = CARGA_SIN_CABECERA; return; }
                a->longitud = le32(v + 4);
                a->crc      = le32(v + 8);
                a->version  = le32(v + 12);
                if (a->longitud < CARGA_CAB_OFF + CARGA_CAB_BYTES || a->longitud > a->tam
                    || (a->longitud & 3U) != 0U) {
                    a->r = CARGA_CAB_RARA;
                    return;
                }
                limite = a->longitud;
                if (n > limite - pos) { n = limite - pos; }
                crc = cargador_crc32(crc, buf, k + 8U);
                crc = cargador_crc32(crc, k_ceros, 4U);
                crc = cargador_crc32(crc, buf + k + 12U, n - k - 12U);
                cab = 1U;
            } else {
                if (n > limite - pos) { n = limite - pos; }
                crc = cargador_crc32(crc, buf, n);
            }
            pos += n;
        }
        if (pos < limite) { c = fat_siguiente(fat1, c); }
    }
    if (!cab)            { a->r = CARGA_SIN_CABECERA; return; }
    if (crc != a->crc)   { a->r = CARGA_CRC_MALO; return; }
}

uint8_t actualiza_instalada(uint32_t *longitud, uint32_t *crc, uint32_t *version)
{
    const volatile uint32_t *v = (const volatile uint32_t *)(CARGA_APP_BASE + CARGA_CAB_OFF);

    if (v[0] != CARGA_CAB_MAGIA) { return 0U; }
    if (longitud) { *longitud = v[1]; }
    if (crc)      { *crc      = v[2]; }
    if (version)  { *version  = v[3]; }
    return 1U;
}
