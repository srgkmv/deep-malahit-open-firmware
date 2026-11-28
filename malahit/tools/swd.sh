#!/usr/bin/env bash
# Talk to a Malahit DSP-1 over SWD with the right transport.
#
# OpenOCD's default stlink.cfg uses the HLA transport, which does not work
# with this board — see the comment at the top of ../openocd.cfg. This wrapper
# always uses the config next to it, which selects dapdirect_swd.
#
#   ./swd.sh                        open an interactive session (telnet :4444,
#                                   gdb :3333), Ctrl-C to quit
#   ./swd.sh id                     print chip ID, flash size, unique ID
#   ./swd.sh rail                   switch the peripheral 3.3V rail on
#   ./swd.sh light                  rail + backlight on
#   ./swd.sh ram firmware.elf       load into AXI SRAM and run it, WITHOUT
#                                   touching flash — the factory firmware
#                                   survives and a power cycle restores it
#   ./swd.sh fault                  print the last crash record, if any
#   ./swd.sh clean                  silence the core after a crash
#   ./swd.sh flash firmware.elf     DO NOT USE on this board: it relies on
#                                   "reset halt", which does not halt here
#                                   (WORKING.md, "The way back"). Flash is
#                                   written over ROM DFU - see "make flash".
#   ./swd.sh flashsrst image.bin    write the application (make flash's
#                                   build_flash/bringup.bin) - at 0x08020000
#                                   since step 75, behind the bootloader;
#                                   flashon: the same, and the radio starts
#                                   by itself (no power press);
#                                   flashboot cargador.bin writes that one at
#                                   0x08000000, flashtodo <cargador> <app>
#                                   both - to bank 1 over
#                                   SWD, CONNECTING UNDER RESET, verify it,
#                                   and release the core. FT2232D only (it
#                                   drives NRST), and only since the owner's
#                                   power change of 22/11/2026 (WORKING.md,
#                                   "Flash over SWD") - before it, a reset
#                                   cut the rail and the connection with it.
#                                   Works with the radio "asleep": the
#                                   firmware then switches itself off again,
#                                   as after a DFU write; a short press on
#                                   the power button starts it.
#                                   The "cannot read IDR" OpenOCD prints
#                                   after the verify is that: the core it
#                                   let go is already asleep.
#   ./swd.sh reset                  reset and run
#   ./swd.sh -c "<openocd cmd>" ... run arbitrary commands, then exit
set -euo pipefail

HERE="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"

# Which cable. Default is the ST-LINK; export ADAPTER=ft2232d for the
# FTDI dongle, which is the one that can actually drive reset.
#
#   ADAPTER=ft2232d ./swd.sh id
#   ADAPTER=ft2232d make ram      (the makefile passes it through)
case "${ADAPTER:-stlink}" in
    stlink)   CFG="$HERE/../openocd.cfg" ;;
    ft2232d)  CFG="$HERE/../openocd-ft2232d.cfg" ;;
    *)        echo "unknown ADAPTER: $ADAPTER (stlink | ft2232d)" >&2; exit 1 ;;
esac

run() { openocd -f "$CFG" "$@"; }

case "${1-}" in
    "")      run ;;
    id)      run -c "init" -c "whoami" -c "exit" ;;
    rail)    run -c "init" -c "rail_on" -c "exit" ;;
    light)   run -c "init" -c "rail_on" -c "backlight_on" -c "exit" ;;
    dark)    run -c "init" -c "backlight_off" -c "exit" ;;
    reset)   run -c "init" -c "reset run" -c "exit" ;;
    ram)
        ELF="${2:?usage: swd.sh ram <firmware.elf>}"
        # ram_run lives in ../openocd.cfg. It cleans the core by hand
        # instead of resetting it, because NRST is not wired on this
        # board and "reset halt" would silently do nothing.
        run -c "init" -c "ram_run $ELF" -c "exit"
        ;;
    fault)
        run -c "init" -c "fault" -c "exit"
        ;;
    clean)
        run -c "init" -c "core_clean" -c "exit"
        ;;
    flashsrst|flashboot)
        # flashsrst: THE APPLICATION, at 0x08020000 since step 75 (sector 0
        # is the bootloader's - src/carga_mapa.h). flashboot: the
        # bootloader, build_cargador/cargador.bin, at 0x08000000.
        # The sectors the image covers and no more: bank 2 is not touched.
        BIN="${2:?usage: swd.sh flashsrst <bringup.bin> | flashboot <cargador.bin>}"
        [ "${ADAPTER:-stlink}" = ft2232d ] || { echo "$1 needs ADAPTER=ft2232d (NRST)" >&2; exit 1; }
        if [ "$1" = flashboot ]; then AT=0x08000000; else AT=0x08020000; fi
        run -c "reset_config srst_only srst_push_pull connect_assert_srst" \
            -c "init" -c "reset halt" \
            -c "flash write_image erase $BIN $AT bin" \
            -c "verify_image $BIN $AT bin" \
            -c "reset run" -c "exit"
        ;;
    flashon)
        # flashsrst, and the radio comes up by itself (step 76): the
        # bootloader's "switched on" mark in RTC BKP4 (src/carga_mapa.h,
        # CARGA_MARCA_ON) written under reset - the RTC's clock and the
        # backup domain's write access first - so no power press is needed.
        BIN="${2:?usage: swd.sh flashon <bringup.bin>}"
        [ "${ADAPTER:-stlink}" = ft2232d ] || { echo "flashon needs ADAPTER=ft2232d (NRST)" >&2; exit 1; }
        run -c "reset_config srst_only srst_push_pull connect_assert_srst" \
            -c "init" -c "reset halt" \
            -c "flash write_image erase $BIN 0x08020000 bin" \
            -c "verify_image $BIN 0x08020000 bin" \
            -c "mmw 0x580244F4 0x10000 0" -c "mmw 0x58024800 0x100 0" \
            -c "mww 0x58004060 0x31434E45" \
            -c "reset run" -c "exit"
        ;;
    flashtodo)
        # Both in one session (the first install, step 75): the application
        # first, then the bootloader over the old image's sector 0.
        LOADER="${2:?usage: swd.sh flashtodo <cargador.bin> <bringup.bin>}"
        APP="${3:?usage: swd.sh flashtodo <cargador.bin> <bringup.bin>}"
        [ "${ADAPTER:-stlink}" = ft2232d ] || { echo "flashtodo needs ADAPTER=ft2232d (NRST)" >&2; exit 1; }
        run -c "reset_config srst_only srst_push_pull connect_assert_srst" \
            -c "init" -c "reset halt" \
            -c "flash write_image erase $APP 0x08020000 bin" \
            -c "verify_image $APP 0x08020000 bin" \
            -c "flash write_image erase $LOADER 0x08000000 bin" \
            -c "verify_image $LOADER 0x08000000 bin" \
            -c "reset run" -c "exit"
        ;;
    flash)
        ELF="${2:?usage: swd.sh flash <firmware.elf>}"
        run -c "init" -c "reset halt" \
            -c "program $ELF verify reset" -c "exit"
        ;;
    *)       run "$@" ;;
esac
