#ifndef MALAHIT_USB_H7_H
#define MALAHIT_USB_H7_H

#include <stdint.h>

/*
 * The STM32H743's OTG_FS as GigaDevice's USB library wants a board to
 * provide it (src/usb_h7.c, step 84): usb_rcu_config(), usb_gpio_config(),
 * usb_timer_init(), usb_udelay(), usb_mdelay() - declared by the library's
 * drv_usb_hw.h - and what they found. usb_intr_config() is each image's
 * own (the application's src/usbdisco.c, the bootloader's
 * cargador/cargador_disco.c).
 */
uint32_t usb_h7_errores(void);  /* clock/supply waits that timed out (cumulative) */
int32_t  usb_h7_modo_ms(void);  /* ms the core took into device mode, -1 never */
uint32_t usb_h7_sueno(void);    /* deep-sleep requests ignored */

#endif /* MALAHIT_USB_H7_H */
