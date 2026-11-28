#!/usr/bin/env python3
"""
cabecera_port.py - the application image's header, for the Malahit port's
bootloader (step 75, 28/11/2026).

    cabecera_port.py build_flash/bringup.bin <step>

Fills, IN PLACE, upstream's 16-byte header (User/cabecera_app.c, its
format and its reasons) at this port's offset, 0x400 (src/carga_mapa.h:
the H743's vector table runs to 0x298, past upstream's 0x200):

    +0x00  magic     0x52445344, "DSDR" in a dump
    +0x04  length    the image's bytes (the .bin, padded to 4)
    +0x08  crc32     CRC-32/MPEG-2 of those bytes, THIS field counted as 0
    +0x0C  version   the port's step

The CRC is upstream's: polynomial 0x04C11DB7, from 0xFFFFFFFF, no
reflection, no final xor - computed here bit by bit, the definition, so
that it is an independent implementation of what User/cargador.c's
nibble table computes on the radio. NOT zlib's.

Not upstream's tools/cabecera.py: that one writes upstream's offset and
keeps upstream's release register (tools/entregas.csv, tracked); this
port has neither.
"""
import struct
import sys

MAGIA   = 0x52445344
CAB_OFF = 0x400
TOPE    = 0x08100000 - 0x08020000       # sectors 1-7: 917 504 bytes
POLI    = 0x04C11DB7


def crc32_mpeg2(datos, crc=0xFFFFFFFF):
    for b in datos:
        crc ^= b << 24
        for _ in range(8):
            crc = ((crc << 1) ^ POLI) & 0xFFFFFFFF if crc & 0x80000000 \
                else (crc << 1) & 0xFFFFFFFF
    return crc


def main():
    if len(sys.argv) != 3:
        sys.exit('usage: cabecera_port.py <image.bin> <step>')
    ruta, paso = sys.argv[1], int(sys.argv[2])
    img = bytearray(open(ruta, 'rb').read())
    while len(img) % 4:
        img.append(0xFF)
    if len(img) > TOPE:
        sys.exit('cabecera_port: %d bytes do not fit in the application\'s %d'
                 % (len(img), TOPE))
    if len(img) < CAB_OFF + 16:
        sys.exit('cabecera_port: %d bytes - no room for the header' % len(img))
    sp, = struct.unpack_from('<I', img, 0)
    if not (0x24000000 < sp <= 0x24080000):
        sys.exit('cabecera_port: initial stack 0x%08X is not in AXI SRAM - '
                 'not a flash image?' % sp)
    if bytes(img[CAB_OFF:CAB_OFF + 16]) != bytes(16) \
            and struct.unpack_from('<I', img, CAB_OFF)[0] != MAGIA:
        sys.exit('cabecera_port: 0x400 holds neither zeros nor a header - '
                 'is g_cabecera_app there? (stm32h743_flash.ld)')
    struct.pack_into('<IIII', img, CAB_OFF, MAGIA, len(img), 0, paso)
    crc = crc32_mpeg2(img)
    struct.pack_into('<I', img, CAB_OFF + 8, crc)
    open(ruta, 'wb').write(img)
    print('  header at 0x%X: %d bytes, CRC-32/MPEG-2 %08X, step %d'
          % (CAB_OFF, len(img), crc, paso))


if __name__ == '__main__':
    main()
