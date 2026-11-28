#ifndef MALAHIT_INFO_H
#define MALAHIT_INFO_H

#include <stdint.h>
#include "ui_grid.h"       /* ../../User - upstream's paged grid */

/*
 * THE INFORMATION SCREEN (step 72) - upstream's GRID_INFO (its main.c,
 * INFO_* and info_valor()), Ajustes > Equipo > Información, on upstream's
 * paged grid. Its pages and rules with this board's rows:
 *
 *   page 1, always:   what is looked for when something does NOT work -
 *                     version, MCU, memory, USB disk, temperature,
 *                     battery, time on, the RTC, DFU mode, Format disk;
 *   pages 2 and 3:    behind FIVE TAPS IN A ROW ON THE VERSION (from the
 *                     third the row counts down), open until the radio is
 *                     switched off - the disk's insides and the radio's
 *                     measures.
 *
 * What rewrites or leaves takes TWO taps - the first arms the row and says
 * what the second will do; leaving the screen disarms. The rows' figures
 * are read while the screen is up, a second at a time.
 */

/* From main.c: the last of the status line's measures. */
typedef struct {
    uint32_t frame_us;
    uint32_t dsp_us;
    uint8_t  adc_pct;
    uint8_t  adc_clip;
    int16_t  floor_db;
    int16_t  snr_db;
    float    iq_fase;           /* degrees */
    float    iq_gan;            /* dB */
    int16_t  espejo_db;
    uint32_t lcd_n, lcd_fallos, lcd_esperas;
    uint32_t sai_err, sai_vacios;
    uint32_t boot_ms;
} radio_medidas_t;
void radio_medidas(radio_medidas_t *m);

/* From main.c too: a notice on the panel (ui_prompt()), and the settings
 * written to the FRAM now if they differ. */
void radio_cartel(const char *titulo, const char *linea);
void radio_guarda_ajustes_ya(void);

/* menus.c's: the screen opened (counters and arms reset), its cells into
 * g for the page in force, a tap on a cell or on the page arrows, and the
 * heartbeat - 1 when the cells' text changed and wants drawing. */
void    info_abre(void);
void    info_rellena(ui_grid_state_t *g);
void    info_toca(int8_t h);
uint8_t info_poll(void);
uint16_t info_cambios(void);     /* after info_rellena(): the cells that changed */

#endif /* MALAHIT_INFO_H */
