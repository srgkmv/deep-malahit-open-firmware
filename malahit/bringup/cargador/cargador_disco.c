/*
 * THE BOOTLOADER'S USB DISK - step 84, 29/11/2026. Upstream's "update
 * mode" (its boot/boot_main.c, modo_actualizacion()): power on with a knob
 * held and the radio is a USB disk and nothing else - copy UPDATE.BIN, and
 * the next start installs it. Here it is the way back when the
 * application cannot get that far: the application's own disk (step 83)
 * needs a working application; this one needs only sector 0.
 *
 * THE GESTURE (the owner's, 29/11/2026): EITHER KNOB held at power-on.
 * Both knobs stay ROM DFU (src/boot.c). The ladder is read by the ADC
 * (boot_botones()): a digital read cannot see the big knob at all. Or the
 * mark "DSK1" in RTC BKP4, which the bench writes over SWD.
 *
 * WHAT IT IS: GigaDevice's MSC class with upstream's bootloader glue
 * (boot/disco_msc.c, boot/usbd_conf.h - interface 0, EP1, the medium
 * always in) on this board's OTG_FS (src/usb_h7.c, shared with the
 * application); the 48 MHz from PLL3 on HSE, which this file starts - the
 * bootloader otherwise runs on HSI and leaves every PLL to the application.
 * The panel is lit and says what to do (src/ili9488.c over SPI3 at per_ck
 * / 8, upstream's fonts and its 4-bit glyph format, in the language the
 * FRAM's settings record says).
 *
 * THE WAYS OUT: the PC's Eject (SCSI START STOP UNIT) - the radio
 * restarts, and that start installs an UPDATE.BIN if there is one; a knob
 * pressed and let go - the same restart; the power button held 3 s -
 * standby. A restart carries "ENC1" in BKP4, so the radio comes back on by
 * itself (src/boot.c, boot_power_check()).
 */
#include <string.h>

#include "stm32h7xx.h"
#include "boot.h"
#include "board.h"
#include "clock.h"
#include "adc.h"            /* ADC_BTN_* */
#include "ili9488.h"
#include "spi3.h"
#include "settings.h"
#include "idioma.h"         /* ../../User */
#include "gfx2_font.h"      /* ../../User */
#include "spi_flash.h"      /* ../../User */
#include "disco.h"          /* ../../User */
#include "usb_h7.h"
#include "cargador_disco.h"

/* GigaDevice's library, compiled with compat/usb_malahit.h forced in. */
#include "drv_usb_hw.h"
#include "drv_usbd_int.h"
#include "usbd_core.h"
#include "usbd_msc_core.h"
#include "usbd_msc_bbb.h"

extern const gfx2_font_t font_ui_18b;   /* ../../User/fonts_data.c */
extern const gfx2_font_t font_ui_14b;
extern volatile uint32_t g_msc_lee, g_msc_escribe, g_msc_bloque, g_msc_fallo;  /* disco_msc.c */

static usb_core_driver s_usb;

/* ------------------------------------------------------------------ */
/* time, on the cycle counter (cargador_main.c's board_cycles())        */
/* ------------------------------------------------------------------ */

static uint32_t ms_ahora(void)
{
    return (uint32_t)(board_cycles() / (clock_sysclk_hz / 1000U));
}

void board_delay_ms(uint32_t ms)        /* src/ili9488.c's */
{
    uint32_t t0 = ms_ahora();

    while ((uint32_t)(ms_ahora() - t0) < ms) { }
}

/* ------------------------------------------------------------------ */
/* the USB: one priority here, nothing else runs                        */
/* ------------------------------------------------------------------ */

void usb_intr_config(void)
{
    NVIC_SetPriority(OTG_FS_IRQn, 0U);
    NVIC_ClearPendingIRQ(OTG_FS_IRQn);
    NVIC_EnableIRQ(OTG_FS_IRQn);
}

void OTG_FS_IRQHandler(void)
{
    usbd_isr(&s_usb);
}

/* HSE in bypass - the 22 MHz module, on the peripheral rail boot.c raised
 * - and PLLSRC on it, which PLL3 (src/usb_h7.c) takes as the application's
 * clock.c leaves it. Bounded: no HSE, no USB, said on the screen. */
static uint8_t hse_on(void)
{
    uint32_t n;

    if ((RCC->CR & (RCC_CR_HSEBYP | RCC_CR_HSERDY)) != (RCC_CR_HSEBYP | RCC_CR_HSERDY)) {
        RCC->CR &= ~RCC_CR_HSEON;
        for (n = 2000000U; n != 0U && (RCC->CR & RCC_CR_HSERDY); n--) { }
        RCC->CR |= RCC_CR_HSEBYP;
        RCC->CR |= RCC_CR_HSEON;
        for (n = 2000000U; n != 0U && !(RCC->CR & RCC_CR_HSERDY); n--) { }
    }
    if (!(RCC->CR & RCC_CR_HSERDY)) { return 0U; }
    RCC->PLLCKSELR = (RCC->PLLCKSELR & ~RCC_PLLCKSELR_PLLSRC_Msk) | RCC_PLLCKSELR_PLLSRC_HSE;
    return 1U;
}

/* ------------------------------------------------------------------ */
/* the screen: 480 x 320, 18-bit (three bytes a pixel, the top six bits) */
/* ------------------------------------------------------------------ */

#define PANT_W      480U
#define PANT_H      320U
#define TIRA_H      28U                 /* the tallest line, font_ui_18b's */

typedef struct { uint8_t r, g, b; } rgb_t;

static const rgb_t k_fondo   = { 0x10, 0x14, 0x1C };
static const rgb_t k_barra   = { 0x20, 0x28, 0x38 };
static const rgb_t k_acento  = { 0x40, 0xA8, 0xF8 };
static const rgb_t k_texto   = { 0xE4, 0xE8, 0xE4 };
static const rgb_t k_suave   = { 0xA4, 0xA8, 0xA4 };
static const rgb_t k_ambar   = { 0xF8, 0xB0, 0x30 };

static uint8_t s_tira[PANT_W * TIRA_H * 3U];

static const gfx2_glyph_t *glifo(const gfx2_font_t *f, uint16_t cp)
{
    for (uint8_t i = 0U; i < f->n_ranges; i++) {
        if (cp >= f->ranges[i].lo && cp <= f->ranges[i].hi) {
            return &f->glyphs[f->ranges[i].first + (cp - f->ranges[i].lo)];
        }
    }
    return (const gfx2_glyph_t *)0;
}

/* One code point out of UTF-8 (the strings have accents); s advanced. */
static uint16_t utf8(const char **s)
{
    const uint8_t *p = (const uint8_t *)*s;
    uint16_t c = p[0];

    if (c >= 0xC0U && (p[1] & 0xC0U) == 0x80U) {
        c = (uint16_t)(((c & 0x1FU) << 6) | (p[1] & 0x3FU));
        *s += 2;
    } else {
        *s += 1;
    }
    return c;
}

static uint16_t ancho(const char *s, const gfx2_font_t *f)
{
    uint16_t w = 0U;

    while (*s != '\0') {
        const gfx2_glyph_t *g = glifo(f, utf8(&s));

        if (g != 0) { w = (uint16_t)(w + g->adv); }
    }
    return w;
}

static void tira_llena(rgb_t c, uint16_t h)
{
    for (uint32_t i = 0U; i < (uint32_t)PANT_W * h; i++) {
        s_tira[3U * i] = c.r; s_tira[3U * i + 1U] = c.g; s_tira[3U * i + 2U] = c.b;
    }
}

static uint8_t mezcla(uint8_t f, uint8_t t, uint8_t a)
{
    return (uint8_t)(((uint32_t)f * (15U - a) + (uint32_t)t * a) / 15U);
}

/* A line of text into the strip at x (or centred, x = 0xFFFF), blended over
 * the background colour; then the strip to the panel at y. */
static void linea(uint16_t y, uint16_t x, const char *s, const gfx2_font_t *f,
                  rgb_t tinta, rgb_t fondo)
{
    uint16_t h = (uint16_t)f->line_h;

    if (h > TIRA_H) { h = TIRA_H; }
    tira_llena(fondo, h);
    if (x == 0xFFFFU) {
        uint16_t w = ancho(s, f);

        x = (w < PANT_W) ? (uint16_t)((PANT_W - w) / 2U) : 0U;
    }
    while (*s != '\0') {
        const gfx2_glyph_t *g = glifo(f, utf8(&s));
        uint32_t paso;

        if (g == 0) { g = glifo(f, (uint16_t)'?'); }
        if (g == 0) { continue; }
        paso = ((uint32_t)g->w + 1U) >> 1;
        for (uint16_t fil = 0U; fil < g->h; fil++) {
            int32_t yy = (int32_t)g->by + fil;

            if (yy < 0 || yy >= (int32_t)h) { continue; }
            for (uint16_t col = 0U; col < g->w; col++) {
                int32_t  xx = (int32_t)x + g->bx + col;
                uint8_t  a;
                uint8_t *p;

                if (xx < 0 || xx >= (int32_t)PANT_W) { continue; }
                a = (col & 1U) ? (uint8_t)(f->bitmap[g->off + fil * paso + (col >> 1)] & 0x0FU)
                               : (uint8_t)(f->bitmap[g->off + fil * paso + (col >> 1)] >> 4);
                if (a == 0U) { continue; }
                p = &s_tira[3U * ((uint32_t)yy * PANT_W + (uint32_t)xx)];
                p[0] = mezcla(fondo.r, tinta.r, a);
                p[1] = mezcla(fondo.g, tinta.g, a);
                p[2] = mezcla(fondo.b, tinta.b, a);
            }
        }
        x = (uint16_t)(x + g->adv);
        if (x >= PANT_W) { break; }
    }
    ili9488_blit(0U, y, PANT_W, h, s_tira);
}

#define Y_TITULO    18U
#define Y_TEXTO     84U
#define PASO_TEXTO  30U
#define Y_ESTADO    264U

static void pantalla(uint8_t con_usb)
{
    ili9488_fill_rect(0U, 0U, PANT_W, PANT_H, k_fondo.r, k_fondo.g, k_fondo.b);
    ili9488_fill_rect(0U, 0U, PANT_W, 64U, k_barra.r, k_barra.g, k_barra.b);
    linea(Y_TITULO, 0xFFFFU, tr("DISCO USB", "USB DISK"), &font_ui_18b, k_acento, k_barra);
    linea(Y_TEXTO, 20U, tr("La radio es un disco USB. Conéctala al PC.",
                           "The radio is a USB disk. Connect it to the PC."),
          &font_ui_14b, k_texto, k_fondo);
    linea(Y_TEXTO + PASO_TEXTO, 20U,
          tr("Copia UPDATE.BIN y expulsa el disco: se instala solo.",
             "Copy UPDATE.BIN and eject the disk: it installs itself."),
          &font_ui_14b, k_texto, k_fondo);
    linea(Y_TEXTO + 2U * PASO_TEXTO, 20U,
          tr("Pulsa una rueda para salir sin cambiar nada.",
             "Press a knob to leave without changing anything."),
          &font_ui_14b, k_suave, k_fondo);
    linea(Y_TEXTO + 3U * PASO_TEXTO, 20U,
          tr("Mantén el botón de encendido 3 s para apagar.",
             "Hold the power button 3 s to switch off."),
          &font_ui_14b, k_suave, k_fondo);
    if (!con_usb) {
        linea(Y_ESTADO, 20U, tr("Sin USB: el reloj de 48 MHz no arranca.",
                                "No USB: the 48 MHz clock does not start."),
              &font_ui_14b, k_ambar, k_fondo);
    }
}

static void estado(const char *t, rgb_t c)
{
    linea(Y_ESTADO, 20U, t, &font_ui_14b, c, k_fondo);
}

/* a number into o, in decimal */
static void num_txt(char *o, uint32_t v)
{
    char d[12];
    uint32_t k = 0U, i = 0U;

    do { d[k++] = (char)('0' + v % 10U); v /= 10U; } while (v != 0U && k < sizeof d);
    while (k > 0U) { o[i++] = d[--k]; }
    o[i] = '\0';
}

/* ------------------------------------------------------------------ */

static void __attribute__((noreturn)) reinicia(void)
{
    RCC->APB4ENR |= RCC_APB4ENR_RTCAPBEN;
    (void)RCC->APB4ENR;
    PWR->CR1 |= PWR_CR1_DBP;
    RTC->BKP4R = CARGA_MARCA_ON;        /* back on by itself (boot.c) */
    NVIC_SystemReset();
    for (;;) { }
}

void cargador_disco(void)
{
    settings_t s;
    uint8_t    con_usb, soltado = 0U, pulsado = 0U;
    uint32_t   t_pot = 0U, t_mira = 0U, t_estado = 0U;
    uint32_t   lee0 = 0xFFFFFFFFU, esc0 = 0xFFFFFFFFU, est0 = 0xFFU;

    /* The language the radio is set to (the FRAM's settings record). */
    if (settings_load(&s) && (s.aj_idioma == 1U || s.aj_idioma == 2U)) {
        idioma_pon((uint8_t)(s.aj_idioma - 1U));
    }

    /* The panel: SPI3 at per_ck / 8 = 8 MHz, the backlight on. */
    spi3_init(SPI3_DIV8);
    ili9488_init(ILI9488_FMT_18BIT);
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOBEN;
    (void)RCC->AHB4ENR;
    GPIOB->BSRR  = (1UL << 8U);
    GPIOB->MODER = (GPIOB->MODER & ~(3UL << 16U)) | (1UL << 16U);

    /* The disk (spi_flash_init() was done by cargador_main.c), its size
     * asked here and not first from the USB interrupt. */
    (void)disco_bloques();

    con_usb = hse_on();
    if (con_usb) {
        uint32_t err0 = usb_h7_errores();

        usb_gpio_config();
        usb_rcu_config();
        con_usb = (uint8_t)(usb_h7_errores() == err0);
    }
    pantalla(con_usb);
    if (con_usb) {
        usb_timer_init();
        usbd_init(&s_usb, USB_CORE_ENUM_FS, &msc_desc, &msc_class);
        usb_intr_config();
    }

    for (;;) {
        uint32_t now = ms_ahora();

        /* the PC's Eject: the next start installs what it left */
        if (con_usb && s_usb.dev.class_data[USBD_MSC_INTERFACE] != 0) {
            usbd_msc_handler *m = (usbd_msc_handler *)s_usb.dev.class_data[USBD_MSC_INTERFACE];

            if (m->scsi_disk_pop != 0U && m->bbb_state == (uint8_t)BBB_IDLE) {
                estado(tr("Expulsado: la radio arranca.", "Ejected: the radio starts."), k_acento);
                board_delay_ms(400U);
                reinicia();
            }
        }

        /* the knobs, ten times a second: wait for the gesture's knob to be
         * let go, then a press and its release leaves */
        if ((uint32_t)(now - t_mira) >= 100U) {
            uint8_t b = boot_botones();

            t_mira = now;
            if (!soltado) { if (b == 0U) { soltado = 1U; } }
            else if (b != 0U) { pulsado = 1U; }
            else if (pulsado) {
                estado(tr("Saliendo: la radio arranca.", "Leaving: the radio starts."), k_acento);
                board_delay_ms(400U);
                reinicia();
            }
        }

        /* the power button held: off */
        if (boot_power_key()) {
            if (t_pot == 0U) { t_pot = now | 1U; }
            else if ((uint32_t)(now - t_pot) >= BOOT_POWER_OFF_MS) {
                ili9488_fill_rect(0U, 0U, PANT_W, PANT_H, 0U, 0U, 0U);
                while (boot_power_key()) { }
                boot_standby();
            }
        } else {
            t_pot = 0U;
        }

        /* what the PC is doing, when it changes (twice a second at most) */
        if (con_usb && (uint32_t)(now - t_estado) >= 500U) {
            uint8_t e = s_usb.dev.cur_status;

            t_estado = now;
            if (e != est0 || g_msc_lee != lee0 || g_msc_escribe != esc0) {
                char t[64], n[12];
                uint32_t i = 0U;
                const char *a;

                est0 = e; lee0 = g_msc_lee; esc0 = g_msc_escribe;
                if (e != (uint8_t)USBD_CONFIGURED) {
                    estado(tr("Esperando al PC...", "Waiting for the PC..."), k_suave);
                    continue;
                }
                a = tr("Con el PC: ", "With the PC: ");
                while (*a) { t[i++] = *a++; }
                num_txt(n, g_msc_lee);
                for (a = n; *a; ) { t[i++] = *a++; }
                a = tr(" lecturas, ", " reads, ");
                while (*a) { t[i++] = *a++; }
                num_txt(n, g_msc_escribe);
                for (a = n; *a; ) { t[i++] = *a++; }
                a = tr(" escrituras", " writes");
                while (*a && i < sizeof t - 1U) { t[i++] = *a++; }
                t[i] = '\0';
                estado(t, k_texto);
            }
        }
    }
}
