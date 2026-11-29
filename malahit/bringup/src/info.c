#include <string.h>
#include <stdio.h>          /* snprintf(): src/snprintf.c - %d %u %s and a width */
#include "stm32h7xx.h"
#include "info.h"
#include "menus.h"
#include "console.h"
#include "board.h"
#include "clock.h"
#include "adc.h"
#include "boot.h"
#include "settings.h"
#include "usbdisco.h"
#include "usb_cdc.h"        /* ../../User - the serial port and the audio (step 83) */
#include "guarda.h"
#include "recoloca.h"
#include "bd.h"
#include "rtc_hw.h"         /* ../../User */
#include "rtc_hw_port.h"
#include "spi_flash.h"      /* ../../User */
#include "disco.h"          /* ../../User */
#include "formato.h"        /* ../../User */
#include "banco.h"          /* ../../User */
#include "mapa_bin.h"       /* ../../User */
#include "mapa_flash.h"     /* ../../User */
#include "emisoras.h"       /* ../../User */
#include "zona_alta.h"      /* ../../User */
#include "idioma.h"         /* ../../User */
#include "demod_am.h"       /* ../../User - SAM's range (step 73) */
#include "carga_mapa.h"     /* where the application starts (step 75) */

/*
 * THE INFORMATION SCREEN - step 72, 28/11/2026. See info.h.
 *
 * Upstream's rows are its board's (a GD32 with an EXMC panel, an IPA, a
 * Si5351, a resistive touch); where this board has the same question the
 * row is upstream's with this board's answer, where it has another the
 * row is this port's own, and where the question does not exist here the
 * row is not:
 *
 *   upstream's            here
 *   Versión + CRC         the port's step + the CRC-32 of the image in
 *                         flash (`make` prints the same of bringup.bin)
 *   Micro / Flash /       STM32H743 and its revision; the image against
 *   SRAM / TCM            bank 1; AXI; DTCM and D2
 *   Puerto serie USB      the USB disk (USB CAT is its own step to come)
 *   Temp / Batería / RTC  the same
 *   Reloj (lost ticks)    time on
 *   Modo DFU              the ROM bootloader, boot.c's jump (the knob
 *                         buttons' gesture at power-on, from a running
 *                         radio)
 *   Formatear disco       upstream's formato.c, and MEM.CSV written back
 *                         from RAM - the port's memories live on the disk
 *   the flash rows        the same questions (chip, serial, file system,
 *                         room, map, load data, erase all)
 *   the radio's measures  the console status line's: frame, DSP, ADC,
 *                         floor and SNR, I/Q, mirror, display, audio,
 *                         reset, boot, saves
 */

#define INFO_PASO       87U         /* the port's step: what is in flash */
#define INFO_TOQUES     5U          /* upstream's: taps on the version */

enum {
    /* page 1 */
    I_VERSION = 0, I_MICRO, I_FLASH, I_RAM, I_TCM, I_USB,
    I_TEMP, I_BATT, I_UPTIME, I_RTC, I_DFU, I_FORMATEAR,
    /* page 2: the disk */
    I_XCHIP, I_XSERIE, I_XFS, I_XSITIO, I_XMEM, I_XMAPA, I_XDATOS, I_XBORRA,
    /* page 3: the measures */
    I_MFRAME, I_MDSP, I_MADC, I_MSNR, I_MIQ, I_MESPEJO, I_MLCD, I_MAUDIO,
    I_MRESET, I_MBOOT, I_MSAVES, I_MSAM,
    I_N
};
static const uint8_t k_pag0[3] = { I_VERSION, I_XCHIP, I_MFRAME };
static const uint8_t k_pagn[3] = { I_XCHIP - I_VERSION, I_MFRAME - I_XCHIP, I_N - I_MFRAME };

static const texto_t k_nom[I_N] = {
    T("Versión", "Version"), T("Micro", "MCU"), T("Flash", "Flash"),
    T("RAM", "RAM"), T("TCM y D2", "TCM and D2"), T("Puerto serie USB", "USB serial port"),
    T("Temp. del chip", "Chip temp."), T("Batería", "Battery"),
    T("Encendida", "Time on"), T("RTC", "RTC"),
    T("Modo DFU", "DFU mode"), T("Formatear disco", "Format disk"),
    T("Flash externa", "External flash"), T("Nº de serie", "Serial number"),
    T("Sist. ficheros", "File system"), T("Sitio para fotos", "Room for photos"),
    T("Memorias", "Memories"), T("Mapa", "Map"), T("Cargar datos", "Load data"),
    T("Borrar el chip", "Erase whole chip"),
    T("Fotograma", "Frame"), T("DSP", "DSP"), T("ADC", "ADC"),
    T("Suelo y SNR", "Floor and SNR"), T("Cuadratura I/Q", "I/Q quadrature"),
    T("Espejo I/Q", "I/Q mirror"), T("Pantalla", "Display"),
    T("Audio", "Audio"), T("Reinicio", "Reset"),
    T("Al arrancar", "At boot"), T("Guardados", "Saves"),
    T("Margen SAM", "SAM range")
};

static uint8_t  s_pag;
static uint8_t  s_avanzado;         /* pages 2-3 open, until power-off */
static uint8_t  s_toques;
static uint8_t  s_arma;             /* the row armed for its second tap, or 0xFF */
static char     s_res[I_N][28];     /* a verdict, shown until the next tap */
static char     s_l2[UIG_CELLS][28], s_l3[UIG_CELLS][28];
static uint16_t s_cambios;          /* the cells whose text the last fill changed */
static uint32_t s_vivo_ms;
static uint32_t s_crc;              /* the image's, once */
static uint8_t  s_crc_hecho;

/* the chip erase: 1 erasing, 2 formatting */
static uint8_t  s_borra;
static uint32_t s_borra_cur, s_borra_fin;

/* what spi_flash_sitio() said, read on the page's opening (a FAT scan) */
static uint32_t s_libre_kb, s_seguido_kb;
static uint8_t  s_sitio_ok;

extern uint32_t _sidata, _sdata, _edata, _ebss, _stcmram, _etcmram, _sd2sram, _ed2sram;

/* ------------------------------------------------------------------ */
/* text                                                                 */
/* ------------------------------------------------------------------ */

static void hex32(char *b, uint32_t v)
{
    static const char h[] = "0123456789ABCDEF";
    int i;

    for (i = 7; i >= 0; i--) { b[i] = h[v & 15U]; v >>= 4; }
    b[8] = '\0';
}

/* v tenths as "12,3" (upstream's decimal comma), with the sign */
static void decimas(char *b, size_t n, int32_t v10, const char *uni)
{
    uint32_t a = (uint32_t)((v10 < 0) ? -v10 : v10);

    (void)snprintf(b, n, "%s%u,%u%s", (v10 < 0) ? "-" : "", (unsigned)(a / 10U), (unsigned)(a % 10U), uni);
}

static void kb(char *b, size_t n, uint32_t usado, uint32_t total, const char *de)
{
    (void)snprintf(b, n, "%u kB %s %u", (unsigned)((usado + 512U) / 1024U), de, (unsigned)(total / 1024U));
}

static uint32_t imagen_fin(void)
{
    return (uint32_t)&_sidata + ((uint32_t)&_edata - (uint32_t)&_sdata);
}

/* CRC-32 (zlib's) of the image in flash: `make` prints the same of
 * bringup.bin, so the screen says which build is in. */
static uint32_t imagen_crc(void)
{
    const uint8_t *p = (const uint8_t *)CARGA_APP_BASE;
    uint32_t n = imagen_fin() - CARGA_APP_BASE, c = 0xFFFFFFFFUL, i;
    int k;

    if (s_crc_hecho) { return s_crc; }
    for (i = 0U; i < n; i++) {
        c ^= p[i];
        for (k = 0; k < 8; k++) { c = (c >> 1) ^ (0xEDB88320UL & (0UL - (c & 1UL))); }
    }
    s_crc = ~c;
    s_crc_hecho = 1U;
    return s_crc;
}

static const char *rev_txt(uint32_t rev)
{
    switch (rev) {
    case 0x1001U: return "Z";
    case 0x1003U: return "Y";
    case 0x2001U: return "X";
    case 0x2003U: return "V";
    default:      return "?";
    }
}

static const char *armado(uint8_t id, const char *que)
{
    return (s_arma == id) ? que : 0;
}

/* ------------------------------------------------------------------ */
/* the rows                                                             */
/* ------------------------------------------------------------------ */

static void valor(uint8_t id, char *l2, char *l3, size_t n)
{
    radio_medidas_t m;

    l2[0] = '\0';
    l3[0] = '\0';
    if (s_res[id][0] != '\0') { (void)snprintf(l2, n, "%s", s_res[id]); }

    switch (id) {
    case I_VERSION: {
        char h[9];

        (void)snprintf(l2, n, tr("Malahit, paso %u", "Malahit, step %u"), INFO_PASO);
        if (!s_avanzado && s_toques >= 2U) {
            (void)snprintf(l3, n, "(%u)", (unsigned)(INFO_TOQUES - s_toques));
        } else {
            hex32(h, imagen_crc());
            (void)snprintf(l3, n, "CRC %s", h);
        }
        break;
    }
    case I_MICRO: {
        uint32_t idc = DBGMCU->IDCODE;

        (void)snprintf(l2, n, "STM32H743");
        (void)snprintf(l3, n, "rev %s, %u MHz", rev_txt(idc >> 16), (unsigned)(clock_sysclk_hz / 1000000U));
        break;
    }
    case I_FLASH:
        /* since step 75 behind the bootloader: sectors 1-7, 896 kB */
        kb(l2, n, imagen_fin() - CARGA_APP_BASE, CARGA_BORRA_HASTA - CARGA_APP_BASE, tr("de", "of"));
        (void)snprintf(l3, n, "%s", tr("tras el cargador", "after the loader"));
        break;
    case I_RAM:
        kb(l2, n, (uint32_t)&_ebss - 0x24000000UL + 8192U, 512U * 1024U, tr("de", "of"));
        (void)snprintf(l3, n, "AXI");
        break;
    case I_TCM:
        kb(l2, n, (uint32_t)&_etcmram - (uint32_t)&_stcmram, 128U * 1024U, tr("de", "of"));
        (void)snprintf(l3, n, "D2 %u kB / %u",
                       (unsigned)(((uint32_t)&_ed2sram - (uint32_t)&_sd2sram + 512U) / 1024U), 288U);
        break;
    case I_USB:
        /*
         * Upstream's row (its main.c, INFO_USBSER), since step 83: the
         * USB device with its serial port, its audio and - here - the
         * disk. Where it stands, so that when it does not work the row
         * says where it stopped: off, no clock (PLL3 or the USB supply),
         * unplugged by hand, waiting for the PC, or open with its
         * interrupts counted (with the cable in and that number still,
         * the fault is before the protocol). Underneath, the bad news
         * first: audio frames that went out empty, then CAT bytes lost;
         * else what it carries.
         */
        if (usbdisco_fallo()) {
            (void)snprintf(l2, n, "%s", tr("sin reloj", "no clock"));
            (void)snprintf(l3, n, "%s", tr("PLL3 o la tensión del USB", "PLL3 or the USB supply"));
        } else if (!usb_cdc_encendido()) {
            (void)snprintf(l2, n, "%s", tr("apagado", "off"));
            (void)snprintf(l3, n, "%s", tr("un toque lo enciende", "one tap turns it on"));
        } else if (usb_cdc_parado()) {
            (void)snprintf(l2, n, "%s", tr("desconectado", "unplugged"));
            (void)snprintf(l3, n, "%s", tr("otro toque lo engancha", "tap again to plug in"));
        } else if (!usb_cdc_conectado()) {
            (void)snprintf(l2, n, "%s", tr("esperando", "waiting"));
            (void)snprintf(l3, n, "%s", tr("enchufa el cable al PC", "plug the cable to the PC"));
        } else {
            (void)snprintf(l2, n, tr("abierto %u", "open %u"), (unsigned)usb_cdc_isrs());
            if (usb_cdc_huecos() != 0U) {
                (void)snprintf(l3, n, tr("%u huecos de audio", "%u audio gaps"), (unsigned)usb_cdc_huecos());
            } else if (usb_cdc_perdidos() != 0U) {
                (void)snprintf(l3, n, tr("%u perdidos", "%u lost"), (unsigned)usb_cdc_perdidos());
            } else if (usb_cdc_audio_on()) {
                (void)snprintf(l3, n, "%s", tr("audio 48k + CAT", "48k audio + CAT"));
            } else {
                (void)snprintf(l3, n, "%s", usbdisco_activo() ? tr("CAT + disco", "CAT + disk")
                                                              : tr("CAT Kenwood TS-2000", "Kenwood TS-2000 CAT"));
            }
        }
        break;
    case I_TEMP:
        decimas(l2, n, adc_temp_c10(), " °C");
        break;
    case I_BATT: {
        uint32_t mv = adc_bat_mv();

        (void)snprintf(l2, n, "%u,%02u V", (unsigned)(mv / 1000U), (unsigned)((mv % 1000U) / 10U));
        (void)snprintf(l3, n, "%u %%", (unsigned)adc_bat_pct());
        break;
    }
    case I_UPTIME: {
        uint32_t s = board_millis() / 1000U;

        (void)snprintf(l2, n, "%u h %02u min", (unsigned)(s / 3600U), (unsigned)((s / 60U) % 60U));
        (void)snprintf(l3, n, "%u s", (unsigned)s);
        break;
    }
    case I_RTC: {
        int32_t c10 = (int32_t)(rtc_hw_cal_ppm() * 10.0f + ((rtc_hw_cal_ppm() < 0.0f) ? -0.5f : 0.5f));

        if (!rtc_hw_has_ever_synced()) {
            (void)snprintf(l2, n, "%s", tr("sin poner en hora", "never set"));
        } else {
            uint32_t s = rtc_hw_get_seconds_since_sync();

            if (s < 3600U) { (void)snprintf(l2, n, tr("puesto hace %u min", "set %u min ago"), s / 60U); }
            else if (s < 172800U) { (void)snprintf(l2, n, tr("puesto hace %u h", "set %u h ago"), s / 3600U); }
            else { (void)snprintf(l2, n, tr("puesto hace %u días", "set %u days ago"), s / 86400U); }
        }
        decimas(l3, n, c10, " ppm CALR");
        break;
    }
    case I_DFU:
        if (!armado(id, "x")) {
            (void)snprintf(l2, n, "%s", tr("dos toques", "two taps"));
            (void)snprintf(l3, n, "%s", tr("cargador de ST por USB", "ST's loader over USB"));
        } else {
            (void)snprintf(l2, n, "%s", tr("otra vez: salta", "again: it goes"));
        }
        break;
    case I_FORMATEAR:
        if (s_res[id][0] != '\0') { break; }
        if (armado(id, "x")) {
            (void)snprintf(l2, n, "%s", tr("otra vez: formatea", "again: it formats"));
            (void)snprintf(l3, n, "%s", tr("las memorias se reescriben", "memories written back"));
        } else {
            (void)snprintf(l2, n, "%s", tr("dos toques", "two taps"));
            (void)snprintf(l3, n, "%s", spi_flash_geo_txt());
        }
        break;

    case I_XCHIP: {
        spi_flash_jedec_id_t j;

        spi_flash_read_jedec_id(&j);
        (void)snprintf(l2, n, "%u kB", (unsigned)(spi_flash_capacidad() / 1024U));
        {
            char h[9];

            hex32(h, ((uint32_t)j.manufacturer_id << 16) | ((uint32_t)j.memory_type << 8)
                     | (uint32_t)j.capacity_code);
            (void)snprintf(l3, n, "JEDEC %s", &h[2]);
        }
        break;
    }
    case I_XSERIE: {
        uint8_t u[8];
        char h[9];

        if (!spi_flash_unique_id(u)) { (void)snprintf(l2, n, "-"); break; }
        hex32(h, ((uint32_t)u[0] << 24) | ((uint32_t)u[1] << 16) | ((uint32_t)u[2] << 8) | u[3]);
        (void)snprintf(l2, n, "%s", h);
        hex32(h, ((uint32_t)u[4] << 24) | ((uint32_t)u[5] << 16) | ((uint32_t)u[6] << 8) | u[7]);
        (void)snprintf(l3, n, "%s", h);
        break;
    }
    case I_XFS:
        (void)snprintf(l2, n, "%s", spi_flash_geo_txt());
        (void)snprintf(l3, n, "%u kB", (unsigned)(disco_bloques() / 2U));
        break;
    case I_XSITIO:
        if (!s_sitio_ok) { (void)snprintf(l2, n, "-"); break; }
        (void)snprintf(l2, n, tr("%u kB libres", "%u kB free"), s_libre_kb);
        (void)snprintf(l3, n, tr("seguidos %u kB", "in a run %u kB"), s_seguido_kb);
        break;
    case I_XMEM: {
        uint32_t u = 0U;
        uint8_t b;

        for (b = 0U; b < (uint8_t)BANCO_N; b++) { u += banco_usadas(b); }
        (void)snprintf(l2, n, tr("%u en uso", "%u in use"), u);
        (void)snprintf(l3, n, "MEM.CSV: %s", memfram_donde_txt());
        break;
    }
    case I_XMAPA:
        if (s_res[id][0] != '\0') { break; }
        if (armado(id, "x")) {
            (void)snprintf(l2, n, "%s", tr("otra vez: lo borra", "again: deletes it"));
            break;
        }
        if (mapa_bin_hay()) {
            (void)snprintf(l2, n, tr("%u puntos", "%u points"), (uint32_t)mapa_bin_puntos());
            (void)snprintf(l3, n, tr("%u trazos%s", "%u outlines%s"), (uint32_t)mapa_bin_trazos(),
                           mapa_flash_hay(0) ? tr(" · borrar", " · delete") : "");
        } else {
            (void)snprintf(l2, n, "%s", tr("el de serie", "the built-in one"));
        }
        break;
    case I_XDATOS:
        if (s_res[id][0] != '\0') { break; }
        if (armado(id, "x")) {
            (void)snprintf(l2, n, "%s", tr("otra vez: carga", "again: loads it"));
            break;
        }
        (void)snprintf(l2, n, tr("zona alta: %u", "high zone: %u"), (uint32_t)zona_alta_secciones());
        (void)snprintf(l3, n, "%s", spi_flash_fichero_hay("BD      ", "BIN")
                                    ? tr("BD.BIN en el disco", "BD.BIN on the disk")
                                    : (emisoras_hay() ? tr("emisoras abiertas", "stations open")
                                                      : tr("sin BD.BIN", "no BD.BIN")));
        break;
    case I_XBORRA:
        if (s_borra == 1U) {
            uint32_t pc = (s_borra_fin != 0U) ? (uint32_t)(((uint64_t)s_borra_cur * 100U) / s_borra_fin) : 0U;

            (void)snprintf(l2, n, tr("borrando %u %%", "erasing %u %%"), pc);
            break;
        }
        if (s_borra == 2U) { (void)snprintf(l2, n, "%s", tr("formateando", "formatting")); break; }
        if (s_res[id][0] != '\0') { break; }
        if (armado(id, "x")) {
            (void)snprintf(l2, n, "%s", tr("otra vez: borra todo", "again: erases all"));
            (void)snprintf(l3, n, "%s", tr("disco, mapa y BD", "disk, map and DB"));
        } else {
            (void)snprintf(l2, n, "%s", tr("dos toques", "two taps"));
            (void)snprintf(l3, n, "%s", tr("y luego formatea", "then formats"));
        }
        break;

    default:
        radio_medidas(&m);
        switch (id) {
        case I_MFRAME:
            (void)snprintf(l2, n, "%u ms", (unsigned)(m.frame_us / 1000U));
            (void)snprintf(l3, n, "%u fps", (unsigned)(m.frame_us ? 1000000U / m.frame_us : 0U));
            break;
        case I_MDSP:
            (void)snprintf(l2, n, tr("%u us un bloque", "%u us a block"), m.dsp_us);
            break;
        case I_MADC:
            (void)snprintf(l2, n, "%u %%", (unsigned)m.adc_pct);
            (void)snprintf(l3, n, "%s", m.adc_clip ? tr("¡RECORTA!", "CLIPPING!") : tr("sin recorte", "no clipping"));
            break;
        case I_MSNR:
            (void)snprintf(l2, n, tr("suelo %d dB", "floor %d dB"), (int32_t)m.floor_db);
            (void)snprintf(l3, n, "SNR %d dB", (int)m.snr_db);
            break;
        case I_MIQ: {
            char f[28], g[28];

            decimas(f, sizeof f, (int32_t)(m.iq_fase * 10.0f), "°");
            decimas(g, sizeof g, (int32_t)(m.iq_gan * 10.0f), " dB");
            (void)snprintf(l2, n, tr("fase %s", "phase %s"), f);
            (void)snprintf(l3, n, tr("ganancia %s", "gain %s"), g);
            break;
        }
        case I_MESPEJO:
            (void)snprintf(l2, n, "%d dB", (int)m.espejo_db);
            break;
        case I_MLCD:
            (void)snprintf(l2, n, tr("%u envíos", "%u transfers"), m.lcd_n);
            (void)snprintf(l3, n, tr("fallos %u, esperas %u", "failed %u, waits %u"), m.lcd_fallos, m.lcd_esperas);
            break;
        case I_MAUDIO:
            (void)snprintf(l2, n, tr("errores DMA %u", "DMA errors %u"), m.sai_err);
            (void)snprintf(l3, n, tr("vacíos %u", "underruns %u"), m.sai_vacios);
            break;
        case I_MRESET:
            (void)snprintf(l2, n, "%s", board_reset_cause());
            break;
        case I_MBOOT:
            (void)snprintf(l2, n, "%u ms", (unsigned)m.boot_ms);
            break;
        case I_MSAVES:
            (void)snprintf(l2, n, "FRAM seq %u", (unsigned)settings_seq());
            (void)snprintf(l3, n, tr("fallos %u", "failed %u"), settings_save_errors());
            break;
        case I_MSAM:
            /* upstream's INFO_XSAMMARG (step 73): the range, and what SAM
             * makes of it - with the sign of a carrier out of reach, said
             * as what to do with the knob */
            (void)snprintf(l2, n, "+-%u Hz", (unsigned)demod_am_sam_margen_get());
            if (demod_am_get_mode() != DEMOD_MODE_SAM) {
                (void)snprintf(l3, n, "%s", tr("en SAM", "in SAM"));
            } else if (!demod_am_sam_enganchado()) {
                int8_t t = demod_am_sam_tope();

                (void)snprintf(l3, n, "%s", (t > 0) ? tr("fuera: sube", "out: higher")
                                          : (t < 0) ? tr("fuera: baja", "out: lower")
                                                    : tr("sin enganche", "no lock"));
            } else {
                float   hz = demod_am_get_sam_carrier_hz();
                int32_t e  = (int32_t)((hz < 0.0f) ? (hz - 0.5f) : (hz + 0.5f));

                (void)snprintf(l3, n, "%s%d Hz", (e >= 0) ? "+" : "", (int)e);
            }
            break;
        default:
            break;
        }
        break;
    }
}

/* ------------------------------------------------------------------ */
/* the screen                                                           */
/* ------------------------------------------------------------------ */

uint16_t info_cambios(void) { return s_cambios; }

void info_abre(void)
{
    s_pag   = 0U;
    s_toques = 0U;
    s_arma  = 0xFFU;
    memset(s_res, 0, sizeof s_res);
    s_vivo_ms = board_millis();
}

static void pagina_abre(void)
{
    s_arma = 0xFFU;
    if (s_pag == 1U) {
        uint16_t h = 0U, r = 0U;

        s_sitio_ok = spi_flash_sitio(&s_libre_kb, &s_seguido_kb, &h, &r);
    }
}

void info_rellena(ui_grid_state_t *g)
{
    static const texto_t k_tit[3] = {
        T("Información", "Information"), T("Información - disco", "Information - disk"),
        T("Información - medidas", "Information - measures")
    };
    uint8_t i, n = k_pagn[s_pag];

    memset(g, 0, sizeof *g);
    g->titulo  = k_tit[s_pag][idioma()];
    g->pagina  = s_pag;
    g->paginas = s_avanzado ? 3U : 1U;
    g->n       = n;
    g->pressed = -1;
    g->cursor  = -1;
    g->marcada = 0xFFU;
    g->nav[0]  = tr("Anterior", "Previous");
    g->nav[1]  = tr("Siguiente", "Next");
    g->nav_on[0] = (uint8_t)(s_avanzado && s_pag > 0U);
    g->nav_on[1] = (uint8_t)(s_avanzado && s_pag < 2U);
    s_cambios = 0U;
    for (i = 0U; i < n; i++) {
        uint8_t id = (uint8_t)(k_pag0[s_pag] + i);
        char a2[28], a3[28];

        memcpy(a2, s_l2[i], sizeof a2);
        memcpy(a3, s_l3[i], sizeof a3);
        valor(id, s_l2[i], s_l3[i], sizeof s_l2[i]);
        if (strcmp(a2, s_l2[i]) != 0 || strcmp(a3, s_l3[i]) != 0) { s_cambios |= (uint16_t)(1U << i); }
        g->cel[i].l1 = k_nom[id][idioma()];
        g->cel[i].l2 = s_l2[i];
        g->cel[i].l3 = (s_l3[i][0] != '\0') ? s_l3[i] : 0;
    }
}

static void res(uint8_t id, const char *t) { (void)snprintf(s_res[id], sizeof s_res[id], "%s", t); }

/* Anything writing the disk now - or the PC holding it - says no. */
static const char *ocupado(void)
{
    if (usbdisco_activo()) { return tr("el disco está en el PC", "the disk is on the PC"); }
    if (guarda_grabando() || recoloca_obra()) { return tr("espera: se está guardando", "busy: saving"); }
    return 0;
}

static void formatea(uint8_t id)
{
    formato_r_t r = formato_haz();

    if (r == FORMATO_OK) { r = formato_comprueba(); }
    if (r == FORMATO_OK) {
        uint8_t ok = menu_mem_reguarda();

        res(id, ok ? tr("hecho; memorias puestas", "done; memories back")
                   : tr("hecho", "done"));
    } else {
        res(id, formato_porque_txt(r));
    }
    console_printf("  info: format - %s\n", s_res[id]);
}

void info_toca(int8_t h)
{
    uint8_t id;
    const char *no;

    if (h == UIG_HIT_PREV || h == UIG_HIT_NEXT) {
        if (!s_avanzado) { return; }
        if (h == UIG_HIT_PREV && s_pag > 0U) { s_pag--; }
        if (h == UIG_HIT_NEXT && s_pag < 2U) { s_pag++; }
        pagina_abre();
        return;
    }
    if (h < 0 || h >= (int8_t)k_pagn[s_pag]) { return; }
    id = (uint8_t)(k_pag0[s_pag] + (uint8_t)h);

    if (s_res[id][0] != '\0') { s_res[id][0] = '\0'; return; }   /* a tap clears a verdict */

    if (id == I_USB) {
        /* upstream's: a tap switches it, no second tap - nothing is lost.
         * Off is unplugged, for the PC the cable pulled; the disk, if the
         * PC had it, is taken out first, so the radio's view of the
         * volume stays its own (step 83). */
        if (!usb_cdc_encendido()) {
            usbdisco_arranca();
        } else if (usb_cdc_parado()) {
            (void)usb_cdc_arranca();
            console_printf("  info: USB plugged in again\n");
        } else {
            usbdisco_cierra();
            usb_cdc_para();
            console_printf("  info: USB unplugged\n");
        }
        s_arma = 0xFFU;
        return;
    }
    if (id == I_VERSION) {
        if (!s_avanzado && ++s_toques >= INFO_TOQUES) {
            s_avanzado = 1U;
            s_toques = 0U;
            console_printf("  info: the advanced pages are open\n");
        }
        return;
    }
    if (id == I_MSAM) {
        /* upstream's: a value a tap, round from the top to the bottom;
         * the index from the value in force, not a copy of its own. The
         * FRAM keeps it (settings_now()). */
        uint8_t k = (uint8_t)((demod_am_sam_margen_idx() + 1U) % (uint8_t)SAM_MARGEN_OPCIONES);

        demod_am_sam_margen_set(k_sam_margen_hz[k]);
        s_arma = 0xFFU;
        console_printf("  info: SAM range -> %u Hz\n", (unsigned)demod_am_sam_margen_get());
        return;
    }
    if (id != I_DFU && id != I_FORMATEAR && id != I_XMAPA && id != I_XDATOS && id != I_XBORRA) {
        s_arma = 0xFFU;
        return;
    }
    if (s_arma != id) {                 /* the first tap arms */
        if (id == I_XMAPA && !mapa_flash_hay(0)) { return; }        /* nothing to delete */
        if (id == I_XBORRA && s_borra != 0U) { return; }
        s_arma = id;
        return;
    }
    s_arma = 0xFFU;                     /* the second does it */

    switch (id) {
    case I_DFU:
        console_printf("  info: DFU - the ROM bootloader, over USB\n");
        radio_guarda_ajustes_ya();
        /* out of the ROM's DFU only by USB - dfu-util's ":leave" - and
         * then the radio is on again by itself (boot.c's mark) */
        radio_cartel(tr("MODO DFU", "DFU MODE"),
                     tr("USB al PC: dfu-util ... :leave",
                        "USB to the PC: dfu-util ... :leave"));
        console_flush();
        boot_dfu_salta();               /* does not come back */
        break;
    case I_FORMATEAR:
        if ((no = ocupado()) != 0) { res(id, no); break; }
        formatea(id);
        break;
    case I_XMAPA:
        if (mapa_flash_borra()) {
            mapa_bin_quita();
            res(id, tr("borrado: vuelve el de serie", "deleted: built-in back"));
        } else {
            res(id, tr("no se pudo borrar", "could not delete"));
        }
        console_printf("  info: map - %s\n", s_res[id]);
        break;
    case I_XDATOS:
        if ((no = ocupado()) != 0) { res(id, no); break; }
        if (!spi_flash_fichero_hay("BD      ", "BIN")) { res(id, tr("no hay BD.BIN", "no BD.BIN")); break; }
        (void)bd_al_arrancar(radio_cartel);         /* the boot's own path */
        bd_abre();
        res(id, emisoras_hay() ? tr("cargado", "loaded") : tr("no se pudo", "failed"));
        console_printf("  info: load data - %s\n", s_res[id]);
        break;
    case I_XBORRA:
        if ((no = ocupado()) != 0) { res(id, no); break; }
        s_borra_cur = 0U;
        s_borra_fin = spi_flash_capacidad();
        if (s_borra_fin == 0U) { res(id, tr("no hay chip", "no chip")); break; }
        s_borra = 1U;
        console_printf("  info: erasing the whole chip, %u kB\n", s_borra_fin / 1024U);
        break;
    default:
        break;
    }
}

/* The heartbeat while the screen is up: the erase a block a pass, the
 * live rows a second at a time. 1 if the cells want drawing again. */
uint8_t info_poll(void)
{
    if (s_borra == 1U) {
        if (!spi_flash_borrado_paso(&s_borra_cur, s_borra_fin)) { s_borra = 2U; }
        if ((board_millis() - s_vivo_ms) < 500U) { return 0U; }
        s_vivo_ms = board_millis();
        return 1U;
    }
    if (s_borra == 2U) {
        s_borra = 0U;
        formatea(I_XBORRA);
        bd_abre();                      /* the high zone is empty now: say so */
        mapa_bin_quita();
        return 1U;
    }
    if ((board_millis() - s_vivo_ms) < 1000U) { return 0U; }
    s_vivo_ms = board_millis();
    return 1U;
}
