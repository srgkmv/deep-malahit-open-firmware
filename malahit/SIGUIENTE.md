# Where to pick this up

Rewritten 19/11/2026, updated through 21/11/2026 - start at "START
HERE". `WORKING.md` is still the file to read first; this one only
says what the next session should do and what it must not trust.

## START HERE — 29/11/2026, ~17:15: step 87 (the waterfall follows the dial) IN FLASH, committed and pushed

Steps 84-86 pushed (c592740). Step 87 - `PORTING.md` 87: the waterfall's
history moves with the window when the dial moves, so a gone signal's
trace stays at its frequency. In flash: application step 87 (625 448
bytes, CRC-32 7DED3E84); the bootloader as before (716624B4). Radio as
found: LSB 7133.0, waterfall Fast. THE OWNER'S WHIP IS ON THE INPUT now,
not the HackRF's cable - a HackRF bench needs the cable back.

**The owner tried it: "works so well there is no point in switching it
off"** - no setting, always on.

## 29/11/2026, ~16:45: steps 84-86 IN FLASH, committed and pushed

Step 86 - `PORTING.md` 86: the power button's short press switches the
screen AND the touch off - the panel's controller asleep with nothing
sent to it, the touch controller in hibernate - with the knobs live (tune
by ear without the radio's own noise); the same press or the big knob's
brings it back. In flash: the application step 86 (624 688 bytes, CRC-32
3DD20617) and the bootloader rebuilt from the same tree (47 208 bytes,
716624B4, behaviour as step 84's). Radio as found: LSB 7133.0.

**Checked by the owner's hand**: the real button, the knobs, the touch
after waking - all as they should; on a telescopic whip the interference
is much lower with the screen and the touch off.

**Next by the owner's list**: the outdoor antenna phase (and there: the
S-meter in dBm, the battery cut-off if a low battery comes, every
decoder on the air, Calibrar PPM's real run).

## 29/11/2026, ~16:00: step 85 (the Malahit page) IN FLASH (committed with 84 and 86)

Step 84's gestures checked by the owner's hand: either knob -> the disk
screen, both -> DFU, "works as it should". Step 85 - `PORTING.md` 85: a
settings page of the factory HARD menu's own (Antenna 50 ohm / Hi-Z,
Board ATT, Preamp, LNA/MIX UP GR, MIX GR, Battery cut-off, Auto off),
opened from the "Malahit" cell on the Radio page (the preamp's old place).
In flash: application step 85 (624 352 bytes, CRC-32 AC771B1B), the
bootloader step 84 (2D284409). FRAM v5 bytes 70-74 used; 75-123 free.
Radio left as found: LSB 7133.0, 50 ohm, Board ATT 0, front-end cuts
off, Battery cut on (the default), Auto off off, the HackRF off.

**Not taken from the factory menu, for later**: an S-meter in dBm (its Ind
type / Sm correct / PRE Gain) - needs a known level at the input: the
outdoor antenna phase. The battery cut-off itself is untested (it needs a
low battery); its way off is the auto-off's, which was tested.

## 29/11/2026, ~15:30: step 84 (the bootloader's recovery USB disk) IN FLASH (committed with 85 and 86)

Step 83 pushed (88f00eb + 3e6ad2d). Step 84 - `PORTING.md` 84: EITHER knob
held at power-on = the bootloader's USB disk with its own screen; BOTH =
ROM DFU (the knobs read by the ADC now, src/boot.c). In flash: the
bootloader 47 160 bytes (CRC-32 2D284409), the application step
84 (621 720 bytes, CRC-32 B6D65B36). Benched over SWD with the "DSK1"
mark: the disk, UPDATE.BIN copied, Eject -> installed and booted. The
radio left as found: LSB 7133.0, the disk empty of UPDATE.BIN.

**THE OWNER'S HANDS STILL NEEDED**: (1) big knob held + power on -> the
disk screen (look at it: legible? in English?), a knob press leaves; (2)
the small knob the same; (3) both knobs -> ROM DFU (`dfu-util -l` shows
0483:df11; leave with `dfu-util -a 0 -s 0x08020000:leave -D
build_flash/bringup.bin`).

**FUTURE TASK, the owner's (29/11/2026)**: I/Q streaming to the PC over
USB for SDR programs (SDR++, GQRX) - 192 kHz x 2 x 16 bit = 768 bytes a
frame, under full speed's 1023; not upstream's. After the outdoor antenna,
or when the owner asks.

**Next by the owner's list**: the outdoor antenna phase.

## START HERE — 29/11/2026, ~13:00: step 83 (USB: CAT + sound card + disk at once) IN FLASH, committed and pushed

Step 82 pushed (e423be2). The owner's choice for item 6 (USB CAT): the
CAT, the sound card and the disk AT ONCE in the application, and a disk in
the bootloader too, for recovery only. Step 83 - `PORTING.md` 83 - is the
first half: one composite USB device (upstream's usb_cdc.c + cat.c + the
disk as a fifth interface), in flash (621 272 bytes, CRC-32 ECEB09E6,
header step 83, the working tree's), benched on the PC (see PORTING). The
radio left as found: LSB 7133.0, the disk out, the HackRF off.

**The USB device is always on now** (from boot): ttyACM0 for the CAT,
"DeepSDR Audio" for WSJT-X, and the disk drive with no medium until
Settings > Device > USB disk puts it in. The PC's Eject gives it back.

**Bench recipes**: raw CAT - `tools/cat_prueba.py /dev/ttyACM0 "FA;"
...` (pyserial; the owner is in uucp); the PC's Eject without a file
manager - `gdbus call --system --dest org.freedesktop.UDisks2
--object-path /org/freedesktop/UDisks2/drives/DEEPSDR_Radio_Disk_00000001
--method org.freedesktop.UDisks2.Drive.Eject "{}"`; audio -
`arecord -D hw:CARD=Audio,DEV=0 -f S16_LE -r 48000 -c 2 -d 10 f.wav`;
`swd-call ... usbdisco_report` (interrupts, disk, audio gaps, frames
missed, the slow half's runs).

**Hamlib's rigctl works** (`rigctl -m 2014 -r /dev/ttyACM0`): read and
set, PORTING 83. WSJT-X not tried.

**Next: step 84, the recovery disk in the bootloader.** The owner's
gesture: ONE knob held at power-on = the disk (upstream's), BOTH = ROM
DFU (as now). The bootloader reads ENC_BUT (PA1) DIGITALLY today
(src/boot.c): only "both" (0.86 V) is a sure 0; the big knob alone (1.96
V) reads 1 and the small alone (1.05 V) probably 0 - so the bootloader
needs an ADC read of the ladder (adc.c's classes) to tell them apart.

## 29/11/2026, ~11:50: step 82 (OVERLOAD, the ATT chip, RF AGC) IN FLASH, committed and pushed

Step 81 pushed (df59216). Step 82 - `PORTING.md` 82: upstream's OVERLOAD
warning (demod_am.c's clip flag, which nobody read here, 3 s hold), the
ATT chip's tap (the ATT detail page, Back to the main screen) and the RF
AGC (upstream's ballistics on the tuner's gain reduction over ATT, plus
this port's own release headroom) - in flash (615 528 bytes, CRC-32
08E16D07, header step 82, the working tree's), benched with a HackRF
carrier; the radio left as found: LSB 7133.0 kHz, ATT 46, preamp off, RF
AGC off, the HackRF off. **Stereo moved to the Digital page** (beside
RDS) to give its Radio cell to upstream's RF AGC.

FRAM v5 byte 69 used; 70-123 free.

**ITEM 5 OF THE REVIEW IS DONE.** Next by the owner's list: 6 USB CAT
(a Kenwood TS-2000 over a USB serial port - upstream's User/cat.c,
usb_cdc*.c; here USB is the disk only, so the device has to become a
composite or switch between the two - decide WITH the owner); then the
outdoor antenna and every decoder on the air.

## 29/11/2026, ~11:15: step 81 (CW pitch, speed, auto lock) IN FLASH, committed and pushed

Step 81 - `PORTING.md` 81: upstream's Tono CW (detail page, the dial
follows the tone in CW), Velocidad CW (six seeds, "seed / measured" as a
live cell) and Autoenganche, on the Digital page - in flash (614 304
bytes, CRC-32 4111D6DE, header step 81, the working tree's), benched with
`hackrf_gen.py cw`; the radio left as found: LSB 7133.0 kHz, CW settings
at their defaults (700 Hz, 20 wpm, Automatic), the HackRF off.

FRAM v5 bytes 66-68 used; 69-123 free.

Item 5's part left: (6) the OVR chip, the ATT chip's tap, RF AGC. Then
(the owner's list) 6 USB CAT; then the outdoor antenna.

## 29/11/2026, ~00:15: steps 79 (Analizador) and 80 (NCO) IN FLASH, committed and pushed

Step 78 pushed (27cc3c0). Steps 79 and 80 - `PORTING.md` 79, 80: the
audio analyzer (upstream's analizador.c in place) and NCO tuning
(upstream's parking rule; vista_sync() is now the one place for the RF
window, the ruler's centre and the dial's mark) - in flash (612 600
bytes, CRC-32 48396F6F, step 80, the working tree's), benched with a
HackRF carrier; the radio left in USB 7878.1 kHz, analyzer off, NCO off,
zoom 1x, the HackRF off. Session closed here (the owner: context full);
NEXT SESSION = item 5 part (5), the CW settings.

FRAM v5 bytes 64 (analyzer) and 65 (NCO) used; 66-123 free.

Item 5's parts left: (5) CW pitch, speed, auto-lock; (6) the OVR chip,
the ATT chip's tap, RF AGC.

## 29/11/2026, ~01:00: step 78 (Reposo, Altavoz, Mando, Filtro FM, RDS; FRAM v5) IN FLASH, committed and pushed

Step 77 pushed (132af9a). Step 78 - `PORTING.md` 78 - in flash (608 960
bytes, CRC-32 34FABA14, step 78, the working tree's), benched over SWD
and with `hackrf_gen.py rds`; the radio left in USB 7878.1 kHz, speaker
on, knob normal, RDS on, FM filter 96 kHz, the HackRF off.

**FRAM: version 5 now** (128-byte slots at 0x5C00, bytes 64-123 free).

**`hackrf_gen.py rds` SETS THE RADIO'S CLOCK** from its CT groups: give
it `--start HH:MM` (UTC, the next minute or two) and start the transfer
`--lead` seconds before that minute - or the radio jumps. Step 69's bench
did not, and the clock ran 88.5 s fast from 28/11 ~16:04 until this step
found it (`tools/rtc_desvio.tcl`) and `tools/hora_pc.sh` put it back
(-2 ms). Check the clock after any RDS bench.

Item 5's parts left: (4) Analizador and NCO; (5) CW pitch, speed,
auto-lock; (6) the OVR chip, the ATT chip's tap, RF AGC.

## 29/11/2026, ~00:35: step 77 (Zoom) IN FLASH, committed and pushed

Step 76 pushed (7f742d7). Step 77 - `PORTING.md` 77: Zoom 1-8x by a
long FFT of the capture (not upstream's decimators - why in PORTING) - in
flash (606 552 bytes, CRC-32 96DB6CE7, step 77, the working tree's),
benched with a HackRF carrier; the radio left at 1x, 7878.1 kHz USB,
the HackRF off.

**The FRAM v4 record is FULL** (byte 59 = the zoom): the next stored
setting needs a version 5 or a bigger slot (settings.c).

Item 5's parts left: (3) Reposo, Altavoz + the SPK chip, Mando, Filtro
FM, RDS on/off; (4) Analizador and NCO; (5) CW pitch, speed, auto-lock;
(6) the OVR chip, the ATT chip's tap, RF AGC.

## 28/11/2026, ~23:50: step 76 (the spectrum page) IN FLASH, committed and pushed

Step 75 pushed (dcdff7c). Item 5 of the review, split by me into six
parts (the owner may reorder): (1) Espectro - Escala, Autoescala,
Contorno, Cascada: DONE, step 76; (2) Zoom 1-8x; (3) Reposo, Altavoz +
the SPK chip, Mando, Filtro FM, RDS on/off; (4) Analizador and NCO; (5)
CW pitch, speed, auto-lock; (6) the OVR chip, the ATT chip's tap, RF AGC.

Step 76 - `PORTING.md` 76 - in flash (605 072 bytes, CRC-32 90E697EC,
step 76, the working tree's), benched over SWD; the settings put back as
they were (scale 40 / 130, auto-scale off - its default HERE, see
PORTING - waterfall Fast).

**`swd.sh flashon build_flash/bringup.bin`**: writes the application and
starts the radio by itself - no power press. Use it for every bench
flash from now on.

**The big knob on the bench** moved address with step 75: read it from
the map, `.bss.s_qsteps` of `up_encoder.o` (0x2405e4a8 now); -4 per
detent is one detent "up".

## 28/11/2026, ~23:30: step 75 (the bootloader, firmware from the disk) IN FLASH, committed and pushed

Step 74 pushed (8ac6b76). Step 75 - `PORTING.md` 75, and **`WORKING.md`
"THE BOOTLOADER" before writing flash**: sector 0 is a bootloader now
(`cargador/`, `make cargador`, 11 384 bytes, CRC-32 B3D7CA85), the
application starts at 0x08020000 (601 424 bytes, CRC-32 B982F4BF, header
step 75), both the working tree's, both in flash and verified.

**Every flash command changed**: `flashsrst` writes at 0x08020000,
`flashboot` the bootloader, `flashtodo` both; dfu-util at 0x08020000.
Writing the application at 0x08000000 kills the boot (way back:
flashtodo over SWD).

**The owner, 28/11/2026**: bank 2 may be used - it is backed up (what is
there: two encrypted 1 kB-page stores, ~5 kB of real content, a 32-byte
word in sector 15; the factory firmware's, unidentified). Not used by
this step. Option bytes: not discussed - ask first.

**The radio's state**: USB 7878.1 kHz (the owner's own long-press test
left it there), the disk without UPDATE.BIN. **Seen by the owner**, one
update from the settings (the step-75 image over itself, 14.4 s):
"UPDATING" on the glass the whole time - the panel keeps it across the
reset and the bootloader keeps the backlight on - then "FIRMWARE UPDATED"
for 3 s.

**Next, the owner's order**: 5 spectrum/screen and the rest, 6 USB CAT;
then the outdoor antenna (and Calibrar PPM's real run).

## 28/11/2026, ~21:25: step 74 (the knob's long press) IN FLASH, committed and pushed

Step 73 committed and pushed (13d521d). Step 74 - `PORTING.md` 74:
upstream's long press of the big knob, `knob_largo()` in main.c - a
screen closed, or else a full-panel digital mode left for USB/NFM - in
flash (597 296 bytes, CRC-32 EFD55BEB, the working tree's code; step
73's renamed console lines with it, so flash and tree agree again),
benched over SWD.

**The radio's state**: WEFAX 7878.1 kHz, as before the bench.

**A long press on the bench**: `mwb <addr> 1` without halting, the
address of `.bss.s_long_presses` from `build_flash/bringup.map` - the
one in `up_encoder.o` (the big knob; `up_encoder2.o` is the small one).
Short presses: `s_presses` the same way.

**Next, the owner's order**: 4 firmware update from the disk, 5
spectrum/screen and the rest, 6 USB CAT; then the outdoor antenna (and
Calibrar PPM's real run).

## 28/11/2026, ~21:10: step 73 (Calibrar PPM) IN FLASH, committed and pushed

**Flash and commit differ by two console strings**: flash holds CRC-32
644F72CB (benched); the commit renames the tuner's reference from "X1"
to "REF" in comments and in two console lines (`Tuner REF :`), CRC-32
E2F956DF, built but NOT written - it goes in with step 74's flash.
build_flash/bringup.elf is the NEW one: **no swd-call before that
flash** (addresses may have moved).

Step 73 - `PORTING.md` 73: upstream's Calibrar PPM on the tuner's
reference (msi001.h `msi001_set_fref_hz()`, the AM path's first IF
following it), the row in
Settings > Device, the header's PPM in SAM (the strip gives way to it),
"SAM range" on Information's measures page, FRAM v4 bytes 49-53 - in
flash (597 032 bytes, CRC-32 644F72CB), benched with the HackRF, a
power-off checked.

**The radio's state**: as before the bench - WEFAX 7878.1 kHz, the
tuner's REF back at the nominal 22 000 000, SAM range 250 Hz.

**THE MSi001 HAS ITS OWN 22 MHz OSCILLATOR ON THIS BOARD** (the owner,
28/11/2026) - not X1, the MCU's, as the schematic of 15/01/2020 draws it
(BOARD.md section 2). So the -11 ppm of 25/11 (CPU cycles against NTP)
is the MCU's clock only and says nothing about where the radio tunes;
only Calibrar PPM on a known carrier does. The console reader writes THIS session's scratchpad now.

**Next, the owner's order**: 3 the knob's long press, 4 firmware update
from the disk, 5 spectrum/screen and the rest, 6 USB CAT; then the
outdoor antenna - where Calibrar PPM gets its real run: a broadcast AM
carrier in SAM (a big one keeps its carrier to a fraction of a hertz),
the row tapped, then FT8/WSPR land where WSJT-X says. The owner put the
calibration off until then (28/11/2026). The tuner's own error is not
known yet.

**The bench for SAM readings without halting**: OpenOCD read_memory of
`s_sam` + its size - 4 (`carrier_hz`, the last field of sam_t) and of
`s_sam_txt` (the header's text), as floats; `hackrf_transfer -R` for a
carrier that does not stop after the file (the first try's 60 s file ran
out mid-test). Do not compare SAM readings across HackRF frequencies:
the HackRF lands several hertz off from one -f to another; move the
tuner's REF instead (`radio_fref`).

## 28/11/2026, ~20:20: step 72 (the Information screen) IN FLASH, committed and pushed

Step 71 pushed (97f7fe7). Step 72 - `PORTING.md` 72: `src/info.c`,
upstream's Información with its five taps, DFU and format from the
screen - in flash (593 872 bytes, CRC-32 090FB2A1, the commit's code),
tested. The owner's order for the review's list (below): 1 Info
(done), 2 Calibrar PPM, 3 the knob's long press, 4 firmware update from
the disk, 5 spectrum/screen and the rest, 6 USB CAT; THEN the outdoor
antenna and every decoder on the air.

**Do not address the radio's disk as /dev/sdX**: after the PC's reboot
/dev/sdc became another disk (931 GB, unmounted) and the radio's came up
as sdd. Use /dev/disk/by-label/DEEPSDR and check the mount point is not
empty before copying (a `cp "$MP"/*` with MP empty reads /).

## UPSTREAM AGAINST THE PORT - the review of 28/11/2026, ~17:45 (asked by the owner)

What upstream has and this port does not, found by going through
upstream's settings table (k_ajustes[]: 39 entries, the port 22), its
screens (GRID_*), the header's chips, the knob, the Info screen, USB and
the bootloader. The owner's order: as proposed (Info first - done, step
72).

**The Information screen** (Ajustes > Equipo > Información; upstream
main.c INFO_*) - none here. Basic page: version, MCU, flash, SRAM, TCM,
USB serial port (CAT on/off), chip temperature, battery, clock, RTC,
**DFU mode** (two taps), **Format disk** (two taps). FIVE TAPS ON THE
VERSION ROW open the advanced page: external flash, serial number, file
system, format, **map** (delete, two taps), waterfall, **room for
photos**, **load data** (BD.BIN without a restart), **erase whole chip**
(then formats), and the radio's measures (display DMA/bus, frame, loop,
audio load, stack, saves, at boot, resets, I/Q quadrature, zone-7 mult,
I/Q mirror, harmonics, stick USB, voltage calibration, SAM range, band
clashes). The port does format/erase/BD only over SWD.

**Firmware update from the USB disk** (done, step 75) - upstream's bootloader takes an
update.bin from the disk (User/cargador.c, boot/). Here: SWD or ROM DFU.
For a closed radio this matters.

**Radio**: ~~Calibrar PPM~~ (done, step 73: the frequency calibration
from a SAM lock on an AM carrier); ~~NCO~~ (done, step 80)
tuning (setting + header chip: tune inside the I/Q band without moving
the LO); ~~RF AGC~~ (done, step 82, on the tuner's gain reduction; Gain
= upstream's PGA, here ATT and the preamp); ~~the ATT chip's tap~~ (step
82); ~~Altavoz + the SPK chip (speaker amp off)~~; ~~the OVR chip~~ (step
82, OVERLOAD in the knob pill); ~~Filtro FM (WFM IF 80/96 kHz); RDS on/off~~ (done, step 78).

**Spectrum and screen**: ~~Zoom 1-8x~~ (done, step 77); ~~Escala (dB range) and Autoescala;
Contorno (line smoothing passes); Cascada (waterfall speed, 5 steps)~~
(done, step 76);
~~Analizador (the audio spectrum at 2400..150 Hz instead of RF)~~ (done, step 79); ~~Reposo
(screen sleep)~~ (done, step 78).

**Controls**: ~~the big knob's LONG PRESS~~ (done, step 74) - upstream's "get me out": knob
back to tuning, menu closed, a full-panel digital mode switched off (the
way out with a dead touch); here "nothing bound to it yet". ~~Mando
(reversed knob)~~ (done, step 78).

**Digital**: ~~CW pitch, CW speed, CW auto-lock~~ (done, step 81). RTTY shift/baud are header buttons here, inversion is
RTTY-L/U; WEFAX lpm is its header button: covered.

**USB CAT**: ~~a Kenwood TS-2000 over a USB serial port (User/cat.c,
usb_cdc*.c) for WSJT-X, fldigi, hamlib~~ (step 83, with the sound card
and the disk at once; the bootloader's recovery disk to come).

**Simplified here, not missing**: SSTV's mode grid (a button cycles
them), HFDL's channel grid (a button cycles them).

**Not for this hardware**: Táctil / Calibrar táctil (upstream's resistive
panel; this one is capacitive), Muestreo 96/192 kHz (another front end).

## START HERE — 28/11/2026, ~17:25: step 71 (a saved chart re-aligned) IN FLASH, committed and pushed

Step 70 pushed (9ede610). Step 71 - `PORTING.md` 71: upstream's
wfx_recoloca.c and its screen (`src/recoloca.c`) - in flash (584 776
bytes, the commit's code), benched. Radio in WEFAX 7878.1 kHz, saving off;
the disk as before (the test charts deleted, W0787801 kept).

**Nothing of upstream left to port** that the owner has asked for. Next
by the owner's plan: the outdoor antenna, every decoder on the air, the
memory scan on real signals.

**Knob on the bench**: write -4 per detent (negative = up) into
up_encoder.o's `s_qsteps` (nm: the second of the two) over SWD.

## START HERE — 28/11/2026, ~16:50: step 70 (FT8's list under the finger) IN FLASH, committed and pushed

Step 69 pushed (c6ad6f2). Step 70 - `PORTING.md` 70: the FT8 rows' drag,
whose moves digi_toque() dropped - in flash (577 656 bytes, the commit's
code), benched. Radio back in WEFAX 7878.1 kHz.

**A vertical drag on the bench** without new firmware: `ui_hold x y ms`
and, while it holds, write the new y into `s_hold_y` (16 bit; nm gives
the address) from an OpenOCD TCL loop - the hold reads it every poll.

**Left of upstream**: wfx_recoloca (re-slant a saved chart). Then the
outdoor antenna and every decoder on the air (the owner's plan), the
memory scan on real signals too.

## START HERE — 28/11/2026, ~16:30: step 69 (the memory scan) IN FLASH, committed and pushed

Step 68 pushed (3a096d4). Step 69 - `PORTING.md` 69: upstream's SCAN
cell in `src/menus.c`, WFM's criterion the 19 kHz pilot - in flash
(577 504 bytes, the commit's code), benched with the HackRF (AM, USB, WFM).
The clock: hora_pc.sh's second run taught CALR -49.59 ppm (15:45).

**The radio's state**: WEFAX at 7878.1 kHz; the owner's MEM.CSV as it
was (two memories, bank 1). The PC rebooted at ~14:11: the console
reader writes this session's scratchpad again.

**Lessons**: `make flash` before the SWD work was done - again, twice
this session (no call made with the wrong ELF this time; but it cost a
power press). And `pgrep -f "hackrf_transfer -t"` in a wait loop matches
the loop's own shell: it never ends - wait on the PID instead.

## START HERE — 28/11/2026, ~00:20: step 68 (the clock from the PC) IN FLASH, committed and pushed

Steps 66-67 pushed (49be01c), the calibration note (f2dbf22) with this. Step 68 - `PORTING.md` 68: `tools/hora_pc.sh` sets
the radio's clock from the PC's over SWD (radio_hora_pc(),
rtc_hw_corrige_ms()), and anchored settings no longer lose 17 ms - in
flash (575 848 bytes, the commit's code), checked: the
clock 3 ms off the PC's, CALR -50.54 ppm, an anchor of 10 ms in BKP2/3.

**Next for the clock**: run `tools/hora_pc.sh` again an hour or more
later (4000 s) - the firmware then learns the crystal from the two and
says it on the console ("calibration -50 -> ..."). The longer apart,
the better the figure.

## 27/11/2026, ~23:15: the clock's calibration put back (no code change)

CALR had been 0 since the battery was lost. Measured over SWD without
halting (SSR/TR/DR against the PC's NTP time): the RTC gained 0.368 s in
2 h 07 min, +48.2 ppm, with the radio on and warm (24-25/11: +50 ppm over
22.9 h, mostly off). Put back the old -50.5: CALR = 0x35 (CALM 53, -50.54
ppm), written over SWD - PWR_CR1 DBP, RTC_WPR 0xCA 0x53, RECALPF clear,
CALR at 0x5800403C, WPR 0xFF; it lives in the backup domain. Check: 0 ms
of walk in the next 607 s (+29 ms without it). The RTC is still 1.004 s
behind the PC, and there is no learning anchor (BKP2 0 - the owner's last
setting was not "On the minute"): an "On the minute" sets both, and a
second one 33 h or more later refines CALR by itself. (The owner could
not hit it to the second - step 68 is the answer.)

## START HERE — 27/11/2026, ~23:00: step 67 (MEM.CSV onto the disk) IN FLASH, committed and pushed

Step 66 committed and pushed (c1b3c57). Step 67 - `PORTING.md` 67:
`src/memfram.c` answers banco.c from the disk; the FRAM's MEM.CSV moved
there once (236 bytes, the FRAM slots' magic now MEMV); read again when
the PC gives the disk back - in flash (574 944 bytes, the commit's
code), checked on the radio.

**The radio's state**: WEFAX at 7878.1 kHz, its save off; memories 01
(104.3 WFM) and 02 (9.6 AM), MEM.CSV on the disk as moved. The disk:
MEM.CSV, PANT001, SSTV001/002, W0787801 (the bench's pictures), PRUEBA.TXT,
RESPALDO.BIN - the empty and noise charts W0787802..05 deleted (owner).

## START HERE — 27/11/2026, ~22:40: step 66 (pictures to the disk) IN FLASH, committed and pushed

Steps 64-65 committed and pushed (413ac0d). Step 66 - `PORTING.md` 66:
`src/guarda.c` (upstream's gsv_* saving: SSTV, WEFAX; the screenshot by
RAMRD, hold the frequency 4 s) - in flash (574 104 bytes, the commit's
code), benched with the HackRF (SSTV002.BMP 256 rows, W0787801.BMP 200
rows, PANT001.BMP); the owner tried the 4 s hold by hand: it works.

**The radio's state**: WEFAX at 7878.1 kHz, its save off, SSTV's at BMP
24. The disk holds PANT001, SSTV001 (255 rows, before the one-pass-late
close), SSTV002, W0787801 (the bench chart), W0787802/03 (empty, 4 kB -
upstream keeps them), W0787804 (5 rows of noise), PRUEBA.TXT,
RESPALDO.BIN.

**Two lessons of this session**: (1) `make flash` rewrites
build_flash/bringup.elf - every swd-call after it, before the flash, calls
the wrong address: one did (radio_band_go) and the radio went to
HardFault. Finish the SWD work, then build. (2) After `swd.sh flashsrst`
the radio goes off (the owner presses power). To see whether it is up,
NOT `swd.sh id` - whoami halts the core and leaves it so (it did, and the
radio sat silent, DHCSR 0x00030003); `swd.sh -c init -c "mdw 0xE000EDF0"
-c exit` reads without halting, `-c init -c resume -c exit` undoes it.

**Open**: upstream's WEFAX decoder false-starts on noise (waiting ->
phasing -> receiving with no signal, a minute after boot); wfx_recoloca
(re-slanting a saved chart) not ported; MEM.CSV onto the disk; CALR.

## START HERE — 27/11/2026, ~20:50: steps 64 (the map) and 65 (phantom touches) IN FLASH, NOT committed

Step 63 committed and pushed (fa40d85). Steps 64-65 - `PORTING.md` 64,
65 - in flash (563 728 bytes), the map checked on the radio with the FT8
bench, the touch guards in; not committed.

**Watch the console for** `touch: bad frame thrown away` and `touch: seen
once at` - the evidence of what the phantoms were; and any `touch (...)
-> reloj` the owner did not make (now with raw coordinates).

**The PC was rebooted on 27/11** before this: the console reader now
writes this session's scratchpad (`consola.log`); /tmp lost the old log.
To call SWD entries on an image the tree no longer holds, build its
commit in a worktree and check it with `verify_image` (read only) first.

**The radio's state**: FT8 at 14.074 MHz, map off (it goes off at every
mode change), catalogue map 001 in the high zone. The disk holds
PRUEBA.TXT and RESPALDO.BIN.

**Open**: the map's AIS/WSPR/JTTY marks not benched; FT8's rows drag is
unreachable (digi_toque() drops moves before it) - older than step 64.

## START HERE — 27/11/2026, ~00:10: step 63 (the date on the clock keypad) IN FLASH, NOT committed

Steps 60-62 committed and pushed (through fd4e0c6). Step 63 - `PORTING.md`
63: "Date" on the clock keypad, rtc_hw_pon_fecha() - in flash (533 136
bytes), checked on the radio over SWD taps, not committed.

**The radio's clock**: date 2026-11-27 right; the time ~60.65 s behind the
PC; the zone +1:00 where the owner is on EET +2:00; no calibration anchor
and CALR not put back (-50.5). The owner's to fix the zone and the time
(On the minute); CALR then by hand or by two anchored settings 22 h apart.

## START HERE — 26/11/2026, ~23:58: step 62 (station banner + JMP) IN FLASH, NOT committed

Step 61 committed locally (b39eb3b), NOT pushed (the owner said "commit"
only). Step 62 - `PORTING.md` 62 - in flash (531 408 bytes), checked on the
radio, not committed.

**The radio's state**: 9880 kHz AM, labels on, JMP off. The DATE was set
over SWD (`radio_fecha 20261126`); the clock runs ~1 min behind the PC and
the ZONE is +1:00 (a city, FRAM byte 37 = 68) where the owner is on EET
+2:00 - both the owner's to fix (On the minute; Settings > Digital > Radio
clock). Until then UTC is an hour off: station schedules, FT8, WSPR.
CALR -50.5 still not put back.

**Open**: a date keypad (upstream has none; the owner asked how to set the
date - answered: radio clock, RDS CT, or SWD); the map; screenshots;
MEM.CSV onto the disk.

## START HERE — 26/11/2026, ~23:50: step 61 (stations on the spectrum) IN FLASH, NOT committed

Step 60 is committed and pushed (c2312e7, 2e5131f, 63c79fb). Step 61 -
`PORTING.md` 61: `src/rotulos.c` (upstream main.c's label glue), the
"DB on spectrum" cell (Settings > Display, FRAM v4 byte 45), the band
taken down to the grid line that holds three rows - is in flash (528 312
bytes) and checked on screen, NOT committed: the owner commits on asking.

**The radio's state**: 9600 kHz AM, labels on. The clock was set by the
owner to the TIME only - the date is still 2026-01-01 (a Thursday, as
26/11/2026 happens to be, so the day filter is right today). Set the
date, and CALR -50.5 again.

**Next, the owner's**: upstream's other two uses of the stations - the
"who is on this frequency" banner (emisoras_tick(), main.c 37290-37500)
and jumping station to station with the knob (JMP, emisoras_salto());
the map; screenshots; MEM.CSV onto the disk.

## START HERE — 26/11/2026, late night: step 60 - the SPI flash AND the USB disk work

**Nothing of step 60 is committed.** `PORTING.md` 60 has the whole of it.

**BD.BIN IS LOADED** (later the same night): copied to the disk over
USB, loaded at boot by `src/bd.c` (upstream's path: copy, check the sums,
delete from the disk) - aircraft models (HFDL's Model column; lookups
checked over SWD) and the stations (open, not drawn: upstream draws them
from its main.c - the next UI step if the owner wants it). To load a new
BD.BIN: copy it to the USB disk, switch the disk off, restart. **In
flash: the working tree's code, 521 720 bytes.** The disk now holds
PRUEBA.TXT and RESPALDO.BIN only.

Earlier the same night: 504 448 bytes, written with
flashsrst and verified, started by the owner's press. **The USB disk
works**: Settings > Device > "USB disk" (or `usbdisco_abre` /
`usbdisco_cierra` / `usbdisco_report` over SWD); Linux sees "DEEPSDR Radio
Disk", 7 MiB vfat, mounts it, reads and writes; a file written survived a
power cycle. The first try failed on a library bug that the H7 exposes
(device mode not waited for - PORTING 60), fixed with a fourth upstream
`#ifdef`. The disk holds PRUEBA.TXT, RESPALDO.BIN (upstream's power-cut
backup area) and AZAR256K.BIN (the 256 kB test file - delete at will).

**Next, the owner's to choose**: the stations' names on the spectrum
(upstream main.c's emisoras_* calls); the map; screenshots / SSTV / WEFAX saves; MEM.CSV onto the disk
(today in the FRAM); NOR at 30 MHz (reads 691 kB/s now). The clock: lost
with the battery - set by hand, CALR -50.5 again.

The section below is this step's earlier state, kept for the record.

**Done and checked on the radio**: upstream's User/spi_flash.c over
`src/spi_nor.c` (SPI2, CS PB0 - the 10k pull-up IS fitted, measured);
boot log `SPI flash : JEDEC ef 40 17 (W25Q64), 8192 kB`; the whole chip
erased, a pattern programmed and read back with 0 bad bytes, erased again
(the owner said: erase, no copy of the old BIOS image); **formatted**
with upstream's formato.c - 7 MB FAT12, PRUEBA.TXT written and read back
through the FAT. SWD entry points: `nor_bench addr len`, `nor_prueba
fase seed` (0 erase, 1 blank, 2 program, 3 verify - DESTRUCTIVE),
`nor_formatea`.

**Written, built, IN FLASH (503 928 bytes), never run**: the USB disk -
GigaDevice's library from upstream's tree + boot/disco_msc.c, three
`#ifndef`s upstream (DEEPSDR's four binaries identical), `src/usbdisco.c`.
The flash was written at 21:30 and the radio is ASLEEP waiting for the
owner's power press. Then: J3 (the DFU micro-USB) to this PC, and over
SWD `usbdisco_abre` (no args), watch `dmesg -w` / `lsusb` for "DEEPSDR
Radio Disk", `usbdisco_report`, mount it, copy a file, eject, then
`usbdisco_cierra`. If it does not enumerate: GCCFG/GOTGCTL in the report
(expect GCCFG 0x00010000, GOTGCTL bits 6-7 set), `usb: not started` on
the console means PLL3 or the USB supply detector (VDD33USB) said no.

**Open after that**: a way to switch the disk on from the radio (a menu
entry - the owner's choice of where), BD.BIN (528 kB, repo root) into
the high zone via upstream's path (copy to the disk, then the radio loads
it - main.c `datos_arranca()` upstream), the map, screenshots. The clock:
the RTC was lost with the battery - set it by hand (tap on the header
clock) and CALR -50.5 again.

The owner's choice for this session (26/11/2026): erase the chip without
a copy; then the USB disk FIRST (before BD.BIN over SWD or screenshots).

## START HERE — 26/11/2026, night: the SPI NOR flash is SOLDERED - next session writes its driver

**The hardware, done by the owner on 26/11/2026**: a Winbond W25Q64CV
(marked 25Q64CVSIG, 8 MB, JEDEC EF 40 17 expected; wide SOIC-8 208 mil)
stacked on the FRAM D11 (FM25W256, narrow SOIC-8): pins 2-8 in parallel
(SO = SPI2 MISO PB14, /WP = 3.3V, GND, SI = MOSI PB15, SCK = PB13, /HOLD =
3.3V, VCC), pin 1 (/CS) bent up and wired to **PB0, LQFP pin 34**
(RESERVED_PB0 - this unit has no J6 and no J7; PD8-PD13 are the add-on
board's). **TO CONFIRM with the owner**: whether the 10k pull-up from the
flash's /CS to its VCC (as R37 for the FRAM) and a 100 nF across its pins
8-4 were fitted. Without the pull-up, PB0 floats until the firmware drives
it, and the flash would hear the FRAM's traffic: FRAM READ 0x03 is the
flash's READ (two chips on MISO), FRAM WREN 0x06 + WRITE 0x02 its page
program. The first boot after soldering read the FRAM fine (record v4 seq
491, mode and QTH).

**The firmware today never touches PB0.** First thing next session:
drive PB0 high as an output in board init, BEFORE fram_init() - then the
driver. Plan (from this session's survey):
- `src/spi_flash.c`, this port's: upstream's `User/spi_flash.h` API on SPI2,
  shared with src/fram.c (15 MHz, MBR from 240 MHz; both from the main
  loop only), CS on PB0; JEDEC ID at boot to the console ("none" reads
  0xFF: MISO is pulled up); clear the status register's block-protect bits
  if set (the chip may be salvaged). Upstream's User/spi_flash.c mixes a
  GD32 transport with ~3000 lines of FAT12 logic (4 kB clusters, up to 16
  MB, 3-byte addresses) - see whether the transport can be swapped under
  it or the FAT part split off;
- then files: SWD first (PC -> RAM -> flash via swd-call), USB mass
  storage later (OTG_FS on PA11/PA12 is wired - the DFU connector);
- uses: screenshots, SSTV/WEFAX saves, ICAO24.BIN (HFDL's Model column),
  BD.BIN, a map.

**Lost with the battery during the soldering**: the RTC - "never set",
2026-01-01 - and its smooth calibration (CALR -50.5 ppm, step 56) and
anchors (backup registers). FT8 and WSPR need the clock: set it again (a
tap on the header clock, "On the minute", or a radio clock), and put CALR
back (-50.5 ppm, CALM 53) or let it relearn from two settings 22 h apart.
VBAT comes from the main battery: unplugging it always costs this.

**The radio's state**: HFDL at 8942 kHz, ATT 46, the HackRF on the input.
QTH still the TEST value JN58td.

## START HERE — 26/11/2026, evening: step 59 (HFDL) IN FLASH, committed with it

**In flash: this commit's code** (step 59; f8b5fdc + 26b84f0, pushed) -
`build_flash/bringup.bin`, 477 232 bytes, written with `swd.sh flashsrst` and verified; the owner's
press started it. `PORTING.md` 59: upstream's HFDL, its RAM lent by
upstream's own hfdl_ram.c now (src/prestamo.c keeps the union and
waterfall_presta()), every giro fitting the 175 kB union, the panel, no
aircraft models (no ICAO24.BIN). Upstream edit: `#ifndef UDG_COLS_HFDL`.
The PC was rebooted on 26/11 between steps 58 and 59: /tmp went, and with
it the old console log; the reader now writes this session's scratchpad.

**The radio's state**: 8942 kHz HFDL, ATT 46, the HackRF on the input. QTH
still the TEST value JN58td.

**Open**: upstream's channel grid (third button) and Map/Bytes (fifth) not
ported; the aircraft database (bank 2?); the live pass: real HFDL, the -11
ppm, FT8/WSPR occupancy.

**Next**: the owner's - the decoders' list is done with this one.

**The bench for HFDL**: `deepsdr-ui/out/hfdlgen b.c32 <giro 0..7> <bursts>
<gap s>`, then `tools/hackrf_gen.py hfdl --in b.c32 [--in ...] --snr 15 --out
h.iq`, `hackrf_transfer -t h.iq -f <dial - 200000 + ~460 at 9 MHz> -s 2016000
-a 0 -x 47` with the radio on an HFDL channel; host `out/hfdlradio b.c32
[sigma]` (built with the FT8 flags it has the radio's union: giro 7 needs
it). Console: `hfdl: right/seen frames, rows, station; newest`. The audio
hook's load: `swd-call ... demod_report`.

## START HERE — 26/11/2026, night: step 58 (WSPR) IN FLASH, committed with it

**In flash until step 59: this commit's code** (step 58; 69c3cc6 + 537da89,
pushed) - `build_flash/bringup.bin`, 448 352 bytes, written with `swd.sh
flashsrst` and verified; the owner's press started it. `PORTING.md` 58: upstream's WSPR, nothing of upstream
changed but its columns (`#ifndef UDG_COLS_WSPR`); the screen, the band
button with upstream's change-after-the-window; `tools/hackrf_gen.py wspr`
and `deepsdr-ui/out/wsprradio`.

**The radio's state**: 14.0956 MHz WSPR, ATT 46, the HackRF on the input.
QTH still the TEST value JN58td.

**Found, for the live pass**: (1) the radio tunes **-11 ppm** (CPU cycles
against NTP; X1 is the tuner's reference too - WRONG on this board, the
owner 28/11/2026: the MSi001 has its own oscillator, so this is the MCU's
error only) - WSPR on 20 m would land
outside its window; needs a frequency calibration first (upstream's SAM
one, or X1 against the RTC); (2) the HackRF drifts while warming - WSPR
bench runs need two to four cycles of warm-up and still lose ~2 dB at
the threshold; (3) WSPR's decode stops the main loop 1.38 s every two
minutes on noise - the D-cache question.

**Next, the owner's order**: HFDL.

**The bench for WSPR**: `tools/hackrf_gen.py wspr --cycles 8 --snr -20
--snr -24 ... --msg 'YL2ABC KO26 37' --msg ... --hz 1500 --out w.iq`
(type-1 calls only; --snr and --msg used in turn, a cycle each), started 5
s before an even minute: `hackrf_transfer -t w.iq -f <dial - 200000 + ~750>
-s 2016000 -a 0 -x 47`. `--audio` for `deepsdr-ui/out/wsprradio w.f32 5 1`.
Console: `wspr: window open`, `wspr: <beacon>`, `wspr: window closed, ...
q N`. Clock checks over SWD without halting: CYCCNT 0xE0001004 and
g_msticks against `[clock microseconds]` in one OpenOCD tcl session; RTC
TR 0x58004000 and SSR 0x58004028 likewise.

## START HERE — 25/11/2026, late: step 57 (FT8 and the QTH screen) IN FLASH, committed with it

**In flash: the working tree's code** (step 57) - `build_flash/bringup.bin`,
439 160 bytes, written with `swd.sh flashsrst` and verified; the owner's
press started it (FT8 and the QTH from the FRAM). `PORTING.md` 57: upstream's
FT8 with ft8_lib, its union as the borrowed RAM (now in AXI), the screen,
and four things this radio needed - the level lifted before FT8
(`__wrap_ft8_modo_come()`), FREQ_OSR=2, a byte a cell, eight hand-off
buffers - plus upstream's QTH screen (src/qth.c, Settings > Device, FRAM v4
bytes 39-44). Upstream edits, all `#ifndef` with upstream's default
(PROCEDENCIA.md): ui_digi.c, ft8_waterfall_adapter.h, ft8_shared_ram.h +
ft8_decimator.c (ee46a71), ui_qth.h/.c (df53182); the port ddc7114. All
pushed, step 56 with them.

**The radio's state**: 14.074 MHz FT8, ATT 46, preamp off, the HackRF on
the input through 40 dB. **QTH = JN58td, a TEST value** set over SWD (the
km column's check) - the owner is to set their own.

**The owner's plan (25/11/2026)**: the outdoor HF antenna goes on only at
the END of the port; then every decoder gets a live pass. Until then,
HackRF benches. For that pass, FT8 wants: stations per slot against what
WSJT-X would show, and whether TIME_OSR=2 is worth its cost (PORTING 57);
and the 51 ppm the HackRF and the radio differ by today, against a known
station.

**Next, the owner's order**: WSPR, HFDL.

**The bench for FT8**: `tools/hackrf_gen.py ft8 --slots 4 --snr -12 --msg
'CQ YL2ABC KO26' --hz 500 ... --out f.iq` (standard messages only: the
calls with the digit 2nd/3rd, a grid, a report, RRR, RR73, 73; one --hz per
--msg, --snr one or one each), then a start 5 s before a slot edge:
`hackrf_transfer -t f.iq -f <dial - 200000 + 719> -s 2016000 -a 0 -x 47`
(719: today's offset; the file is at 2.016 MHz). `--audio --level 913` writes
the 12 kHz file for `deepsdr-ui/out/ft8radio f.f32 5 1 [tick_ms]
[ms_per_candidate]` (build it with FT8RADIO_FLAGS="-DFT8_ADAPTER_FREQ_OSR=2
-DFT8_ADAPTER_MAG_BITS=8 -DFTX_MAG_4BITS=0" to be the radio). Console: `ft8:
<fields>` per decode, `ft8 slot N: candidates, decoded, ms, lost, short, DT,
dB, in <sigma> LSB x <gain>` at each slot's second 5. Over SWD:
`s_polls_max_us` (worst decoders' pass), `qth_knob N` / `qth_knob_press`
on the QTH screen.

## START HERE — 25/11/2026, evening: step 56 (the clock, by hand and by radio) IN FLASH, committed with it

**In flash: this commit's code** (step 56, on top of ededcc2, ui_hora.c's #ifndef) -
`build_flash/bringup.bin`, 398 472 bytes, written with `swd.sh flashsrst`
and verified. `PORTING.md` 56: the RTC (src/rtc_hw.c) with a learnt smooth
calibration (CALR now -50.5 ppm, from +50 ppm measured over a day), the
keypad of the time, and upstream's radio clock (src/hora.c, Settings >
Digital) with each decoder's latency taken off, the zone in the FRAM, and
RDS trusted only for a plainly wrong clock. WWV from the HackRF set the
RTC to -0.04 s of the PC; the clock is now "On the minute" at 20:48:00
(-0.18 s, the SWD tap), zone Helsinki +2:00.

**The radio's state**: 90.7 MHz WFM (LR-1), ATT 46, preamp off. **The
HackRF is back on the input** through the 40 dB pad (the owner, end of
25/11/2026) - the HackRF benches before used ATT 59 and the preamp on.
Commits ededcc2 + f5502b9 are NOT pushed.

**Open**: (1) a HardFault at 103.1 MHz during an SWD-driven scan, inside
an interrupt, origin lost - fault.c now keeps the first record; (2) FM on
the antenna overloaded (20 dB of the add-on's PE4312 helps; the ATT pill
drives only the MSi001's baseband) - not a regression; (3) the dial's 100
kHz floor keeps DCF77/MSF/RBU off their frequencies; (4) calibration: the
next good setting 22 h after 20:48 25/11 (On the minute) teaches CALR.

**Next, the owner's order**: FT8, WSPR, HFDL.

**Benches**: `tools/hackrf_gen.py wwv --minutes 4 --lead 5 --rate 2016000`
then hackrf_transfer at -f <dial - 200 kHz>, started `--lead` s before the
printed minute; `rds --minutes 3 --lead 5` likewise at 99.8 MHz for a 100
MHz dial, `-a 1 -x 47` (weaker loses to the radio's LO leakage). RTC over
SWD: `mdw 0x58004028` SSR, `0x58004000` TR, `0x58004004` DR, `0x5800403C`
CALR, `0x58004050` BKP0-3. rds.c's state: `s_info` (nm), blocks ok/bad at
+8.

## START HERE — 24/11/2026, evening: step 55 (AIS) IN FLASH, committed with it

**In flash: this commit's code** (step 55) -
`build_flash/bringup.bin`, 361 936 bytes, sha256 `fffb14fe…`, written
with `swd.sh flashsrst` and verified; the owner's press started it (AIS
from the FRAM). **Step 55** (`PORTING.md` 55) - upstream's AIS, plus two
changes to User/ais_rx.c in their own commit (83774f6, the one before
this one): the octets' bit order
(M.1371 / gr-ais; only a real ship confirms it) and `AIS_CAF` (off by
default, on here), the per-burst DC with a carrier gate. On the air: 8 of
8 from -x 30, 3-4 at -x 25, none at -x 20; +-2 kHz of HackRF offset holds.

**The radio's state**: 161.975 MHz, AIS, from flash.

**Next, the owner's order**: FT8, WSPR, HFDL - the Digital family's last
three (it reaches 16, its ceiling). Open: AIS under ~15 dB of SNR (the
one-bit average on the discriminator); SSTV-FM's wide channel filter,
restored in texto_modo(), not retried on the air.

**The bench for AIS**: `tools/hackrf_gen.py ais --out a.iq` then
`hackrf_transfer -t a.iq -f 161775000 -s 2000000 -a 0 -x 30` with the
radio on 161.975 AIS (162.025 is channel B, button 4). Host
`deepsdr-ui/out/aisradio disc.f32 [96000|48000]` takes the FM
discriminator in radians per sample (any scale works with AIS_CAF);
upstream's `make aisaire` builds without the flag. Console: `ais: <row>
(good/seen frames)` on each changed row.

## START HERE — 24/11/2026: step 54 (APRS, PKT300 with an AFC) IN FLASH, committed with it

**In flash: this commit's code** (step 54) - `build_flash/bringup.bin`,
353 904 bytes, sha256 `871e2c97…`, written with `swd.sh flashsrst` and
verified; the owner's press started it ("last reset: NRST pin", PKT300
from the FRAM, 2355 ms). **Step 54** (`PORTING.md` 54) - upstream's
ax25.c as APRS (NFM) and PKT300 (LSB), and, the owner's word, an AFC for
PKT300 in User/ax25.c under `AX25_CAF` (off by default, on here; its own
commit). On the air: APRS 4 frames of 4; PKT300 4 of 4 with the HackRF
where the dial says and 100 Hz either side, the AFC finding the offset.

**The radio's state**: 14.109 MHz, PKT300, from flash.

**Next, the owner's order**: AIS, FT8, WSPR, HFDL. Open: an 850 Hz FSK
on a PKT300 channel still moves the AFC (it comes back on real packet).

**The bench for AX.25**: `tools/hackrf_gen.py ax25 --fm 3000 --out a.iq`
then `hackrf_transfer -t a.iq -f 144600000 -s 2000000 -a 0 -x 20` with
the radio on 144.800 APRS (give the mode a few seconds after a change);
`ax25 --hf --lsb --snr 20 --out p.iq` then `-f <dial - 1700 - 200000>` on
PKT300; host `deepsdr-ui/out/ax25radio f.f32 [aprs|pkt300]` (with the
scope and ax25_espectro() as the radio; `-DAX25_TRAZA` on ax25.c prints
each AFC step and each spectral pass). Console: `ax25: <frame>`,
`ax25: AFC <n> Hz`.

## START HERE — 23/11/2026, night: step 53 (IDENT) IN FLASH, committed with it

**In flash: this commit's code** (step 53) - `build_flash/bringup.bin`, 348 600
bytes, sha256 `b6c9429e…`, written with `swd.sh flashsrst` and verified;
the owner's press started it ("last reset: NRST pin", STANAG from the
FRAM, 2355 ms). Pushed through `324c8d7` (step 52). **Step 53**
(`PORTING.md` 53) - upstream's IDENT, nothing of upstream changed; the
port's own `src/snprintf.c` for ident.c. On the air it names RTTY, ALE
and STANAG 4285; NAVTEX half the time.

**The radio's state**: 14.109 MHz, IDENT, from flash.

**Next, the owner's order**: APRS, PKT300, AIS, FT8, WSPR, HFDL.

**The bench for IDENT**: any of `tools/hackrf_gen.py`'s signals (the
dial + the signal's centre - 200 kHz for the HackRF); host
`deepsdr-ui/out/identradio f.f32 [kHz]` (`IDENT_TRAZA=1`: rows every 5 s
- the last rows alone are of whatever followed the signal). Console:
`ident: <row> <text>` when a row changes.

**Console reader**: `timeout N cat` ends after N seconds - a 2-hour one
ended mid-session and a boot went unlogged; restart it with a longer N.

## START HERE — 23/11/2026, evening: step 52 (STANAG) IN FLASH, committed with it

**In flash: this commit's code** (step 52) - `build_flash/bringup.bin`,
333 472 bytes, sha256 `69a23526…`, written with `swd.sh flashsrst` and
verified; the owner's press started it (STANAG from the FRAM, 2355 ms).
**Step 52** (`PORTING.md` 52) - upstream's STANAG on the decoders'
screen, and FOUR FIXES TO UPSTREAM'S User/stanag_rx.c, the owner's yes
(23/11/2026), in their own commit: the 4285 read nothing on the
air when it had listened to noise first (always, on a radio) - the
preamble's 31-symbol echo, half the frame never searched, a lock without
probes kept, the fast relock trusting a wrong carrier. After them, from
flash on the air: 600 S, 1200 S, 300 L read, 97-100 % of frames.

**The radio's state**: 14.109 MHz, STANAG, S4285 300 bps long, from flash.

**Next, the owner's order**: IDENT (it shares STANAG's detector and
table), then APRS, PKT300, AIS, FT8, WSPR, HFDL. **Open**: (1) the 4415
has no generator here and is untested on the radio; (2) a real 4285 station (the French Navy, NATO shore stations: 4-16 MHz,
mostly encrypted; the 4481 test message is in clear); (3) still open
from step 51: a real ALE station.

**The bench for STANAG**: `deepsdr-ui/out/stanaggenera f.f32 600 S 30
["text"]` (75..2400, S/L), `tools/hackrf_gen.py audio --in f.f32 --tone
1800 [--snr N] --out f.iq`, `hackrf_transfer -t f.iq -f <dial + 1800 -
200000> -s 2000000 -a 0 -x 47` with the radio on the dial in STANAG;
host: `deepsdr-ui/out/stanagradio f.f32 S4285 600 S` (`STANAG_TRAZA=1`),
and `-DSTANAG_RX_TRAZA` on stanag_rx.c prints every lock with its
correlation around. Console: `stanag: <row> <text>` once a second when a
row changes; `digi: STANAG ...` for each button.

## START HERE — 23/11/2026: step 51 (ALE, with an AFC) IN FLASH (14c6796), over SWD

**In flash: `14c6796`** - `build_flash/bringup.bin`, 292 752 bytes, sha256
`3fc4e261…`, SELFTEST 0, written with `swd.sh flashsrst` and verified;
the owner's press started it: "last reset: NRST pin", record v4 (slot 0,
seq 275), ALE at 14.109 MHz from the FRAM, screen and audio 2355 ms after
SysTick, SAI DMA err 0; and from flash, on the air, 22 words of 24 at
quality 48, the AFC finding -84 Hz by itself after the boot. **Step 51** (`PORTING.md`
51) - upstream's ALE 2G (ale_rx.c, ale_golay.c, ale_modo.c) on the
decoders' screen, entry 17 "Sondeos de HF" in Digital, upstream's table
of stations with its quality bar and "last one N min" clock - **and, the
owner's word ("without AFC it will most likely not work in practice"),
an AFC** in User/ale_rx.c under `ALE_CAF` (off by default: the DEEPSDR's
flash has no room; on in this port's reglas.mk; its own commit, `4703ae0`).
Checked on the radio from RAM first (AXI 518.2 of 524.3 kB in a RAM
image, 6.1 kB left - STANAG will not fit one: flash over SWD from now).

On the air against the HackRF at 14109 kHz: the AFC finds the ~-81 Hz
between the two references by itself, every word at quality 48; with the
HackRF moved a further -250..+150 Hz, 30-36 words of 36, the AFC moving
up to 400 Hz; SNR 4 from zero, 24 of 36. Host: +-400 Hz at SNR 10 and 4;
30 min of noise, strong carriers, RTTY, PSK31, CW, JTTY leave it at 0.

**The radio's state**: 14.109 MHz, ALE, from flash.

**Open**: a REAL station - the one independent check of the Golay's
bit conventions, shared by upstream's decoder and this file's generator
only through the standard's text. 2G soundings are on HF day and night
(ham ALE: 3596, 7102, 10145.5, 14109, 18106 kHz USB; and the utility
networks). The AFC's value on a real one is this radio's own error there.
The owner will do it when the test rig comes apart; until then, the next
decoders (owner, 23/11/2026): STANAG, IDENT, APRS, PKT300, AIS, FT8,
WSPR, HFDL.

**The bench for ALE**: `tools/hackrf_gen.py ale --call R1TEST --snr N
[--to MIAMI] [--twas] [--words 6 --sounds 3] [--offset-hz F] --out a.iq`,
`hackrf_transfer -t a.iq -f <dial + 1625 - 200000> -s 2000000 -a 0 -x 47`
with the radio on the dial in ALE; host: `deepsdr-ui/out/aleradio f.f32
[kHz]` (the radio's 16 ms poll; `ALE_TRAZA=1` prints each AFC move), and
`make aleaire` (section 7: the AFC). Console: `ale: <row> <table row>
(... afc N Hz)` each time a row changes.

## START HERE — 22/11/2026, late night: step 50 (JTTY) IN FLASH (10c2ece), over SWD

**In flash: `10c2ece`** - `build_flash/bringup.bin`, 282 288 bytes,
sha256 `0830e502…`, SELFTEST 0, clean build - **the first image written
over SWD, not DFU**: `swd.sh flashsrst`, connecting under reset while a
RAM image was running, 8.3 s, verified; the radio slept, the owner's
press started it: "last reset: NRST pin", record v4 (slot 0, seq 267),
JTTY at 14.090 MHz from the FRAM, screen and audio 2352 ms after SysTick,
SAI DMA err 0; and from flash, JTTY's messages read on the air. Step 50
(`PORTING.md` 50) - WSJT-X's JTTY with upstream's table panel (columns
for 480 px through a new `#ifndef UDG_COLS_JTTY` in User/ui_digi.c, the
DEEPSDR byte-identical), the borrowed RAM at 56 kB, an uptime clock for
its "hh:mm". On the air: the six normative messages at SNR 0 dB.

**The radio's state**: 14.090 MHz, JTTY, from RAM.

**Memory**: AXI 506.3 of 512 kB - the RAM image is at its end. The next
decoder goes in over SWD into FLASH: `make flash` then `ADAPTER=ft2232d
../tools/swd.sh flashsrst build_flash/bringup.bin`, and a press on the
power button (WORKING.md, "Flash over SWD"). Next in the owner's order:
ALE, STANAG, IDENT, APRS, PKT300, AIS, FT8, WSPR, HFDL.

**The bench for JTTY**: `tools/hackrf_gen.py jtty --snr N [--messages 0
2 ..] [--offset-hz F] --out j.iq`, `hackrf_transfer -t j.iq -f 13891500
-s 2000000 -a 0 -x 47` with the radio on 14.090 USB; host:
`deepsdr-ui/out/jttyradio f.f32`.

## 22/11/2026, late night: steps 48-49 (SSTV, HELL) IN FLASH (3274486), pushed

**In flash: `3274486`** - `build_flash/bringup.bin`, 267 936 bytes, sha256
`8177ae11…`, SELFTEST 0, clean build; written over DFU without `:leave`,
read back identical byte for byte, left with the 4-byte `:leave` upload;
the first image to reach sector 2 of bank 1. **Cold boot**: record v4
(slot 0, seq 265), HELL at 14.063 MHz from the FRAM, the memories, screen
and audio 2365 ms after SysTick, SAI DMA err 0; and from flash, Hell's
text read on the air. Steps 48-49
(`PORTING.md` 48-49) - SSTV and SSTV-FM, and Feld-Hell, as upstream has
them, the owner's word; their screens upstream's way (the panel's memory,
nothing kept), SSTV's picture scaled to 263 x 211. On the air against the
HackRF: SSTV Martin 1 and SSTV-FM received, Scottie 1 only above SNR ~30
and jittery, every picture found by line rhythm, none by its VIS header
(upstream's disc_fm.c filter, PORTING 48); Hell's text read at SNR 15.

**The radio's state**: 14.063 MHz, HELL, from RAM.

**The owner's answers, 22/11/2026**: WEFAX's slant estimate (289 ppm
once) is not critical. The 14 touches at (479, 0) were NOT the owner's,
and the touch panel is mounted firmly in the case - only the back cover
is off. So they are phantom touches the firmware sees: to be traced
(the FT6236's report at those moments - a corner, the maximum x and zero
y, smells of a read gone wrong rather than a finger). Open.

**Memory**: AXI 491.7 of 512 kB - 20 kB left for a RAM image. The next
decoders will not fit: time for the owner's U3 bridge and flash over SWD
(below).

**The bench**: `tools/hackrf_gen.py sstv --sstv-mode martin1|scottie1
--snr N [--fm 3000] --out s.iq` (dial 14.230 USB: `-f 14031900`; SSTV-FM
on 145.5 NFM: `-f 145300000 -x 20`), `hell --snr N --out h.iq` (dial
14.063 USB, tone 1000: `-f 13864000`); host: `out/sstvimagen f.f32
out.ppm`, `out/hellaire f.f32 out.pgm`.

## 22/11/2026, night: steps 46-47 IN FLASH (5813452), pushed

**In flash: `5813452`** (steps 46 DSC and 47 WEFAX, `PORTING.md` 46-47,
on top of `766d0a9`) - `build_flash/bringup.bin`, 255 408 bytes, sha256
`e4423f39…`, SELFTEST 0, clean build; written over DFU without `:leave`,
read back identical byte for byte, left with the 4-byte `:leave` upload.
**Cold boot**, from the power button: record v4 (slot 1, seq 260), WEFAX
at 7878.10 kHz from the FRAM, the memories, screen and audio 2367 ms
after SysTick, SAI DMA err 0. **From flash, on the air**: a chart at SNR
15 with the transmitter 80 ppm fast was received and drawn, but SLANTED
- 289 ppm measured, where the same file from RAM had measured 98 and
come out straight. Upstream's slant estimate from the phasing signal
spreads at that SNR (host, six seeds: 65-120 ppm for 80); 289 is outside
that - open, not chased (real DWD charts are usually strong).

The image is 255 408 bytes: sectors 0-1 of bank 1 hold 262 144, so the
next step writes into sector 2 (what is left there is factory code; the
backup is in `Deep-Malahit/backups/`).

**The owner's plan for when the RAM image no longer fits** (22/11/2026):
the owner will bridge pins 1 and 3 of the regulator U3 (and may solder
JP3), so the rail stays up whatever the firmware does, and flash can then
be written over SWD without the power latch getting in the way; while the
radio is open, it is switched off by unplugging the battery. Until then,
SSTV and HELL go in as upstream has them, from RAM while they fit.

Also seen this session: 14 touches at exactly (479, 0) - the clock
corner - in ~40 minutes that nobody made (one in the DSC session too):
the touch controller, with the radio open. Watch for it.

**The radio's state**: 7878.10 kHz (band FAX 8), WEFAX, from flash.

**The bench for WEFAX**: `tools/hackrf_gen.py wefax --snr N --lines 200
--phasing 30 [--ppm P] --out w.iq` (~4 MB a second: 150 s is 600 MB),
`hackrf_transfer -t w.iq -f 7680000 -s 2000000 -a 0 -x 47` with the
radio on band FAX 8; host: `deepsdr-ui/out/wefaxaire f.f32 out.pgm`.

**Memory**: AXI 474.5 of 512 kB - the RAM image has 37 kB left. SSTV and
HELL are the next image modes; the big ones (FT8, STANAG, HFDL) will not
fit a RAM image at all - decided: the owner's U3 bridge and flash over
SWD (above), not a code/data split.

## 22/11/2026, night: step 46 (DSC) committed and pushed, NOT in flash

**In flash: `766d0a9`** (step 45, below) - the owner chose not to flash
step 46 yet. **Committed, checked from RAM**: step 46
(`PORTING.md` 46) - DSC on the decoders' screen, the owner's four fixes to
upstream's dsc.c (small centre corrections keep the phase search; the
search's counts in 1.6 s windows; the bit clock's integrator clamped at
+-0.5 % and cleared at the lock; peaks 8x the floor), this port's own
borrowed RAM (`src/prestamo.c`, 8 kB of D2), and a fifth band family,
**Maritime**, with NAVTEX's three rows and the six GMDSS DSC channels. On
the air against the HackRF at 8414.5 kHz: 20 calls of 20, SNR 5 and 10,
long and short dot patterns.

**The radio's state**: 8412.80 kHz (band DSC 8), DSC, from RAM; the FRAM
holds mode 11, which the flash image does not know (boots AM, allowed).

**The bench for DSC**: `tools/hackrf_gen.py dsc --snr N --dots 200|20
--repeat 4 --pause 8 --out d.iq` (`--format individual|allships|distress`,
`--mmsi`, `--to`), `hackrf_transfer -t d.iq -f 8214500 -s 2000000 -a 0
-x 47` with the radio on band DSC 8; host: `deepsdr-ui/out/dscradio f.f32`
(the radio's loop: scope and dsc_poll()), `out/dscaire` (upstream's, the
decoder alone), `make dsc` (upstream's bench, section 6 new).

**Next**: the owner's pick among the decoders left - JTTY, ALE, STANAG,
IDENT, APRS, PKT300, AIS, WEFAX, SSTV, SSTV-FM, HELL, FT8, WSPR, HFDL;
DCF77; SAM-U/L. WEFAX was proposed: upstream's DWD rows are real stations
to test on. FT8/WSPR want a settable clock; HFDL, STANAG and FT8 will not
fit a RAM image (AXI 462 of 512 kB) - decide the memory split with the
owner first.

## 22/11/2026, evening: step 45 (NAVTEX) IN FLASH (766d0a9), pushed

**In flash: `766d0a9`** (step 45, `PORTING.md` 45, on top of `d95bd4d`,
the three fixes to upstream's navtex.c and its band rows) -
`build_flash/bringup.bin`, 240 000 bytes, sha256 `84812e15…`, SELFTEST 0,
clean build; written over DFU without `:leave`, read back identical byte
for byte, left with the 4-byte `:leave` upload. **Cold boot**, from the
power button: record v4 (slot 1, seq 254), NAVTEX at 4207.80 kHz from
the FRAM, the memories, screen and audio 2359 ms after SysTick, SAI DMA
err 0. **And from flash, on the air**: SNR 8 from the HackRF, both
repeats clean, the centre found by itself at 1668 Hz (4 Hz under the
warm radio's 1672 - the cold crystal). Pushed through this commit.

NAVTEX on the decoders' screen, with the owner's two fixes to upstream
(the tone centre found in the scope's spectrum instead of by zero
crossings, a tap on the scope that holds) and a third that was my call
on the evidence (a lock that moves to the right bit offset after a
slip), plus upstream's three NAVTEX band rows with the dial 1.7 kHz
under the published frequency. On the air against the HackRF at 4209.5
kHz: clean from SNR 8 up wherever the station sits, readable at 3.

**The radio's state**: 4207.80 kHz, NAVTEX, from flash and the FRAM.

**To do next**: the test the
HackRF cannot do: a real NAVTEX station at 518 kHz (or 490) on an
antenna, band NAVTEX (dial 516.3) - the CCIR 476 letters were checked
against upstream's table only, and upstream's table is the one proven
on the air. Stations transmit in fixed 10-minute slots every 4 hours
(ITU-R M.540 B1 letters; the schedule is public). Open upstream
weaknesses left as they are, for the owner to pick: garbage for a few
seconds after each emission, the header chip outliving the lock.

**The bench for NAVTEX**: `tools/hackrf_gen.py navtex --snr N --out
n.iq` (`--repeat`, `--pause`, `--phasing`, `--lead`, `--reverse`;
`--audio --tone 1700` for the host), `hackrf_transfer -t n.iq -f 4009500
-s 2000000 -a 0 -x 47` with the radio on 4207.8 USB NAVTEX; host:
`deepsdr-ui/out/navtexaire f.f32 [centre [reversed [spectrum]]]`
(`NAVTEX_TRAZA=1` prints every centre the spectrum finds), and `make
navtex2` for upstream's bench. `digi_report` over swd-call prints the
decoder's state, the spectrum's pair and score.

## 22/11/2026, night: steps 42-44 IN FLASH (e51e82d), pushed

**In flash: `e51e82d`** (steps 42-44 - CW, RTTY with the three upstream
fixes, PSK31, on the decoders' screen) - `build_flash/bringup.bin`,
231 600 bytes, sha256 `f640693f…`, SELFTEST 0, clean build; written over
DFU without `:leave`, read back identical byte for byte, left with the
4-byte `:leave` upload. **Cold boot**, from the power button: record v4
(slot 1, seq 250), PSK31 at 14.070 MHz from the FRAM, the memories,
screen and audio 2358 ms after SysTick, SAI DMA err 0. **And from flash,
on the air**: PSK31 decoded after a tap on the scope - which found the
signal at 954 Hz, 30 Hz from where it was with the radio warm (the cold
crystal); the tap is the way to tune it. Pushed through this commit.

The PSK31 centre a tap sets is not kept: every boot and every entry starts
at upstream's 1000 Hz. The owner decided so (22/11/2026): not in the FRAM.

**Next, the owner's order**: NAVTEX (HF NAVTEX at 4209.5 kHz is in the
HackRF's range; 518/490 kHz are not) - SITOR-B, 100 Bd FSK 170 Hz, which
hackrf_gen.py's FSK can be extended to. The HackRF and the radio differ
by 60-90 Hz at 14 MHz and it moves with the radio's temperature: measure
(a tap, `digi_report`) before trusting a compensation.

## 22/11/2026, evening: step 43 (RTTY) committed and pushed

**Step 43** (`PORTING.md` 43): RTTY-L / RTTY-U on the decoders' screen,
on the air against the HackRF, and **three fixes to upstream's RTTY in
User/** the owner asked for (config.h's polarity, rtty.c's detector flip
kept apart from the setting, rtty_auto.c: nothing moves without a tone
pair, and it now finds 45.45/170). Flash is still `484b36e` - the owner
chose not to flash yet. Pushed.

**The radio's state**: 14.087,30 kHz, RTTY-L, 45.45 Bd / 170 Hz (what
Auto found last), from RAM.

**Next, the owner's order**: PSK31, then NAVTEX (HF NAVTEX at 4209.5 kHz
is in the HackRF's range; 518/490 kHz are not). `tools/hackrf_gen.py`
gets a subcommand for each; `sim/rtty_auto_aire.c` is the pattern for a
host bench on its `--audio` files.

## 22/11/2026, day: step 42 (CW) from RAM, committed, NOT in flash

**In git, not in flash**: step 42 (`PORTING.md` 42) - upstream's CW
decoder, the Digital family on the mode screen, and upstream's text-mode
screen (tone scope over ui_digi.c's panel, `src/digi.c`), checked on
the glass and on the air against a HackRF. **Flash is still `484b36e`**
(below) - the owner chose not to flash yet. **Pushed.**

**User/ changed this time, and it is a fix for the DEEPSDR too**:
`User/cw.c` (`CW_KM_MESETA` - a weaker station after a strong one no
longer deadlocks the decoder) and `User/ui_digi.c/.h` (`#ifndef` on its
geometry, the DEEPSDR's renders identical). Upstream's `make cw` has two
new cases for the fix; the copies in deepsdr-ui/gfx2 are in step.

**The radio's state**: 14.059,30 kHz, CW, ATT 59, BW 0,5 k, from RAM -
a power cycle brings back flash's image, which reads the FRAM's mode 6
as unknown and boots AM (the owner allows that, 21/11/2026).

**The HackRF bench**, to repeat any of it: HackRF -> 10 dB -> 40 dB ->
the antenna input; `hackrf_transfer -t f.iq -f <carrier - 200 kHz> -s
2000000 -a 0 -x 47` (amp OFF always). The I/Q files come from
`tools/hackrf_gen.py` (`carrier`, `cw`; its header says how): the signal
at +200 kHz, its own tables, noise band-limited to +/-4 kHz with the SNR
in 500 Hz, and `--audio` for the same signal through upstream's host
tools (sim/cwaire). The HackRF and the radio differ by ~9 ppm at 14 MHz.

**Next, the owner's order (simple to hard)**: RTTY - its stubs are the
next block in decoders_off.c, and it uses the SAME scope and panel
(`src/digi.c` grows a branch: its chip, its mark/space lines, upstream's
Shift/Baud buttons). Then PSK31, NAVTEX (HF NAVTEX at 4209.5 kHz is
inside the HackRF's range; 518/490 kHz are not). Also still open: the
SCAN cell, the clock from RDS.

## 22/11/2026: step 41 (FM stereo) IN FLASH, pushed

**In flash: `484b36e`** (step 41 - FM stereo, this port's own - on top
of `88aafb2` below) - `build_flash/bringup.bin`, 198 776 bytes, sha256
`b198f8d5…`, SELFTEST 0, clean build; written over DFU without `:leave`,
read back identical byte for byte, left with the 4-byte `:leave` upload.
**Cold boot**: record v4 (slot 1, seq 214), WFM from the FRAM, "RDS on",
"stereo ON" and the station's name within seconds, the memories, screen
and audio 2112 ms after SysTick, SAI DMA err 0. **Pushed** through this
commit. The owner listened before it was flashed: "the sound is quite
satisfactory".

**Next: the owner picks** - the list below (decoders, the SCAN cell, the
clock from RDS).

## 22/11/2026: step 40 (RDS) in flash (88aafb2), pushed

**In flash: `88aafb2`** (step 40 - RDS, and the header rearranged to
make room for it - on top of `e71764d` below) - `build_flash/
bringup.bin`, 194 880 bytes, sha256 `d5bb3a55…`, SELFTEST 0, clean
build; written over DFU without `:leave`, read back identical byte for
byte, left with the 4-byte `:leave` upload. **Cold boot**: record v4
(slot 0, seq 211), WFM from the FRAM, "RDS on" and the station's name
within seconds, the memories from the FRAM, screen and audio 2108 ms
after SysTick, SAI DMA err 0. **Pushed** through this commit.

**Then, step 41, FM stereo (now in flash, above)** - `src/estereo.c`,
this port's own; 65-75 dB separation on the bench, stereo on the air at
104.3; "WFM ST" in the mode chip; Settings > Radio > Stereo Auto/Mono.
Costs 3.5 ms a block in WFM (frame 79 ms against 72 without).

**Next: the owner picks.** On the list: the other decoders one by one
(each: delete its stubs in decoders_off.c, add its .c, let the linker
speak - PORTING.md step 8), the memory screen's SCAN cell, the clock
from RDS (needs a settable clock first).

## 22/11/2026, ~01:00: steps 37-39 in flash (e71764d), pushed

**In flash: `e71764d`** (steps 37-39 - touch-tuning on the spectrum,
the memory channels in the FRAM, brightness - on top of `22c50fe`
below) - `build_flash/bringup.bin`, 186 672 bytes, sha256 `2d5c4173…`,
SELFTEST 0, clean build; written over DFU without `:leave`, read back
identical byte for byte, left with the 4-byte `:leave` upload. **Cold
boot**: record v4 (slot 1, seq 204), 104.3 MHz WFM with the tuner on the
dial, "Memories: 2 in use, MEM.CSV from the FRAM", screen and audio
2100 ms after SysTick, SAI DMA err 0. **Pushed**: `origin/malahit` has
everything through this commit.

To be confirmed by the owner's hand: the brightness by eye, and the
backlight going dark at once under a held power button (boot.c now puts
PB8 back to an output first). **Next, the owner's order: decoders one by
one, RDS first.** Also open: upstream's SCAN cell on the memory screen.

**Since, from RAM (not in flash): step 40, RDS** - the header made room
(clock over battery, MEM narrowed against them, pills' side air 5 px,
the frequency from x 3, 4 px from "kHz" to the mode chip; strip 109 px
at the widest, 146 on HF), upstream's rds.c in place, name + scrolling
radiotext on the air at 104.3. The owner declined moving MEM down to
the status band for more (JMP/NCO there are inert on this port).

## 22/11/2026, just after midnight: step 9 done and in flash (22c50fe)

**In flash: `22c50fe`** (steps 33-36 on top of the `df61818` below) -
`build_flash/bringup.bin`, 179 440 bytes, sha256 `0ca7feb9…`, SELFTEST
0, clean build; written over DFU without `:leave`, read back identical
byte for byte, left with the 4-byte `:leave` upload. **Cold boot**, from
the power button: record version 4 read (slot 0, seq 171, at 0x4100),
the owner's 104.3 MHz in WFM with the tuner on the dial, English, screen
and audio 2097 ms after SysTick, SAI DMA err 0. Not pushed.

The owner's state on the radio: 104.3 MHz, WFM, 100 kHz step, -46 dB,
ATT 59, theme Dark, AGC Medium, WFM low-pass 15 k, smoothing 25 %,
language English.

**Since, from RAM (not in flash)**: step 37, touching the spectrum
tunes (tap snaps to the signal, drag pans) - checked on the air; step
38, the memory channels (MEM chip; upstream's banco.c, MEM.CSV in the
FRAM at 0x4200) - two test memories left in bank 1: 01 = 104.3 WFM,
02 = 9.6 AM. Upstream's SCAN cell still to do. Step 39, brightness
(TIM16 PWM on PB8, Settings > Display > Brightness, FRAM byte 29) - the
power-off's "dark at once" under a held button needs a hand to confirm.
Next on the owner's list: RDS. The
owner chose the order of what follows: spectrum touch (done), MEM in
the FRAM, backlight brightness, then decoders one by one, RDS first.

**Next: the owner picks** - step 9 has nothing left. Open small things:
the WFM low-pass surviving a reboot was not checked on the radio (same
FRAM path as the rest); WFM is mono, as upstream's is.

## 21/11/2026, late night: steps 33-36 from RAM (now in flash, above)

**Since, from RAM - NOT in flash, flash is still `df61818` below:**

- **The frequency keypad** (`PORTING.md` step 33) - a tap on the
  frequency opens upstream's `ui_kbd.c` at 480 x 320, kHz/MHz tune, out
  of range clamps to 30 MHz / 100 kHz.
- **Suavizado** (step 34) - the trace's average between frames, on the
  Espectro page, measured on the radio.
- **The FRAM record is VERSION 4** (step 34): 64-byte slots at 0x4100.
  **The owner allowed breaking compatibility with older firmware**, so
  an image before this one boots on DEFAULTS over it - and the radio's
  FRAM holds v4 now (seq 156). Writing the new image to flash puts that
  right; a RAM load of an OLDER commit, from here on, comes up on
  defaults and is not a fault. New firmware still reads v1-3 at 0x4000.

- **VHF to 180 MHz and WFM** (step 35) - the owner chose "VHF + tuner
  on the dial": MSi001 AM/VHF/B3 paths and VHF1/VHF2 filters on the
  factory firmware's edges (60/120/250), upstream's WFM hook, the tuner
  ON the dial in WFM and 12 kHz under it otherwise. Every path checked
  over SWD (registers, filter mask, timing, back to 10 MHz AM at 94 dB).

Checked on the glass over SWD (`ui_tap` + `grab.py`), and **WFM heard
by the owner on an antenna: plays fine, mono** (upstream's WFM is mono
by design - demod_am.h, its WFM note). Not checked on the radio: that
the WFM low-pass (BW chip 15/8/4 k) survives a reboot - same FRAM path
as the rest, byte 27 of record v4.

- **English** (step 36) - Settings > Device > Language, upstream's
  idioma.c; everything the port draws in both languages, in the FRAM
  (record v4 byte 28). The owner's radio is in English now.

Step 9 is done. Next: write all this to flash (the owner's
DFU), then step 10 or whatever the owner picks.

**In flash: `df61818`** - `build_flash/bringup.bin`, 169 248 bytes,
sha256 `077fda85…`, SELFTEST 0, clean build; written over DFU without
`:leave`, read back identical, left with the 4-byte `:leave` upload.
Everything is pushed. The owner's state on the radio: 10.000 MHz, AM,
1 kHz step, -46 dB, ATT 59, theme Oscura, AGC Media, BW 0-4,0k, notch
and blanker off, squelch 0 dB, NR off with strength 48.

**What the session did** (`PORTING.md` steps 26-32, each with its
measurements):

| step | what |
|---|---|
| 26 | upstream's demod_am.c + 9 modules beside am.c; .tcmram in the DTCM |
| 27 | the action bar: Modo, Bandas, Paso on upstream's ui_cfg/ui_grid at 480x320; knob cursor; AGC/BW chips; upstream's demodulator boots |
| 28 | the SAI rings in D2 SRAM: RAM image 484 -> 353 kB of AXI |
| 29 | the mode in the FRAM (record v3); upstream's 11 steps GENERATED from its main.c; a band brings its step; band pill follows the dial |
| 30-31 | Ajustes (13 settings, upstream's pages and names, 18 generated themes) kept in the FRAM as an extension older firmware does not see |
| 32 | ui_det.c: Silenciador, Reducción (strength), Volumen, Atenuador; the NR strength was never set (0 = bypass) - 48 now |

**Next session - what is left of step 9:**

1. ~~**The frequency keypad**~~ - DONE from RAM, step 33. Was:
   `ui_kbd.c`, opened by a tap on the
   frequency (`ui_top_freq_hit()` already answers). Same job as ui_det:
   its geometry is 800 px literals; `#ifndef` them with the old values,
   prove the DEEPSDR renders identical (`out/kbd 0` and `out/kbd 1`:
   render them before the edit, keep the PPMs, compare after), lay it
   out in `deepsdr-ui make malahit-menus`,
   then `src/menus.c` + `radio_band_go()`-style tuning.
2. ~~**WFM**~~ - DONE from RAM, step 35, heard by the owner. Was: upstream's WFM hook takes 512 frames at 192 kHz, exactly
   this port's chunk, but demodulates the station at 0 Hz while this
   port parks the LO 12 kHz below the dial (am.h). Either tune WFM with
   the LO on the dial, or mix it - decide first, with the owner.
3. ~~**Smoothing**~~ - DONE from RAM, step 34, with the record v4.

**How this session worked, and it is worth keeping:** nobody needs to be
at the bench to test the UI - `tools/grab.py` reads the panel's GRAM
(9 s a screenshot) and `swd-call ... ui_tap x y` presses it; check each
call printed `stopped at` (WORKING.md). Every upstream UI edit was
proven with before/after renders of the DEEPSDR screens, byte for byte.
Every FRAM format change was proven against the OLDER firmware too:
build the flash's commit in a `git worktree`, load it over the new
record, read its boot line, load the new one back.

## 21/11/2026, night: steps 8, 9 and 28 in git and IN FLASH

**In flash: `93eaba6` since later the same night - see below.** Before
that, `4d9848a` - `build_flash/bringup.bin`, 153 544 bytes,
sha256 `deb595dd…`, SELFTEST 0, clean build; written over DFU without
`:leave`, read back identical byte for byte, left with the 4-byte
`:leave` upload. **Cold boot**: settings from the FRAM (10 MHz, -46 dB,
1 kHz step, ATT 59), touch and add-on board up, upstream's demodulator
playing, screen and audio 2019 ms after SysTick, SAI DMA err 0, no
overrun.

**One thing to watch, not a fault so far:** after the cold boot
`baseband: station` started at 9 and climbed slowly (21 at one minute,
23 at 72 s) where every warm RAM run today read 28, while the spectrum
peak read 94 dB throughout. `station` is a correlation at EXACTLY
+12 kHz over a 42.7 ms block, so it falls off for a carrier only a few
hertz away - 1 ppm of the 22 MHz reference is 10 Hz at 10 MHz - and the
reference was cold. **It settled: 27 by five minutes and flat after**,
DMA err 0 and no overrun throughout, and the owner's taps on Ruido and
Ajustes all landed. The deaf cold start (`station` 3-8, FLAT until a
re-init) looked different. If a cold boot ever reads low and STAYS low,
that is the deaf start again.

Step 9, from `PORTING.md` step 27, in short:

- **Bandas, Modo, Paso** open upstream's own screens (`ui_cfg.c`,
  `ui_grid.c`) at 480 x 320, laid out on the PC first (deepsdr-ui
  `make malahit-menus`, 0 labels overflowing) and then seen ON THE GLASS.
  Choosing tunes / switches mode / sets the step and closes the screen.
  Ruido = upstream's NR on/off, Volumen = small knob back to volume.
  Big knob in a menu = cursor, its press = choose. AGC and BW chips
  cycle; the band pill opens the band screen. Upstream's demodulator
  boots (am.c still in the image: `demod_path 0` for the click A/B).
- **The bench can now see the panel and touch it**: `tools/grab.py`
  (the panel's GRAM over SPI3 MISO, 9 s a screenshot) and
  `swd-call ... ui_tap x y`. Negative swd-call arguments must be given
  as `0xFFFFFFFE`, not `-2` - OpenOCD silently does not set the register.
- Upstream edits: `#ifndef` geometry + named text offsets in
  `ui_grid.h/.c`, `ui_cfg.h/.c`; nine DEEPSDR renders byte-identical
  before/after (`PROCEDENCIA.md`).

**Memory: the SAI rings went to D2 SRAM** (`PORTING.md` step 28): RAM
image 484 -> 353 kB of AXI, nothing slower, DMA errors 0. D2 still has
160 kB free (SRAM2 half, SRAM3) and the DTCM 50 kB. Still cheap:
`ui_top.o` carries its own static copies of font_ui_10/10b (8 kB) -
`src/fonts_menu.c` shows how to drop them.

**Flash is behind:** it holds `41a0523`, before steps 8-9 and the
rings. A RAM image loaded over it inherits that image's DMA writing
into AXI at the OLD ring addresses until our sai1 re-arms - harmless so
far, and gone once the flash carries the D2 layout too (both images
then put the rings at the same D2 address). Writing flash is the
owner's DFU, two button presses.

**Done since (`PORTING.md` step 29) and IN FLASH: `93eaba6`** -
154 856 bytes, sha256 `0e05b56c…`, clean build, written over
DFU, read back identical, left with the 4-byte `:leave`. Cold boot: the
v3 record read (slot 1, seq 74), "Mode: AM, from the FRAM", screen and
audio 2053 ms, DMA err 0. Mode kept in the FRAM (record v3), upstream's
eleven steps generated from its main.c, a band's own step on choosing
it, the band pill following the dial. Firmware older than 93eaba6
cannot read a v3 record and boots on defaults.

**Ajustes works and is kept in the FRAM** (`PORTING.md` steps 30-31,
from RAM): 13 settings on upstream's three pages, the 18 themes
generated from upstream, stored as an extension of the v3 record that
the flash's older firmware does not see - checked on the radio by
loading 93eaba6 over it.

**ui_det.c too** (`PORTING.md` step 32): Silenciador, Reducción
(strength), Volumen and Atenuador on upstream's detail page, squelch and
NR strength in the FRAM. The NR strength had never been set (0 = bypass)
- the Ruido button did nothing until this; 48 now.

**Open in step 9:** smoothing (the third continuous one upstream has -
the port's waterfall/trace smoothing API first); the frequency keypad (`ui_kbd.c`, tap on
the frequency); WFM (upstream's WFM wants the station at 0 Hz, this port
keeps it 12 kHz off the LO).

## 21/11/2026, evening: step 8 started, upstream's modes run

**What is in flash is still `41a0523`** (sha `214e3e8b…`). What is new
was checked from RAM only: `PORTING.md` step 26.

- **The census was the answer, and it was small.** `demod_am.c`'s
  106-file closure is the `#include` one; to LINK it needs ten modules
  and 52 decoder hooks answering "off" - exactly what upstream's host
  bench stubs (`deepsdr-ui`, `make demod`, `sim/demod_stubs.c`). On this
  port's flags: ten files clean, four errors in `demod_am.c` on one
  spot (speaker pin, PB7 there, PE1 here: an `#ifndef` upstream,
  GD32 disassembly identical before and after, `PROCEDENCIA.md`).
- **Memory, settled without the owner's buttons:** upstream's `.tcmram`
  is CPU-only by upstream's own rule (the GD32's TCM has no DMA either),
  so it now lives in the DTCM, NOLOAD, zeroed by the startup (all six
  objects' sections checked to be zeros). RAM image AXI 439 -> 409 kB
  before the graft, **460 / 512 kB with it**, DTCM 32 / 128 kB. The SWD
  RAM loop survives. Next lever when a decoder needs it: the 128 kB of
  SAI rings into D2 SRAM.
- **The graft:** `demod_am.c`, `semibanda.c`, `nco.c`, `nco_tabla.c`,
  `nb.c`, `anotch.c`, `nr_ss.c`, `sam.c`, `rapido.c`, `bip.c` in place;
  `src/demod.c` cuts each 8192-frame half into 16 upstream calls of 512;
  `src/decoders_off.c` the stubs, type-checked against upstream's
  headers. **am.c still boots**; upstream is switched in the running
  radio: `swd-call.sh build/bringup.elf demod_path 1|0`,
  `demod_mode 0..5` (no WFM), `demod_mix <hz>`, `demod_report`.
- **On the radio, by the owner: every mode checked, "seems all fine"**
  - by ear, on the generator; no measurement of the audio yet. So the
  mix sign (+12000 Hz, predicted from the I/Q order) is right: wrong,
  AM would have been silent on the dial.
  `demod_report` in LSB: hook **11.9 ms of 42.7** (am.c's AM: 9.0),
  worst 808 us per call, SAI overruns 0, sink errors 0, silent calls 0.
  Frame 42.7 ms against 47.5 at the panel-DMA step, with MORE in the
  interrupt - the DTCM is the likely reason and was NOT A/B'd.

**Open, for the next session:**

1. Commit (the owner asks for it), then decide whether upstream becomes
   the boot path. Before that, by ear: the **retune click** - am.c has
   the predicted fill (step 25), upstream's path has none, so tuning
   with upstream on may click again.
2. No mode UI yet: the mode is set over SWD only. The mode chip and
   the buttons are step 9 territory.
3. WFM is a separate upstream hook at another block size - not wired.
4. `swd.sh id` HALTS the core (`whoami` starts with `halt`) and does not
   resume. Run on the radio this session, the console was silent after
   it - whether that was the cause was not established. Resume by hand,
   or give `whoami` a `resume`.

## The session before: end of 21/11/2026, afternoon — the plan for step 8

**What is in flash is exactly `41a0523`** (sha `214e3e8b…`, 104 960
bytes), verified by read-back and a cold boot. Nothing is open from
this session. What it did, each with its own section below and its own
step in `PORTING.md`:

| step | what | the number |
|---|---|---|
| 21 | the panel on DMA, blocks chained from SPI3's EOT interrupt | frame ~80 -> ~47 ms |
| 22 | the touch controller left alone 300 ms after its reset | lost 2/20 -> 0/20 |
| 23 | dial, volume, step kept in the FM25W256 FRAM (checked to BE FRAM first; factory content backed up) | cold boot restores them |
| 24 | ATT and preamp kept too; the dial no longer loses 1 Hz a retune | 14 993/29 990 dials off -> 0 |
| 25 | the retune click filled with the modulation's own period instead of faded | -7.0 -> -47.9 dB rms |

**The next session: PORTING.md step 8, the upstream DSP tree** - the
modes. The owner chose it, 21/11/2026. The radio is AM-only today, on
this port's own `am.c` and a scaffold `main.c`. What is known already
(`PORTING.md`, the box under step 7, and §3.3):

- `demod_am.c` is the hub of every mode, and its transitive closure is
  **106 `.c` files, 72 126 lines**; upstream has no switch to leave
  modes out, so it comes as essentially all of `User/` at once. 12 of
  the files touch GD32 registers (`lcd_dma.c` - already replaced by
  `compat/` -, `ipa_blit.c` -> DMA2D, `spi_flash.c`, ...).
- Storage is decided: **build without the disk** - no SPI NOR, no SD on
  this board - so maps, the station database, screenshots and USB mass
  storage are off. Settings already live in the FRAM (`settings.c`).
- Upstream's `main.c` (39 094 lines) replaces the scaffold loop and
  brings the band table, menus, keypad and FT8 screen with it - the rest
  of step 9.

**Start with a census, not with code**: compile that closure against
this port - storage and USB stubbed - and let the compiler and the
linker write the work list (undefined symbols, GD32 registers, missing
headers), sorted by file. That turns 72 000 lines into a number.

**And settle MEMORY before the census can mislead.** Today:

| image | AXI SRAM (512 kB) |
|---|---|
| flash image, `.data` + `.bss` | 335 kB |
| RAM image (code too), `make` | 439 kB |
| RAM image, `SELFTEST=1` | 98 %, 8 kB stack included |

72 000 lines of code will not fit a RAM image that also carries the
code, so **the SWD RAM-load loop - the whole working method of this
port, `WORKING.md` "The loop" - stops working the day step 8 links**,
unless the image is split: code in AXI, data elsewhere. Unused today:
**DTCM 128 kB** (CPU only - right for DSP state, wrong for any DMA
buffer: `spi3.c`'s `dma_reachable()` and `sai1.h` say why), **D2 SRAM1-3
288 kB** (DMA-reachable; needs its RCC clock bits), SRAM4 64 kB in D3.
The other way out - every test a DFU write - costs the owner two button
presses a load; decide with the owner, not by default.

## 21/11/2026, night: the retune click — predicted, not faded — in git and in flash

**In git and in flash.** `build_flash/bringup.bin`, 104 960 bytes,
sha256 `214e3e8b…`, written over DFU, read back identical, left.
`PORTING.md` step 25, `WORKING.md` "The retune click, part two".

The dull click on every retune with a signal on the dial was the 19/11
hold's own hole in the modulation. The window is now filled with the
envelope's last period (`am.c`, `pred_period()`); measured on the
codec's output, A/B interleaved in one run: -7.0 -> -47.9 dB rms re the
tone, >2 kHz -20 -> -50 dB. The owner listened to the RAM image: "Всё
хорошо".

**The 10 MHz digital noise is the owner's, and parked.** The owner, the
same day: the SMA socket sits loose in the home-made aluminium case, not
fixed with its nuts, so its ground does not reach the case - the bond
SIGUIENTE already said makes the noise go. A hardware fix, the owner's
to make, later. Nothing in the firmware to chase until then.

**Open from this:**
- The prediction was measured on a pure 1 kHz tone, its best case. On
  speech and music it was only listened to - no numbers. If a retune on
  the air ever sounds like a stutter, `RETUNE_TEST` 2 and
  `tools/clickaudio.py` on a broadcast station are the instrument.
- `SELFTEST=1` in RAM is at 98 % of AXI SRAM. The next buffer that
  grows wants the 128 kB of DTCM - CPU-only memory, and the envelope
  history is CPU-only - rather than another squeeze.

## 21/11/2026, late: ATT and preamp remembered too, and the dial keeps its hertz — in git and in flash

**In git and in flash.** `build_flash/bringup.bin`, 103 728 bytes,
sha256 `b9f9e4da…`, written over DFU, read back identical, left.
`PORTING.md` step 24.

- **ATT and preamp in the FRAM** (the owner asked): the settings record
  is version 2, 24 bytes - the gain reduction the ATT pill shows and
  the preamp added. When a record has them, the boot restores them and
  `rf_autorange()` does not run; it runs only with nothing to restore.
  Version-1 records still load (dial, volume, step) - checked on the
  radio before the first v2 save.
- **The dial no longer loses a hertz a retune.** `msi001_plan()` now
  rounds `f_actual` instead of truncating it. `MSI_ROUND_TEST`, on the
  radio, arithmetic only: before, 14 993 of 29 990 dials across HF read
  1 Hz under their request and 1 000 detents of +1 kHz from 10 MHz ended
  at 10 999 541; after, 0 of 29 990, and every walk - 1 kHz, 100 Hz,
  10 Hz, up and back - ends exactly where it should.
- **What the bug left in the FRAM is cleaned at load**: a stored dial
  off the 10 Hz grid (the finest step) is rounded onto it, with a line
  on the console. The owner's 9 000 003 came back as 9 000 000.

**Cold boot from flash**: ATT 59 dB, preamp OFF "from the FRAM ...
rf_autorange() not run"; dial 9 000 000 (rounded from 9 000 003),
-29 dB, 10 kHz step; record v2, seq 30. Boot **1 978 ms** - the
autorange's captures were most of the difference from ~2.65 s.

## 21/11/2026, evening: the radio remembers the dial, the volume and the step — in git and in flash

**In git and in flash.** `build_flash/bringup.bin`, 102 912 bytes,
sha256 `b74abb2c…`, written over DFU, read back identical, left. The
first cold boot from it came up on the stored 9 990 093 Hz, -31 dB,
100 Hz (slot 1, seq 10); touch found, no I2C3 line, boot 2 763 ms.
`PORTING.md` step 23, `BOARD.md` "FM25W256 — FRAM", `settings.h`.

- **D11 is FRAM**, identified by behaviour before anything was written
  (the owner asked for that first): no busy bit and no page wrap on a
  96-byte write across a 64-byte page line, no RDID, 32 kB. Test image
  `FRAM_TEST=1|2`, built into a scratch `BUILD_DIR`, never `build/`.
- **Its 32 kB went to `Deep-Malahit/backups/fram_a.bin`/`fram_b.bin`
  first** - it holds the factory firmware's settings (0x0000-0x0CFF,
  0x7000-0x7FFF). Ours are at 0x4000-0x403F; a full read afterwards
  differed from the backup in those 40 bytes only.
- **On the radio:** blank FRAM -> defaults; the owner tuned, changed
  volume and step (each saved a second later, slots alternating, seq
  1..10), held power off, switched on; the next RAM load came up on
  9 990 093 Hz, -31 dB, 100 Hz - the last save, exactly.

**Found on the way - FIXED later the same evening (section above): the
dial lost up to 1 Hz per retune.**
The saves show it: 10 000 000 Hz in 1 kHz steps became 9 990 997, then
in 100 Hz steps 9 990 093. `msi001_plan()` reports `f_actual` by
integer division - truncated - and `dial_tune()` takes the next dial
from `s_tuned_hz`, which is that truncated figure plus the IF. The
synthesiser's step is ~0.33 Hz, so rounding `f_actual` to the nearest
hertz instead (half the divisor added before the division) should make
round dials stay round. One line, but in the tuner's arithmetic: check
`err_hz` and the 10 Hz step across the generator after changing it.

## 21/11/2026, later: the touch at power-on — measured, fixed, in git and in flash

**In git and in flash.** `build_flash/bringup.bin`, 100 576 bytes,
sha256 `c10ada62…`, written over DFU ~12:27, read back identical, left
with the 4-byte `:leave`. `PORTING.md` step 22, `BOARD.md` "Touch —
FT6236".

**Three cold boots after the write, all alike:** no `I2C3 : bus
recovered` line (the AFR-before-MODER fix: the recovery now needs 0
clocks at a power-on), touch found, boot **2 753 ms** each time. Read
over SWD after the last: 1 identify read, SDA never low, 0 recoveries,
1 attempt.

The owner did three more cold boots of `deba396`: boot times 8 479,
2 647 and 2 647 ms. The first of them: `*** no answer at 0x38 ***`,
touch dead for the session, SDA stuck from the 6th read. With the
first one that makes two bad power-ons of four, both stuck at read 5-6.
And `I2C3 : bus recovered, -1 clocks` on all four.

`test_touch_wake()` (`TOUCH_WAKE_TEST=n`, off by default) reproduced it
warm and separated the fixes - 20 resets each, interleaved:

| after the reset | not found | SDA stuck | mean |
|---|---|---|---|
| 120 ms, no recovery (deba396) | 2 / 20 | 3 / 20 | 629 ms |
| 120 ms + recovery in the poll | 0 / 20 | 3 / 20 | 184 ms |
| 300 ms + recovery (the fix) | 0 / 20 | 0 / 20 | 311 ms |

Built for that run with `make BUILD_DIR=<scratch> OPT="-O2 -g3
-DTOUCH_WAKE_TEST=20"` and loaded to RAM - a test image never lands in
`build/` or `build_flash/`.

Three cold boots are three; the bad rate on the old code was two in
four cold and two in twenty warm, so a bad boot from here on would mean
a second cause - read the touch counters over SWD (`s_dbg_*` in
`touch.c`, addresses from `build_flash/bringup.elf`) before reloading.

## 21/11/2026, afternoon: the panel on DMA — frame ~80 -> ~47 ms, in git and in flash

**In git and in flash.** `build_flash/bringup.bin`, 100 392 bytes,
sha256 `6f991a4e…`, written over DFU ~12:13, read back identical byte
for byte, left with the 4-byte `:leave` upload (see below).

The panel's pixels go by DMA now (`PORTING.md` step 21; `WORKING.md`,
"The panel on DMA, and why the queue runs from an interrupt"): a queue
of eight 4-row slots, DMA1 stream 2 on request 62, each next block
started by SPI3's end-of-transfer interrupt at priority 0, above the AM
block interrupt. Measured on one run, the switch flipped over SWD
(`swd-call.sh build/bringup.elf ili9488_dma_enable 0|1`), generator on
the dial: **frame median 79.9 ms polled -> 47.5 ms (21 fps)**, waterfall
48.3 -> 30.2 ms. A first version that started blocks from the display
loop stopped at 65.5 ms, and why it stopped is the useful part: the
8.4 ms AM interrupt idles any bus the CPU has to restart.

Seen on the radio: self-test 256 B in 69 us (68.3 us of bit times),
118 455 transfers, 0 failed, 0 stalls, `dry 0`, no block overrun, the
carrier at full level throughout. FEIF on every transfer - explained
as far as it can be without a test, harmless, `WORKING.md` says why.

**Checked by the owner, same afternoon, from RAM:** the picture is the
same with and without the DMA - and with it **the waterfall is much
smoother; without it there was a flicker, with it it is clean**. The
audio is unchanged. The 10 MHz digital noise was not noticeable (it
had been expected to sound steadier, not louder).

**The first cold boot of this image from flash, ~12:15: it works, and
it took 4.46 s instead of 2.7.** Panel DMA on, probe 70 us, the carrier
at full level, transfers clean. The extra 1.8 s is the TOUCH, not the
panel - read over SWD from the running radio afterwards, without a
halt (`swd.sh -c init -c "mdh <addr> 1"`, addresses from
`build_flash/bringup.elf`):

| `touch.c` / `i2c3.c` | read | meaning |
|---|---|---|
| `s_recover_clocks` | -1 | the recovery before the reset: SDA never came back |
| `s_dbg_after_reset` | 0x03 | both lines high after the reset pulse |
| `s_dbg_sda_low_at` | 5 | SDA found low from the 5th identify read on |
| `s_dbg_rc_at` | 0 | ... and that read had failed |
| `s_dbg_tries` | 66 | the first identify ran all 60 tries; the second, after recovering the bus again, got it on its 6th |

The console showed only `I2C3 : bus recovered, -1 clocks` - the
identify's counters print only when BOTH attempts fail. **This is the
"touch controller silent" seen once before (section below), now at a
real power-on - so by that note's own rule it is real.** Nothing links
it to the DMA that can be seen: another bus (I2C3, PA8/PC9), no shared
pins, and the queue's interrupt only writes CS and DC through BSRR.
One cold boot is one sample; two or three more, watching the boot time
and that console line, say whether it is every cold start or some.
`touch_init()`'s second attempt is what saved this one.

**Not run:** `make SELFTEST=1` builds (93.96 % of AXI SRAM in the RAM image); it
  has not been run.

**Next, in order of what the radio gains:**
1. ~~**The touch at power-on**~~ - measured, fixed and cold-booted, see
   the section above.
2. ~~**Remember the dial and the volume**~~ - done that evening, see the
   top section. (Was:) across power-offs - FM25W256
   FRAM on SPI2, `BOARD.md` section 6, no driver yet. The same FRAM
   could keep the crash record.
3. ~~**The dial's 1 Hz per retune**~~ - fixed, see the top section.
4. The 100 kHz-step test for the 10 MHz digital noise (below).
5. The frame is now near the bus: one waterfall alone is 32.4 ms of
   wire. Going faster means fewer bytes (the waterfall shorter, or
   redrawn less often than the trace) or a faster SPI clock than 30 MHz
   - and 30 MHz is already 1.5 times the datasheet's (ILI9488 17.4.3,
   4-line SPI: `twc` 50 ns minimum, 20 MHz), and a faster clock moves
   the digital-noise comb.

## 21/11/2026: in flash and verified — fast boot, buffered console, a crash that can be switched off, no more deaf cold starts

**In git and in flash:** the fast boot (`SELFTEST`, `PORTING.md` step
18), step 20 - the deaf cold start, below - and step 19: the buffered console (frame ~113 ms
-> **~80 ms, 12.5 fps**), the first-capture-after-arm fix, and the crash
path - `fault_park()` flushes the console and polls the power button,
`boot_standby()` clears pending exceptions so it really sleeps, and
`core_clean` clears a pending SysTick. All of it tested on the radio over
RAM; the crash path with a deliberate fault (a throwaway build, not in
the tree) and the owner's hand on the button. **Both ways of switching
off were checked to the end**, the normal 3 s hold and the same hold
after a crash: the backlight goes at 3 s, and after the release the
debug port is dead - the chip really unpowered, not just dark.

**Seen once, not chased:** a RAM load onto the OLD flash image while its
37 s test boot was running left the touch controller silent (`*** no
answer at 0x38 ***`), and the boot spent 6 s scanning the bus for it
(8.3 s instead of 2.5 s). Most likely the load caught the old image
mid-transfer with the FT6236; it did not happen on any load over the new
image. If it shows up after a cold boot of the new image, it is real.

**How the flash is written now** (first on 21/11/2026, ~00:15; the
current image is in the next section): over DFU WITHOUT `:leave`, read back (`-U`, same length) and identical byte for
byte, THEN left with a 4-byte `-s 0x08000000:4:leave -U` (its "get_status"
error is the device leaving, normal). It boots cold in ~2.7 s (2.3 s
before the add-on board's 200 ms), touch works. That write-verify-leave sequence is the one to repeat;
`tools/flash-dfu.sh` still writes with `:leave` and verifies nothing.

**FOUND AND FIXED 21/11/2026, IN FLASH AND VERIFIED: the deaf cold
start.** Some cold starts came up with no carrier at all (`leak DC`
normal, interrupts counting, `station` 3-8, ADC ~7 %) until anything
re-ran the init. Caught live the morning after - the owner switched on
cold, it was deaf, and nobody reloaded:

1. A snapshot of GPIO, SPI1 and the clocks matched a good start exactly
   (PA15 differed: it is the panel's CS, caught mid-transfer).
2. ONE call over SWD, `tools/swd-call.sh build_flash/bringup.elf
   addon_set_filter 2`, and the carrier was back - console, screen and
   the owner's ear. The add-on board's 74HC595 had lost the filter code.
3. `test_addon_cold()` (`main.c`, `ADDON_COLD_TEST`) then powered the
   add-on board down and up 96 times with the MCU warm. The relay is
   innocent; it is TIME: writes 10-20 ms after `Vext_ON` are lost every
   time, from 25 ms never. `BOARD.md` section 7 has the table.

`addon_init()` waited 10 ms; it now waits `ADDON_RAIL_MS` = 200 ms when
it finds the board unpowered. The boot's real writes had landed at
~15-25 ms - pushed there by console lines - which is why it came and
went, and why a cold morning found it.

**Verified from flash, 21/11/2026 ~11:20**: `build_flash/bringup.bin`,
96 968 bytes, sha256 `5b7cb243…`, written, read back identical, left.
Four cold starts in the console log (the owner counted about five, with
pauses between them), the first straight after DFU `:leave` - the very
case that had come up deaf the night before - and every one with the
carrier at full level: autorange 44 dB at 41-44 % ADC, peak +12 000 Hz
124-125 dB. Boot 2.68-2.70 s, the 0.2 s of the new wait included. A
deaf start from here on would mean a second cause. The old flash
image's deafness, which this does not obviously explain (its tests
rewrote the filter seconds after power-up), is moot with that image
gone.

The same log is a reminder about `baseband:`'s verdict: two of the four
starts read `station` ~200-260, under its 400 threshold, so no
`<- carrier on the dial`, with the carrier at full level and heard. A
±12 Hz probe follows the generator's drift; `peak`, `adc` and the
autorange are the reception test.

**The OLD flash image did not receive the generator after a power-on,
20/11/2026 late.** `leak DC` normal (~1 680) and the block interrupt
counting, but `station` 4-8, the peak wandering over noise, SNR 10 dB;
a RAM load of the new image a minute later, nothing touched on the
bench, had it at full level (`adc 43%`, peak +12 000 Hz 124 dB), and the
owner heard and saw it. Its boot log was not captured, so its relay and
filter decisions are unknown. The new image did the same - see
the OPEN paragraph above.

**Two things about this bench, also from tonight:**
- **There is no watchdog.** Nothing in our firmware starts the IWDG and
  the option bytes leave it to software. Every note below that says "the
  watchdog resets it after 32 s" is about the factory firmware.
  Whether the radio WANTS one is a decision, not done: on this unit a
  watchdog reset is a power-off.
- **`station` in the `baseband:` line is a ±12 Hz probe.** It read ~20
  instead of ~900 tonight with the carrier at full level and the audio
  normal - most likely the generator a few tens of hertz off 10.000 MHz.
  It is not a reception test; `peak`, `adc` and the ear are.

**Three new RAM-load traps tonight, all fixed, all in `WORKING.md`** under
"LOADING OVER SWD RESETS NOTHING" - the old image's DMA, a halt inside
the block interrupt (`irq 0/0`, no audio), and a SysTick left pending by
a parked crash (the radio switches off on the next load). **If a RAM run
shows `irq 0/0`, or the radio dies on a load, start there.**

**Next, in order of what the radio gains:**

1. ~~**The panel on SPI DMA**~~ - done the same afternoon, see the
   section above.
2. **Remember the dial and the volume** across power-offs. Every boot
   starts on 10.000 MHz at -24 dB; there is an FM25W256 FRAM on the
   board (`BOARD.md` section 6) and no driver for it yet. The same FRAM
   could keep the crash record, which a power-off now loses.
3. The 100 kHz-step test for the 10 MHz digital noise (below), when the
   owner has the radio in hand.

## THE RADIO RUNS OUR FIRMWARE FROM FLASH — read this first

Since 20/11/2026 the factory firmware is NOT in flash: ours is, in bank
1 sectors 0–1, and it boots cold from the power button. The factory
image is backed up outside the repo (`Deep-Malahit/backups/`, README
there) and the round trip — factory restored, then ours again — has
been done once, over DFU, and verified. `WORKING.md`, "The way back",
has the table and the update procedure. In short:

- **Update**: `make flash` in `bringup/` (builds only), then switch on
  with BOTH encoder buttons held and
  `dfu-util -a 0 -s 0x08000000:leave -D build_flash/bringup.bin`.
- **Power**: short press on; hold more than 3 s off. After a DFU
  `:leave` it switches itself off — correct.
- **RAM loads still work** for development: switch on, then
  `swd.sh ram build/bringup.elf` as before. What they inherit is now
  OUR firmware's state, not the factory's — a different set of
  assumptions; keep that in mind before trusting one again.
- **THIS UNIT IS MODIFIED** (`BOARD.md` section 3): the MCU's own supply
  is latched by PC6 or the power button. Any reset is a power cut;
  "off" is no power at all; SWD is dead when off.
- **The boot is the bring-up image** in what is in flash today: 37 s
  of self-tests before the main screen. The fast boot is built and
  waiting to be written - see the section above.
- `make flash` writes nothing and never will; `swd.sh flash` uses
  `reset halt`, which does not work on this board — do not use it.

## The tuning arrangement changed again, and this one is modelled

The zero-IF build the previous session left untested was **replaced
before it was ever loaded**. At zero IF the AM carrier and the
oscillator's leakage are the same DC term, and `am.c`'s DC subtraction
removed both: `tools/ifmodel.py --zero-if` puts the 2nd harmonic 7 dB
above the tone with the carrier 0.5 Hz off, and the tone gone at 0 Hz.
The bench generator sits 2 250 Hz off the dial, so no bench test could
have shown it. `WORKING.md`, "Forward again, to a fixed 12 kHz", has the
whole story, including what the RE report does and does not say.

What is in the tree now:

- **The tuner is parked 12 kHz below the dial** (`AM_IF_HZ` in `am.h`),
  on every detent. No window, no re-park.
- **`am.c` subtracts the leakage at DC, then rotates by +12 kHz** with an
  exact 16-entry table. The sign is the one `am_probe()` measured for
  the old Fs/4 mixer, not a new derivation.
- **The panadapter shows 168 kHz centred on the dial** (bins [64, 512));
  the leakage line is 12 kHz left of centre.
- **The console's `baseband:` line** reads `leak DC / station / mirror`
  and flags it when the mirror is the loudest.

`python3 tools/ifmodel.py` models the new chain: clean from 0 to 100 Hz
of carrier error.

**Run on the radio twice, 19/11/2026, generator off:** boots, `Tuning :
dial 10000000 Hz, tuner 9988000 Hz`, 572 and 456 frames in the display
loop, no fault, stayed on both times. `leak DC` steady at 1 650-1 780
(the old figure was 1 712).

**Something is on 10.000 MHz.** `station` beat `mirror` in 52 of 65
lines on the first run and 46 of 52 on the second (medians 78/35 and
171/47, peaks to 625, three `<- carrier on the dial` verdicts) - a weak,
fading signal within about ±12 Hz of the dial. It was first written down
as noise, from glancing at a few lines; counting them said otherwise.

**It is the radio's own interference, and it settled the sign.** The
owner, same evening: nothing on the antenna; the stock firmware shows a
leak at 10 MHz too; in the headphones it is bursts of pulses, plainly
digital, most likely the panel or the touch controller; it fades
smoothly when the dial is moved off 10 MHz.

- **The rotation's sign is CONFIRMED on hardware**, without a
  generator, by three things that do not share an assumption: the
  stock firmware puts the leak at 10 MHz; `am_probe()` puts it on the
  station side; and the audio path plays it with the dial on 10 MHz.
  With the sign wrong the dial at 10 MHz would play 9.976 MHz, the
  10 MHz leak would sit 24 kHz outside the 4 kHz channel, and it would
  only be heard with the dial at 10.024 MHz.
- **It says NOTHING about the dial's absolute accuracy.** It is made on
  this board from this board's clocks, so it lands where the board's
  own reference puts it. The 2 250 Hz and `sai1.h`'s "X1 ... measured
  1500 ppm in step 1" (repeated in `PORTING.md`) stay open - and they
  do disagree with each other: 1 500 ppm is 15 kHz at 10 MHz.
- It is also the zero-IF failure case in real life - a carrier within
  hertz of the dial - and it demodulates. "Audible" is all that says;
  a pulse train is no test of distortion.

**How it gets in - measured by the owner, 19/11/2026: bonding the
antenna socket's ground to the case makes the digital noise go away.**
So it arrives through the connector's ground, common-mode, rather than
as a field on the input. A proper bond is a hardware job and the owner
is designing one ("not a snotty wire"); until it exists, the 10 MHz
burst noise is a property of the bench, not of the firmware.

**Where it comes from - a guess with arithmetic, not a measurement.**
The panel's SPI runs at 30 MHz with 3 bytes a pixel: 30 MHz / 24 bits
is a 1.25 MHz pixel rate, and its 8th harmonic is exactly 10.000 MHz.
The trace and the waterfall go out for 38 + 41 ms of every 120 ms
frame, which would be the bursts. The touch controller's I²C is the
other candidate, though a weak one: it runs at **100 kHz** (`i2c3.c`,
standard mode on purpose), so 10 MHz would be its 100th harmonic, from
slow open-drain edges. **The test that separates them** is the knob,
100 kHz step: a 1.25 MHz comb is also at 8.75 and 11.25 MHz and not at
10.1; a 100 kHz comb is at 10.1 and not at 11.25. If it is the SPI comb
it is in every 1.25 MHz across HF, and that is worth knowing before
anybody calls a band deaf.

### What to check the first time the generator is connected

Item 1 is already settled by the 10 MHz leak (above); it stays here as
the check to repeat if `am.c`'s rotation or the slot order is ever
touched.

1. `baseband:` - the line ends `<- carrier on the dial` when `station`
   is over 400 and four times `mirror`. **The leakage (`leak DC`, ~1 700)
   is normally the largest of the three and that is fine** - at the
   bench level the carrier read ~715. If the line says
   `MIRROR LOUDEST`, the rotation turns the wrong way: flip the sign of
   `k_rot_s` in `am.c` (and nothing else - the probe uses the same
   table, so it flips with it). The 400 floor was measured once, on
   noise; if a real carrier reads below it there is no verdict, and
   the two numbers have to be compared by eye.
2. The carrier sits under the centre mark of the trace, the leakage
   line 12 kHz to its left, and the ruler reads the dial frequency in
   the middle.
3. **The test the bench could not do before:** set the 10 Hz step and
   tune across the carrier in single detents, through the point where
   the readout matches the generator. The tone must stay clean at
   every step. The generator's 2 250 Hz error means "the readout
   matches" is not "zero beat"; tune until the console's peak sits at
   `+12000 Hz` from the tuner.

## Noticed on the first run, not chased

**The frame is 120 ms (8 fps), and the trace alone is 38 ms.** WORKING.md
records 91 ms and 16 ms from 05/11. Not attributed: nothing between
then and now ran on the radio, so there is no baseline to compare with.
One piece of arithmetic worth having: a full repaint of the 440 x 120
trace at 18 bpp is 158 kB, which at 30 MHz SPI is 42 ms - so 38 ms is
nearly the whole trace going out.

**It depends on the picture, and that is upstream's design.** An
earlier version of this note said `spectrum_draw()` pushes the whole
rectangle "whatever the signal"; it does not. It works out each
column's CEILING - the highest row the trace, fill or peak reaches -
and skips the bands of rows above it, which are only the unchanged
background and grid (`User/spectrum.c`, "LAS BANDAS QUE NO HACE FALTA
..."). Measured 20/11/2026 on the same image: **7.7 ms** with the preamp
off and the ADC at 6 %, against **38 ms** with it on and a noisy floor
at 58 %. A high noise floor fills the trace and costs a full repaint;
16 ms on 05/11 is a picture in between. Not a regression, and the
waterfall's 41 ms - which has no such skipping - is the bigger item.
Either way it is the SPI DMA's job (WORKING.md, "THE NEXT THING TO
DO").

## The radio switching itself off: what was ruled out, and what the modification explains

**Half-explained, 20/11/2026**: on this unit any reset is a power cut —
the reset drops PC6 and PC6 is what keeps the MCU powered (`BOARD.md`
section 3). So "it switched itself off" means "something reset it", and
the candidates are the ones below: a fault (the handler spins, the
watchdog bites 32 s later), the watchdog, a brown-out. What reset it is
still not known. The notes below are from 19/11 and still stand:

The radio was **on** at the start of this session. Read before
concluding anything from an empty log:

- **A debugger halt does not cause it.** `DBGMCU_APB4FZ1` reads
  `0x000C0000`: both independent watchdogs freeze while the core is
  halted. (`swd.sh id` halts the core - `whoami` starts with `halt` -
  and that is safe.)
- **Nothing in this firmware drives `PC6` low.** The GD32 shim only
  touches masked pins; test 12b restores `GPIOC->MODER` with PC6 still
  an output.
- **No crash record** at `0x2407FF00`, and `RCC_RSR` read `0x00FE0000`
  - the cold-power-on pattern, no `IWDG1RSTF`. The factory firmware's
  standby/wake cycle runs between our image dying and the next read, so
  this cannot name the cause after the fact.
- **The fault handler spins forever and blocks SysTick**, so any crash
  ends as a watchdog reset 32 s later - which, on this board, is a
  power-off. That fits the symptom and is not proven.

What would settle it is a breadcrumb that survives standby: an RTC
backup register or backup SRAM, written by our firmware once a second
with the phase marker and uptime, read over SWD after the next
unexplained power-off. **Neither region is known to be free.** A literal
search of `dsp1_dump.bin` found the RTC base `0x58004000` next to
`PWR_CR1` three times (`0x201e8`, `0x39274`, `0x3934c` - the backup
domain unlocked, then the RTC set up), and two word-aligned literals
into backup SRAM, `0x38800298` and `0x38800518`. Backup registers are
reached as base + offset, so the absence of a `0x580040xx` literal
proves nothing. Disassemble those three sites before writing a byte
there - the factory firmware may keep its clock, or a DFU flag, in
them.

## The button thresholds: done, 20/11/2026

Remeasured with `PMCR` written, off the display loop's `buttons:` line:
big knob 38 924, small 20 855, both 17 091 - **the schematic's
47k/68k/22k to half a per cent**. The 05/11 table that said "the
resistors are not what is fitted" was measured through the closed `PA1`
switch; with its thresholds the big knob read as the small one and the
small one as both. New midpoints in `adc.c`, and verified on the radio
the same day: classes 1, 2, 3 for big, small, both; short big cycles the
step, short small swaps volume and RF gain, long small toggles the
preamp - by the log and by the owner's eye. `BOARD.md` §6 has the table.

A press of BOTH is delivered to both knobs at once (upstream's encoder.c
runs per knob), so it cycles the step and swaps the small knob's job
together, and a long one toggles the preamp. Nothing is bound to "both"
as a gesture of its own; if something ever is, it has to swallow the two
single presses it currently produces.

## Still not finished

**`test_adc(1)` hangs.** Not diagnosed, worked around. It printed its
first heartbeat and then neither looped nor returned. Given the list
above, "hung" may have been a power-off.

## What NOT to trust

- Any conclusion drawn from a log that ends mid-line.
- The "Back to zero IF" section of `WORKING.md`. It is kept for its
  reasoning and marked superseded; its premise was a misreading.
- `ticks 0` was real, but the reasoning built on top of it ("the boot
  is fifteen times too slow") was speculation.
- The claim that the watchdog being fed proves SysTick is running.
  Several polled loops feed it themselves.

## The AGC: measured, and left alone

The plan was to smooth upstream's instant attack so `am_resettle()` could
go. **Measured first** (`WORKING.md`, "The retune transient, measured"),
and the premise did not hold: a retune inside the channel costs ~2 dB
for under 100 ms with no mute at all, and **the mute made it worse** -
85 ms of silence and then a 6.5 dB dip for 400 ms, because it reset the
DC blocker and the carrier came back as a step from zero.

So, as of 19/11/2026:

- **The mute is gone, by ear too.** The owner: "the second of quiet
  after a retune has gone - much better than it was." `am_resettle()`,
  the fade and `s_settle` are deleted.
- **The click that remained is repaired** - `WORKING.md`, "The retune
  click, found and repaired". The MSi001 relocks for 0.2-0.3 ms after
  every synthesiser write; `am_retune_note()` pins the write to the
  sample and the hook holds the carrier level across it, fading only
  the modulation (2.7 ms in all). Measured on the radio: the click's
  energy above 2 kHz down to -22 dB re the tone on four moves of four,
  and the AGC dip on ±1 kHz gone (0.0-0.3 dB). **Heard by the owner,
  same evening:** on the generator's steady tone the clicks are still
  audible but no longer sharp - duller; tuned off the signal, on noise
  alone, no retune click is heard at all. "Tolerable, it will do." What
  is left on the tone is the planned 2 ms gap in the modulation, not
  the spike. If it ever needs to go further, the window is three
  constants in `am.h` (`AM_HOLD_*`), and `tools/clickmodel.py` scores
  any change on the four captured glitches before it goes near the
  radio: shorter windows trade gap for click (the model: [16, 224) with
  a 96-sample ramp gives -16 dB). Filling the gap with a prediction of
  the modulation, rather than fading it, is the step after that. (DONE
  21/11/2026 - the top of this file.)
- **Still there: tuning ONTO a carrier**, 2 dB for 90 ms. That is the DC
  blocker meeting a carrier that just appeared, not the synthesiser,
  and the click repair does not touch it. Seeding the blocker with the
  new carrier level after the hold would - but `am_resettle()` died of
  resetting that blocker to the wrong value, so measure first.
- **Upstream's `agc.c` is untouched**, and should stay that way unless
  something new is measured. Changing it would change the DEEPSDR too,
  and `deepsdr-ui/sim/agc_test.c` compares it sample by sample with a
  textbook AGC.
- **`RETUNE_TEST` in `am.h`** reruns the measurement: 1 for the table,
  2 for the fine and raw dumps (`tools/clickdump.py <log> --png`,
  `tools/clickmodel.py <log>`). It takes the dial for a minute after
  boot. Off by default, and at 0 its buffers give back ~35 kB.

What could still be worth doing, and is NOT measured yet: the instant
attack also latches on **impulsive noise** - the 10 MHz bursts above
are exactly that - and ducks the audio after each one. The stock
firmware has a noise blanker ahead of its detector for this (RE report
2.4 item 4). If that is audible once the antenna ground is bonded, a
blanker is the answer, not the AGC's attack.

## The generator, today

**Its carrier sat within ±12 Hz of the dial at 10.000 MHz** (`station
889, mirror 5`; at 10.001 MHz the probe saw the upper sideband at 0.35
of it, exactly 70 % AM). The "repeatable 2 250 Hz" in `WORKING.md` did
not reproduce, and **the owner had not touched the generator** - so it
was on the radio's side, most likely the arithmetic of the old
arrangement. Not verified. It also makes `sai1.h`'s "X1 ... 1500 ppm"
harder to believe: 1 500 ppm is 15 kHz at 10 MHz, unless the tuner has
a reference of its own.

## In git

Everything up to the click repair is committed on branch `malahit`
(19/11/2026, the commit after `cda75be`) - the SAI on DMA, both knobs,
the ADC, the add-on board, AM, the 12 kHz IF and the retune work. Not
pushed. Before committing anything in `User/`, the checks in
`WORKING.md` ("Regression checks"); for `User/encoder.c` the commit
also compared the DEEPSDR's `encoder.o` disassembly before and after -
identical - which is the stronger check for a file both boards compile.
