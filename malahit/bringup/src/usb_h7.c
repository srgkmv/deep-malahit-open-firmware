/*
 * THE USB'S HARDWARE ON THIS BOARD - out of src/usbdisco.c at step 84, so
 * that the bootloader's recovery disk (cargador/cargador_disco.c) and the
 * application's composite device (src/usbdisco.c) drive the same
 * STM32H743 OTG_FS the same way: what GigaDevice's library asks of a
 * board (drv_usb_hw.h - the clock, the pins, its delays) and the two
 * hooks compat/usb_malahit.h sends here (device mode, deep sleep).
 *
 * Not here: usb_intr_config(), which differs - the application runs two
 * priorities (usbdisco.c says why), the bootloader one.
 *
 * PLL3 takes HSE through PLLSRC, which all three PLLs share: the
 * application's clock.c sets it; the bootloader, on HSI, sets it itself
 * before calling usb_rcu_config().
 */
#include <stdint.h>

#include "stm32h7xx.h"
#include "board.h"
#include "clock.h"
#include "usb_h7.h"

/* GigaDevice's library, as upstream carries it, compiled with
 * compat/usb_malahit.h forced in - this file too, for its types. */
#include "drv_usb_hw.h"

static uint32_t s_errores;              /* clock steps that timed out */
static uint32_t s_sueno;                /* the library asked for deep sleep */

uint32_t usb_h7_errores(void) { return s_errores; }
uint32_t usb_h7_sueno(void)   { return s_sueno; }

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

/* compat/usb_malahit.h: reached only with low_power set, which it is
 * not (usb_conf.h, USBFS_LOW_POWER 0). Counted, and nothing done. */
void pmu_to_deepsleepmode(uint32_t ldo, uint32_t lowdrive, uint8_t cmd)
{
    (void)ldo; (void)lowdrive; (void)cmd;
    s_sueno++;                          /* counted; usb_h7_sueno() */
}

int32_t usb_h7_modo_ms(void) { return (int32_t)s_modo_ms; }
