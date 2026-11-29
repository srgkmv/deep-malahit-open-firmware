/*
 * THE BOOTLOADER - step 75, 28/11/2026, asked by the owner ("as upstream").
 *
 * Upstream's: boot/boot_main.c around User/cargador.c - at every start,
 * an UPDATE.BIN on the disk is copied over the application, the file is
 * deleted, and the application is checked (its header's length and CRC)
 * before it is started. Here in sector 0 of the STM32H743 (128 kB), the
 * application from 0x08020000 (src/carga_mapa.h).
 *
 * WHAT IS UPSTREAM'S, compiled in place: cargador.c - the copy, the
 * erase of only the sectors the image covers, the deletion of the file,
 * the final check - through its carga_fmc_t; spi_flash.c on this board's
 * SPI2 (src/spi_nor.c), as in the application.
 *
 * WHAT IS THIS PORT'S, and why:
 *
 *   - The power button first (src/boot.c, boot_power_check(), and the DFU
 *     gesture after it), because this unit's MCU is powered only while
 *     the button is held until PC6 is up (BOARD.md section 3). The
 *     application then gets a mark in RTC BKP4 (CARGA_MARCA_ON): by the
 *     time it runs the finger may be gone, and it must not go back to
 *     sleep.
 *
 *   - The FILE is checked before anything is erased (src/actualiza.c):
 *     here the USB disk is the application's, so a file that wiped a
 *     working application would leave no way to replace it but DFU.
 *
 *   - With no application to start - nothing there, or a CRC that does
 *     not match, and no good file - the ROM DFU, so dfu-util can put one
 *     there. And a fault here (reading a flash word whose programming a
 *     power cut interrupted is a double ECC error, a bus fault) resets
 *     into a start that does not read the application at all: the file if
 *     there is one, else DFU.
 *
 *   - On HSI, as reset leaves it: the PLLs and HSE are the application's
 *     to start (src/clock.c), and SPI2 runs from per_ck (HSI, 64 MHz).
 *     Everything touched is put back before the jump.
 *
 * The verdict goes to the application in RTC BKP5 (carga_mapa.h), which
 * says it on the console and, if a file was involved, on the screen.
 */
#include <string.h>
#include "stm32h7xx.h"
#include "carga_mapa.h"
#include "cargador.h"       /* ../../User */
#include "spi_flash.h"      /* ../../User */
#include "actualiza.h"      /* ../src */
#include "boot.h"           /* ../src */
#include "fram.h"           /* ../src */
#include "clock.h"          /* ../src - clock_sysclk_hz, for boot.c */
#include "adc.h"            /* ../src - ADC_BTN_*, the knobs (step 84) */
#include "cargador_disco.h" /* the recovery USB disk (step 84) */

#define CARGA_PASO          84U         /* this loader's step (src/info.c shows it) */

/* What the shared files expect of a running firmware. */
uint32_t clock_sysclk_hz = 64000000U;
uint32_t clock_apb1_hz   = 64000000U;

/* ------------------------------------------------------------------ */
/* console: UART7 on PE7/PE8, 115200, polled                           */
/* ------------------------------------------------------------------ */

static void uart_init(void)
{
    RCC->AHB4ENR  |= RCC_AHB4ENR_GPIOEEN;
    RCC->APB1LENR |= RCC_APB1LENR_UART7EN;
    (void)RCC->APB1LENR;
    for (uint32_t pin = 7U; pin <= 8U; pin++) {
        GPIOE->MODER  = (GPIOE->MODER & ~(3UL << (pin * 2U))) | (2UL << (pin * 2U));
        GPIOE->PUPDR  = (GPIOE->PUPDR & ~(3UL << (pin * 2U))) | (1UL << (pin * 2U));
        GPIOE->AFR[pin >> 3U] = (GPIOE->AFR[pin >> 3U] & ~(0xFUL << ((pin & 7U) * 4U)))
                              | (7UL << ((pin & 7U) * 4U));
    }
    UART7->CR1 = 0U;
    UART7->BRR = (64000000U + 57600U) / 115200U;    /* rcc_pclk1 = HSI at reset */
    UART7->CR2 = 0U;
    UART7->CR3 = 0U;
    UART7->CR1 = USART_CR1_TE | USART_CR1_UE;
}

static void dice(const char *s)
{
    while (*s) {
        while (!(UART7->ISR & USART_ISR_TXE_TXFNF)) { }
        UART7->TDR = (uint8_t)*s++;
    }
}

static void dice_hex(uint32_t v)
{
    static const char h[] = "0123456789ABCDEF";
    char b[9];

    for (int i = 7; i >= 0; i--) { b[i] = h[v & 15U]; v >>= 4; }
    b[8] = '\0';
    dice(b);
}

static void dice_dec(uint32_t v)
{
    char b[11];
    int  i = 10;

    b[i] = '\0';
    do { b[--i] = (char)('0' + v % 10U); v /= 10U; } while (v && i > 0);
    dice(&b[i]);
}

static void dice_fin(void)
{
    while (!(UART7->ISR & USART_ISR_TC)) { }
}

/* ------------------------------------------------------------------ */
/* the internal flash, bank 1: upstream's carga_fmc_t                  */
/* ------------------------------------------------------------------ */

/*
 * ERASE AND PROGRAM RUN FROM RAM (.ramfunc goes with .data, into AXI SRAM)
 * with interrupts off: the code that waits for an operation on bank 1
 * must not be fetched from bank 1 while it runs. Bank 1, 256-bit flash
 * words (eight 32-bit writes), x64 parallelism (PSIZE 3) at 3.3 V.
 */
#define RAMFUNC __attribute__((section(".ramfunc"), noinline, long_call))

#define FLASH_LLAVE1    0x45670123UL
#define FLASH_LLAVE2    0xCDEF89ABUL
#define FLASH_ERRORES   (FLASH_SR_WRPERR | FLASH_SR_PGSERR | FLASH_SR_STRBERR \
                       | FLASH_SR_INCERR | FLASH_SR_OPERR | FLASH_SR_RDPERR \
                       | FLASH_SR_RDSERR | FLASH_SR_SNECCERR | FLASH_SR_DBECCERR \
                       | FLASH_SR_CRCRDERR)
#define FLASH_LIMPIA    0x1FEF0000UL    /* every CCR1 clear bit */

static RAMFUNC uint32_t fmc_borra_ram(uint32_t sector)
{
    uint32_t sr;

    FLASH->CCR1 = FLASH_LIMPIA;
    FLASH->CR1  = (FLASH->CR1 & ~(FLASH_CR_PSIZE_Msk | FLASH_CR_SNB_Msk))
                | (3UL << FLASH_CR_PSIZE_Pos) | FLASH_CR_SER | (sector << FLASH_CR_SNB_Pos);
    FLASH->CR1 |= FLASH_CR_START;
    __DSB();
    while (FLASH->SR1 & (FLASH_SR_QW | FLASH_SR_BSY)) { }
    sr = FLASH->SR1;
    FLASH->CR1 &= ~FLASH_CR_SER;
    return sr;
}

static RAMFUNC uint32_t fmc_palabra_ram(uint32_t addr, const uint32_t *w)
{
    volatile uint32_t *d = (volatile uint32_t *)addr;
    uint32_t sr;

    FLASH->CCR1 = FLASH_LIMPIA;
    FLASH->CR1  = (FLASH->CR1 & ~FLASH_CR_PSIZE_Msk) | (3UL << FLASH_CR_PSIZE_Pos) | FLASH_CR_PG;
    __ISB();
    __DSB();
    for (uint32_t i = 0; i < 8U; i++) { d[i] = w[i]; }
    __ISB();
    __DSB();
    while (FLASH->SR1 & (FLASH_SR_QW | FLASH_SR_BSY | FLASH_SR_WBNE)) { }
    sr = FLASH->SR1;
    FLASH->CR1 &= ~FLASH_CR_PG;
    return sr;
}

static void fmc_abre(void)
{
    if (FLASH->CR1 & FLASH_CR_LOCK) {
        FLASH->KEYR1 = FLASH_LLAVE1;
        FLASH->KEYR1 = FLASH_LLAVE2;
    }
}

static void fmc_lee(uint32_t addr, uint8_t *buf, uint32_t len)
{
    memcpy(buf, (const void *)addr, len);
}

static uint8_t fmc_borra(uint32_t addr)
{
    uint32_t sector, sr;

    /* sector 0 is this code: never, whatever a table says */
    if (addr < CARGA_APP_BASE || addr >= CARGA_BORRA_HASTA) { return 0U; }
    sector = (addr - FLASH_BANK1_BASE) / 0x20000UL;
    fmc_abre();
    __disable_irq();
    sr = fmc_borra_ram(sector);
    __enable_irq();
    dice("cargador: sector "); dice_dec(sector);
    dice((sr & FLASH_ERRORES) ? " NOT erased, SR1 " : " erased\r\n");
    if (sr & FLASH_ERRORES) { dice_hex(sr); dice("\r\n"); return 0U; }
    return 1U;
}

static uint8_t fmc_escribe(uint32_t addr, const uint8_t *datos, uint32_t len)
{
    uint32_t w[8];

    if (addr < CARGA_APP_BASE || addr + len > CARGA_BORRA_HASTA || (addr & 31U)) { return 0U; }
    fmc_abre();
    for (uint32_t off = 0U; off < len; off += 32U) {
        uint32_t n = (len - off < 32U) ? (len - off) : 32U, sr;

        memset(w, 0xFF, sizeof w);              /* a short last word: the rest erased */
        memcpy(w, datos + off, n);
        __disable_irq();
        sr = fmc_palabra_ram(addr + off, w);
        __enable_irq();
        if (sr & FLASH_ERRORES) { return 0U; }
        if (memcmp((const void *)(addr + off), datos + off, n) != 0) { return 0U; }
    }
    return 1U;
}

static const carga_fmc_t k_fmc = { fmc_lee, fmc_borra, fmc_escribe };

/*
 * THE APPLICATION'S CHECK AT EVERY START, ON THE CRC UNIT - upstream's
 * cargador_imagen_vale() asks the same three things (the stack, the
 * header, the CRC-32/MPEG-2 with its own field as zero) with a nibble
 * table, which here took 0.5 s of every power-on (64 MHz, flash at reset
 * wait states). The H743's CRC unit computes the same CRC - polynomial
 * 0x04C11DB7, from 0xFFFFFFFF, no reflection, no final xor are its reset
 * values - a word at a time; the words go in byte-swapped (__REV) so the
 * bytes are taken in memory order, as the table takes them. Only the
 * yes: a no goes to upstream's for the reason.
 */
static uint8_t app_vale_rapido(void)
{
    const volatile uint32_t *p = (const volatile uint32_t *)CARGA_APP_BASE;
    const volatile uint32_t *cab = (const volatile uint32_t *)(CARGA_APP_BASE + CARGA_CAB_OFF);
    uint32_t n, i, crc;

    if (!CARGA_PILA_VALE(p[0]) || cab[0] != CARGA_CAB_MAGIA) { return 0U; }
    n = cab[1];
    if (n < CARGA_CAB_OFF + CARGA_CAB_BYTES || n > CARGA_BORRA_HASTA - CARGA_APP_BASE
        || (n & 3U) != 0U) { return 0U; }
    RCC->AHB4ENR |= RCC_AHB4ENR_CRCEN;
    (void)RCC->AHB4ENR;
    CRC->CR = CRC_CR_RESET;                     /* 32-bit, no reversal: INIT loaded */
    for (i = 0U; i < n / 4U; i++) {
        uint32_t w = (i == (CARGA_CAB_OFF + 8U) / 4U) ? 0U : p[i];

        CRC->DR = __REV(w);
    }
    crc = CRC->DR;
    RCC->AHB4ENR &= ~RCC_AHB4ENR_CRCEN;
    return (uint8_t)(crc == cab[2]);
}

/* ------------------------------------------------------------------ */
/* the way out                                                         */
/* ------------------------------------------------------------------ */

static void rtc_abre(void)
{
    RCC->APB4ENR |= RCC_APB4ENR_RTCAPBEN;
    (void)RCC->APB4ENR;
    PWR->CR1 |= PWR_CR1_DBP;
}

/* Everything this file switched on, back to reset - the application's
 * startup was written against a part fresh from reset. PC6 stays high
 * (the supply), and the backlight pin as it is. */
static void suelta(void)
{
    FLASH->CR1 |= FLASH_CR_LOCK;
    RCC->APB1LRSTR |= RCC_APB1LRSTR_SPI2RST | RCC_APB1LRSTR_UART7RST;
    (void)RCC->APB1LRSTR;
    RCC->APB1LRSTR &= ~(RCC_APB1LRSTR_SPI2RST | RCC_APB1LRSTR_UART7RST);
    RCC->APB1LENR  &= ~(RCC_APB1LENR_SPI2EN | RCC_APB1LENR_UART7EN);
    RCC->D2CCIP1R   = 0U;
}

static void __attribute__((noreturn)) salta_app(void)
{
    uint32_t sp = *(volatile uint32_t *)(CARGA_APP_BASE + 0U);
    uint32_t pc = *(volatile uint32_t *)(CARGA_APP_BASE + 4U);

    suelta();
    __disable_irq();
    SCB->VTOR = CARGA_APP_BASE;
    __DSB();
    __ISB();
    /* PRIMASK back as reset leaves it; the application's Reset_Handler
     * clears it anyway (startup_stm32h743.S, 1a). */
    __enable_irq();
    __asm volatile ("msr msp, %0\n\t"
                    "bx  %1"
                    : : "r" (sp), "r" (pc) : "memory");
    for (;;) { }
}

static void __attribute__((noreturn)) a_dfu(const char *por_que)
{
    /* No report: dfu-util's ":leave" at 0x08020000 starts the
     * application straight from the ROM, past this file, and a verdict
     * left here would describe an image that is no longer there. */
    RTC->BKP5R = 0U;
    dice("cargador: ");
    dice(por_que);
    dice(" - ROM DFU (dfu-util -a 0 -s 0x08020000:leave -D bringup.bin)\r\n");
    dice_fin();
    suelta();
    boot_dfu_salta();
}

/* ------------------------------------------------------------------ */
/* faults: reset into a start that does not read the application       */
/* ------------------------------------------------------------------ */

void fault_record(uint32_t *sf, uint32_t exc_return)
{
    (void)sf;
    (void)exc_return;
    rtc_abre();
    RTC->BKP4R = CARGA_MARCA_FALLO;
    NVIC_SystemReset();
    for (;;) { }
}

void fault_unexpected(uint32_t code)
{
    fault_record((uint32_t *)0, code);
}

void NMI_Handler(void)
{
    fault_record((uint32_t *)0, 0U);
}

/* The startup calls it after .data and .bss: nothing to do on HSI. */
void SystemInit(void)
{
}

/* spi_nor_delay_us()'s clock (src/board.h): the cycle counter, made 64
 * bits by being asked often enough - it is, inside a wait loop. */
uint64_t board_cycles(void)
{
    static uint32_t ult;
    static uint64_t alto;
    uint32_t c;

    if (!(DWT->CTRL & DWT_CTRL_CYCCNTENA_Msk)) {
        CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
        DWT->CYCCNT = 0U;
        DWT->CTRL  |= DWT_CTRL_CYCCNTENA_Msk;
    }
    c = DWT->CYCCNT;
    if (c < ult) { alto += 1ULL << 32; }
    ult = c;
    return alto | c;
}

/* ------------------------------------------------------------------ */

int main(void)
{
    uint32_t    marca, res = CARGA_RES_MAGIA;
    uint8_t     pedido, fallo, disco, b;
    actualiza_t a;
    carga_r_t   r = CARGA_ARRANCA, porque;

    uint64_t    t0 = board_cycles();    /* the time this takes (DWT survives a reset: a difference) */
    uart_init();
    dice("\r\ncargador: Malahit bootloader, step ");
    dice_dec(CARGA_PASO);
    dice("\r\n");

    rtc_abre();
    marca  = RTC->BKP4R;                /* boot_power_check() left UPD1 and FLT1 */
    pedido = (uint8_t)(marca == CARGA_MARCA_UPD);
    fallo  = (uint8_t)(marca == CARGA_MARCA_FALLO);
    disco  = (uint8_t)(marca == CARGA_MARCA_DISCO);
    RTC->BKP4R = 0U;
    if (pedido) { dice("cargador: the application asked for UPDATE.BIN\r\n"); }
    if (fallo)  { dice("cargador: a fault last time - not reading the application\r\n"); }

    /* the disk: SPI2 at per_ck (HSI 64 MHz) / 4 */
    spi_flash_init();
    RCC->D2CCIP1R = (RCC->D2CCIP1R & ~RCC_D2CCIP1R_SPI123SEL_Msk) | (4UL << RCC_D2CCIP1R_SPI123SEL_Pos);
    SPI2->CFG1 = (SPI2->CFG1 & ~SPI_CFG1_MBR_Msk) | (1UL << SPI_CFG1_MBR_Pos);

    /*
     * THE RECOVERY DISK (step 84): either knob held at power-on - read
     * twice, 20 ms apart, by the ADC (boot.c; both knobs never get here,
     * they are ROM DFU from the startup) - or the bench's "DSK1". Before
     * anything reads the application or a file: this is the way in when
     * those are what is broken.
     */
    b = boot_botones();
    if (b == (uint8_t)ADC_BTN_ENC1 || b == (uint8_t)ADC_BTN_ENC2) {
        for (uint64_t t = board_cycles(); board_cycles() - t < 64000ULL * 20U; ) { }
        if (boot_botones() == b) { disco = 1U; }
    }
    dice("cargador: knobs ");
    dice(b == 0U ? "none" : b == (uint8_t)ADC_BTN_ENC1 ? "big" : b == (uint8_t)ADC_BTN_ENC2 ? "small" : "both");
    dice("\r\n");
    if (disco) {
        dice("cargador: the USB disk (recovery) - eject on the PC or press a knob to leave\r\n");
        dice_fin();
        cargador_disco();               /* does not come back */
    }

    actualiza_examina(&a);
    if (a.tam != 0U) {
        res |= CARGA_RES_FICHERO;
        dice("cargador: UPDATE.BIN "); dice_dec(a.tam);
        dice(" bytes, step "); dice_dec(a.version);
        dice(", CRC "); dice_hex(a.crc);
        dice(a.r == CARGA_ARRANCA ? " - good\r\n" : " - BAD: ");
        if (a.r != CARGA_ARRANCA) {
            dice(cargador_porque_txt(a.r));
            dice(" - the application is left as it is\r\n");
            r = a.r;
        } else {
            if (pedido) {
                /* the application's notice is on the glass: keep it lit */
                RCC->AHB4ENR |= RCC_AHB4ENR_GPIOBEN;
                (void)RCC->AHB4ENR;
                GPIOB->BSRR  = (1UL << 8U);
                GPIOB->MODER = (GPIOB->MODER & ~(3UL << 16U)) | (1UL << 16U);
            }
            r = cargador_arranca(&k_fmc);       /* upstream's: copy, delete, check */
            dice("cargador: ");
            dice(cargador_porque_txt(r));
            dice(", ");
            dice_dec(cargador_grabados());
            dice(" bytes written\r\n");
            if (r == CARGA_GRABADA) { res |= CARGA_RES_COPIADO; }
            if (r == CARGA_GRABADA || r == CARGA_ARRANCA) {
                RTC->BKP5R = res | (uint32_t)r;
                RTC->BKP4R = CARGA_MARCA_ON;
                dice_fin();
                salta_app();
            }
        }
    }

    if (fallo) { a_dfu("no application read after a fault, no good UPDATE.BIN"); }

    if (!app_vale_rapido() && !cargador_imagen_vale(&k_fmc, &porque)) {
        a_dfu(cargador_porque_txt(porque));
    }
    RTC->BKP5R = res | (uint32_t)r;
    RTC->BKP4R = CARGA_MARCA_ON;
    dice("cargador: application at 0x08020000 checks - starting it after ");
    dice_dec((uint32_t)((board_cycles() - t0) / 64000U));
    dice(" ms\r\n");
    dice_fin();
    salta_app();
}
