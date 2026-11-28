#ifndef MALAHIT_RECOLOCA_H
#define MALAHIT_RECOLOCA_H

#include <stdint.h>

/*
 * RE-ALIGNING A SAVED CHART (step 71) - upstream's wfxr_* screen from its
 * main.c over its User/wfx_recoloca.c, which does the file. The why is in
 * User/wfx_recoloca.h: the decoder locks its line where the station's
 * phasing pulse happens to be, so a chart comes out straight but SPLIT -
 * the part that belongs against one margin is against the other. When a
 * saved chart ends, a notice asks "Re-align the picture?"; Yes shows the
 * end of the file with a vertical line that the knob and the finger move;
 * OK makes that column the left edge, every row of the file turned round
 * by it, a 4 kB block a pass of the loop with a bar.
 *
 * The notice is MODAL while it shows: it takes the touches and, with the
 * line up, the knob. It does not show, and is withdrawn, with a menu up,
 * out of WEFAX or with the disk on the PC - but never in the middle of the
 * rewrite, which cannot be cut without leaving the chart half turned.
 */

/* From guarda.c when a WEFAX chart's file closes, finished: its 8.3 name
 * and the rows it kept. Says nothing if it cannot show. */
void    recoloca_pide(const char n8[8], uint16_t filas);

/* Every pass of the main loop: the rewrite's block, the timeouts. */
void    recoloca_poll(void);

/* The touch dispatch, every poll: 1 if the notice took it. */
uint8_t recoloca_dedo(uint8_t pulsado, uint16_t x, uint16_t y);

/* The knob: 1 if the line took the detents. */
uint8_t recoloca_mando(int32_t detents);

/* 1 while the notice is on the glass: the fax panel must not paint. */
uint8_t recoloca_tapando(void);

/* 1 during the rewrite: guarda.c's buffer is lent, no file opens. */
uint8_t recoloca_obra(void);

#endif /* MALAHIT_RECOLOCA_H */
