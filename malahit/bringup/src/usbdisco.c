#include <string.h>

#include "stm32h7xx.h"
#include "board.h"
#include "clock.h"
#include "console.h"
#include "fram.h"
#include "usbdisco.h"
#include "guarda.h"
#include "recoloca.h"
#include "menus.h"
#include "spi_flash.h"
#include "disco.h"
#include "sai1.h"           /* what the codec plays, for the PC's sound card */

/* GigaDevice's library, as upstream carries it (usb/), compiled with
 * compat/usb_malahit.h forced in - this file too, for its types. */
#include "drv_usb_hw.h"
#include "drv_usb_dev.h"
#include "drv_usbd_int.h"
#include "usbd_core.h"
#include "usbd_msc_core.h"
#include "usbd_msc_bbb.h"   /* the class's state: a command in flight, the PC's eject */
#include "usb_cdc.h"        /* ../../User - upstream: the serial port, the audio */
#include "usb_cdc_desc.h"   /*   and the composite descriptor (USB_CDC_DISCO) */

/* boot/disco_msc.c's counters (it says what they are for). */
extern volatile uint32_t g_msc_lee, g_msc_escribe, g_msc_bloque, g_msc_fallo;

/*
 * THE COMPOSITE DEVICE - step 83, 29/11/2026. Until step 82 this file
 * started a USB disk and nothing else (step 60). Now the USB device is
 * upstream's application's - its serial port with the Kenwood CAT and its
 * audio, User/usb_cdc.c, whose core driver g_usb_cdc this file serves -
 * with the disk as a fifth interface (usb_cdc_desc.h, USB_CDC_DISCO), so
 * the three work at once. The device starts once and stays (the PC sees
 * the serial port and the sound card whenever the cable is in); the DISK
 * is a medium inside it, a card in a reader: in (usbdisco_abre()) the PC
 * has it and the radio writes nothing to it, as before; out
 * (usbdisco_cierra(), or the PC's eject) the PC sees a drive with no
 * medium and the radio has its volume back.
 */
extern usb_core_driver   g_usb_cdc;     /* User/usb_cdc.c */
extern usb_class_core *const usb_cdc_clase_propia;
static volatile uint8_t  s_activo;      /* the medium is in */
static uint32_t          s_errores;     /* clock steps that timed out */

#define WAIT_LIMIT  2000000U

static void espera(volatile uint32_t *reg, uint32_t mask, uint32_t want)
{
    for (uint32_t n = WAIT_LIMIT; n != 0U; n--) {
        if ((*reg & mask) == want) { return; }
    }
    s_errores++;
}

/* ------------------------------------------------------------------ */
/* drv_usb_hw.h - the four calls upstream's boot/usb_hw.c makes on the  */
/* GD32, and the two delays the library calls.                         */
/* ------------------------------------------------------------------ */

/*
 * 48 MHz from PLL3, the one PLL nothing else uses (PLL1 is the core and
 * the SPIs, PLL2 the codec's MCLK, sai1.c). Its reference is HSE like
 * PLL1's - PLLSRC is shared - so the same division: 22 MHz / 11 = 2 MHz,
 * the 1-2 MHz input range (clock.c says why exactly 2 belongs there),
 * x 240 = 480 MHz on the wide VCO, / 10 = 48 MHz on Q. The crystal's
 * -11 ppm (SIGUIENTE.md) is far inside USB full speed's 2500.
 *
 * Then the USB's own supply detector (VDD33USB, PWR_CR3.USB33DEN) - the
 * PHY stays off until it says ready - and the core's clock. Its ULPI
 * clock's sleep enable is cleared: there is no ULPI PHY, and with that
 * bit set an FS core stops when the CPU sleeps (ST's examples clear it).
 */
void usb_rcu_config(void)
{
    RCC->CR &= ~RCC_CR_PLL3ON;
    espera(&RCC->CR, RCC_CR_PLL3RDY, 0U);

    RCC->PLLCKSELR = (RCC->PLLCKSELR & ~RCC_PLLCKSELR_DIVM3_Msk)
                   | (11U << RCC_PLLCKSELR_DIVM3_Pos);
    RCC->PLLCFGR = (RCC->PLLCFGR & ~(RCC_PLLCFGR_PLL3RGE_Msk
                                     | RCC_PLLCFGR_PLL3VCOSEL
                                     | RCC_PLLCFGR_PLL3FRACEN
                                     | RCC_PLLCFGR_DIVP3EN
                                     | RCC_PLLCFGR_DIVQ3EN
                                     | RCC_PLLCFGR_DIVR3EN))
                 | RCC_PLLCFGR_DIVQ3EN;
    /* Every field "value minus one"; P and R are off, set legal anyway. */
    RCC->PLL3DIVR = ((240U - 1U) << RCC_PLL3DIVR_N3_Pos)
                  | ((2U - 1U)   << RCC_PLL3DIVR_P3_Pos)
                  | ((10U - 1U)  << RCC_PLL3DIVR_Q3_Pos)
                  | ((2U - 1U)   << RCC_PLL3DIVR_R3_Pos);
    RCC->CR |= RCC_CR_PLL3ON;
    espera(&RCC->CR, RCC_CR_PLL3RDY, RCC_CR_PLL3RDY);

    /* USBSEL = 10: pll3_q_ck. */
    RCC->D2CCIP2R = (RCC->D2CCIP2R & ~RCC_D2CCIP2R_USBSEL_Msk)
                  | (2U << RCC_D2CCIP2R_USBSEL_Pos);

    PWR->CR3 |= PWR_CR3_USB33DEN;
    espera(&PWR->CR3, PWR_CR3_USB33RDY, PWR_CR3_USB33RDY);

    RCC->AHB1LPENR &= ~RCC_AHB1LPENR_USB2OTGFSULPILPEN;
    RCC->AHB1ENR   |= RCC_AHB1ENR_USB2OTGFSEN;
    (void)RCC->AHB1ENR;
}

/* PA11 = D-, PA12 = D+, AF10. AFR before MODER (fram.c's lesson). PA9
 * (VBUS through JP2) and PA10 (ID) are left alone. */
void usb_gpio_config(void)
{
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOAEN;
    (void)RCC->AHB4ENR;

    for (uint32_t pin = 11U; pin <= 12U; pin++) {
        GPIOA->AFR[1]  = (GPIOA->AFR[1] & ~(0xFUL << ((pin - 8U) * 4U)))
                       | (10UL << ((pin - 8U) * 4U));
        GPIOA->OTYPER &= ~(1UL << pin);
        GPIOA->OSPEEDR = (GPIOA->OSPEEDR & ~(3UL << (pin * 2U)))
                       | (3UL << (pin * 2U));
        GPIOA->PUPDR  &= ~(3UL << (pin * 2U));
        GPIOA->MODER   = (GPIOA->MODER & ~(3UL << (pin * 2U)))
                       | (2UL << (pin * 2U));
    }
}

/* Upstream's GD32 runs its delays off TIMER2; here SysTick already
 * counts cycles (board_cycles()). Nothing to set up. */
void usb_timer_init(void)
{
}

/*
 * TWO PRIORITIES, SINCE STEP 83.
 *
 * Until then the USB interrupt was the lowest there is, because the disk
 * reads and writes the flash inside it - a 4 kB write is ~70 ms (an erase
 * and sixteen pages) - and nothing else may wait for that. But the device
 * now also carries the audio, an isochronous endpoint that must be fed
 * every millisecond, and the block hook (the audio DMA's interrupt,
 * priority 1) runs 12 ms in a row every 42.7 ms: under it the USB missed
 * a dozen frames at a time, the library's chain of "a frame went, queue
 * the next" broke, and the PC recorded nothing.
 *
 * So the USB interrupt goes to the TOP (0, with the console's and the
 * panel's, both short): the serial port, the audio, the control requests
 * - all short. And the disk's slow half - everything the mass-storage
 * class does when its endpoint completes, the flash included - is pended
 * to an interrupt of its own at the BOTTOM: CEC's vector, IRQ 94, which
 * this board has no use for (no HDMI). See usbdisco_lento().
 */
#define USB_LENTO_IRQn   CEC_IRQn

void usb_intr_config(void)
{
    NVIC_SetPriority(USB_LENTO_IRQn, (1UL << __NVIC_PRIO_BITS) - 1UL);
    NVIC_ClearPendingIRQ(USB_LENTO_IRQn);
    NVIC_EnableIRQ(USB_LENTO_IRQn);

    NVIC_SetPriority(OTG_FS_IRQn, 0U);
    NVIC_ClearPendingIRQ(OTG_FS_IRQn);
    NVIC_EnableIRQ(OTG_FS_IRQn);
}

static void espera_us(uint32_t us)
{
    uint64_t t0  = board_cycles();
    uint64_t len = (uint64_t)us * (clock_sysclk_hz / 1000000U);

    /* Bounded as spi_nor_delay_us() is: board_cycles() wants SysTick,
     * which does preempt this interrupt - but a bound costs nothing. */
    for (uint32_t n = us * 64U + 64U; n != 0U; n--) {
        if (board_cycles() - t0 >= len) { break; }
    }
}

void usb_udelay(const uint32_t usec)
{
    espera_us(usec);
}

void usb_mdelay(const uint32_t msec)
{
    for (uint32_t i = 0U; i < msec; i++) { espera_us(1000U); }
}

/* compat/usb_malahit.h, USB_MODO_ESPERA: device mode forced, wait until
 * the core is in it (GINTSTS.CMOD = 0) - up to 50 ms, as ST's driver. */
static uint32_t s_modo_ms = 0xFFFFFFFFU;

void usbdisco_espera_modo(volatile uint32_t *gintsts)
{
    for (uint32_t ms = 0U; ms <= 50U; ms++) {
        if ((*gintsts & 1U) == 0U) { s_modo_ms = ms; return; }
        usb_mdelay(1U);
    }
    s_modo_ms = 0xFFFFFFFFU;
    s_errores++;
}

/* The vector is User/usb_cdc.c's handler under this name (usbd_conf.h,
 * USB_CDC_IRQ): it counts and calls usbd_isr(&g_usb_cdc). */

/* compat/usb_malahit.h: reached only with low_power set, which it is
 * not (usb_conf.h, USBFS_LOW_POWER 0). Said once, and nothing done. */
void pmu_to_deepsleepmode(uint32_t ldo, uint32_t lowdrive, uint8_t cmd)
{
    static uint8_t dicho;

    (void)ldo; (void)lowdrive; (void)cmd;
    if (!dicho) {
        dicho = 1U;
        console_printf("usb: the library asked for deep sleep - ignored\n");
    }
}

/* ------------------------------------------------------------------ */
/* The composite class: upstream's serial port and audio, and the disk */
/* ------------------------------------------------------------------ */

_Static_assert(USB_MSC_EP_IN == MSC_IN_EP && USB_MSC_EP_OUT == MSC_OUT_EP
               && USB_MSC_ITF == USBD_MSC_INTERFACE,
               "the disk's interface and endpoints: usb_cdc_desc.h and usbd_conf.h agree");

/* The disk's endpoints, both directions: the class gets ep_num without
 * the direction bit (usbd_transc.c). */
static uint8_t es_del_disco(uint8_t ep)
{
    return (uint8_t)((ep & 0x7FU) == (USB_MSC_EP_IN & 0x7FU));
}

static uint8_t comp_init(usb_dev *udev, uint8_t cfg)
{
    (void)usb_cdc_clase_propia->init(udev, cfg);
    return msc_class.init(udev, cfg);
}

static uint8_t comp_deinit(usb_dev *udev, uint8_t cfg)
{
    (void)usb_cdc_clase_propia->deinit(udev, cfg);
    return msc_class.deinit(udev, cfg);
}

/*
 * Who a request is for. To an interface: the disk's is number 4 (its two
 * class requests, Get Max LUN and the Bulk-Only reset), the rest are the
 * serial port's and the audio's. To an endpoint: a CLEAR_FEATURE on one
 * of the disk's two (the library sends it to the class after clearing the
 * stall - the Bulk-Only recovery needs it), else upstream's class (the
 * audio endpoint's sampling rate).
 */
static uint8_t comp_req(usb_dev *udev, usb_req *req)
{
    uint8_t recp = (uint8_t)(req->bmRequestType & 0x1FU);

    if (recp == 0x01U && (uint8_t)(req->wIndex & 0xFFU) == USB_MSC_ITF) {
        return msc_class.req_proc(udev, req);
    }
    if (recp == 0x02U && es_del_disco((uint8_t)(req->wIndex & 0xFFU))) {
        return msc_class.req_proc(udev, req);
    }
    return usb_cdc_clase_propia->req_proc(udev, req);
}

static uint8_t comp_set_intf(usb_dev *udev, usb_req *req)
{
    return usb_cdc_clase_propia->set_intf(udev, req);   /* the audio's alternate setting */
}

/*
 * THE DISK'S SLOW HALF, PENDED (usb_intr_config() says why). A transfer on
 * the disk's endpoints completing is all the USB interrupt sees of it:
 * which direction, noted, and the low interrupt pended. That one runs the
 * class - the Bulk-Only state machine, SCSI, disco_msc.c and the flash -
 * with the USB interrupt MASKED, because the library's state and the
 * endpoint registers (DIEPFEINTEN is read-modified-written from both
 * sides) want one context at a time; and UNMASKED around the flash itself
 * (usbdisco_suelta()/retoma(), disco_msc.c's DISCO_MSC_SUELTA/RETOMA),
 * which is where the 70 ms are - the disk's endpoints are idle then, the
 * host waiting, so the serial port and the audio go on. The disk's two
 * class requests (Get Max LUN, the reset) stay in the USB interrupt:
 * short, and rare.
 */
static volatile uint8_t  s_msc_in, s_msc_out;
static volatile uint32_t s_msc_lentos;          /* times the slow half ran */

static uint8_t comp_in(usb_dev *udev, uint8_t ep)
{
    if (es_del_disco(ep)) {
        s_msc_in = 1U;
        NVIC_SetPendingIRQ(USB_LENTO_IRQn);
        return USBD_OK;
    }
    return usb_cdc_clase_propia->data_in(udev, ep);
}

static uint8_t comp_out(usb_dev *udev, uint8_t ep)
{
    if (es_del_disco(ep)) {
        s_msc_out = 1U;
        NVIC_SetPendingIRQ(USB_LENTO_IRQn);
        return USBD_OK;
    }
    return usb_cdc_clase_propia->data_out(udev, ep);
}

void CEC_IRQHandler(void)
{
    s_msc_lentos++;
    NVIC_DisableIRQ(OTG_FS_IRQn);
    while (s_msc_out || s_msc_in) {
        if (s_msc_out) { s_msc_out = 0U; (void)msc_class.data_out(&g_usb_cdc, USB_MSC_EP_OUT & 0x7FU); }
        if (s_msc_in)  { s_msc_in = 0U;  (void)msc_class.data_in(&g_usb_cdc, USB_MSC_EP_IN & 0x7FU); }
    }
    NVIC_EnableIRQ(OTG_FS_IRQn);
}

/* disco_msc.c's hooks around the flash (usbd_conf.h) - only ever reached
 * from the handler above. */
void usbdisco_suelta(void) { NVIC_EnableIRQ(OTG_FS_IRQn); }
void usbdisco_retoma(void) { NVIC_DisableIRQ(OTG_FS_IRQn); }

/*
 * THE PC'S SOUND CARD, FED ON THE USB'S START OF FRAME - step 83. Upstream
 * taps its I2S sink; here that sink runs sixteen times in a row inside
 * the block hook, 42.7 ms of audio in 12 ms (src/demod.c says what that
 * did). So once a millisecond - the start of frame, in the USB interrupt,
 * which now preempts the hook - what the codec's stream has PLAYED since
 * the last one is handed to upstream's usb_cdc_audio(): the speaker's
 * samples, at the codec's 192 kHz, in four-frame steps (it takes one in
 * four, and the phase must carry from one millisecond to the next). The
 * audio follows the codec's crystal, and the endpoint, asynchronous,
 * sends what has come (upstream's audio_manda()). Not upstream's: this
 * radio's volume is the codec's, after these samples, so the PC's level
 * does not follow the knob (nor the speaker's mute).
 */
static uint32_t s_aud_pos;              /* the ring's half-word the PC's copy has reached */

#define AUD_CODEC_HZ   192000U          /* sai1.c: every mode */
#define AUD_PASO_HW    8U               /* four stereo frames, in half-words */

static uint8_t comp_sof(usb_dev *udev)
{
    uint32_t        total, pos, n;
    const int16_t  *r = sai1_tx_anillo(&total);

    (void)udev;
    if (total == 0U) { return USBD_OK; }
    pos = sai1_tx_pos();
    if (!usb_cdc_audio_on()) {
        s_aud_pos = pos - (pos % AUD_PASO_HW);  /* kept in step: a start begins now */
        return USBD_OK;
    }
    n = (pos + total - s_aud_pos) % total;
    n -= n % AUD_PASO_HW;
    if (n == 0U || n > total / 2U) { return USBD_OK; } /* nothing, or lost track: catch up next time */
    if (s_aud_pos + n > total) {
        uint32_t a = total - s_aud_pos;

        usb_cdc_audio(&r[s_aud_pos], a / 2U, AUD_CODEC_HZ);
        usb_cdc_audio(r, (n - a) / 2U, AUD_CODEC_HZ);
    } else {
        usb_cdc_audio(&r[s_aud_pos], n / 2U, AUD_CODEC_HZ);
    }
    s_aud_pos = (s_aud_pos + n) % total;
    return USBD_OK;
}

/*
 * AN AUDIO FRAME MISSED. The packet queued for a frame that has gone by
 * stays armed for it, and the core says so at the end of the frame
 * ("incomplete isochronous IN"); upstream's class has no answer to that,
 * and then no frame ever completes again - the chain stops for good. Here
 * the stale packet is taken back (NAK and disable, bounded), its queue
 * flushed, and the next one queued: one frame lost, not the stream. The
 * USB interrupt is masked while the disk's slow half works on its
 * endpoints, so this is how the audio rides over a disk command.
 */
static volatile uint32_t s_iso_perdidos;

static uint8_t comp_iso_incompleto(usb_dev *udev)
{
    uint8_t   ep = (uint8_t)(USB_AUD_EP_IN & 0x7FU);
    usb_erin *e  = udev->regs.er_in[ep];

    if (usb_cdc_audio_on() && (e->DIEPCTL & DEPCTL_EPEN)) {
        s_iso_perdidos++;                       /* a packet really taken back */
        e->DIEPCTL |= DEPCTL_SNAK | DEPCTL_EPD;
        for (uint32_t n = 20000U; n != 0U && (e->DIEPCTL & DEPCTL_EPEN); n--) { }
        e->DIEPINTF = DIEPINTF_EPDIS;
        (void)usb_txfifo_flush(&udev->regs, ep);
        (void)usb_cdc_clase_propia->data_in(udev, ep);  /* audio_manda(): the next frame */
    }
    return USBD_OK;
}

static usb_class_core s_comp = {
    .init     = comp_init,
    .deinit   = comp_deinit,
    .req_proc = comp_req,
    .set_intf = comp_set_intf,
    .data_in  = comp_in,
    .data_out = comp_out,
    .SOF      = comp_sof,
    .incomplete_isoc_in = comp_iso_incompleto
};

/* usbd_conf.h's hooks into User/usb_cdc.c */
void *usbdisco_clase(void) { return &s_comp; }

/*
 * The 48 MHz and the pins, as the disk's start did (step 60): the clock
 * and the PHY's supply checked first, because the library's waits have no
 * way out without them - a radio with no USB is better than one stuck in
 * usbd_init().
 */
unsigned char usbdisco_reloj(void)
{
    uint32_t err0 = s_errores;

    usb_gpio_config();
    usb_rcu_config();
    if (s_errores != err0) {
        console_printf("usb: not started - PLL3 %s, USB supply %s\n",
                       (RCC->CR & RCC_CR_PLL3RDY) ? "locked" : "NOT LOCKED",
                       (PWR->CR3 & PWR_CR3_USB33RDY) ? "ready" : "NOT READY");
        RCC->AHB1ENR &= ~RCC_AHB1ENR_USB2OTGFSEN;
        RCC->CR      &= ~RCC_CR_PLL3ON;
        GPIOA->MODER |= (3UL << (11U * 2U)) | (3UL << (12U * 2U));
        return 0U;
    }
    usb_timer_init();
    s_modo_ms = 0xFFFFFFFFU;
    return 1U;
}

/* ------------------------------------------------------------------ */
/* The device, and the disk inside it                                  */
/* ------------------------------------------------------------------ */

static usbd_msc_handler *msc_estado(void)
{
    return (usbd_msc_handler *)g_usb_cdc.dev.class_data[USBD_MSC_INTERFACE];
}

uint8_t usbdisco_activo(void) { return s_activo; }

/* disco_msc.c's DISCO_MSC_DENTRO (usbd_conf.h), from the USB interrupt */
uint8_t usbdisco_dentro(void) { return s_activo; }

uint8_t usbdisco_con_pc(void)
{
    return (s_activo && g_usb_cdc.dev.cur_status == (uint8_t)USBD_CONFIGURED)
           ? 1U : 0U;
}

uint8_t usbdisco_usb(void) { return usb_cdc_encendido(); }

/*
 * THE DEVICE ON: upstream's usb_cdc_arranca() - its rings, its class
 * (here the composite), usbd_init(), the interrupt; usbd_init() ends
 * connected, D+ pulled up, and the PC enumerates from there. Once: from
 * then on the device stays, and the disk comes and goes inside it.
 *
 * The flash's size first, in the main loop: the disk's class asks for it
 * from the USB interrupt when the PC configures the device (disco_msc.c,
 * ini()), and spi_flash_capacidad() reads the chip only the first time.
 */
static uint8_t s_fallo;                 /* the clock did not come: no USB */

uint8_t usbdisco_fallo(void) { return s_fallo; }

__attribute__((noinline)) void usbdisco_arranca(void)
{
    if (usb_cdc_encendido()) {
        if (usb_cdc_parado()) { (void)usb_cdc_arranca(); }  /* unplugged by hand: back */
        return;
    }
    (void)disco_bloques();
    if (!usb_cdc_arranca()) { s_fallo = 1U; return; }
    s_fallo = 0U;

    console_printf("usb: on - serial port (CAT), audio and the disk (%s), "
                   "device mode after %d ms, waits timed out %u\n",
                   s_activo ? "in" : "out", (int32_t)s_modo_ms, s_errores);

    /* What the 26/11 failure looked like, said if it ever comes back:
     * the speed (DCFG 1:0 = 11, the internal FS PHY) or the connect
     * (DCTL.SDIS clear) not taken. */
    if ((g_usb_cdc.regs.dr->DCFG & 3U) != 3U || (g_usb_cdc.regs.dr->DCTL & 2U) != 0U) {
        console_printf("usb: *** DCFG %08x DCTL %08x - the core dropped the "
                       "library's setup; the PC will not see the radio ***\n",
                       g_usb_cdc.regs.dr->DCFG, g_usb_cdc.regs.dr->DCTL);
    }
}

/*
 * THE DISK IN: the PC gets the volume. Its next TEST UNIT READY says
 * ready, which a PC polling a removable drive reads as a medium put in
 * (Linux every 2 s, udev's default; Windows about every second). From
 * here the disk's slow interrupt reads and writes the SPI flash, which
 * shares SPI2 with the FRAM: fram_bus_irq() masks it around every FRAM
 * and flash transaction of the main loop - the slow half only, so the
 * serial port and the audio are never held up by the FRAM.
 */
__attribute__((noinline)) void usbdisco_abre(void)
{
    if (s_activo) { return; }
    if (recoloca_obra()) {
        /* step 71: a chart half rewritten cannot be handed over - its
         * dozen seconds first */
        console_printf("usb: not now - a chart is being re-aligned\n");
        return;
    }

    guarda_suelta();        /* step 66: no file of ours open under the PC */
    usbdisco_arranca();
    if (!usb_cdc_encendido()) { return; }

    g_msc_lee = g_msc_escribe = g_msc_bloque = g_msc_fallo = 0U;
    if (msc_estado() != 0) { msc_estado()->scsi_disk_pop = 0U; }
    fram_bus_irq((int32_t)USB_LENTO_IRQn);   /* the flash's user is the slow half now */
    s_activo = 1U;
    console_printf("usb: disk in - %u blocks of 512 (%u kB), the PC has it\n",
                   disco_bloques(), disco_bloques() / 2U);
}

/*
 * THE DISK OUT: not ready again for the PC. A command half way through -
 * a 4 kB write arrives as 64 packets, each its own interrupt, and the
 * library checks "ready" only at a command's start - is let finish first
 * (bounded, 300 ms). Then the volume is the radio's again: everything it
 * knew of it forgotten, the files the PC may have changed looked at again.
 * Eject on the PC first, or its unflushed writes are lost.
 */
__attribute__((noinline)) void usbdisco_cierra(void)
{
    uint32_t t0;

    if (!s_activo) { return; }

    s_activo = 0U;
    t0 = board_millis();
    while (msc_estado() != 0 && msc_estado()->bbb_state != (uint8_t)BBB_IDLE
           && (board_millis() - t0) < 300U) { }
    fram_bus_irq(-1);

    /* The PC may have changed anything on the volume. */
    spi_flash_geo_olvida();
    menu_actualiza_olvida();            /* UPDATE.BIN looked at again (step 75) */

    console_printf("usb: disk out - %u reads, %u writes, %u failed\n",
                   g_msc_lee, g_msc_escribe, g_msc_fallo);
    if (spi_flash_fichero_hay("UPDATE  ", "BIN")) {
        console_printf("usb: UPDATE.BIN is on the disk - Settings > Device > "
                       "Update, or the next power-on installs it (step 75)\n");
    }
    if (spi_flash_fichero_hay("BD      ", "BIN")) {
        console_printf("usb: BD.BIN is on the disk - restart the radio to "
                       "load it (src/bd.c)\n");
    }
    /* MEM.CSV again (step 67): the PC may have edited it, or deleted it.
     * Upstream reads it at boot, and its disk is only the PC's with the
     * firmware not running - so here the boot's read comes now. */
    menu_mem_init();
}

/*
 * Once a pass of the main loop: upstream's usb_cdc_poll() - what the PC
 * sent, through the CAT, and the answers back - and the PC's eject. An
 * "Eject" on the PC is a SCSI START STOP UNIT, which the library notes
 * (scsi_disk_pop): the PC has let the disk go, so the radio takes it back
 * - the same as Settings > Device > USB disk, without the walk to it.
 */
void usbdisco_poll(void)
{
    usbd_msc_handler *m;

    if (!usb_cdc_encendido()) { return; }
    usb_cdc_poll();
    m = msc_estado();
    if (s_activo && m != 0 && m->scsi_disk_pop != 0U && m->bbb_state == (uint8_t)BBB_IDLE) {
        m->scsi_disk_pop = 0U;
        console_printf("usb: the PC ejected the disk\n");
        usbdisco_cierra();             /* the Device page's cell follows (menus.c, live) */
    }
}

__attribute__((noinline)) void usbdisco_report(void)
{
    if (!usb_cdc_encendido()) {
        console_printf("usb: off\n");
        return;
    }
    console_printf("usb: %u interrupts, state %u, disk %s, %u reads %u writes "
                   "%u failed, last block %u, audio %s (%u gaps, %u frames missed), "
                   "%u lost, disk slow half %u; "
                   "GOTGCTL %08x GCCFG %08x DSTS %08x\n",
                   usb_cdc_isrs(), (uint32_t)g_usb_cdc.dev.cur_status,
                   s_activo ? "in" : "out", g_msc_lee, g_msc_escribe,
                   g_msc_fallo, g_msc_bloque, usb_cdc_audio_on() ? "on" : "off",
                   usb_cdc_huecos(), s_iso_perdidos, usb_cdc_perdidos(), s_msc_lentos,
                   g_usb_cdc.regs.gr->GOTGCS, g_usb_cdc.regs.gr->GCCFG,
                   g_usb_cdc.regs.dr->DSTAT);
}
