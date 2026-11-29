#include <stddef.h>
#include <string.h>

#include "settings.h"
#include "fram.h"

/*
 * VERSIONS 1-3, at 0x4000 - READ ONLY since version 4 (below), which is
 * what this firmware writes. Kept so a radio comes back on its last
 * record the first time it boots a version-4 image.
 *
 * One slot: a 24-byte record, padded to 32 so the slot boundaries are
 * round numbers in a hex dump. Little-endian, as the core stores it -
 * nothing but this firmware reads it.
 *
 * VERSION 1 (21/11/2026, b2534c3) was 20 bytes: the same first 16, and
 * its CRC at offset 16 - where version 2 keeps rf_gr and preamp. Both
 * are read: a radio that has only a version-1 record comes back on its
 * dial, volume and step, with the RF front end measured as before, and
 * its first save writes version 2.
 *
 * VERSION 3 (21/11/2026, step 9) is version 2 plus the demodulator's
 * mode in the byte that was `rsv`, and a different MEANING for step_idx:
 * an index into upstream's eleven steps instead of this port's first
 * five. The bytes are the same either way; main.c reads
 * settings_version() and maps an older index through its hertz. Older
 * firmware rejects a version-3 record and boots on defaults - it does
 * not misread it.
 *
 * THE EXTENSION (21/11/2026, the settings screen) is the slot's last 8
 * bytes, past the 24 of the record, and the version byte STAYS 3. That is
 * the point: firmware that knows version 3 and nothing more reads and
 * checks its 24 bytes as always and never looks further, so loading an
 * older image - which this project does over SWD every hour - keeps the
 * dial, the mode and the rest. A version 4 would have sent it to
 * defaults, which is exactly what version 3 did to the image before it.
 *
 *   24  ext_ver  1
 *   25  AGC profile (bits 0-1) | spectrum style (bits 2-3) | EXT_SQLNR
 *       (bit 7: bytes 18-19, squelch and NR strength, are values)
 *   26  SET_AJ_* flags: blanker, notch, NR, bridge, white trace
 *   27  theme index      28  waterfall palette
 *   29  filter presets, 2 bits a family
 *   30  CRC-32 of bytes 0-29, low 16 bits
 *
 * And two values that did not fit there live in the base record's two
 * spare bytes (18, 19: squelch and NR strength). Version-3 firmware
 * writes them as zeros and never reads them; they count only when the
 * extension checks, and the extension's check covers them - so a base
 * rewritten by an older image cannot hand over stale ones.
 *
 * The check covers the base record too, so an extension left behind by
 * a newer image under a base an OLDER image has since rewritten (it
 * writes 24 bytes, not 32) fails, and is ignored - its settings were
 * about another record.
 */
#define SLOT_BYTES      32U
#define REC_MAGIC       0x31484C4DU     /* "MLH1" */

typedef struct {
    uint32_t magic;
    uint32_t seq;
    uint32_t dial_hz;
    int8_t   vol_db;
    uint8_t  step_idx;
    uint8_t  version;
    uint8_t  mode;          /* v3: upstream's demod_mode_t; v1/v2: 0 */
    uint8_t  rf_gr;         /* v2; v1's CRC started here */
    uint8_t  preamp;        /* v2 */
    uint8_t  sql;           /* the base's two spare bytes, written as 0 by */
    uint8_t  nr;            /* v3 firmware: squelch and NR strength, read
                               ONLY when the extension checks - see below */
    uint32_t crc;           /* v2: CRC-32 of the 20 bytes above */
} rec_t;

_Static_assert(sizeof(rec_t) == 24U, "the record is 24 bytes on the FRAM");

typedef struct {
    rec_t    base;
    uint8_t  ext_ver;
    uint8_t  agc_estilo;
    uint8_t  flags;
    uint8_t  tema;
    uint8_t  paleta;
    uint8_t  bw;
    uint16_t check;
} slot_t;

_Static_assert(sizeof(slot_t) == SLOT_BYTES, "the extension fills the slot");

/* 21/11/2026, the settings screen. It STAYS 1 when squelch and NR were
 * added: 705749d reads only an extension of exactly version 1, and a 2
 * would have cost it the whole settings screen. EXT_SQLNR says instead. */
#define EXT_VERSION  1U
/*
 * Squelch and NR strength live in the base's two spare bytes, which an
 * extension written before them also covers - as ZEROS. This bit, in
 * the AGC/style byte's unused top half (705749d masks it away), says
 * they were written as values.
 */
#define EXT_SQLNR    0x80U

/*
 * VERSION 4 (21/11/2026, late night) - and the end of squeezing.
 *
 * Everything above was shaped by one rule: the firmware BEFORE must still
 * read what this one writes, because this project loads older images over
 * SWD every hour. That is why the settings screen went into an extension
 * the older image does not see, why squelch and NR went into two spare
 * bytes under a flag bit, and why the smoothing would have had three
 * bits left. The owner dropped the rule the same night: a record an
 * older image cannot read is fine - it boots on defaults.
 *
 * So version 4 is a record of its own, laid out plainly - a byte a
 * value, as the modules hold them - in 64-byte slots at a NEW address,
 * 0x4100, in the same blank stretch of the FRAM. The two old slots at
 * 0x4000 are only READ now: a radio whose newest record is version 1-3
 * boots on it exactly as before (the code above), and its first save
 * writes version 4, continuing the sequence number. Nothing ever writes
 * the old slots again, so going back to an older image finds its last
 * record there, stale but whole.
 *
 *   0  magic "MLH4"   4 seq   8 dial_hz
 *  12  version 4      13 vol_db   14 step_idx   15 mode
 *  16  rf_gr  17 preamp  18 AGC profile  19 spectrum style
 *  20  SET_AJ_* flags  21 theme  22 waterfall palette  23 filter presets
 *  24  squelch (dB + 10) / 2   25 NR strength / 16   26 smoothing, %
 *  27  WFM audio low-pass: upstream's audio_bw_t + 1, 0 = not stored
 *  28  language: IDIOMA_ES / IDIOMA_EN + 1, 0 = not stored (Spanish)
 *  29  backlight, % (20-100), 0 = not stored (100 %)
 *  30  FM stereo: 1 mono, 2 auto; 0 = not stored (auto)
 *  31  CW band-pass in tens of hertz (25/50/100); 0 = not stored (500 Hz)
 *  15  (mode) is 6 for CW since 22/11/2026, 7 and 8 RTTY-L and RTTY-U:
 *      menus.h, RADIO_MODE_*
 *  32  RTTY shift in 5 Hz (34/85/90/170); 0 = not stored (450 Hz)
 *  33  RTTY speed, upstream's index + 1 (45.45/50/75/100); 0 = not stored (50)
 *  34  RTTY automatic: 1 off, 2 on; 0 = not stored (on)
 *  35  CW learning: 1 off, 2 on; 0 = not stored (off)
 *  36  WEFAX line rate, upstream's index + 1; 0 = not stored (120)
 *  37  the time zone in quarter hours + 64 (1..120: -12:00..+14:00);
 *      0 = not stored (upstream's +1:00) - step 56
 *  38  the zone's source: 2 a station measured it, 1 a city; 0 = not stored
 *  39..44  the QTH locator, ASCII ("KO26dx"), zeros past its end; 39 = 0:
 *          not stored, no locator - step 57
 *  45  stations on the spectrum ("DB on spectrum"): 1 off, 2 on; 0 = not
 *      stored (off) - step 61
 *  46  JMP, the knob from station to station: 1 off, 2 on; 0 = not
 *      stored (off) - step 62
 *  47  SSTV pictures to the disk: 1 no, 2 BMP 24, 3 BMP 16; 0 = not
 *      stored (no) - step 66
 *  48  WEFAX charts to the disk: 1 no, 2 grey BMP; 0 = not stored (no)
 *  49..52  the tuner's REF in Hz as Calibrar PPM left it, little-endian (bytes: the
 *          field is not 4-aligned); 0 = not stored (22 000 000) - step 73
 *  53  SAM's lock range, upstream's k_sam_margen_hz[] index + 1;
 *      0 = not stored (250 Hz) - step 73
 *  54  Autoescala: 1 off, 2 on; 0 = not stored (off) - step 76
 *  55  Contorno: line smoothing passes + 1; 0 = not stored (none)
 *  56  Cascada: the waterfall's speed, index + 1; 0 = not stored (Fast)
 *  57  the scale's bottom, dB + 40 (Escala, the person's - not what the
 *  58  auto-scale draws) and its top; 0 = not stored (40 / 130)
 *  59  Zoom: 0..3 (1x, 2x, 4x, 8x) + 1; 0 = not stored (1x) - step 77.
 *      THE RECORD IS FULL WITH THIS: the next field is a version 5 (or a
 *      bigger slot), not a spare byte. A field added there reads 0 from a record
 *          written before it, so it must mean "not stored" at 0, or
 *          the version goes to 5 (the owner's word allows it).
 *  60  CRC-32 of bytes 0-59
 *
 * Two slots and the newest valid one, as before; 64 bytes are 35 us of
 * SPI at 15 MHz, so a power cut mid-write is still the rare case the
 * second slot is there for.
 */
#define V4_ADDR     0x4100U
#define V4_BYTES    64U
#define V4_MAGIC    0x34484C4DU         /* "MLH4" */
#define V4_VERSION  4U

typedef struct {
    uint32_t magic;
    uint32_t seq;
    uint32_t dial_hz;
    uint8_t  version;
    int8_t   vol_db;
    uint8_t  step_idx;
    uint8_t  mode;
    uint8_t  rf_gr;
    uint8_t  preamp;
    uint8_t  agc;
    uint8_t  estilo;
    uint8_t  flags;
    uint8_t  tema;
    uint8_t  paleta;
    uint8_t  bw;
    uint8_t  sql;
    uint8_t  nr;
    uint8_t  suav;
    uint8_t  wfm_bw;        /* audio_bw_t + 1; 0 = written before it */
    uint8_t  idioma;        /* IDIOMA_* + 1; 0 = written before it */
    uint8_t  brillo;        /* %; 0 = written before it */
    uint8_t  estereo;       /* 1 mono, 2 auto; 0 = written before it */
    uint8_t  cw_bw;         /* CW band-pass / 10 Hz; 0 = written before it */
    uint8_t  rtty_shift;    /* RTTY shift / 5 Hz; 0 = written before it */
    uint8_t  rtty_baud;     /* upstream's baud index + 1; 0 = written before it */
    uint8_t  rtty_auto;     /* 1 off, 2 on; 0 = written before it */
    uint8_t  cw_aprende;    /* 1 off, 2 on; 0 = written before it */
    uint8_t  wfx_lpm;       /* WEFAX lpm index + 1; 0 = written before it */
    uint8_t  huso;          /* the zone, quarter hours + 64; 0 = written before it */
    uint8_t  huso_medido;   /* 2 measured, 1 a city; 0 = written before it */
    char     qth[6];        /* the locator; 0 = written before it, or none */
    uint8_t  bd;            /* stations on the spectrum 1 off 2 on; 0 = before it */
    uint8_t  jmp;           /* JMP 1 off 2 on; 0 = written before it */
    uint8_t  sstv_g;        /* SSTV save + 1; 0 = written before it */
    uint8_t  wfx_g;         /* WEFAX save + 1; 0 = written before it */
    uint8_t  fref[4];       /* tuner REF, Hz, LE; 0 = written before it */
    uint8_t  sam_m;         /* SAM range index + 1; 0 = written before it */
    uint8_t  autoesc;       /* step 76: 1 off 2 on; 0 = written before it */
    uint8_t  contorno;      /* passes + 1; 0 = written before it */
    uint8_t  cascada;       /* speed index + 1; 0 = written before it */
    uint8_t  esc_lo;        /* dB + 40; 0 = written before it */
    uint8_t  esc_hi;
    uint8_t  zoom;          /* step 77: 0..3 + 1; 0 = written before it */
} cuerpo_t;                              /* bytes 0-59: the v4 layout, also v5's */

typedef struct {
    cuerpo_t c;
    uint32_t crc;
} rec4_t;

/*
 * VERSION 5 - step 78, 29/11/2026. Version 4's 64 bytes were full (byte
 * 59, the zoom). Version 5 is version 4's first 60 bytes as they are -
 * the same field at the same offset, so both are read and written by the
 * same two functions (cuerpo_de(), cuerpo_a()) - and 64 more, in 128-byte
 * slots at a new place, 0x5C00 (after MEM.CSV's FRAM copy at 0x4200-0x5BFF,
 * before the factory's 0x7000). Loaded first; with no valid version 5 the
 * version 4 slots are read as before (and before them versions 1-3), and
 * the first save writes version 5, the sequence carried on. Older firmware
 * keeps finding its version 4, stale (the owner's rule allows it).
 *
 *  0..59  version 4's bytes 0-59, with the magic "MLH5" and version 5
 *  60  Altavoz: 1 muted, 2 on; 0 = not stored (on)
 *  61  Mando: 1 normal, 2 reversed; 0 = not stored (normal)
 *  62  Filtro FM (WFM's IF): 1 = 96 kHz, 2 = 80 kHz; 0 = not stored (96)
 *  63  RDS: 1 off, 2 on; 0 = not stored (on)
 *  64  Analizador: 0 off, 1..5 the ranges, + 1; 0 = not stored (off) - step 79
 *  65  NCO: 1 off, 2 on; 0 = not stored (off) - step 80
 *  66  CW pitch in tens of hertz, 20..200; 0 = not stored (700 Hz) - step 81
 *  67  CW speed seed, upstream's k_cw_wpm[] index + 1; 0 = not stored (20 wpm)
 *  68  CW auto lock: 1 off, 2 on; 0 = not stored (on)
 *  69  RF AGC: 1 off, 2 on; 0 = not stored (off) - step 82
 *  70  antenna input (the add-on board's relay): 1 = 50 ohm, 2 = Hi-Z;
 *      0 = not stored (50 ohm) - step 85
 *  71  the add-on board's attenuator, dB + 1; 0 = not stored (0 dB)
 *  72  the tuner's front-end cuts: 0x80 | bit 0 LNA/MIX UP GR | bit 1 MIX
 *      GR; 0 = not stored (both off)
 *  73  battery cut-off at 3.3 V: 1 none, 2 cut; 0 = not stored (cut)
 *  74  auto-off, main.c's k_apagado_min[] index + 1; 0 = not stored (off)
 *  75..123  zero - room: a field added there reads 0 from a record
 *           written before it, so 0 must mean "not stored"
 *  124 CRC-32 of bytes 0-123
 */
#define V5_ADDR     0x5C00U
#define V5_BYTES    128U
#define V5_MAGIC    0x35484C4DU         /* "MLH5" */
#define V5_VERSION  5U

typedef struct {
    cuerpo_t c;
    uint8_t  altavoz;
    uint8_t  mando;
    uint8_t  ifbw;
    uint8_t  rds;
    uint8_t  analiz;        /* step 79 */
    uint8_t  nco;           /* step 80 */
    uint8_t  cw_tono;       /* step 81 */
    uint8_t  cw_ppm;
    uint8_t  cw_auto;
    uint8_t  rf_agc;        /* step 82 */
    uint8_t  ml_antena;     /* step 85 */
    uint8_t  ml_att;
    uint8_t  ml_frontal;
    uint8_t  ml_bat;
    uint8_t  ml_apagado;
    uint8_t  rsv[49];
    uint32_t crc;
} rec5_t;

_Static_assert(sizeof(rec4_t) == V4_BYTES, "a version-4 slot is 64 bytes");
_Static_assert(sizeof(rec5_t) == V5_BYTES, "a version-5 slot is 128 bytes");
_Static_assert(offsetof(rec5_t, altavoz) == 60U, "version 5's own from byte 60");
_Static_assert(offsetof(rec5_t, cw_tono) == 66U && offsetof(rec5_t, cw_auto) == 68U
               && offsetof(rec5_t, rf_agc) == 69U && offsetof(rec5_t, ml_apagado) == 74U,
               "bytes 66-74 as the table above says");
_Static_assert(offsetof(cuerpo_t, zoom) == 59U && offsetof(cuerpo_t, esc_hi) == 58U,
               "bytes 54-59 as the table above says");
_Static_assert(offsetof(cuerpo_t, fref) == 49U && offsetof(cuerpo_t, sam_m) == 53U,
               "bytes 49-53 as the table above says");

static int      s_slot = -1;            /* where the newest record is */
static int      s_v5_slot = -1;         /* ...if it is a version-5 one */
static uint32_t s_seq;
static uint32_t s_version;
static uint32_t s_addr;
static uint32_t s_save_errors;

uint32_t settings_version(void)     { return s_version; }
uint32_t settings_addr(void)        { return s_addr; }

int      settings_slot(void)        { return s_slot; }
uint32_t settings_seq(void)         { return s_seq; }
uint32_t settings_save_errors(void)  { return s_save_errors; }

static uint32_t crc32_of(const uint8_t *p, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFU;

    for (uint32_t i = 0; i < n; i++) {
        c ^= p[i];
        for (uint32_t k = 0; k < 8U; k++) {
            c = (c >> 1) ^ (0xEDB88320U & (0U - (c & 1U)));
        }
    }
    return ~c;
}

static int rec_ok(const rec_t *r)
{
    if (r->magic != REC_MAGIC) { return 0; }

    if (r->version == 2U || r->version == 3U) {
        return r->crc == crc32_of((const uint8_t *)r, 20U);
    }
    if (r->version == 1U) {
        const uint8_t *b = (const uint8_t *)r;
        uint32_t crc1 = (uint32_t)b[16] | ((uint32_t)b[17] << 8)
                      | ((uint32_t)b[18] << 16) | ((uint32_t)b[19] << 24);

        return crc1 == crc32_of(b, 16U);
    }
    return 0;
}

static uint32_t slot_addr(int slot)
{
    return SETTINGS_ADDR + (uint32_t)slot * SLOT_BYTES;
}

static uint16_t ext_check(const slot_t *sl)
{
    return (uint16_t)crc32_of((const uint8_t *)sl, 30U);
}

/* A version 1-3 record at 0x4000, as the firmware before version 4 wrote
 * it. Read only. */
static int legacy_load(settings_t *out)
{
    slot_t sl[2];
    rec_t  r[2];

    fram_read(slot_addr(0), (uint8_t *)&sl[0], sizeof sl[0]);
    fram_read(slot_addr(1), (uint8_t *)&sl[1], sizeof sl[1]);
    r[0] = sl[0].base;
    r[1] = sl[1].base;

    int ok0 = rec_ok(&r[0]);
    int ok1 = rec_ok(&r[1]);

    if (!ok0 && !ok1) {
        s_slot    = -1;
        s_seq     = 0U;
        s_version = 0U;
        return 0;
    }

    /* Newer by sequence, compared the way that survives a wrap. */
    int pick = (!ok0) ? 1
             : (!ok1) ? 0
             : ((int32_t)(r[1].seq - r[0].seq) > 0) ? 1 : 0;

    s_slot    = pick;
    s_seq     = r[pick].seq;
    s_version = r[pick].version;
    s_addr    = slot_addr(pick);

    out->dial_hz  = r[pick].dial_hz;
    out->vol_db   = r[pick].vol_db;
    out->step_idx = r[pick].step_idx;
    out->has_rf   = (r[pick].version >= 2U);
    out->rf_gr    = out->has_rf ? r[pick].rf_gr  : 0U;
    out->preamp   = out->has_rf ? r[pick].preamp : 0U;
    out->has_mode = (r[pick].version >= 3U);
    out->mode     = out->has_mode ? r[pick].mode : 0U;

    {
        const slot_t *e = &sl[pick];

        out->has_aj = (uint8_t)(r[pick].version >= 3U
                                && e->ext_ver == EXT_VERSION
                                && e->check == ext_check(e));
        out->has_sqlnr = (uint8_t)(out->has_aj && (e->agc_estilo & EXT_SQLNR));
        out->aj_agc    = (uint8_t)(e->agc_estilo & 3U);
        out->aj_estilo = (uint8_t)((e->agc_estilo >> 2) & 3U);
        out->aj_flags  = e->flags;
        out->aj_tema   = e->tema;
        out->aj_paleta = e->paleta;
        out->aj_bw     = e->bw;
        out->aj_sql    = r[pick].sql;
        out->aj_nr     = r[pick].nr;
    }
    return 1;
}

static int rec4_ok(const rec4_t *r)
{
    return r->c.magic == V4_MAGIC && r->c.version == V4_VERSION
        && r->crc == crc32_of((const uint8_t *)r, V4_BYTES - 4U);
}

static int rec5_ok(const rec5_t *r)
{
    return r->c.magic == V5_MAGIC && r->c.version == V5_VERSION
        && r->crc == crc32_of((const uint8_t *)r, V5_BYTES - 4U);
}

static uint32_t v4_addr(int slot) { return V4_ADDR + (uint32_t)slot * V4_BYTES; }
static uint32_t v5_addr(int slot) { return V5_ADDR + (uint32_t)slot * V5_BYTES; }

/* The 60 bytes versions 4 and 5 share, into the caller's struct and back. */
static void cuerpo_de(const cuerpo_t *p, settings_t *out)
{
    out->dial_hz   = p->dial_hz;
    out->vol_db    = p->vol_db;
    out->step_idx  = p->step_idx;
    out->mode      = p->mode;
    out->rf_gr     = p->rf_gr;
    out->preamp    = p->preamp;
    out->aj_agc    = p->agc;
    out->aj_estilo = p->estilo;
    out->aj_flags  = p->flags;
    out->aj_tema   = p->tema;
    out->aj_paleta = p->paleta;
    out->aj_bw     = p->bw;
    out->aj_sql    = p->sql;
    out->aj_nr     = p->nr;
    out->aj_suav   = p->suav;
    out->aj_wfm_bw = p->wfm_bw;
    out->aj_idioma = p->idioma;
    out->aj_brillo = p->brillo;
    out->aj_estereo = p->estereo;
    out->cw_bw      = p->cw_bw;
    out->rtty_shift = p->rtty_shift;
    out->rtty_baud  = p->rtty_baud;
    out->rtty_auto  = p->rtty_auto;
    out->cw_aprende = p->cw_aprende;
    out->wfx_lpm    = p->wfx_lpm;
    out->huso       = p->huso;
    out->huso_medido = p->huso_medido;
    memcpy(out->qth, p->qth, sizeof out->qth);
    out->aj_bd      = p->bd;
    out->aj_jmp     = p->jmp;
    out->aj_sstv_guarda = p->sstv_g;
    out->aj_wfx_guarda  = p->wfx_g;
    out->fref_hz    = (uint32_t)p->fref[0] | ((uint32_t)p->fref[1] << 8)
                    | ((uint32_t)p->fref[2] << 16) | ((uint32_t)p->fref[3] << 24);
    out->sam_margen = p->sam_m;
    out->aj_autoesc  = p->autoesc;
    out->aj_contorno = p->contorno;
    out->aj_cascada  = p->cascada;
    out->aj_esc_lo   = p->esc_lo;
    out->aj_esc_hi   = p->esc_hi;
    out->aj_zoom     = p->zoom;
    out->has_rf = out->has_mode = out->has_aj = 1U;
    out->has_sqlnr = out->has_suav = 1U;
}

static void cuerpo_a(const settings_t *s, cuerpo_t *w)
{
    w->dial_hz  = s->dial_hz;
    w->vol_db   = s->vol_db;
    w->step_idx = s->step_idx;
    w->mode     = s->mode;
    w->rf_gr    = s->rf_gr;
    w->preamp   = s->preamp;
    w->agc      = s->aj_agc;
    w->estilo   = s->aj_estilo;
    w->flags    = s->aj_flags;
    w->tema     = s->aj_tema;
    w->paleta   = s->aj_paleta;
    w->bw       = s->aj_bw;
    w->sql      = s->aj_sql;
    w->nr       = s->aj_nr;
    w->suav     = s->aj_suav;
    w->wfm_bw   = s->aj_wfm_bw;
    w->idioma   = s->aj_idioma;
    w->brillo   = s->aj_brillo;
    w->estereo  = s->aj_estereo;
    w->cw_bw    = s->cw_bw;
    w->rtty_shift = s->rtty_shift;
    w->rtty_baud  = s->rtty_baud;
    w->rtty_auto  = s->rtty_auto;
    w->cw_aprende = s->cw_aprende;
    w->wfx_lpm    = s->wfx_lpm;
    w->huso       = s->huso;
    w->huso_medido = s->huso_medido;
    memcpy(w->qth, s->qth, sizeof w->qth);
    w->bd       = s->aj_bd;
    w->jmp      = s->aj_jmp;
    w->sstv_g   = s->aj_sstv_guarda;
    w->wfx_g    = s->aj_wfx_guarda;
    w->fref[0]  = (uint8_t)s->fref_hz;
    w->fref[1]  = (uint8_t)(s->fref_hz >> 8);
    w->fref[2]  = (uint8_t)(s->fref_hz >> 16);
    w->fref[3]  = (uint8_t)(s->fref_hz >> 24);
    w->sam_m    = s->sam_margen;
    w->autoesc  = s->aj_autoesc;
    w->contorno = s->aj_contorno;
    w->cascada  = s->aj_cascada;
    w->esc_lo   = s->aj_esc_lo;
    w->esc_hi   = s->aj_esc_hi;
    w->zoom     = s->aj_zoom;
}

/* Of two slots, which: the valid one, or the newer of two valid ones. */
static int elige(int ok0, int ok1, uint32_t seq0, uint32_t seq1)
{
    if (!ok0) { return 1; }
    if (!ok1) { return 0; }
    return ((int32_t)(seq1 - seq0) > 0) ? 1 : 0;
}

int settings_load(settings_t *out)
{
    rec5_t r5[2];
    rec4_t r4[2];
    int    ok0, ok1, pick;

    memset(out, 0, sizeof *out);

    /* 15 MHz: inside the part's 20, and the probe in main.c
     * (test_fram()) showed nothing in this footprint but FRAM. */
    fram_init(3U);

    fram_read(v5_addr(0), (uint8_t *)&r5[0], sizeof r5[0]);
    fram_read(v5_addr(1), (uint8_t *)&r5[1], sizeof r5[1]);
    ok0 = rec5_ok(&r5[0]);
    ok1 = rec5_ok(&r5[1]);
    if (ok0 || ok1) {
        const rec5_t *p;

        pick = elige(ok0, ok1, r5[0].c.seq, r5[1].c.seq);
        p    = &r5[pick];
        s_v5_slot = pick;
        s_slot    = pick;
        s_seq     = p->c.seq;
        s_version = V5_VERSION;
        s_addr    = v5_addr(pick);
        cuerpo_de(&p->c, out);
        out->aj_altavoz = p->altavoz;
        out->aj_mando   = p->mando;
        out->aj_ifbw    = p->ifbw;
        out->aj_rds     = p->rds;
        out->aj_analiz  = p->analiz;
        out->aj_nco     = p->nco;
        out->cw_tono    = p->cw_tono;
        out->cw_ppm     = p->cw_ppm;
        out->cw_auto    = p->cw_auto;
        out->rf_agc     = p->rf_agc;
        out->ml_antena  = p->ml_antena;
        out->ml_att     = p->ml_att;
        out->ml_frontal = p->ml_frontal;
        out->ml_bat     = p->ml_bat;
        out->ml_apagado = p->ml_apagado;
        return 1;
    }

    /* No version 5 yet: version 4 as before - its first save will be a 5. */
    s_v5_slot = -1;
    fram_read(v4_addr(0), (uint8_t *)&r4[0], sizeof r4[0]);
    fram_read(v4_addr(1), (uint8_t *)&r4[1], sizeof r4[1]);
    ok0 = rec4_ok(&r4[0]);
    ok1 = rec4_ok(&r4[1]);
    if (!ok0 && !ok1) {
        return legacy_load(out);        /* versions 1-3 */
    }
    pick = elige(ok0, ok1, r4[0].c.seq, r4[1].c.seq);
    s_slot    = pick;
    s_seq     = r4[pick].c.seq;
    s_version = V4_VERSION;
    s_addr    = v4_addr(pick);
    cuerpo_de(&r4[pick].c, out);
    return 1;
}

int settings_save(const settings_t *s)
{
    rec5_t w, back;
    int    slot = (s_v5_slot == 0) ? 1 : 0;   /* the other one */

    memset(&w, 0, sizeof w);
    cuerpo_a(s, &w.c);
    w.c.magic   = V5_MAGIC;
    w.c.seq     = s_seq + 1U;                 /* on from a v1-4 record too */
    w.c.version = V5_VERSION;
    w.altavoz   = s->aj_altavoz;
    w.mando     = s->aj_mando;
    w.ifbw      = s->aj_ifbw;
    w.rds       = s->aj_rds;
    w.analiz    = s->aj_analiz;
    w.nco       = s->aj_nco;
    w.cw_tono   = s->cw_tono;
    w.cw_ppm    = s->cw_ppm;
    w.cw_auto   = s->cw_auto;
    w.rf_agc    = s->rf_agc;
    w.ml_antena  = s->ml_antena;
    w.ml_att     = s->ml_att;
    w.ml_frontal = s->ml_frontal;
    w.ml_bat     = s->ml_bat;
    w.ml_apagado = s->ml_apagado;
    w.crc       = crc32_of((const uint8_t *)&w, V5_BYTES - 4U);

    fram_write(v5_addr(slot), (const uint8_t *)&w, sizeof w);
    fram_read(v5_addr(slot), (uint8_t *)&back, sizeof back);

    if (memcmp(&w, &back, sizeof w) != 0) {
        /* The other slot still holds the last good record, and
         * s_v5_slot still points at it: the next save tries this slot
         * again. */
        s_save_errors++;
        return 0;
    }

    s_v5_slot = slot;
    s_slot    = slot;
    s_seq     = w.c.seq;
    s_version = V5_VERSION;
    s_addr    = v5_addr(slot);
    return 1;
}
