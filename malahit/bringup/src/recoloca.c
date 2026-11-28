#include <string.h>
#include "recoloca.h"
#include "guarda.h"
#include "digi.h"
#include "menus.h"
#include "usbdisco.h"
#include "console.h"
#include "board.h"
#include "gfx.h"           /* ../../User - gfx_blit() */
#include "gfx2.h"          /* ../../User */
#include "palette.h"       /* ../../User - PAL_* */
#include "ui_digi.h"       /* ../../User - UDG_HDR_H */
#include "font_ui_14b.h"   /* ../../User */
#include "spi_flash.h"     /* ../../User - the file's blocks */
#include "wefax.h"         /* ../../User - WEFAX_ANCHO */
#include "wfx_recoloca.h"  /* ../../User - the rewrite itself */
#include "idioma.h"        /* ../../User - tr() */

/*
 * RE-ALIGNING A SAVED CHART - step 71, 28/11/2026. See recoloca.h for what
 * and User/wfx_recoloca.h for why. Upstream's screen (main.c, "RECOLOCAR
 * LA CARTA, AL ACABARLA", 20-21/10/2026) under its own names where they
 * are its - pide, toca, dedo, mando, acepta, poll, cierra, mapa, lee - with
 * its sequence, its timeouts and its messages:
 *
 *   1. a saved chart ends (the stop tone, or saving switched off);
 *   2. "Re-align the picture?" [Yes] [No];
 *   3. Yes: the END of the file is drawn - read from the flash in order,
 *      not the panel's ring, against which a vertical line means nothing -
 *      with a black line, and the notice becomes [OK] with the line's
 *      column;
 *   4. the knob moves it a chart point a detent, the finger puts it where
 *      it touches;
 *   5. OK: that column is the new left edge, the file rewritten with its
 *      bar (wfx_recoloca_paso(), a block a pass), the result shown turned.
 *
 * THIS PORT'S SCALE: the chart is drawn as digi.c draws it live, 756
 * points into 480 px and 1809/480 = 3.77 lines averaged a row (step 47).
 * The line stands on a chart POINT, 0..755 - that is what OK turns by -
 * and is drawn on the pixel that point falls in; so the knob moves the
 * number every detent and the line every 1.6. The column under the line is
 * put back from the flash, not from the glass.
 *
 * Upstream's buffer contract holds: the rewrite borrows guarda.c's 4 kB
 * block buffer (guarda_buffer_libre()), so OK first closes a chart being
 * saved, and while it runs no file opens (recoloca_obra(), in guarda.c).
 */

#define FAX_Y        ((uint16_t)(DIGI_SCOPE_Y + UDG_HDR_H))
#define FAX_ALTO     ((uint16_t)(DIGI_PANEL_Y + DIGI_PANEL_H - FAX_Y))
#define FAX_W        ((uint16_t)GFX2_W)
#define LINEAS_FILA  (1809.0f / (float)GFX2_W)     /* digi.c's FAX_PX_LINEA */
#define BLOQUE       WFX_REC_BLOQUE

#define R_SIN_LINEA  ((int16_t)-1)  /* upstream's WFXR_SIN_LINEA: no column at all */
#define R_MIN_FILAS  32U
#define R_BLQ_MAX    160U           /* 211 rows x 3.77 lines x 756 = 601 kB, and a block */
#define R_PIDE_MS    300000UL       /* unanswered, it lapses into No */
#define R_DICHO_MS   4000UL

/*
 * The notice: upstream's 560 x 92 of 800, in 480 x 211 - and NOT at the top
 * as upstream's. There a chart is a row a line and the notice covers a
 * third of what is shown; here 3.77 lines make a row, a 200-line chart is
 * 53 rows, and at the top the notice covered all of it, line included
 * (bench, 28/11). So it goes under the picture when there is room, and at
 * the bottom of the panel when the chart fills it (s_cy, from pide()).
 */
#define C_W   340
#define C_H    72
#define C_X   ((int16_t)((GFX2_W - C_W) / 2))
#define C_Y   s_cy
#define B_W   110
#define B_H    26
#define B_Y   ((int16_t)(C_Y + C_H - B_H - 8))
#define B_X1  ((int16_t)(C_X + 24))                 /* Yes, and the number */
#define B_X2  ((int16_t)(C_X + C_W - 24 - B_W))     /* No, and OK */

enum { R_NO = 0, R_PIDE, R_LINEA, R_OBRA, R_DICHO };

static uint8_t     s_r;
static char        s_n8[8];
static uint16_t    s_alto;          /* rows in the file */
static int16_t     s_col;           /* the line's chart point, or R_SIN_LINEA */
static uint32_t    s_blq[R_BLQ_MAX];
static uint16_t    s_nblq;
static uint32_t    s_l0;            /* the first line drawn */
static uint16_t    s_vis;           /* rows drawn */
static const char *s_dicho;
static uint32_t    s_dicho_ms;
static uint32_t    s_ms;            /* armed, or last used: the timeout */
static uint8_t     s_pct;
static uint8_t     s_dedo;          /* upstream's s_wfxr_dedo: a finger last poll */
static int16_t     s_cy;            /* the notice's top: under the picture, or the bottom */

static uint8_t     s_linea[WEFAX_ANCHO];
static uint32_t    s_acc[GFX2_W];
static uint8_t     s_cnt[GFX2_W];
static uint16_t    s_px[GFX2_W];
static uint16_t    s_colpx[FAX_ALTO];

_Static_assert(WFX_REC_BLOQUE == 4096U, "guarda.c lends a 4 kB block");

/* ------------------------------------------------------------------ */
/* the file                                                             */
/* ------------------------------------------------------------------ */

static uint32_t fila_l0(uint16_t r) { return s_l0 + (uint32_t)((float)r * LINEAS_FILA); }

static uint32_t dir(uint32_t p)
{
    uint32_t b0 = (s_l0 * WEFAX_ANCHO) / BLOQUE;
    uint32_t b  = p / BLOQUE;

    if (b < b0 || (b - b0) >= (uint32_t)s_nblq) { return 0UL; }
    return s_blq[b - b0] + (p % BLOQUE);
}

/* n bytes of picture from p - across a block's edge, two reads. */
static uint8_t lee(uint32_t p, uint8_t *dst, uint32_t n)
{
    while (n > 0UL) {
        uint32_t d = dir(p);
        uint32_t cabe = BLOQUE - (p % BLOQUE);
        uint32_t m = (n < cabe) ? n : cabe;

        if (d == 0UL) { return 0U; }
        spi_flash_read(d, dst, m);
        dst += m; p += m; n -= m;
    }
    return 1U;
}

/* What is drawn, and the addresses of the blocks under it - once: the
 * file grows in pieces, so each byte is found through the FAT's chain. */
static uint8_t mapa(void)
{
    spi_bloques_t it;
    uint32_t a, b = 0UL, b0, b1;
    uint16_t filas = (uint16_t)((float)s_alto / LINEAS_FILA);
    uint16_t i;

    s_nblq = 0U;
    s_vis = (filas < FAX_ALTO) ? filas : FAX_ALTO;
    if (s_vis == 0U) { return 0U; }
    s_l0 = (uint32_t)s_alto - (uint32_t)((float)s_vis * LINEAS_FILA);
    b0 = (s_l0 * WEFAX_ANCHO) / BLOQUE;
    b1 = ((uint32_t)s_alto * WEFAX_ANCHO - 1UL) / BLOQUE;
    if (b1 - b0 + 1UL > R_BLQ_MAX) { return 0U; }

    if (!spi_flash_bloques_abre(s_n8, "BMP", &it)) { return 0U; }
    if (!spi_flash_bloques_sig(&it, &a)) { return 0U; }      /* block 0: the header */
    while (spi_flash_bloques_sig(&it, &a)) {
        if (b >= b0 && b <= b1) { s_blq[s_nblq++] = a; }
        if (b >= b1) { break; }
        b++;
    }
    memset(s_cnt, 0, sizeof s_cnt);
    for (i = 0U; i < WEFAX_ANCHO; i++) { s_cnt[(uint32_t)i * FAX_W / WEFAX_ANCHO]++; }
    return (uint8_t)(s_nblq == (uint16_t)(b1 - b0 + 1UL));
}

/* upstream's fax_gris565() */
static uint16_t gris(uint32_t g)
{
    if (g > 255U) { g = 255U; }
    return (uint16_t)(((g >> 3) << 11) | ((g >> 2) << 5) | (g >> 3));
}

static uint16_t px_de(int16_t col)
{
    return (col < 0) ? 0xFFFFU : (uint16_t)((uint32_t)col * FAX_W / WEFAX_ANCHO);
}

static uint8_t visible(void)
{
    return (uint8_t)(wefax_activo() && menu_open_id() == MENU_NONE);
}

/* A screen row: its lines averaged, as digi.c does live. */
static void fila(uint16_t r)
{
    uint32_t la = fila_l0(r), lb = fila_l0((uint16_t)(r + 1U)), l, n = 0UL;
    uint16_t x, i, lx = px_de(s_col);

    if (lb > s_alto) { lb = s_alto; }
    if (lb <= la) { lb = la + 1UL; }
    memset(s_acc, 0, sizeof s_acc);
    for (l = la; l < lb; l++) {
        if (!lee(l * WEFAX_ANCHO, s_linea, WEFAX_ANCHO)) { return; }
        for (i = 0U; i < WEFAX_ANCHO; i++) { s_acc[(uint32_t)i * FAX_W / WEFAX_ANCHO] += s_linea[i]; }
        n++;
    }
    for (x = 0U; x < FAX_W; x++) {
        uint32_t den = (uint32_t)s_cnt[x] * n;

        s_px[x] = (x == lx) ? 0x0000U : gris(den ? (s_acc[x] + den / 2U) / den : 0U);
    }
    gfx_blit(0, (uint16_t)(FAX_Y + r), FAX_W, 1, s_px);
}

static void imagen(void)
{
    uint16_t r;

    if (!visible()) { return; }
    for (r = 0U; r < s_vis; r++) { fila(r); }
    if (s_vis < FAX_ALTO) {             /* below a short chart: nothing */
        gfx_fill_rect(0, (uint16_t)(FAX_Y + s_vis), FAX_W, (uint16_t)(FAX_ALTO - s_vis), 0x0000U);
    }
}

/* A screen column: the line, or the picture back where it was. */
static void columna(uint16_t x, uint8_t es_linea)
{
    uint16_t r, i0, i1, i;
    uint8_t  b[4];

    if (x >= FAX_W || !visible()) { return; }
    i0 = (uint16_t)(((uint32_t)x * WEFAX_ANCHO + FAX_W - 1U) / FAX_W);
    i1 = (uint16_t)((((uint32_t)x + 1U) * WEFAX_ANCHO + FAX_W - 1U) / FAX_W - 1U);
    if (i1 >= WEFAX_ANCHO) { i1 = WEFAX_ANCHO - 1U; }
    for (r = 0U; r < s_vis; r++) {
        uint32_t la = fila_l0(r), lb = fila_l0((uint16_t)(r + 1U)), l, s = 0UL, n = 0UL;

        if (es_linea) { s_colpx[r] = 0x0000U; continue; }
        if (lb > s_alto) { lb = s_alto; }
        if (lb <= la) { lb = la + 1UL; }
        for (l = la; l < lb; l++) {
            if (!lee(l * WEFAX_ANCHO + i0, b, (uint32_t)(i1 - i0 + 1U))) { break; }
            for (i = 0U; i <= (uint16_t)(i1 - i0); i++) { s += b[i]; n++; }
        }
        s_colpx[r] = gris(n ? (s + n / 2U) / n : 0U);
    }
    gfx_blit(x, FAX_Y, 1, s_vis, s_colpx);
}

/* ------------------------------------------------------------------ */
/* the notice                                                           */
/* ------------------------------------------------------------------ */

static void boton(gfx2_surf_t *s, int16_t x, const char *t, uint8_t vivo)
{
    gfx2_rrect(s, x, B_Y, B_W, B_H, 6, gfx2_rgb(vivo ? PAL_ACCENT : PAL_SURF_2));
    gfx2_text_in(s, x, (int16_t)(B_Y + 6), B_W, t, &font_ui_14b,
                 gfx2_rgb(vivo ? PAL_SURF_0 : PAL_INK), GFX2_ALIGN_C);
}

static void cartel_pinta(gfx2_surf_t *s, void *ctx)
{
    const char *t;

    (void)ctx;
    gfx2_rrect(s, C_X, C_Y, C_W, C_H, 8, gfx2_rgb(PAL_SURF_0));
    gfx2_rrect_outline(s, C_X, C_Y, C_W, C_H, 8, 1, gfx2_rgb(PAL_ACCENT));
    switch (s_r) {
    case R_PIDE:  t = tr("¿Recolocar la imagen?", "Re-align the picture?"); break;
    case R_LINEA: t = tr("Pon la linea donde parte la carta",
                         "Put the line where the chart splits"); break;
    case R_OBRA:  t = tr("Recolocando...", "Re-aligning..."); break;
    default:      t = s_dicho ? s_dicho : ""; break;
    }
    gfx2_text_in(s, C_X, (int16_t)(C_Y + 10), C_W, t, &font_ui_14b,
                 gfx2_rgb(PAL_INK), GFX2_ALIGN_C);

    if (s_r == R_PIDE) {
        boton(s, B_X1, tr("Si", "Yes"), 1U);
        boton(s, B_X2, "No", 0U);
    } else if (s_r == R_LINEA) {
        /* the number by the OK: what repeats it on the station's next chart */
        char n[12];
        uint32_t v = (uint32_t)((s_col < 0) ? 0 : s_col), k = 0U;
        char d[6];
        uint32_t j = 0U;

        do { d[j++] = (char)('0' + v % 10U); v /= 10U; } while (v != 0U && j < sizeof d);
        while (j > 0U) { n[k++] = d[--j]; }
        n[k++] = ' '; n[k++] = 'p'; n[k++] = 'x'; n[k] = '\0';
        gfx2_text_in(s, B_X1, (int16_t)(B_Y + 6), B_W, n, &font_ui_14b,
                     gfx2_rgb(PAL_INK), GFX2_ALIGN_C);
        boton(s, B_X2, "OK", 1U);
    } else if (s_r == R_OBRA) {
        int16_t w = (int16_t)(((int32_t)(C_W - 48) * (int32_t)wfx_recoloca_pct()) / 100);

        gfx2_rrect(s, (int16_t)(C_X + 24), B_Y, (int16_t)(C_W - 48), B_H, 4, gfx2_rgb(PAL_SURF_2));
        if (w > 0) { gfx2_rrect(s, (int16_t)(C_X + 24), B_Y, w, B_H, 4, gfx2_rgb(PAL_ACCENT)); }
    } else if (s_r == R_DICHO) {
        /* upstream's: and WHY it failed, small, under it */
        const char *porque = wfx_recoloca_porque();

        if (porque != 0) {
            gfx2_text_in(s, C_X, (int16_t)(B_Y + 6), C_W, porque, &font_ui_14b,
                         gfx2_rgb(PAL_INK_DIM), GFX2_ALIGN_C);
        }
    }
}

static void cartel(void)
{
    if (!visible()) { return; }
    gfx2_render(C_X, C_Y, C_W, C_H, cartel_pinta, 0);
}

static void dice(const char *t)
{
    s_r = R_DICHO;
    s_dicho = t;
    s_dicho_ms = board_millis();
    console_printf("  recoloca: \"%s\"\n", t);
    cartel();
}

/* ------------------------------------------------------------------ */
/* in and out                                                           */
/* ------------------------------------------------------------------ */

static void cierra(void)
{
    uint8_t habia = (uint8_t)(s_r != R_NO);

    s_r = R_NO;
    s_dicho = 0;
    wfx_recoloca_olvida();
    if (habia) { digi_fax_todo(); }     /* the panel the fax's again, cleared */
}

void recoloca_pide(const char n8[8], uint16_t filas)
{
    char n[9];

    if (s_r != R_NO) { return; }        /* one is half way */
    if (!wefax_activo() || filas < R_MIN_FILAS) { return; }
    if (menu_open_id() != MENU_NONE || usbdisco_activo()) { return; }   /* modal: only if seen */
    memcpy(s_n8, n8, 8U);
    s_alto = filas;
    s_col  = 0;
    {
        uint16_t vis = (uint16_t)((float)filas / LINEAS_FILA);

        if (vis > FAX_ALTO) { vis = FAX_ALTO; }
        s_cy = ((uint32_t)vis + 16U + C_H <= FAX_ALTO)
             ? (int16_t)(FAX_Y + vis + 8U)
             : (int16_t)(FAX_Y + FAX_ALTO - C_H - 4U);
    }
    s_r    = R_PIDE;
    s_ms   = board_millis();
    memcpy(n, n8, 8U);
    n[8] = '\0';
    console_printf("  recoloca: %s.BMP, %u rows - offered\n", n, (uint32_t)filas);
    cartel();
}

/* The line to chart point c. */
static void mueve(int16_t c)
{
    uint16_t antes = px_de(s_col), ahora = px_de(c);

    s_col = c;
    s_ms  = board_millis();             /* in use: it does not lapse */
    if (antes != ahora) {
        columna(antes, 0U);
        columna(ahora, 1U);
    }
    cartel();                           /* the number, and over the line */
}

uint8_t recoloca_mando(int32_t detents)
{
    int32_t v;

    if (s_r != R_LINEA || detents == 0 || !visible()) { return 0U; }
    v = (int32_t)s_col + detents;
    while (v >= (int32_t)WEFAX_ANCHO) { v -= (int32_t)WEFAX_ANCHO; }
    while (v < 0)                     { v += (int32_t)WEFAX_ANCHO; }
    mueve((int16_t)v);
    return 1U;
}

static void acepta(void)
{
    uint8_t *buf;

    /* upstream's: the left edge is "leave it" - and nothing is paid for it */
    if (s_col == 0) { dice(tr("La carta se deja como esta", "The chart is left as it is")); return; }
    if (usbdisco_activo()) { dice(tr("Ahora no: el disco esta en el PC", "Not now: the disk is on the PC")); return; }
    guarda_cierra_fax();                /* the buffer is the saver's: a chart open closes */
    buf = guarda_buffer_libre();
    if (buf == 0) { dice(tr("Ahora no se puede: se esta guardando", "Not now: something is being saved")); return; }
    if (!wfx_recoloca_empieza(s_n8, "BMP", (uint16_t)WEFAX_ANCHO, s_alto, (uint16_t)s_col, buf)) {
        dice(tr("No se ha podido recolocar", "Could not re-align"));
        return;
    }
    s_r = R_OBRA;
    s_pct = 255U;
    console_printf("  recoloca: point %d to the left edge, %u rows\n", (int32_t)s_col, (uint32_t)s_alto);
    cartel();
}

static void toca(uint16_t x, uint16_t y, uint8_t nuevo)
{
    int16_t xi = (int16_t)x, yi = (int16_t)y;

    if (s_r == R_DICHO) { if (nuevo) { cierra(); } return; }
    if (s_r == R_OBRA) { return; }

    if (nuevo && yi >= B_Y && yi < (int16_t)(B_Y + B_H)) {
        if (s_r == R_PIDE) {
            if (xi >= B_X1 && xi < (int16_t)(B_X1 + B_W)) {
                if (!mapa()) { dice(tr("No se puede leer la carta", "The chart cannot be read")); return; }
                s_r   = R_LINEA;
                s_ms  = board_millis();
                s_col = (int16_t)(WEFAX_ANCHO / 2U);
                imagen();
                cartel();
                return;
            }
            if (xi >= B_X2 && xi < (int16_t)(B_X2 + B_W)) {
                console_printf("  recoloca: No\n");
                cierra();
                return;
            }
        } else if (s_r == R_LINEA && xi >= B_X2 && xi < (int16_t)(B_X2 + B_W)) {
            acepta();
            return;
        }
    }
    /* inside the notice there is no chart to touch */
    if (xi >= C_X && xi < (int16_t)(C_X + C_W) && yi >= C_Y && yi < (int16_t)(C_Y + C_H)) { return; }
    /* on the picture: the line jumps there */
    if (s_r == R_LINEA && yi >= (int16_t)FAX_Y && yi < (int16_t)(FAX_Y + s_vis)) {
        int16_t c = (int16_t)(((uint32_t)x * WEFAX_ANCHO + FAX_W / 2U) / FAX_W);

        if (c >= (int16_t)WEFAX_ANCHO) { c = (int16_t)(WEFAX_ANCHO - 1U); }
        if (c != s_col) { mueve(c); }
    }
}

uint8_t recoloca_tapando(void)
{
    return (uint8_t)(s_r != R_NO && visible());
}

uint8_t recoloca_obra(void) { return (uint8_t)(s_r == R_OBRA); }

/* upstream's wfxr_dedo(): every poll, a finger or not; the buttons want a
 * NEW finger - the one that set a message must not take it away, nor a
 * finger already down when the stop tone armed the notice answer it. */
uint8_t recoloca_dedo(uint8_t pulsado, uint16_t x, uint16_t y)
{
    uint8_t nuevo;

    if (!pulsado) { s_dedo = 0U; return recoloca_tapando(); }
    nuevo = (uint8_t)(s_dedo == 0U);
    s_dedo = 1U;
    if (!recoloca_tapando()) { return 0U; }
    toca(x, y, nuevo);
    return 1U;
}

void recoloca_poll(void)
{
    /* out of WEFAX, or the disk gone to the PC: withdrawn - but never in
     * the middle of the rewrite, which would leave the chart half turned */
    if (s_r != R_NO && s_r != R_OBRA && (!wefax_activo() || usbdisco_activo())) { cierra(); return; }
    if (s_r == R_PIDE || s_r == R_LINEA || s_r == R_DICHO) {
        if (menu_open_id() != MENU_NONE
            || (s_r != R_DICHO && (board_millis() - s_ms) > R_PIDE_MS)) {
            cierra();
            return;
        }
    }
    if (s_r == R_DICHO) {
        if ((board_millis() - s_dicho_ms) > R_DICHO_MS) { cierra(); }
        return;
    }
    if (s_r != R_OBRA) { return; }

    switch (wfx_recoloca_paso()) {
    case WFX_REC_ANDA:
        if (wfx_recoloca_pct() != s_pct) { s_pct = wfx_recoloca_pct(); cartel(); }
        break;
    case WFX_REC_BIEN:
        s_col = R_SIN_LINEA;            /* shown turned, the proof - with no line */
        imagen();
        dice(tr("Carta recolocada", "Chart re-aligned"));
        break;
    default:
        /* upstream's: it is NOT "nothing touched" - the top is turned */
        dice(tr("Cortado: la carta queda a medias", "Cut short: the chart is half done"));
        break;
    }
}
