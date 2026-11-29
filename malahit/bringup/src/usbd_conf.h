#ifndef USBD_CONF_H
#define USBD_CONF_H

/*
 * THE USB DEVICE'S CONFIGURATION FOR THIS PORT - step 83, 29/11/2026.
 *
 * GigaDevice's library reads its class parameters from a usbd_conf.h:
 * upstream has two, boot/'s (the bootloader's disk) and usb/'s (the
 * application's serial port and audio). This port's application is both
 * at once - one composite device, five interfaces (usb_cdc_desc.h,
 * USB_CDC_DISCO) - so it has a third, found first (-Isrc precedes
 * -I../../boot in reglas.mk).
 *
 *   interfaces 0-1  CDC, the Kenwood CAT (User/usb_cdc.c, User/cat.c)
 *   interfaces 2-3  USB audio, the receiver's audio to the PC
 *   interface  4    mass storage, the SPI flash's FAT volume (disco_msc.c)
 *
 * The FIFO split and the endpoint count are -D flags in reglas.mk: the
 * library's driver reads them without this file.
 */
#include "usb_conf.h"

#define USBD_CFG_MAX_NUM                1U
/* The highest interface number the core serves ("<=" in usbd_enum.c). */
#define USBD_ITF_MAX_NUM                4U
#define USB_STR_DESC_MAX_SIZE           64U

/* The MSC class: its interface and endpoints (usb_cdc_desc.h, the same
 * numbers - checked in src/usbdisco.c). */
#define USBD_MSC_INTERFACE              4U
#define MSC_IN_EP                       EP4_IN
#define MSC_OUT_EP                      EP4_OUT
#define MSC_DATA_PACKET_SIZE            64U
#define MSC_MEDIA_PACKET_SIZE           4096U
#define MEM_LUN_NUM                     1U

/* upstream's application's strings: language, maker, product, serial */
#define USB_STRING_COUNT                4U

/* User/usb_cdc.c's three hooks (src/usbdisco.c): this board's 48 MHz,
 * the composite class, the H7's vector. */
#define USB_CDC_RELOJ()                 usbdisco_reloj()
#define USB_CDC_CLASE                   usbdisco_clase()
#define USB_CDC_IRQ                     OTG_FS_IRQHandler
unsigned char usbdisco_reloj(void);
void         *usbdisco_clase(void);

/* boot/disco_msc.c's hooks: the disk's medium in or out, and the USB
 * interrupt let run around the flash (src/usbdisco.c, the slow half). */
#define DISCO_MSC_DENTRO()              usbdisco_dentro()
#define DISCO_MSC_SUELTA()              usbdisco_suelta()
#define DISCO_MSC_RETOMA()              usbdisco_retoma()
unsigned char usbdisco_dentro(void);
void          usbdisco_suelta(void);
void          usbdisco_retoma(void);

#endif /* USBD_CONF_H */
