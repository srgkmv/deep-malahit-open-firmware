#include <string.h>
#include <stdio.h>          /* snprintf(): src/snprintf.c */
#include "menus.h"
#include "ui_cfg.h"        /* ../../User - upstream */
#include "ui_grid.h"       /* ../../User - upstream */
#include "gfx2.h"
#include "gfx2_font.h"
#include "console.h"
#include "demod_am.h"      /* DEMOD_MODE_* */
#include "bandas_tabla.h"  /* GENERATED from ../../User/main.c, see reglas.mk */
#include "temas_tabla.h"   /* GENERATED from ../../User/main.c: the themes */
#include "spectrum.h"      /* ../../User - palette, style, bridge, trace */
#include "anotch.h"        /* ../../User - the automatic notch */
#include "nb.h"            /* ../../User - the noise blanker */
#include "nr_ss.h"         /* ../../User - the noise reduction */
#include "cw.h"            /* ../../User - the Morse decoder: its auto lock, wpm (step 81) */
#include "palette.h"       /* g_pal */
#include "settings.h"      /* src/ - the FRAM record, not upstream's */
#include "ui_det.h"        /* ../../User - upstream: one continuous setting */
#include "ui_kbd.h"        /* ../../User - upstream: the frequency keypad */
#include "idioma.h"        /* ../../User - upstream: tr(), T(), idioma() */
#include "banco.h"         /* ../../User - upstream: the memory channels */
#include "rtc_hw.h"        /* ../../User - upstream's contract, src/rtc_hw.c (step 56) */
#include "hora.h"          /* src/ - the radio clock (step 56) */
#include "qth.h"           /* src/ - the locator (step 57) */
#include "ft8_decoder.h"   /* ../../User - the locator in force, for its cell */
#include "rtc_hw_port.h"   /* src/ - rtc_hw_pon_anclado() */
#include "bip.h"           /* ../../User - upstream: the pips */
#include "board.h"         /* src/ - board_millis(), for the long press */
#include "backlight.h"     /* ../../User - upstream's API, src/backlight.c */
#include "estereo.h"      /* src/ - FM stereo: Auto / Mono */
#include "usbdisco.h"     /* src/ - the USB disk, Device page (step 60) */
#include "actualiza.h"    /* src/ - UPDATE.BIN, Device page (step 75) */
#include "rotulos.h"      /* src/ - the stations on the spectrum (step 61) */
#include "guarda.h"       /* src/ - SSTV/WEFAX save settings (step 66) */
#include "ft8_modo.h"     /* ../../User - the eight full-panel modes, which */
#include "hfdl_modo.h"    /*   stop a memory scan (step 69) */
#include "wspr_modo.h"
#include "ais_modo.h"
#include "ale_modo.h"
#include "jtty_modo.h"
#include "stanag_modo.h"
#include "ident.h"
#include "estereo.h"      /* src/ - the 19 kHz pilot: WFM's "a station" in a scan */
#include "info.h"         /* src/ - the Information screen (step 72) */
#include "emisoras.h"     /* ../../User - emisoras_hay() */

/* What ui_cfg.c draws the range line in, defined once in fonts_menu.c. */
extern const gfx2_font_t font_ui_10;

static menu_t          s_open;
static ui_cfg_state_t  s_cfg;
static ui_grid_state_t s_grid;
static int8_t          s_pressed = -1;   /* the hit index under the finger */

/* ------------------------------------------------------------------ */
/* MODES                                                               */
/* ------------------------------------------------------------------ */

/*
 * Upstream's mode screen, its families in the column (k_modo_familias[]
 * in its main.c). Analogue: WFM since 21/11/2026 - upstream's WFM path
 * demodulates the station at 0 Hz, so in WFM the tuner goes ON the dial
 * instead of 12 kHz under it (main.c, radio_mode_set()) - the owner's
 * choice, as upstream does it. The descriptions are upstream's, except
 * AM's: "Amplitud modulada" is 91 px in a 92 px cell, measured by the
 * host render (deepsdr-ui `make malahit-menus`).
 *
 * DIGITAL since 22/11/2026, one decoder at a time as each is grafted
 * (PORTING.md step 42 on): an entry is a demodulator plus a decoder,
 * numbered after upstream's demodulators (menus.h, RADIO_MODE_CW). The
 * families upstream has and this port does not yet are left out, not
 * shown empty: Images since 22/11/2026 (WEFAX, step 47), Aeronautical
 * still to come.
 */
#define FAM_ANA 0U
#define FAM_DIG 1U
#define FAM_IMG 2U
#define N_FAM   3U

static const texto_t k_modo_fam[N_FAM] = {
    T("Analógico", "Analogue"), T("Digital", "Digital"), T("Imágenes", "Images")
};

static const struct { int mode; uint8_t fam; const char *n; texto_t d; } k_modos[] = {
    { DEMOD_MODE_AM,  FAM_ANA, "AM",  T("Envolvente", "Envelope") },
    { DEMOD_MODE_SAM, FAM_ANA, "SAM", T("AM síncrona", "Synchronous AM") },
    { DEMOD_MODE_USB, FAM_ANA, "USB", T("Banda lateral alta", "Upper sideband") },
    { DEMOD_MODE_LSB, FAM_ANA, "LSB", T("Banda lateral baja", "Lower sideband") },
    { DEMOD_MODE_NFM, FAM_ANA, "NFM", T("FM estrecha", "Narrow FM") },
    { DEMOD_MODE_WFM, FAM_ANA, "WFM", T("FM ancha", "Wide FM") },
    { RADIO_MODE_CW,  FAM_DIG, "CW",  T("Telegrafía Morse", "Morse telegraphy") },
    { RADIO_MODE_RTTY_L, FAM_DIG, "RTTY-L", T("Teletipo en LSB", "Teletype on LSB") },
    { RADIO_MODE_RTTY_U, FAM_DIG, "RTTY-U", T("Teletipo en USB", "Teletype on USB") },
    { RADIO_MODE_PSK31,  FAM_DIG, "PSK31",  T("Charla en fase", "Phase-shift chat") },
    { RADIO_MODE_NAVTEX, FAM_DIG, "NAVTEX", T("Avisos marítimos", "Marine warnings") },
    { RADIO_MODE_DSC,    FAM_DIG, "DSC",    T("Llamada marítima", "Maritime DSC") },
    { RADIO_MODE_FT8,    FAM_DIG, "FT8",    T("Digital de HF", "HF digital") },
    { RADIO_MODE_WSPR,   FAM_DIG, "WSPR",   T("Balizas de HF", "HF beacons") },
    /* upstream's own family for it is "Aire"; here Digital, whose sixteenth
     * cell it fills */
    { RADIO_MODE_HFDL,   FAM_DIG, "HFDL",   T("Datos de aviones", "Aircraft data") },
    { RADIO_MODE_JTTY,   FAM_DIG, "JTTY",   T("Teletipo digital", "Digital teletype") },
    { RADIO_MODE_ALE,    FAM_DIG, "ALE",    T("Sondeos de HF", "HF soundings") },
    /* upstream's "Módem naval OTAN" / "NATO naval modem" are 92 and 93 px
     * in a 90 px cell (font_ui_10) */
    { RADIO_MODE_STANAG, FAM_DIG, "STANAG", T("Módem OTAN", "NATO modem") },
    { RADIO_MODE_IDENT,  FAM_DIG, "IDENT",  T("¿Qué señal es?", "What signal is this?") },
    { RADIO_MODE_APRS,   FAM_DIG, "APRS",   T("Paquete AX.25", "AX.25 packet") },
    { RADIO_MODE_PKT300, FAM_DIG, "PKT300", T("Paquete de HF", "HF packet") },
    { RADIO_MODE_AIS,    FAM_DIG, "AIS",    T("Barcos", "Ships") },
    { RADIO_MODE_WEFAX,  FAM_IMG, "WEFAX",  T("Mapas del tiempo", "Weather charts") },
    { RADIO_MODE_SSTV,   FAM_IMG, "SSTV",   T("Fotos por radio", "Pictures over radio") },
    /* upstream's "Fotos por radio (FM)" / "Pictures, narrow FM" are 96 and
     * 92 px in a 90 px cell (make malahit-menus) */
    { RADIO_MODE_SSTV_FM, FAM_IMG, "SSTV-FM", T("Fotos en FM", "Pictures on FM") },
    { RADIO_MODE_HELL,   FAM_IMG, "HELL",   T("Texto dibujado", "Drawn text") },
};
#define N_MODOS ((uint8_t)(sizeof k_modos / sizeof k_modos[0]))

static uint8_t s_modo_fam;                  /* the family shown */
static uint8_t s_modo_of_cel[UIC_CELLS];    /* cell -> index in k_modos[] */

/* The family the mode in force belongs to: where the screen opens. */
static uint8_t modo_fam_actual(void)
{
    uint8_t i;
    int     m = radio_mode_get();

    for (i = 0U; i < N_MODOS; i++) {
        if (k_modos[i].mode == m) { return k_modos[i].fam; }
    }
    return FAM_ANA;
}

static void modos_rellena(void)
{
    uint8_t i, n = 0U, f;
    int     m = radio_mode_get();

    memset(&s_cfg, 0, sizeof s_cfg);
    for (f = 0U; f < N_FAM; f++) { s_cfg.cat[f] = k_modo_fam[f][idioma()]; }
    s_cfg.cats    = N_FAM;
    s_cfg.cat_sel = s_modo_fam;
    s_cfg.denso   = 1U;
    s_cfg.marcada = 0xFFU;
    s_cfg.cursor  = -1;
    s_cfg.pressed = -1;
    for (i = 0U; i < N_MODOS && n < (uint8_t)UIC_CELLS; i++) {
        if (k_modos[i].fam != s_modo_fam) { continue; }
        s_modo_of_cel[n] = i;
        s_cfg.cel[n].nombre = k_modos[i].n;
        s_cfg.cel[n].valor  = k_modos[i].d[idioma()];
        s_cfg.cel[n].extra  = "";
        if (k_modos[i].mode == m) { s_cfg.marcada = n; }
        n++;
    }
    s_cfg.n = n;
}

/* ------------------------------------------------------------------ */
/* BANDS                                                               */
/* ------------------------------------------------------------------ */

/*
 * Upstream's whole table is generated in; what this radio can tune is
 * main.c's TUNE_MIN_HZ..TUNE_MAX_HZ, so a band outside it is left out, and
 * so is a family left with none. radio_band_go() would clamp the dial
 * instead, which is a band button that tunes somewhere else.
 */
#define BAND_LO_HZ  RADIO_TUNE_MIN_HZ
#define BAND_HI_HZ  RADIO_TUNE_MAX_HZ

static uint8_t s_fam_of_cat[UIC_CATS];   /* visible category -> family */
static uint8_t s_band_of_cel[UIC_CELLS]; /* cell -> index in banda[] */
static uint8_t s_fam_sel;                /* the family last shown */
static int     s_band_last = -1;         /* the band last chosen */
static char    s_rango[UIC_CELLS][24];

static int banda_ok(int k)
{
    return banda[k].hz >= BAND_LO_HZ && banda[k].hz <= BAND_HI_HZ;
}

/*
 * WHICH BAND THE DIAL IS IN - upstream's banda_indice(), the same rule:
 * the NARROWEST band whose edges hold the frequency, because the ranges
 * overlap on purpose (40 m ends where 41 m begins, and at the edge the
 * small one says more). A preset with no edges - "Horaria", three
 * frequencies - is not a range and is never the answer.
 */
int menu_band_at(uint32_t hz)
{
    int      k, best = -1;
    uint32_t w_best = UINT32_MAX;

    for (k = 0; k < N_BANDAS; k++) {
        uint32_t w;

        if (banda[k].lo == 0UL && banda[k].hi == 0UL) { continue; }
        if (hz < banda[k].lo || hz > banda[k].hi)    { continue; }
        w = (uint32_t)(banda[k].hi - banda[k].lo);
        if (w < w_best) { w_best = w; best = k; }
    }
    return best;
}

const char *menu_band_name(int k)
{
    if (k < 0 || k >= N_BANDAS) { return (const char *)0; }
    return idioma() == IDIOMA_EN ? banda[k].nombre_en : banda[k].nombre;
}

static int modo_de(const char *s)
{
    if (!strcmp(s, "AM"))  { return DEMOD_MODE_AM; }
    if (!strcmp(s, "SAM")) { return DEMOD_MODE_SAM; }
    if (!strcmp(s, "USB")) { return DEMOD_MODE_USB; }
    if (!strcmp(s, "LSB")) { return DEMOD_MODE_LSB; }
    if (!strcmp(s, "NFM")) { return DEMOD_MODE_NFM; }
    if (!strcmp(s, "WFM")) { return DEMOD_MODE_WFM; }
    return -1;
}

/*
 * The range line is upstream's text, and a few are 1-2 px wider than this
 * cell ("26,965-27,405 MHz", 92 px in 92). ui_cfg.c would clip them in
 * silence, so the unit goes instead - the band's own name says the rest.
 */
static const char *rango_cabe(uint8_t cel, const char *r)
{
    size_t n = strlen(r);
    char  *o = s_rango[cel];

    if (gfx2_text_w(r, &font_ui_10) <= (int16_t)(UIC_DCELL_W - 2)) {
        return r;
    }
    if (n >= sizeof s_rango[0]) { n = sizeof s_rango[0] - 1U; }
    memcpy(o, r, n);
    o[n] = '\0';
    if (n > 4U && (!strcmp(&o[n - 4U], " kHz") || !strcmp(&o[n - 4U], " MHz"))) {
        o[n - 4U] = '\0';
    }
    return o;
}

static void bandas_rellena(void)
{
    uint8_t c = 0U, n = 0U, f;
    int     k;

    memset(&s_cfg, 0, sizeof s_cfg);

    for (f = 0U; f < (uint8_t)(sizeof familia_nombre / sizeof familia_nombre[0])
                 && c < UIC_CATS; f++) {
        for (k = 0; k < N_BANDAS; k++) {
            if (banda[k].familia == f && banda_ok(k)) { break; }
        }
        if (k == N_BANDAS) { continue; }        /* nothing tunable in it */
        s_fam_of_cat[c] = f;
        s_cfg.cat[c]    = idioma() == IDIOMA_EN ? familia_nombre_en[f]
                                                : familia_nombre[f];
        if (f == s_fam_sel) { s_cfg.cat_sel = c; }
        c++;
    }
    s_cfg.cats    = c;
    s_cfg.denso   = 1U;
    s_cfg.marcada = 0xFFU;
    s_cfg.cursor  = -1;
    s_cfg.pressed = -1;
    s_fam_sel     = s_fam_of_cat[s_cfg.cat_sel];

    for (k = 0; k < N_BANDAS && n < UIC_CELLS; k++) {
        if (banda[k].familia != s_fam_sel || !banda_ok(k)) { continue; }
        s_cfg.cel[n].nombre = menu_band_name(k);
        s_cfg.cel[n].valor  = rango_cabe(n, banda[k].rango);
        s_cfg.cel[n].extra  = banda[k].modo;
        s_band_of_cel[n]    = (uint8_t)k;
        if (k == menu_band_at(radio_dial_hz())) { s_cfg.marcada = n; }
        n++;
    }
    s_cfg.n = n;
}

/* The family to open on: the band last chosen, or the one whose centre is
 * nearest the dial. */
static void bandas_familia_inicial(void)
{
    uint32_t dial = radio_dial_hz(), best = UINT32_MAX;
    int      k;

    {
        int here = menu_band_at(dial);

        if (here >= 0) { s_fam_sel = (uint8_t)banda[here].familia; return; }
    }
    if (s_band_last >= 0) { s_fam_sel = (uint8_t)banda[s_band_last].familia; return; }
    for (k = 0; k < N_BANDAS; k++) {
        uint32_t d;

        if (!banda_ok(k)) { continue; }
        d = (banda[k].hz > dial) ? (uint32_t)(banda[k].hz - dial)
                                 : (uint32_t)(dial - banda[k].hz);
        if (d < best) { best = d; s_fam_sel = (uint8_t)banda[k].familia; }
    }
}

/* ------------------------------------------------------------------ */
/* STEPS                                                               */
/* ------------------------------------------------------------------ */

/* The steps are upstream's TUNE_STEPS_LISTA, generated into
 * bandas_tabla.h with the bands: value, label and what each is for. */

/*
 * A step's second line, in the language in force. Upstream's English for
 * 10 kHz, "CB and MW in the Americas", is 136 px in a 114 px cell here
 * (deepsdr-ui `make malahit-menus` measures every one), so it is said
 * shorter - the same rule as AM's "Envolvente" on the mode screen.
 */
static const char *paso_l2(uint32_t i)
{
    if (idioma() != IDIOMA_EN) { return paso_tabla[i].desc; }
    if (paso_tabla[i].hz == 10000UL) { return "CB, MW Americas"; }
    return paso_tabla[i].desc_en;
}

static void pasos_rellena(void)
{
    uint32_t i, n = radio_step_count();

    memset(&s_grid, 0, sizeof s_grid);
    if (n > UIG_CELLS) { n = UIG_CELLS; }
    s_grid.titulo  = tr("Paso de sintonía", "Tuning step");
    s_grid.pagina  = 0U;
    s_grid.paginas = 1U;
    s_grid.n       = (uint8_t)n;
    s_grid.pressed = -1;
    s_grid.cursor  = -1;
    s_grid.marcada = 0xFFU;
    s_grid.nav[0]  = tr("Anterior", "Previous");
    s_grid.nav[1]  = tr("Siguiente", "Next");
    for (i = 0U; i < n; i++) {
        s_grid.cel[i].l1 = paso_tabla[i].rotulo;
        s_grid.cel[i].l2 = paso_l2(i);
        if (i == radio_step_get()) { s_grid.marcada = (uint8_t)i; }
    }
}

/* ------------------------------------------------------------------ */
/* SETTINGS                                                            */
/* ------------------------------------------------------------------ */

/*
 * Upstream's settings screen is a table, k_ajustes[] in its main.c: a
 * name, a page and an id, and two functions that give each id its value
 * and its action. This is the same shape with the settings this port
 * can actually honour - the ones whose module is grafted - on the same
 * pages under the same names, and the values in upstream's words. A tap
 * (or the knob's press on the cursor) steps an enumerated value, as
 * upstream's does; the two the small knob owns - ATT and volume - hand
 * it over instead. Kept in the FRAM (settings.c, record version 4).
 */
typedef enum {
    AJ_AGC, AJ_BW, AJ_NOTCH, AJ_SQL, AJ_NR, AJ_NB, AJ_PRE, AJ_ATT,
    AJ_TEMA, AJ_PALETA, AJ_ESTILO, AJ_VOL,
    AJ_SUAV, AJ_PUENTE, AJ_TRAZA,
    AJ_IDIOMA, AJ_BRILLO, AJ_ESTEREO,
    AJ_HORA, AJ_QTH, AJ_USB, AJ_BD, AJ_INFO, AJ_CAL_PPM, AJ_ACTUALIZA,
    AJ_ESCALA, AJ_AUTOESC, AJ_CONTORNO, AJ_CASCADA, AJ_ZOOM,
    AJ_REPOSO, AJ_ALTAVOZ, AJ_MANDO, AJ_IFBW, AJ_RDS, AJ_ANALIZ, AJ_NCO,
    AJ_CW_TONO, AJ_CW_PPM, AJ_CW_AUTO, AJ_RFAGC,
    AJ_MALAHIT, AJ_ANTENA, AJ_ATT_PLACA, AJ_LNA_GR, AJ_MIX_GR, AJ_BATERIA,
    AJ_APAGADO, AJ_VOLVER
} aj_id_t;

/*
 * BOTH LANGUAGES, 21/11/2026 - upstream's idioma.c, which was in the
 * image all along (ui_top.c and spectrum.c already ask it), and its T()
 * and tr(): the English beside the Spanish, in the same place. The
 * English is UPSTREAM'S wherever upstream has the string - k_ajustes[],
 * k_modos[], k_temas[], the band table; the few that are this port's
 * own (Preamplif., Envolvente, the detail pages' lines) are written here
 * in the same style. Numbers keep upstream's format in both, as upstream
 * decided (idioma.h: "14.090,00" either way).
 *
 * Idioma goes where upstream has it: its own page, Equipo / Device.
 */
enum { AJ_PAG_RADIO = 0, AJ_PAG_PANTALLA, AJ_PAG_ESPECTRO, AJ_PAG_DIGITAL,
       AJ_PAG_EQUIPO, AJ_PAGS,
       /*
        * THE MALAHIT PAGE (step 85) - the factory firmware's HARD menu, what
        * this radio has and upstream's does not: the add-on board's antenna
        * relay and attenuator, the tuner's front-end cuts, the preamp, the
        * battery's cut-off, the auto-off. A page with no category button:
        * upstream's five fill the column (a sixth would be under a finger's
        * 47 px - ui_cfg.h), and the Radio and Device pages are full. So it
        * opens from the Malahit cell on the Radio page, which it gave the
        * preamp's place, shows the Radio category lit (where it lives), and
        * goes back by its Back cell or any category.
        */
       AJ_PAG_MALAHIT = AJ_PAGS };

static const texto_t k_aj_pags[AJ_PAGS] = {
    T("Radio", "Radio"), T("Pantalla", "Display"), T("Espectro", "Spectrum"),
    T("Digital", "Digital"), T("Equipo", "Device")
};

static const struct { texto_t nombre; uint8_t pag; uint8_t id; } k_aj[] = {
    { T("AGC", "AGC"),                 AJ_PAG_RADIO,    AJ_AGC    },
    { T("Ancho (BW)", "Bandwidth"),    AJ_PAG_RADIO,    AJ_BW     },
    { T("Notch", "Notch"),             AJ_PAG_RADIO,    AJ_NOTCH  },
    { T("Silenciador", "Squelch"),     AJ_PAG_RADIO,    AJ_SQL    },
    { T("Reducción", "Noise red."),    AJ_PAG_RADIO,    AJ_NR     },
    { T("Blanker", "Blanker"),         AJ_PAG_RADIO,    AJ_NB     },
    /* step 85: the Malahit page's door, in the preamp's place (the
     * preamp went in with the rest of the front end) */
    { T("Malahit", "Malahit"),         AJ_PAG_RADIO,    AJ_MALAHIT },
    /* upstream's, in its place before Atenuador (step 82) - it moves what
     * ATT sets here, as upstream's moves its Ganancia */
    { T("AGC de RF", "RF AGC"),        AJ_PAG_RADIO,    AJ_RFAGC  },
    { T("Atenuador", "Attenuator"),    AJ_PAG_RADIO,    AJ_ATT    },
    { T("Tema", "Theme"),              AJ_PAG_PANTALLA, AJ_TEMA   },
    { T("Paleta", "Palette"),          AJ_PAG_PANTALLA, AJ_PALETA },
    { T("Estilo", "Style"),            AJ_PAG_PANTALLA, AJ_ESTILO },
    /* upstream's place since step 76 - it was on Espectro here, which
     * needs the room for upstream's own nine */
    { T("Traza", "Trace"),             AJ_PAG_PANTALLA, AJ_TRAZA  },
    { T("Volumen", "Volume"),          AJ_PAG_PANTALLA, AJ_VOL    },
    { T("Brillo", "Brightness"),       AJ_PAG_PANTALLA, AJ_BRILLO },   /* upstream's: after Volumen */
    { T("BD en espectro", "DB on spectrum"), AJ_PAG_PANTALLA, AJ_BD }, /* upstream's, step 61 (rotulos.c) */
    /* upstream's, on its Equipo page; here the Device page is full (its nine
     * plus this port's USB disk and Update), and it is the screen's (step 78) */
    { T("Reposo", "Sleep"),            AJ_PAG_PANTALLA, AJ_REPOSO },
    /* upstream's Espectro page, in its order (step 76; Zoom, Analizador
     * and NCO to come) */
    { T("Escala", "Scale"),            AJ_PAG_ESPECTRO, AJ_ESCALA },
    { T("Autoescala", "Auto scale"),   AJ_PAG_ESPECTRO, AJ_AUTOESC },
    { T("Zoom", "Zoom"),               AJ_PAG_ESPECTRO, AJ_ZOOM   },   /* step 77 */
    { T("Suavizado", "Smoothing"),     AJ_PAG_ESPECTRO, AJ_SUAV   },   /* upstream's place: before Puente */
    { T("Contorno", "Contour"),        AJ_PAG_ESPECTRO, AJ_CONTORNO },
    { T("Puente", "Bridge"),           AJ_PAG_ESPECTRO, AJ_PUENTE },
    { T("Cascada", "Waterfall"),       AJ_PAG_ESPECTRO, AJ_CASCADA },
    { T("Analizador", "Analyzer"),     AJ_PAG_ESPECTRO, AJ_ANALIZ },  /* step 79 */
    { T("NCO", "NCO"),                 AJ_PAG_ESPECTRO, AJ_NCO    },  /* step 80 */
    /* upstream's three, in its order (step 81); its RTTY rows and fax
     * speed are the decoders' header buttons here */
    { T("Tono CW", "CW pitch"),        AJ_PAG_DIGITAL,  AJ_CW_TONO },
    { T("Velocidad CW", "CW speed"),   AJ_PAG_DIGITAL,  AJ_CW_PPM },
    { T("Autoenganche", "Auto lock"),  AJ_PAG_DIGITAL,  AJ_CW_AUTO },
    /* this port's own (step 41); on Radio until step 82 gave its cell to
     * upstream's RF AGC - here beside RDS, both from the FM multiplex */
    { T("Estéreo", "Stereo"),          AJ_PAG_DIGITAL,  AJ_ESTEREO },
    { T("RDS", "RDS"),                 AJ_PAG_DIGITAL,  AJ_RDS    },   /* upstream's, step 78: before the clock */
    { T("Hora por radio", "Radio clock"), AJ_PAG_DIGITAL, AJ_HORA },  /* upstream's, step 56 */
    /* upstream's order (step 78): Altavoz, Filtro FM, QTH, Mando, Idioma */
    { T("Altavoz", "Speaker"),         AJ_PAG_EQUIPO,   AJ_ALTAVOZ },
    { T("Filtro FM", "FM filter"),     AJ_PAG_EQUIPO,   AJ_IFBW   },
    { T("QTH", "QTH"),                 AJ_PAG_EQUIPO,   AJ_QTH    },   /* upstream's, step 57: before Idioma */
    { T("Mando", "Knob"),              AJ_PAG_EQUIPO,   AJ_MANDO  },
    { T("Idioma", "Language"),         AJ_PAG_EQUIPO,   AJ_IDIOMA },
    /* this port's own (step 60): upstream's USB disk is in its
     * bootloader; here a tap switches it on and off (usbdisco.h). Not
     * kept in the FRAM: every power-on starts with it off. */
    { T("Disco USB", "USB disk"),      AJ_PAG_EQUIPO,   AJ_USB    },
    /* this port's own (step 75): upstream's bootloader takes UPDATE.BIN at
     * every start, its disk being the bootloader's; here the disk is the
     * application's, so it is checked and offered here, after the disk */
    { T("Actualizar", "Update"),       AJ_PAG_EQUIPO,   AJ_ACTUALIZA },
    /* upstream's, before Información (step 73, main.c radio_cal_ppm()) */
    { T("Calibrar PPM", "PPM calib."), AJ_PAG_EQUIPO,   AJ_CAL_PPM },
    /* upstream's, last on its page (step 72, src/info.c) */
    { T("Información", "Information"), AJ_PAG_EQUIPO,   AJ_INFO   },
    /* step 85, the Malahit page: the factory firmware's HARD menu names in
     * brackets - SW antenna, ATT, PREAMP, LNA/MIX UP GR, MIX GR, Vbat
     * control, Activity timer - in the order of the signal's path, then
     * the power */
    { T("Antena", "Antenna"),          AJ_PAG_MALAHIT,  AJ_ANTENA },
    { T("Aten. placa", "Board ATT"),   AJ_PAG_MALAHIT,  AJ_ATT_PLACA },
    { T("Preamplif.", "Preamp"),       AJ_PAG_MALAHIT,  AJ_PRE    },
    { T("LNA/MIX UP GR", "LNA/MIX UP GR"), AJ_PAG_MALAHIT, AJ_LNA_GR },
    { T("MIX GR", "MIX GR"),           AJ_PAG_MALAHIT,  AJ_MIX_GR },
    { T("Batería", "Battery"),         AJ_PAG_MALAHIT,  AJ_BATERIA },
    { T("Apagado auto", "Auto off"),   AJ_PAG_MALAHIT,  AJ_APAGADO },
    { T("Volver", "Back"),             AJ_PAG_MALAHIT,  AJ_VOLVER },
};
#define N_AJ ((uint8_t)(sizeof k_aj / sizeof k_aj[0]))

/* Upstream's k_notch_nombres[] and k_nb_nombres[] (User/main.c). */
static const texto_t k_notch_nom[4] = {
    T("Suave", "Gentle"), T("Normal", "Normal"), T("Fuerte", "Strong"), T("A saco", "Maximum")
};
static const texto_t k_nb_nom[4] = {
    T("Apagado", "Off"), T("Suave", "Gentle"), T("Medio", "Medium"), T("Fuerte", "Strong")
};

/*
 * THE DETAIL PAGE - upstream's ui_det.c, for the five continuous ones:
 * "-" and "+" either side of the value, the knob turning it, the knob's
 * press or "Volver" back to the grid. Opened from a cell, and part of the
 * settings screen: the Ajustes button stays lit, and pressing it from
 * here goes back to the grid, as upstream's does.
 *
 * Squelch: upstream's -10..60 dB in 2 dB steps (SQUELCH_DB_* in its
 * main.c). NR strength: 0..4080 in 16s - upstream's 0..4095 in 10s,
 * moved onto the grid the FRAM stores it on (settings.h). Suavizado:
 * upstream's 0..95 % in 5s (SPECTRUM_SMOOTH_* in its main.c).
 */
enum { DET_NINGUNO = 0, DET_SQL, DET_NR, DET_VOL, DET_ATT, DET_SUAV, DET_BRILLO, DET_ESCALA,
       DET_CW_TONO, DET_ATT_PLACA };

/* Upstream's knob on Tono CW: 10 Hz a detent (its tune_encoder_poll()). */
#define CW_TONO_STEP_HZ  10

/* Escala's page moves one limit at a time, upstream's: the knob's press or
 * the LO / HI button changes which (s_scale_adjust_max in its main.c). */
static uint8_t s_esc_alto = 1U;

/* Upstream's knob on Brillo: 20..100 % in 5s (BACKLIGHT_STEP and the
 * clamp in its tune_encoder_poll()); backlight.c's own floor is 10. */
#define BRILLO_MIN   20
#define BRILLO_STEP   5

#define SQL_FLOOR_DB   (-10)
#define SQL_CEIL_DB      60
#define SQL_STEP_DB       2
#define NR_STEP          16U
#define NR_MAX         4080U

static uint8_t        s_det;             /* DET_*: which one is up, 0 = grid */
static uint8_t        s_det_chip;        /* opened from the ATT chip: Back goes home (step 82) */
static ui_det_state_t s_dst;
static char           s_det_val[16];
static char           s_det_pie[64];
/*
 * Upstream boots with 50 (s_nr_strength in its main.c); nr_ss_init()
 * leaves 0, which nr_ss.c documents as a transparent bypass. This port
 * never set it - so until now the Ruido button switched on an NR that
 * did nothing. 48 is 50 on the 16 grid.
 */
static uint16_t       s_nr_strength = 48U;

static uint8_t s_aj_pag;
static uint8_t s_aj_of_cel[UIC_CELLS];
static uint8_t s_tema;                   /* index into k_sim_temas[]; 0 at boot */

static char s_aj_buf[16];

/*
 * UPDATE.BIN (step 75, src/actualiza.h): looked at once - it reads the
 * whole file off the disk, ~0.4 s - and again after the PC has had the
 * disk (menu_actualiza_olvida(), from usbdisco_cierra()) or on a tap
 * while it is not one to install. Two taps install it, the first arming,
 * as the Information screen's DFU and Format.
 */
static actualiza_t s_upd;
static uint8_t     s_upd_visto;
static uint8_t     s_upd_arma;
static char        s_upd_txt[24];

void menu_actualiza_olvida(void)
{
    s_upd_visto = 0U;
    s_upd_arma  = 0U;
}

static const actualiza_t *upd_mira(void)
{
    if (!s_upd_visto && !usbdisco_activo()) {
        actualiza_examina(&s_upd);
        s_upd_visto = 1U;
        if (s_upd.tam != 0U) {
            console_printf("  UPDATE.BIN: %u bytes, step %u, CRC/MPEG-2 %08x - %s\n",
                           s_upd.tam, s_upd.version, s_upd.crc,
                           cargador_porque_txt(s_upd.r));
        }
    }
    return &s_upd;
}

static const char *upd_valor(void)
{
    const actualiza_t *u;

    if (usbdisco_activo()) { return tr("disco en el PC", "disk on the PC"); }
    u = upd_mira();
    if (u->tam == 0U) { return tr("sin UPDATE.BIN", "no UPDATE.BIN"); }
    switch (u->r) {
    case CARGA_ARRANCA:
        if (s_upd_arma) { return tr("otra vez: instala", "again: installs"); }
        (void)snprintf(s_upd_txt, sizeof s_upd_txt, tr("paso %u", "step %u"), (unsigned)u->version);
        return s_upd_txt;
    case CARGA_FICHERO_GRANDE:  return tr("no cabe", "too big");
    case CARGA_FICHERO_ROTO:    return tr("cadena rota", "broken chain");
    case CARGA_NO_HAY_VOLUMEN:  return tr("sin disco", "no disk");
    case CARGA_SIN_APP:
    case CARGA_SIN_CABECERA:    return tr("no es firmware", "not firmware");
    default:                    return tr("dañado", "damaged");
    }
}

/* "-10 dB", "48": a signed number and an optional unit. */
static const char *num_txt(char *o, int32_t v, const char *unit)
{
    char     d[10];
    uint32_t n = (uint32_t)((v < 0) ? -v : v), k = 0U, i = 0U;

    if (v < 0) { o[i++] = '-'; }
    do { d[k++] = (char)('0' + n % 10U); n /= 10U; } while (n);
    while (k) { o[i++] = d[--k]; }
    while (unit && *unit) { o[i++] = *unit++; }
    o[i] = '\0';
    return o;
}

static const char *aj_valor(uint8_t id)
{
    switch (id) {
    case AJ_SQL:    return num_txt(s_aj_buf, (int32_t)demod_am_get_squelch_db(), " dB");
    case AJ_AGC:    return radio_agc_text();
    case AJ_BW:     return radio_bw_text();
    case AJ_NOTCH:  return anotch_activo() ? k_notch_nom[anotch_fuerza() & 3U][idioma()]
                                           : tr("Apagado", "Off");
    case AJ_NR:     return num_txt(s_aj_buf + 8, (int32_t)s_nr_strength, 0);
    case AJ_NB:     return k_nb_nom[nb_get_nivel() & 3U][idioma()];
    case AJ_PRE:    return radio_preamp() ? tr("Activo", "On") : tr("Apagado", "Off");
    /* step 85, the Malahit page */
    case AJ_MALAHIT: {
        static char b[20];      /* the door says the two that change what is heard */

        if (radio_att_placa() != 0U) {
            (void)snprintf(b, sizeof b, "%s, -%u dB", radio_antena_hiz() ? "Hi-Z" : "50 ohm",
                           (unsigned)radio_att_placa());
        } else {
            (void)snprintf(b, sizeof b, "%s", radio_antena_hiz() ? "Hi-Z" : "50 ohm");
        }
        return b;
    }
    case AJ_ANTENA:  return radio_antena_hiz() ? "Hi-Z" : "50 ohm";
    case AJ_ATT_PLACA: {
        static char b[10];
        return num_txt(b, -(int32_t)radio_att_placa(), " dB");
    }
    case AJ_LNA_GR:  return radio_lna_gr() ? tr("Activo", "On") : tr("Apagado", "Off");
    case AJ_MIX_GR:  return radio_mix_gr() ? tr("Activo", "On") : tr("Apagado", "Off");
    case AJ_BATERIA: return radio_bat_corte() ? tr("corte 3,3 V", "cut 3.3 V")
                                              : tr("sin corte", "no cut-off");
    case AJ_APAGADO: {
        static char b[12];
        uint16_t m = radio_apagado_min(radio_apagado());

        if (m == 0U) { return tr("Apagado", "Off"); }
        return num_txt(b, (int32_t)m, " min");
    }
    case AJ_VOLVER:  return tr("Radio", "Radio");
    case AJ_RFAGC:  return radio_rf_agc() ? tr("Activo", "On") : tr("Apagado", "Off");   /* upstream's words */
    case AJ_ESTEREO: return estereo_puesto() ? tr("Auto", "Auto") : tr("Mono", "Mono");
    case AJ_ATT:    return radio_att_text();
    case AJ_TEMA:   return menu_tema_nombre();
    case AJ_PALETA: return spectrum_palette_nombre((uint8_t)spectrum_get_palette());
    case AJ_ESTILO:
        switch (spectrum_get_style()) {
        case SPECTRUM_STYLE_HEATMAP: return tr("Relleno", "Filled");
        case SPECTRUM_STYLE_LINE:    return tr("Línea", "Line");
        default:                     return tr("Contorno", "Outline");
        }
    case AJ_VOL:    return radio_vol_text();
    case AJ_SUAV: {
        static char b[8];               /* its own: a page's values all live at once */
        return num_txt(b, (int32_t)radio_suav_pct(), " %");
    }
    case AJ_BRILLO: {
        static char b[8];
        return num_txt(b, (int32_t)backlight_get_percent(), " %");
    }
    case AJ_PUENTE: return spectrum_get_bridge() ? tr("Unido", "Joined") : tr("Suelto", "Loose");
    case AJ_TRAZA:  return spectrum_get_heatmap_trace_white() ? tr("Blanca", "White")
                                                              : tr("Del color", "Palette");
    case AJ_IDIOMA: return idioma_nombre();       /* each in its own: "English" */
    case AJ_QTH: {
        /* upstream's: the locator as it is, or that there is none - an
         * empty cell would read as a broken one (its main.c, AJ_QTH) */
        const char *g = ft8_decoder_get_own_grid();
        return (g != 0 && g[0] != '\0') ? g : tr("sin poner", "not set");
    }
    case AJ_BD:
        /* upstream's: and if there is no database, it says so */
        if (!emisoras_hay()) { return tr("Sin base", "No database"); }
        return rotulos_puesto() ? tr("Activo", "On") : tr("Apagado", "Off");
    case AJ_CAL_PPM:
        /* upstream's: the reading to know when to tap, and for 6 s the
         * last tap's outcome */
        return radio_cal_ppm_txt();
    case AJ_ACTUALIZA:
        return upd_valor();
    case AJ_ESCALA: {
        /* upstream's: both limits at once, "-110 / -20" - what is drawn */
        int16_t lo, hi;
        char    a[8], b[8];

        static char t[16];      /* its own: the page's other cells share s_aj_buf */

        radio_escala(&lo, &hi);
        (void)num_txt(a, lo, 0);
        (void)num_txt(b, hi, 0);
        (void)snprintf(t, sizeof t, "%s / %s", a, b);
        return t;
    }
    case AJ_AUTOESC:  return radio_autoesc() ? tr("Activa", "On") : tr("Apagada", "Off");
    case AJ_CONTORNO: return num_txt(s_aj_buf, (int32_t)radio_contorno(), 0);
    case AJ_CASCADA:  return radio_cascada_nombre();
    case AJ_ZOOM: {
        static const char *const k_z[4] = { "1x", "2x", "4x", "8x" };   /* upstream's */
        return k_z[radio_zoom() & 3U];
    }
    /* upstream's words (its ajuste_valor()) */
    case AJ_REPOSO:  return "";                 /* an action: it sleeps */
    case AJ_ALTAVOZ: return radio_altavoz() ? tr("Activo", "On") : tr("Mudo", "Muted");
    case AJ_MANDO:   return radio_mando() ? tr("Invertido", "Reversed") : tr("Normal", "Normal");
    case AJ_IFBW:    return radio_ifbw_estrecho() ? "80 kHz" : "96 kHz";
    case AJ_RDS:     return radio_rds_ver() ? tr("Activo", "On") : tr("Apagado", "Off");
    case AJ_ANALIZ:  return radio_analiz_nombre();
    case AJ_NCO:     return radio_nco() ? tr("Activo", "On") : tr("Apagado", "Off");   /* upstream's words */
    /* upstream's ajuste_valor(): "700 Hz"; the speed is TWO numbers, the
     * seed and what the decoder measures now - the second says whether it
     * is locked (if it dances, it is not) */
    case AJ_CW_TONO: {
        static char b[10];
        return num_txt(b, (int32_t)radio_cw_tono(), " Hz");
    }
    case AJ_CW_PPM: {
        static char b[12];
        (void)snprintf(b, sizeof b, "%u / %u", (unsigned)radio_cw_ppm_semilla(),
                       (unsigned)(cw_get_wpm() + 0.5f));
        return b;
    }
    case AJ_CW_AUTO: return cw_get_autotune() ? tr("Automático", "Automatic")
                                              : tr("Fijo en el tono", "Fixed on pitch");
    case AJ_USB:
        return !usbdisco_activo() ? tr("Apagado", "Off")
             : usbdisco_con_pc()  ? tr("Con el PC", "PC")
                                  : tr("Esperando", "Waiting");
    default:        return "";
    }
}

static void ajustes_rellena(void)
{
    uint8_t i, n = 0U;

    memset(&s_cfg, 0, sizeof s_cfg);
    for (i = 0U; i < AJ_PAGS; i++) { s_cfg.cat[i] = k_aj_pags[i][idioma()]; }
    s_cfg.cats    = AJ_PAGS;
    s_cfg.cat_sel = (s_aj_pag == AJ_PAG_MALAHIT) ? AJ_PAG_RADIO : s_aj_pag;   /* where it lives */
    s_cfg.denso   = 0U;                 /* 3 x 3: name small, value big */
    s_cfg.marcada = 0xFFU;
    s_cfg.cursor  = -1;
    s_cfg.pressed = -1;
    for (i = 0U; i < N_AJ && n < (uint8_t)(UIC_COLS * UIC_ROWS); i++) {
        if (k_aj[i].pag != s_aj_pag) { continue; }
        s_cfg.cel[n].nombre = k_aj[i].nombre[idioma()];
        s_cfg.cel[n].valor  = aj_valor(k_aj[i].id);
        s_cfg.cel[n].extra  = 0;
        s_aj_of_cel[n]      = i;
        n++;
    }
    s_cfg.n = n;
}

static void menu_dibuja(void);

static void det_fmt(void)
{
    s_dst.pie = 0;
    switch (s_det) {
    case DET_SQL:
        s_dst.titulo = tr("Silenciador", "Squelch");
        s_dst.valor  = num_txt(s_det_val, (int32_t)demod_am_get_squelch_db(), " dB");
        if ((int32_t)demod_am_get_squelch_db() <= SQL_FLOOR_DB) {
            s_dst.pie = tr("abajo del todo: abierto siempre", "at the bottom: always open");
        }
        break;
    case DET_NR:
        s_dst.titulo = tr("Reducción de ruido", "Noise reduction");
        s_dst.valor  = num_txt(s_det_val, (int32_t)s_nr_strength, 0);
        s_dst.pie    = nr_ss_get_enabled() ? tr("encendida (botón Ruido)", "on (Noise button)")
                                           : tr("apagada: se enciende con Ruido",
                                                "off: the Noise button turns it on");
        break;
    case DET_VOL:
        s_dst.titulo = tr("Volumen", "Volume");
        s_dst.valor  = num_txt(s_det_val, (int32_t)radio_vol_db(), " dB");
        break;
    case DET_ATT:
        s_dst.titulo = tr("Atenuador", "Attenuator");
        s_dst.valor  = num_txt(s_det_val, -(int32_t)radio_att_db(), " dB");
        s_dst.pie    = tr("reducción de ganancia del sintonizador", "the tuner's gain reduction");
        break;
    case DET_BRILLO:
        /* The number alone, as Suavizado's: no '%' in font_num_31. */
        s_dst.titulo = tr("Brillo", "Brightness");
        s_dst.valor  = num_txt(s_det_val, (int32_t)backlight_get_percent(), 0);
        s_dst.pie    = tr("% de la luz de la pantalla", "% of the screen's light");
        break;
    case DET_ESCALA: {
        /* upstream's: the big number is the limit being moved, the title
         * says which, the line under it where the other one is */
        int16_t lo, hi;
        char    o[8];

        radio_escala(&lo, &hi);
        s_dst.titulo = s_esc_alto ? tr("Escala: límite alto", "Scale: upper limit")
                                  : tr("Escala: límite bajo", "Scale: lower limit");
        s_dst.valor  = num_txt(s_det_val, s_esc_alto ? hi : lo, " dB");
        (void)num_txt(o, s_esc_alto ? lo : hi, " dB");
        (void)snprintf(s_det_pie, sizeof s_det_pie,
                       s_esc_alto ? tr("el bajo en %s%s", "the lower one at %s%s")
                                  : tr("el alto en %s%s", "the upper one at %s%s"),
                       o, radio_autoesc() ? tr(" (autoescala: el mando la apaga)",
                                               " (auto scale: the knob turns it off)") : "");
        s_dst.pie    = s_det_pie;
        s_dst.alt    = tr("Cambiar a LO / HI", "Switch to LO / HI");
        s_dst.alt_on = s_esc_alto;
        break;
    }
    case DET_SUAV:
        /* The number alone: font_num_31 has no '%' (nor has upstream's
         * font_num_44, so upstream's own page draws "25 " here), so the
         * unit goes to the line under it. */
        s_dst.titulo = tr("Suavizado", "Smoothing");
        s_dst.valor  = num_txt(s_det_val, (int32_t)radio_suav_pct(), 0);
        s_dst.pie    = tr("% promediado entre fotogramas", "% averaged between frames");
        break;
    case DET_ATT_PLACA:
        /* step 85: the factory's "ATT", 1 dB a step */
        s_dst.titulo = tr("Atenuador de la placa", "Board attenuator");
        s_dst.valor  = num_txt(s_det_val, -(int32_t)radio_att_placa(), " dB");
        s_dst.pie    = tr("delante del sintonizador (placa de extensión)",
                          "ahead of the tuner (the add-on board)");
        break;
    case DET_CW_TONO:
        /* upstream's: the title and the value; the line under it is this
         * port's - why the frequency on top moves with it */
        s_dst.titulo = tr("Tono de CW", "CW pitch");
        s_dst.valor  = num_txt(s_det_val, (int32_t)radio_cw_tono(), " Hz");
        s_dst.pie    = cw_get_enabled()
                     ? tr("el dial lo sigue: la estación no se mueve",
                          "the dial follows: the station stays")
                     : tr("donde empieza a buscar el decodificador",
                          "where the decoder starts looking");
        break;
    default:
        break;
    }
}

/* One knob detent or one press of "-"/"+": d = -1 or +1, or more. */
static void det_add(int32_t d)
{
    switch (s_det) {
    case DET_SQL: {
        int32_t v = (int32_t)demod_am_get_squelch_db() + d * SQL_STEP_DB;

        if (v < SQL_FLOOR_DB) { v = SQL_FLOOR_DB; }
        if (v > SQL_CEIL_DB)  { v = SQL_CEIL_DB; }
        demod_am_set_squelch_db((float)v);
        break;
    }
    case DET_NR: {
        int32_t v = (int32_t)s_nr_strength + d * (int32_t)NR_STEP;

        if (v < 0)               { v = 0; }
        if (v > (int32_t)NR_MAX) { v = (int32_t)NR_MAX; }
        s_nr_strength = (uint16_t)v;
        nr_ss_set_strength(s_nr_strength);
        break;
    }
    case DET_VOL: (void)radio_vol_set(radio_vol_db() + (int)d); break;
    /* "+" is more gain, so the shown "-59 dB" goes UP: less reduction. */
    case DET_ATT: (void)radio_att_set(radio_att_db() - (int)d); break;
    case DET_SUAV: (void)radio_suav_set(radio_suav_pct() + 5 * (int)d); break;
    case DET_ESCALA: radio_escala_mueve(s_esc_alto, d); break;
    case DET_CW_TONO: radio_cw_tono_mueve(d * CW_TONO_STEP_HZ); break;
    case DET_ATT_PLACA: radio_att_placa_pon((int)radio_att_placa() - (int)d); break;   /* "+" less, as DET_ATT */
    case DET_BRILLO: {
        int32_t v = (int32_t)backlight_get_percent() + d * BRILLO_STEP;

        if (v < BRILLO_MIN) { v = BRILLO_MIN; }
        if (v > 100)        { v = 100; }
        backlight_set_percent((uint8_t)v);
        break;
    }
    default: break;
    }
    det_fmt();
    ui_det_draw_valor(&s_dst);
}

static void det_open(uint8_t which)
{
    s_det_chip = 0U;
    memset(&s_dst, 0, sizeof s_dst);
    s_dst.pressed   = -1;
    s_dst.preset_on = -1;
    s_det = which;
    det_fmt();
    ui_det_draw(&s_dst);
}

static void det_close(void)
{
    s_det = DET_NINGUNO;
    if (s_det_chip) {                   /* back where it was opened from */
        s_det_chip = 0U;
        menu_close();
        return;
    }
    ajustes_rellena();
    ui_cfg_draw(&s_cfg);
}

void menu_refresh_det(void)
{
    if (s_open != MENU_AJUSTES || s_det == DET_NINGUNO) { return; }
    det_fmt();
    ui_det_draw_valor(&s_dst);
}

static void aj_toca(uint8_t id)
{
    if (id != AJ_ACTUALIZA) { s_upd_arma = 0U; }
    switch (id) {
    case AJ_HORA:
        /* An action, not a value: upstream's opens its screen. */
        s_det = DET_NINGUNO;
        s_pressed = -1;
        s_open = MENU_HORA;
        hora_abre();
        radio_act_refresh();
        return;
    case AJ_QTH:
        /* An action too: upstream's opens its screen (src/qth.c). */
        s_det = DET_NINGUNO;
        s_pressed = -1;
        s_open = MENU_QTH;
        qth_abre();
        radio_act_refresh();
        return;
    case AJ_BD:
        /* upstream's: only with a database to show */
        if (emisoras_hay()) { rotulos_pon((uint8_t)!rotulos_puesto()); }
        break;
    case AJ_CAL_PPM:
        /* An action that depends on a reading (upstream's words): the
         * value says what it did. The FRAM keeps the result. */
        radio_cal_ppm();
        break;
    case AJ_ACTUALIZA: {
        const actualiza_t *u;

        if (usbdisco_activo()) { break; }
        if (!s_upd_arma) { s_upd_visto = 0U; }  /* the first tap looks again */
        u = upd_mira();
        if (u->tam == 0U || u->r != CARGA_ARRANCA) { s_upd_arma = 0U; break; }
        if (!s_upd_arma) { s_upd_arma = 1U; break; }
        radio_actualiza(u->version);            /* does not come back */
        break;
    }
    case AJ_USB:
        /* Off: detaches - the PC should have ejected it first. */
        if (usbdisco_activo()) { usbdisco_cierra(); } else { usbdisco_abre(); }
        break;
    case AJ_INFO:
        /* An action, as upstream's: its screen (src/info.c). */
        s_det = DET_NINGUNO;
        s_pressed = -1;
        s_open = MENU_INFO;
        info_abre();
        info_rellena(&s_grid);
        ui_grid_draw(&s_grid);
        radio_act_refresh();
        console_printf("  menu -> Informacion\n");
        return;
    case AJ_SQL:   det_open(DET_SQL); return;
    case AJ_AGC:   radio_agc_cycle(); break;
    case AJ_BW:    radio_bw_cycle();  break;
    case AJ_NOTCH:
        /* upstream's five: off, then the four strengths */
        if (!anotch_activo())            { anotch_set_fuerza(0U); anotch_set_activo(1U); }
        else if (anotch_fuerza() < 3U)   { anotch_set_fuerza((uint8_t)(anotch_fuerza() + 1U)); }
        else                             { anotch_set_activo(0U); }
        break;
    case AJ_NR:    det_open(DET_NR); return;
    case AJ_NB:    nb_set_nivel((uint8_t)((nb_get_nivel() + 1U) & 3U)); break;
    case AJ_PRE:   radio_preamp_toggle(); break;
    /* step 85, the Malahit page */
    case AJ_MALAHIT:
    case AJ_VOLVER:
        s_aj_pag = (id == AJ_MALAHIT) ? (uint8_t)AJ_PAG_MALAHIT : (uint8_t)AJ_PAG_RADIO;
        ajustes_rellena();
        ui_cfg_draw(&s_cfg);
        return;
    case AJ_ANTENA:    radio_antena_pon((uint8_t)!radio_antena_hiz()); break;
    case AJ_ATT_PLACA: det_open(DET_ATT_PLACA); return;
    case AJ_LNA_GR:    radio_frontal_pon((uint8_t)!radio_lna_gr(), radio_mix_gr()); break;
    case AJ_MIX_GR:    radio_frontal_pon(radio_lna_gr(), (uint8_t)!radio_mix_gr()); break;
    case AJ_BATERIA:   radio_bat_corte_pon((uint8_t)!radio_bat_corte()); break;
    case AJ_APAGADO:   radio_apagado_pon((uint8_t)(radio_apagado() + 1U)); break;   /* off, 15 ... 120, off */
    case AJ_RFAGC: radio_rf_agc_pon((uint8_t)!radio_rf_agc()); break;   /* upstream's: a plain toggle */
    case AJ_ESTEREO: estereo_pon((uint8_t)!estereo_puesto()); break;
    case AJ_ATT:   det_open(DET_ATT); return;
    case AJ_VOL:   det_open(DET_VOL); return;
    case AJ_SUAV:  det_open(DET_SUAV); return;
    case AJ_BRILLO: det_open(DET_BRILLO); return;
    case AJ_IDIOMA:
        /* As upstream's idioma_cambiar(): the other one, and everything
         * painted again in it - this screen included. */
        radio_idioma((uint8_t)(idioma() == IDIOMA_ES ? IDIOMA_EN : IDIOMA_ES));
        console_printf("  idioma -> %s\n", idioma_nombre());
        radio_repaint_all();
        ajustes_rellena();
        menu_dibuja();
        return;
    case AJ_TEMA:
        s_tema = (uint8_t)((s_tema + 1U) % (uint8_t)SIM_TEMA_COUNT);
        g_pal  = k_sim_temas[s_tema].pal;
        spectrum_set_palette(k_sim_temas[s_tema].wf);
        console_printf("  tema -> %s\n", k_sim_temas[s_tema].nombre);
        radio_repaint_all();            /* everything, in the new colours */
        ajustes_rellena();
        menu_dibuja();
        return;
    case AJ_PALETA:
        spectrum_set_palette((spectrum_palette_t)
            (((uint8_t)spectrum_get_palette() + 1U) % spectrum_palette_count()));
        break;
    case AJ_ESTILO:
        spectrum_set_style((spectrum_style_t)(((uint8_t)spectrum_get_style() + 1U) % 3U));
        break;
    case AJ_PUENTE: spectrum_set_bridge(spectrum_get_bridge() ? 0U : 1U); break;
    case AJ_ESCALA:   det_open(DET_ESCALA); return;
    case AJ_AUTOESC:  radio_autoesc_pon((uint8_t)!radio_autoesc()); break;
    case AJ_ZOOM:     radio_zoom_pon((uint8_t)((radio_zoom() + 1U) & 3U)); break;   /* upstream's 1-2-4-8-1 */
    case AJ_REPOSO:
        s_det = DET_NINGUNO;
        s_pressed = -1;
        radio_reposo();                 /* closes the menu itself */
        return;
    case AJ_ALTAVOZ:  radio_altavoz_pon((uint8_t)!radio_altavoz()); break;
    case AJ_MANDO:    radio_mando_pon((uint8_t)!radio_mando()); break;
    case AJ_IFBW:     radio_ifbw_pon((uint8_t)!radio_ifbw_estrecho()); break;
    case AJ_RDS:      radio_rds_ver_pon((uint8_t)!radio_rds_ver()); break;
    case AJ_ANALIZ:   radio_analiz_pon((uint8_t)((radio_analiz() + 1U) % 6U)); break;   /* upstream's: off, 2400 ... 150, off */
    case AJ_NCO:      radio_nco_pon((uint8_t)!radio_nco()); break;
    case AJ_CW_TONO:  det_open(DET_CW_TONO); return;
    case AJ_CW_PPM:   radio_cw_ppm_siguiente(); break;     /* upstream's: a seed, cycled */
    case AJ_CW_AUTO:  radio_cw_auto_pon((uint8_t)!cw_get_autotune()); break;
    case AJ_CONTORNO:
        radio_contorno_pon((uint8_t)((radio_contorno() + 1U) % (SPECTRUM_LINE_SMOOTH_MAX + 1U)));
        break;
    case AJ_CASCADA:
        /* upstream's direction: towards faster, round from the fastest
         * to the slowest (its wf_vel_siguiente()) */
        radio_cascada_pon((uint8_t)((radio_cascada() + radio_cascada_n() - 1U) % radio_cascada_n()));
        break;
    case AJ_TRAZA:
        spectrum_set_heatmap_trace_white(spectrum_get_heatmap_trace_white() ? 0U : 1U);
        break;
    default: break;
    }
}

/*
 * THE SETTINGS SCREEN IN THE FRAM - the extension of the settings record
 * (settings.c). Read from the modules that hold each value, so the record
 * says what is in force and not what this file thinks it set; applied in
 * two halves because the boot needs them at two different moments.
 */
void menu_ajustes_get(settings_t *s)
{
    uint8_t f = (uint8_t)(nb_get_nivel() & SET_AJ_NB_MASK);

    f |= (uint8_t)((anotch_fuerza() & 3U) << SET_AJ_NOTCH_F_SH);
    if (anotch_activo())                    { f |= SET_AJ_NOTCH_ON; }
    if (nr_ss_get_enabled())                { f |= SET_AJ_NR_ON; }
    if (spectrum_get_bridge())              { f |= SET_AJ_PUENTE; }
    if (spectrum_get_heatmap_trace_white()) { f |= SET_AJ_TRAZA_W; }

    s->has_aj    = 1U;
    s->aj_agc    = (uint8_t)demod_am_get_agc_profile();
    s->aj_estilo = (uint8_t)spectrum_get_style();
    s->aj_flags  = f;
    s->aj_tema   = s_tema;
    s->aj_paleta = (uint8_t)spectrum_get_palette();
    s->aj_bw     = radio_bw_pack();
    {
        int32_t q = ((int32_t)demod_am_get_squelch_db() - SQL_FLOOR_DB) / SQL_STEP_DB;

        s->aj_sql = (uint8_t)((q < 0) ? 0 : q);
    }
    s->aj_nr = (uint8_t)(s_nr_strength / NR_STEP);
    s->aj_suav   = (uint8_t)radio_suav_pct();
    s->has_suav  = 1U;
    s->aj_wfm_bw = (uint8_t)(demod_am_get_audio_bw() + 1U);
    s->aj_idioma = (uint8_t)(idioma() + 1U);
    s->aj_brillo = backlight_get_percent();
    s->aj_estereo = (uint8_t)(estereo_puesto() + 1U);
    s->aj_bd      = (uint8_t)(rotulos_puesto() + 1U);
    s->aj_jmp     = (uint8_t)(rotulos_jmp() + 1U);
    s->aj_sstv_guarda = (uint8_t)(guarda_sstv_formato() + 1U);
    s->aj_wfx_guarda  = (uint8_t)(guarda_fax() + 1U);
}

/* What the screen shows - before the first paint, so a stored theme is
 * the first thing drawn rather than a repaint over the default. */
void menu_ajustes_apply_pantalla(const settings_t *s)
{
    if (!s->has_aj) { return; }
    if (s->aj_tema < (uint8_t)SIM_TEMA_COUNT) {
        s_tema = s->aj_tema;
        g_pal  = k_sim_temas[s_tema].pal;
        spectrum_set_palette(k_sim_temas[s_tema].wf);
    }
    /* After the theme: Paleta can be set apart from it, and was saved
     * as it was in force. */
    if (s->aj_paleta < spectrum_palette_count()) {
        spectrum_set_palette((spectrum_palette_t)s->aj_paleta);
    }
    if (s->aj_estilo < 3U) { spectrum_set_style((spectrum_style_t)s->aj_estilo); }
    if (s->has_suav) { (void)radio_suav_set((int)s->aj_suav); }   /* clamps */
    if (s->aj_estereo == 1U || s->aj_estereo == 2U) {
        estereo_pon((uint8_t)(s->aj_estereo - 1U));
    }
    if (s->aj_bd == 1U || s->aj_bd == 2U) {
        rotulos_pon((uint8_t)(s->aj_bd - 1U));
    }
    if (s->aj_jmp == 1U || s->aj_jmp == 2U) {
        rotulos_jmp_pon((uint8_t)(s->aj_jmp - 1U));
    }
    if (s->aj_sstv_guarda >= 1U && s->aj_sstv_guarda <= 3U) {
        guarda_sstv_formato_pon((uint8_t)(s->aj_sstv_guarda - 1U));
    }
    if (s->aj_wfx_guarda == 1U || s->aj_wfx_guarda == 2U) {
        guarda_fax_pon((uint8_t)(s->aj_wfx_guarda - 1U));
    }
    if (s->aj_brillo >= (uint8_t)BRILLO_MIN && s->aj_brillo <= 100U) {
        backlight_set_percent(s->aj_brillo);
    }
    if (s->aj_idioma >= 1U && s->aj_idioma <= IDIOMA_N) {
        radio_idioma((uint8_t)(s->aj_idioma - 1U));
    }
    spectrum_set_bridge((s->aj_flags & SET_AJ_PUENTE) ? 1U : 0U);
    spectrum_set_heatmap_trace_white((s->aj_flags & SET_AJ_TRAZA_W) ? 1U : 0U);
}

/* What the demodulator does - AFTER demod_am_init(), which resets the
 * notch and the NR. */
void menu_ajustes_apply_radio(const settings_t *s)
{
    /* The NR strength goes in even with nothing stored: demod_am_init()
     * has just put nr_ss at 0, the bypass. See s_nr_strength. */
    if (s->has_sqlnr) {
        uint32_t v = (uint32_t)s->aj_nr * NR_STEP;
        s_nr_strength = (uint16_t)((v > NR_MAX) ? NR_MAX : v);
    }
    nr_ss_set_strength(s_nr_strength);

    if (s->has_sqlnr) {
        int32_t db = SQL_FLOOR_DB + (int32_t)s->aj_sql * SQL_STEP_DB;

        if (db > SQL_CEIL_DB) { db = SQL_CEIL_DB; }
        demod_am_set_squelch_db((float)db);
    }

    if (!s->has_aj) { return; }
    if (s->aj_agc <= (uint8_t)AGC_PROFILE_FAST) {
        demod_am_set_agc_profile((agc_profile_t)s->aj_agc);
    }
    nb_set_nivel((uint8_t)(s->aj_flags & SET_AJ_NB_MASK));
    anotch_set_fuerza((uint8_t)((s->aj_flags >> SET_AJ_NOTCH_F_SH) & 3U));
    anotch_set_activo((s->aj_flags & SET_AJ_NOTCH_ON) ? 1U : 0U);
    nr_ss_set_enabled((s->aj_flags & SET_AJ_NR_ON) ? 1U : 0U);
    radio_bw_unpack(s->aj_bw);
    if (s->aj_wfm_bw >= 1U && s->aj_wfm_bw <= (uint8_t)AUDIO_BW_1K8 + 1U) {
        demod_am_set_audio_bw((audio_bw_t)(s->aj_wfm_bw - 1U));
    }
}

const char *menu_tema_nombre(void)
{
    return idioma() == IDIOMA_EN ? k_sim_temas[s_tema].nombre_en : k_sim_temas[s_tema].nombre;
}
uint32_t    menu_nr_strength(void) { return s_nr_strength; }

/* ------------------------------------------------------------------ */
/* THE MEMORY CHANNELS                                                 */
/* ------------------------------------------------------------------ */

/*
 * Upstream's bank of memories (banco.c, compiled in place): four banks of
 * fifteen, each memory the frequency, the mode, the step and the filter's
 * two cuts - what it takes to be back listening exactly as before, not
 * only on the frequency. Upstream's screen, on ui_cfg.c: the banks in the
 * column, the memories in the grid, each cell its frequency, its mode and
 * its number. And upstream's gestures:
 *
 *   a short tap on a memory   recalls it and closes the screen
 *   a short tap on an empty   the "no" pip, and the screen stays
 *   two seconds on any cell   SAVES the radio as it is into it, with the
 *                             "done" pip - "saving over a memory is
 *                             destructive, so it has to cost more than
 *                             brushing the screen" (upstream, 4 s, then 3,
 *                             then 2 at its owner's word)
 *
 * The bank names are upstream's k_banco_nombres[]. Upstream renames them
 * by editing MEM.CSV on a PC - and so does this board since step 67, the
 * file on its USB disk: remove the hash of a "nombre" line.
 *
 * Kept as upstream's own MEM.CSV, written at once on every save - on the
 * disk since step 67 (src/memfram.c). The 16th cell is upstream's SCAN
 * (step 69): see "THE SCAN" below.
 */
static const texto_t k_banco_nombres[BANCO_N] = {
    T("HF", "HF"), T("Aviones", "Aircraft"), T("Marina", "Marine"),
    T("Repetidores", "Repeaters")
};

#define MEM_LARGO_MS  2000U             /* upstream's CFG_LARGO_MS */

static uint8_t  s_mem_bk;               /* the bank on screen */
static char     s_mem_txt[BANCO_MEM_N][16];     /* "07" and, from [3], "9.600,00" */
static uint32_t s_press_ms;             /* when the press on a cell began */
static uint8_t  s_largo;                /* this press has saved already */
static char     s_mem_csv[3072];        /* upstream's BANCO_CSV_MIN is 2560 */
static uint32_t s_pasos_hz[N_PASOS];    /* banco_pasos_pon(): the file keeps hertz */

/* The scan's state (step 69, upstream's s_scan_*): see "THE SCAN". */
static uint8_t  s_scan_on;
static uint8_t  s_scan_banco;
static uint8_t  s_scan_mem;             /* 0xFF before the first jump */
static uint8_t  s_scan_para_en;         /* stopped on someone, listening */
static uint32_t s_scan_ms;              /* this window opened */
static uint32_t s_scan_espera;          /* and its settling, before looking */
static uint32_t s_scan_oida_ms;         /* last time someone was heard */
static float    s_scan_pico;            /* the loudest seen (WFM: the quietest noise) */
static float    s_scan_valle;           /* and the quietest - the floor comes from it */
static float    s_scan_piso[BANCO_MEM_N];  /* each memory's floor; 9999 unvisited */
static uint8_t  s_scan_piloto;          /* WFM: a pilot seen in this window */
static char     s_scan_num[3];          /* the MEM chip's "07" */

static const char *mem_banco_nombre(uint8_t b)
{
    const char *n = banco_nombre(b);

    return (n[0] != '\0') ? n : k_banco_nombres[b][idioma()];
}

static void mem_rellena(void)
{
    uint8_t i;

    memset(&s_cfg, 0, sizeof s_cfg);
    for (i = 0U; i < (uint8_t)BANCO_N; i++) { s_cfg.cat[i] = mem_banco_nombre(i); }
    s_cfg.cats    = (uint8_t)BANCO_N;
    s_cfg.cat_sel = s_mem_bk;
    s_cfg.denso   = 1U;                 /* 4 x 4, as the band screen */
    s_cfg.marcada = 0xFFU;
    s_cfg.cursor  = -1;
    s_cfg.pressed = -1;
    for (i = 0U; i < (uint8_t)BANCO_MEM_N; i++) {
        char       *t = s_mem_txt[i];
        banco_mem_t m;

        /* The number always, full or empty: it is what a memory is
         * called by, and where the finger has to stay two seconds. */
        t[0] = (char)('0' + (i + 1U) / 10U);
        t[1] = (char)('0' + (i + 1U) % 10U);
        t[2] = '\0';
        s_cfg.cel[i].extra = t;
        if (!banco_lee(s_mem_bk, i, &m)) {
            s_cfg.cel[i].nombre = tr("libre", "empty");
            s_cfg.cel[i].valor  = "";
        } else {
            radio_fmt_khz(m.hz, &t[3], (uint32_t)(sizeof s_mem_txt[i] - 3U));
            s_cfg.cel[i].nombre = &t[3];
            s_cfg.cel[i].valor  = radio_mode_name((int)m.modo);
            /* The one playing now: the frequency AND the mode. */
            if (m.hz == radio_dial_hz() && (int)m.modo == radio_mode_get()) {
                s_cfg.marcada = i;
            }
        }
    }
    /* The last cell of a bank: the scan (step 69). No number under it -
     * it is not a memory, and nothing is saved into it. */
    s_cfg.cel[BANCO_MEM_N].nombre = "SCAN";
    s_cfg.cel[BANCO_MEM_N].valor  = !s_scan_on ? tr("tocar para empezar", "tap to start")
                                  : (s_scan_para_en ? tr("escuchando", "listening")
                                                    : tr("barriendo", "scanning"));
    s_cfg.cel[BANCO_MEM_N].extra  = "";
    if (s_scan_on && s_scan_banco == s_mem_bk) { s_cfg.marcada = (uint8_t)BANCO_MEM_N; }
    s_cfg.n = (uint8_t)(BANCO_MEM_N + 1U);
}

static void mem_graba(uint8_t bk, uint8_t c)
{
    static const char *serie[BANCO_N];
    banco_mem_t m;
    uint8_t     b;

    memset(&m, 0, sizeof m);
    m.hz   = radio_dial_hz();
    m.modo = (uint8_t)radio_mode_get();
    m.paso = (uint8_t)radio_step_get();
    radio_filtro_get(&m.fil_lo, &m.fil_hi);
    if (!banco_graba(bk, c, &m)) { bip_error(); return; }

    /* The default names and the line that explains them, translated, just
     * before writing - upstream's order, so a file written after a change
     * of language has them in it. */
    for (b = 0U; b < (uint8_t)BANCO_N; b++) { serie[b] = k_banco_nombres[b][idioma()]; }
    banco_nombres_pon(serie, (uint8_t)BANCO_N,
                      tr("Para ponerle nombre a un banco, quita la almohadilla"
                         " y escribe el tuyo:",
                         "To name a bank, remove the hash and write your own:"));
    if (banco_guarda(s_mem_csv, (uint32_t)sizeof s_mem_csv)) {
        bip_listo();
        console_printf("  MEM: bank %u memory %u <- %u Hz %s (MEM.CSV on %s)\n",
                       (uint32_t)bk + 1U, (uint32_t)c + 1U, m.hz,
                       radio_mode_name((int)m.modo), memfram_donde_txt());
    } else {
        /* Kept in RAM, which is what matters for using it; said. Upstream
         * beeps the same while a picture is being saved: saved again after
         * it, it goes. */
        bip_error();
        console_printf("  *** MEM: bank %u memory %u kept, but NOT written to %s"
                       " - %s ***\n", (uint32_t)bk + 1U, (uint32_t)c + 1U,
                       memfram_donde_txt(), memfram_porque());
    }
}

/* Step 72: MEM.CSV again from the table in RAM - a format or an erase has
 * taken the disk's. The default names and their line as mem_graba() puts
 * them. */
uint8_t menu_mem_reguarda(void)
{
    static const char *serie[BANCO_N];
    uint8_t b, n = 0U;

    for (b = 0U; b < (uint8_t)BANCO_N; b++) { n = (uint8_t)(n + banco_usadas(b)); }
    if (n == 0U) { return 0U; }
    for (b = 0U; b < (uint8_t)BANCO_N; b++) { serie[b] = k_banco_nombres[b][idioma()]; }
    banco_nombres_pon(serie, (uint8_t)BANCO_N,
                      tr("Para ponerle nombre a un banco, quita la almohadilla"
                         " y escribe el tuyo:",
                         "To name a bank, remove the hash and write your own:"));
    return banco_guarda(s_mem_csv, (uint32_t)sizeof s_mem_csv);
}

/* Step 72: the Information screen's live rows, a second at a time - only
 * the cells whose text changed are drawn again. */
/*
 * THE SETTINGS SCREEN'S LIVE CELL - step 73. Calibrar PPM shows SAM's
 * reading as it moves (upstream repaints its rows on every touch and
 * looks at the clock then; this screen is not repainted unasked), so its
 * cell is looked at four times a second and drawn again only when its
 * text changed. Velocidad CW's second number too (step 81): what the
 * decoder measures now.
 */
void menu_ajustes_poll(void)
{
    static uint32_t s_ms;
    static char     s_visto[UIC_CELLS][16];     /* per cell: a page has two since step 83 */
    uint8_t         h;

    if (s_open != MENU_AJUSTES || s_det != DET_NINGUNO) {
        for (h = 0U; h < (uint8_t)UIC_CELLS; h++) { s_visto[h][0] = '\0'; }
        return;
    }
    if ((uint32_t)(board_millis() - s_ms) < 250U) { return; }
    s_ms = board_millis();
    for (h = 0U; h < s_cfg.n && h < (uint8_t)UIC_CELLS; h++) {
        const char *v;
        uint8_t     id = k_aj[s_aj_of_cel[h]].id;

        /* the measured wpm (step 81); the USB disk, which the PC's eject
         * takes back and the PC's arrival turns from Waiting to PC (83) */
        if (id != AJ_CAL_PPM && id != AJ_CW_PPM && id != AJ_USB) { continue; }
        v = aj_valor(id);
        if (strcmp(v, s_visto[h]) == 0) { continue; }
        (void)snprintf(s_visto[h], sizeof s_visto[h], "%s", v);
        s_cfg.cel[h].valor = v;
        ui_cfg_draw_one(&s_cfg, (int8_t)h);
    }
}

void menu_info_poll(void)
{
    uint16_t c;
    int8_t   i;

    int8_t   cur, pre;

    if (s_open != MENU_INFO || !info_poll()) { return; }
    cur = s_grid.cursor;                /* the knob's and the finger's, kept */
    pre = s_grid.pressed;
    info_rellena(&s_grid);
    s_grid.cursor  = cur;
    s_grid.pressed = pre;
    c = info_cambios();
    for (i = 0; i < (int8_t)s_grid.n; i++) {
        if (c & (uint16_t)(1U << i)) { ui_grid_draw_one(&s_grid, i); }
    }
}

/* Upstream's mem_recupera(): the mode first, then the dial, the step and
 * the filter - the filter last because it is the mode's family's. 0 if
 * nothing was recalled, 1 if it was, 2 if the mode changed as well - the
 * chain rebuilt, which a scan has to wait for (upstream's return). The
 * mode is set only if it changes: the same mode set again pays the
 * chain's entry mute for nothing (upstream, 26/10). `dice`: the console
 * line - not for a scan's every jump. */
static int mem_recupera(uint8_t bk, uint8_t c, uint8_t dice)
{
    banco_mem_t m;
    int         cambia;

    if (!banco_lee(bk, c, &m)) { return 0; }
    cambia = ((int)m.modo != radio_mode_get());
    if (cambia) { radio_mode_set((int)m.modo); }
    if (radio_dial_go(m.hz) == 0U) { return 0; }
    if ((uint32_t)m.paso < radio_step_count()) { radio_step_set((uint32_t)m.paso); }
    if (m.fil_hi > m.fil_lo) { radio_filtro_set(m.fil_lo, m.fil_hi); }
    if (dice) {
        console_printf("  MEM: bank %u memory %u -> %u Hz %s\n", (uint32_t)bk + 1U,
                       (uint32_t)c + 1U, m.hz, radio_mode_name((int)m.modo));
    }
    return cambia ? 2 : 1;
}

/*
 * THE SCAN - step 69, 28/11/2026. Upstream's (main.c, "EL BARRIDO",
 * 26-29/10/2026), its functions under their names and its numbers.
 *
 * It runs through the bank's USED memories, stops where someone is, and
 * moves on by itself when the channel has been quiet SCAN_VUELVE_MS. The
 * 16th cell starts and stops it; it closes the screen after the first
 * jump - the spectrum is what is wanted in front while it looks - and the
 * header's MEM chip shows the memory it is on, filled; a tap on it stops
 * the scan (main.c). The eight full-panel modes stop it too: each lives
 * on one channel, and the level it reads costs 256 multiplications and a
 * log a block, which drowned STANAG upstream.
 *
 * "SOMEONE IS THERE" IS NOT THE SQUELCH - upstream's third try: the
 * squelch is an absolute threshold the owner sets for listening, and
 * short-wave noise passes it. It is a RELATIVE measure, each memory
 * against the noise of ITS OWN frequency (a floor per memory: band noise
 * at 3 MHz and at 28 MHz differs by more than twice the margin), learnt
 * from the quiet part of each visit - the valley, a voice has pauses -
 * so it can stop on the first pass, and a memory busy when the scan
 * began cures itself. The floor falls at once and rises SCAN_PISO_SUBE_DB
 * a visit, and not at all while it listens. What is read differs by mode
 * (scan_lee()): the channel's RF level in AM and NFM, the audio level in
 * SSB and CW.
 *
 * AND IN WFM, THIS PORT'S OWN: THE PILOT. Upstream reads WFM's squelch
 * noise above 60 kHz, absolute - a station about 47 dB, an empty channel
 * about 75 on its DEEPSDR. Not on this radio, measured 28/11/2026: the
 * tuner sits on the dial, its own LO leaks into the channel as a clean
 * carrier, and upstream's WFM learns that leakage only from a station's
 * modulation (s_rf_fuga, demod_am.c) - and forgets it at every change of
 * mode, which is how a scan enters a WFM memory. So an empty channel read
 * 34-38 dB (the leak quieting the discriminator, "a station"), or 55-61
 * once a station had taught the leak; a station 47. No threshold divides
 * those. A station's 19 kHz pilot does (estereo.c: SNR 12 dB, 2.5 kHz of
 * deviation), whatever the leak and the gain. A mono station is not
 * stopped at - nearly none on the air. (And upstream's own reading is 0
 * with its WFM squelch at the floor, the factory setting: its
 * "apagado es apagado" of 26/10 left it unmeasured, so upstream's scan
 * stops on every WFM memory - its AM side asks s_nivel_on, WFM's does
 * not. Left as it is: this port does not read it.)
 *
 * A visit: settle SCAN_ESPERA_MS (only the oscillator moved), or
 * SCAN_ESPERA_MODO_MS (the chain rebuilt: 50 blocks of mute, 133 ms), or
 * SCAN_ESPERA_WFM_MS (WFM's 200 blocks, 533 ms) - asking inside the mute
 * is asking the transient - then SCAN_MIRA_MS of looking. Upstream
 * measured both on its bench (sim/scan_nivel.c): 250 ms catches a voice
 * 24 times of 24 in the five modes with no station invented on noise;
 * this port's blocks are the same 128 samples at 48 kHz.
 */
#define SCAN_MIRA_MS        250U
#define SCAN_ESPERA_MS      150U
#define SCAN_ESPERA_MODO_MS 200U
#define SCAN_ESPERA_WFM_MS  600U
#define SCAN_VUELVE_MS     2500U        /* quiet this long, it moves on */
#define SCAN_MARGEN_DB     10.0f        /* over the memory's floor */
#define SCAN_PISO_SUBE_DB   0.5f        /* the floor's rise per visit */

static float scan_lee(void)
{
    demod_mode_t md = demod_am_get_mode();

    if (md == DEMOD_MODE_AM || md == DEMOD_MODE_NFM) {
        return demod_am_get_squelch_level_db();
    }
    return demod_am_get_nivel_db();
}

/* Every pass of the loop while looking: the best seen - in WFM, whether
 * the pilot was there at all. */
static void scan_mira(void)
{
    float v;

    if (demod_am_get_mode() == DEMOD_MODE_WFM) {
        estereo_estado_t e;

        estereo_estado(&e);
        if (e.piloto) { s_scan_piloto = 1U; }
        return;
    }
    v = scan_lee();
    if (v > s_scan_pico)  { s_scan_pico  = v; }         /* the HIGHEST level */
    if (v < s_scan_valle) { s_scan_valle = v; }         /* and the quietest */
}

/* At the end of a visit: is someone on memory c? The floor updated
 * first - which is what lets the first pass stop. `sube_ok` 0 while
 * listening: the floor must not climb over the station being heard. */
static uint8_t mem_hay_senal(uint8_t c, uint8_t sube_ok)
{
    float sube;

    if (demod_am_get_mode() == DEMOD_MODE_WFM) { return s_scan_piloto; }
    if (c >= BANCO_MEM_N) { return 0U; }
    sube = sube_ok ? (s_scan_piso[c] + SCAN_PISO_SUBE_DB) : s_scan_piso[c];
    s_scan_piso[c] = (s_scan_valle < sube) ? s_scan_valle : sube;
    return (uint8_t)(s_scan_pico >= (s_scan_piso[c] + SCAN_MARGEN_DB));
}

/* A window of looking on the memory that is set. */
static void scan_ventana(uint32_t espera_ms)
{
    s_scan_ms     = board_millis();
    s_scan_espera = espera_ms;
    s_scan_pico   = -9999.0f;
    s_scan_valle  = 9999.0f;
    s_scan_piloto = 0U;
}

/* The bank's screen, if it is still up. */
static void mem_rejilla_repinta(void)
{
    if (s_open != MENU_MEM) { return; }
    mem_rellena();
    ui_cfg_draw(&s_cfg);
}

/* The MEM chip: the memory's number while scanning, "MEM" otherwise. */
static void mem_boton_repinta(void)
{
    if (s_scan_on && s_scan_mem < BANCO_MEM_N) {
        s_scan_num[0] = (char)('0' + (s_scan_mem + 1U) / 10U);
        s_scan_num[1] = (char)('0' + (s_scan_mem + 1U) % 10U);
        s_scan_num[2] = '\0';
        radio_mem_chip(s_scan_num);
    } else {
        radio_mem_chip((const char *)0);
    }
}

void menu_mem_scan_para(void)
{
    if (!s_scan_on) { return; }
    s_scan_on      = 0U;
    s_scan_para_en = 0U;
    demod_am_set_nivel_medir(0U);       /* the level exists only for this */
    console_printf("  MEM: scan stopped on memory %u\n", (uint32_t)s_scan_mem + 1U);
    mem_boton_repinta();
    mem_rejilla_repinta();
}

uint8_t menu_mem_scan_activo(void) { return s_scan_on; }

/* To the next used one, round the bank (banco_siguiente() wraps). */
static void mem_scan_salta(void)
{
    uint8_t sig = banco_siguiente(s_scan_banco, s_scan_mem);
    int     r;

    if (sig == 0xFFU) { menu_mem_scan_para(); return; }
    s_scan_mem     = sig;
    s_scan_para_en = 0U;
    r = mem_recupera(s_scan_banco, sig, 0U);
    scan_ventana((r != 2) ? SCAN_ESPERA_MS
                 : ((demod_am_get_mode() == DEMOD_MODE_WFM) ? SCAN_ESPERA_WFM_MS
                                                           : SCAN_ESPERA_MODO_MS));
    mem_boton_repinta();
    mem_rejilla_repinta();
}

static void mem_scan_conmuta(uint8_t bk)
{
    uint8_t i;

    if (s_scan_on && s_scan_banco == bk) { menu_mem_scan_para(); return; }
    if (banco_usadas(bk) == 0U) { bip_error(); return; }   /* an empty bank */
    s_scan_on    = 1U;
    demod_am_set_nivel_medir(1U);
    s_scan_banco = bk;
    s_scan_mem   = 0xFFU;
    for (i = 0U; i < (uint8_t)BANCO_MEM_N; i++) { s_scan_piso[i] = 9999.0f; }
    console_printf("  MEM: scanning bank %u, %u memories\n", (uint32_t)bk + 1U,
                   (uint32_t)banco_usadas(bk));
    mem_scan_salta();
    menu_close();                       /* the spectrum in front, after the first jump */
}

/* The scan's heartbeat, from the main loop. */
void menu_mem_scan_poll(void)
{
    uint8_t hay;

    if (!s_scan_on) { return; }
    if (ft8_modo_activo() || hfdl_modo_activo() || wspr_modo_activo()
        || ais_modo_activo() || ale_modo_activo() || jtty_modo_activo()
        || stanag_modo_activo() || ident_modo_activo()) {
        menu_mem_scan_para();
        return;
    }
    {
        uint32_t t = board_millis() - s_scan_ms;

        if (t < s_scan_espera) { return; }
        scan_mira();
        if (t < s_scan_espera + SCAN_MIRA_MS) { return; }
    }

    hay = mem_hay_senal(s_scan_mem, (uint8_t)(s_scan_para_en ? 0U : 1U));
    if (hay) {
        if (!s_scan_para_en) {
            s_scan_para_en = 1U;
            bip_listo();
            console_printf("  MEM: scan stops on memory %u\n", (uint32_t)s_scan_mem + 1U);
            mem_rejilla_repinta();
        }
        s_scan_oida_ms = board_millis();
        scan_ventana(0U);
        return;
    }
    if (s_scan_para_en && (board_millis() - s_scan_oida_ms) < SCAN_VUELVE_MS) {
        scan_ventana(0U);               /* a gap between two phrases */
        return;
    }
    mem_scan_salta();
}

/* The finger is still on a cell: two seconds of it save. Once a press. */
static void mem_largo_poll(void)
{
    if (s_open != MENU_MEM || s_pressed < 0 || s_largo) { return; }
    if (s_pressed >= (int8_t)BANCO_MEM_N) { return; }          /* the column */
    if ((uint32_t)(board_millis() - s_press_ms) < MEM_LARGO_MS) { return; }
    s_largo = 1U;
    mem_graba(s_mem_bk, (uint8_t)s_pressed);
    {
        int8_t h = s_pressed;

        mem_rellena();
        s_cfg.pressed = h;              /* still under the finger */
        ui_cfg_draw_one(&s_cfg, h);
    }
}

void menu_mem_init(void)
{
    uint32_t i;
    int      n = 0;

    for (i = 0U; i < (uint32_t)N_PASOS; i++) { s_pasos_hz[i] = (uint32_t)paso_tabla[i].hz; }
    banco_init();
    banco_pasos_pon(s_pasos_hz, (uint8_t)N_PASOS);
    (void)banco_carga(s_mem_csv, (uint32_t)sizeof s_mem_csv);
    for (i = 0U; i < (uint32_t)BANCO_N; i++) { n += (int)banco_usadas((uint8_t)i); }
    console_printf("Memories  : %d in use, MEM.CSV on %s\n", n, memfram_donde_txt());
    /* read again with the screen up (the disk back from the PC, step 67):
     * its cells are the old table's */
    if (s_open == MENU_MEM) { mem_rellena(); ui_cfg_draw(&s_cfg); }
}

/* ------------------------------------------------------------------ */
/* THE FREQUENCY KEYPAD                                                */
/* ------------------------------------------------------------------ */

/*
 * Upstream's ui_kbd.c, opened by a tap on the frequency in the header.
 * What a key DOES is upstream's too, from its main.c, and kept as it is
 * there for the reason upstream gives: the entry functions carry their
 * odd cases already solved - a comma with nothing after it yet, Borrar
 * back past the comma, nine digits times a million done in 64 bits.
 *
 *   menu_freq_keypad_digit/point/del/clr/accept_callback  -> kbd_*()
 *   kbd_lectura_freq()                                    -> kbd_lectura()
 *   k_kbd_freq_rot[], k_kbd_freq_tipo[], k_kbd_digito[]   -> the same
 *   kbd_apply(), kbd_touch()                              -> kbd_apply(),
 *                                         menu_touch_down()/menu_touch_up()
 *
 * The digits are typed, never pre-filled with the dial: "typing a fresh
 * number is the point" (upstream). Out of the dial's range clamps to its
 * edge, as upstream's does to its own (radio_dial_go()). The big knob
 * does nothing here, as upstream's does nothing (its comment, 23/09/2026:
 * a knob that fell through repainted the radio over invisible keys).
 * Upstream's clock keypad is the same module, and since step 56 it is
 * wired too: a tap on the clock opens it (menu_hora_open(), below).
 */
static void suelta_hora(void);   /* below, with menu_close() */

#define FE_MAX_DIGITS  9U       /* upstream's FREQ_ENTRY_MAX_DIGITS */
#define FE_NO_POINT    0xFFU    /* upstream's FREQ_ENTRY_NO_POINT */

static ui_kbd_state_t s_kbd;
static uint32_t       s_fe_value;
static uint8_t        s_fe_digits;
static uint8_t        s_fe_point = FE_NO_POINT;  /* digits before the comma */
static char           s_kbd_lectura[16];

static const texto_t k_kbd_rot[UIK_KEYS] = {        /* upstream's k_kbd_freq_rot[] */
    T("1","1"), T("2","2"), T("3","3"), T("Borrar","Delete"),
    T("4","4"), T("5","5"), T("6","6"), T("Vaciar","Clear"),
    T("7","7"), T("8","8"), T("9","9"), T("Volver","Back"),
    T(",",","), T("0","0"), T("kHz","kHz"), T("MHz","MHz"),
};
static const uint8_t k_kbd_tipo[UIK_KEYS] = {
    UIK_DIGITO, UIK_DIGITO, UIK_DIGITO, UIK_BORRA,
    UIK_DIGITO, UIK_DIGITO, UIK_DIGITO, UIK_BORRA,
    UIK_DIGITO, UIK_DIGITO, UIK_DIGITO, UIK_VUELVE,
    UIK_DIGITO, UIK_DIGITO, UIK_ACEPTA, UIK_ACEPTA,
};
static const uint8_t k_kbd_digito[UIK_KEYS] = {
    1U, 2U, 3U, 0xFFU,
    4U, 5U, 6U, 0xFFU,
    7U, 8U, 9U, 0xFFU,
    0xFFU, 0U, 0xFFU, 0xFFU,
};

/* The digits as typed, leading zeros and all, the comma where it went. */
static void kbd_lectura(void)
{
    char     tmp[FE_MAX_DIGITS + 1U];
    uint32_t v = s_fe_value;
    uint8_t  n = s_fe_digits, i = n, k = 0U, j;

    s_kbd.lectura = s_kbd_lectura;
    if (n == 0U && s_fe_point == FE_NO_POINT) {
        s_kbd_lectura[0] = '\0';
        return;
    }
    tmp[n] = '\0';
    while (i > 0U) { tmp[--i] = (char)('0' + (v % 10U)); v /= 10U; }
    for (j = 0U; j < n; j++) {
        if (s_fe_point != FE_NO_POINT && j == s_fe_point) { s_kbd_lectura[k++] = ','; }
        s_kbd_lectura[k++] = tmp[j];
    }
    /* A comma with no digits after it yet is shown, or the tap looks lost. */
    if (s_fe_point != FE_NO_POINT && s_fe_point >= n) { s_kbd_lectura[k++] = ','; }
    s_kbd_lectura[k] = '\0';
}

static void kbd_lectura_draw(void)
{
    kbd_lectura();
    ui_kbd_draw_lectura(&s_kbd);
}

static void kbd_digit(uint8_t d)
{
    if (s_fe_digits >= FE_MAX_DIGITS) { return; }
    s_fe_value = s_fe_value * 10U + d;
    s_fe_digits++;
    kbd_lectura_draw();
}

static void kbd_point(void)
{
    if (s_fe_point != FE_NO_POINT) { return; }      /* one per entry */
    s_fe_point = s_fe_digits;
    kbd_lectura_draw();
}

static void kbd_del(void)
{
    if (s_fe_digits > 0U) {
        s_fe_value /= 10U;
        s_fe_digits--;
        /* Back past the comma, or onto it: the comma goes too. */
        if (s_fe_point != FE_NO_POINT && s_fe_point > s_fe_digits) {
            s_fe_point = FE_NO_POINT;
        }
        kbd_lectura_draw();
    } else if (s_fe_point != FE_NO_POINT) {
        s_fe_point = FE_NO_POINT;                    /* a lone comma */
        kbd_lectura_draw();
    }
}

static void kbd_clr(void)
{
    s_fe_value  = 0U;
    s_fe_digits = 0U;
    s_fe_point  = FE_NO_POINT;
    kbd_lectura_draw();
}

/* kHz or MHz. Nothing typed is nothing done: no retune to the bottom of
 * the dial from an empty entry. The multiply and the divide are in 64
 * bits, so nine digits times a million cannot overflow on the way. */
static void kbd_accept(uint32_t mult)
{
    uint64_t hz;
    uint32_t got;

    if (s_fe_digits == 0U && s_fe_point == FE_NO_POINT) { return; }
    hz = (uint64_t)s_fe_value * mult;
    if (s_fe_point != FE_NO_POINT) {
        uint8_t i;

        for (i = s_fe_point; i < s_fe_digits; i++) { hz /= 10U; }
    }
    if (hz > 0xFFFFFFFFULL) { hz = 0xFFFFFFFFULL; }

    got = radio_dial_go((uint32_t)hz);
    if (got == 0U) {
        console_printf("  teclado: %s -> el sintetizador no fue a %u Hz\n",
                       s_kbd_lectura, (uint32_t)hz);
    } else {
        console_printf("  teclado: %s %s -> %u Hz%s\n", s_kbd_lectura,
                       mult == 1000U ? "kHz" : "MHz", got,
                       (uint64_t)got != hz ? " (el borde del dial)" : "");
    }
    menu_close();
}

/*
 * THE CLOCK'S KEYPAD - step 56, upstream's (KBD_HORA in its main.c): the
 * same grid, four digits HHMM shown each in its own place with dashes for
 * the ones not typed (upstream's kbd_lectura_hora(): "0","4","2" must not
 * read as 00:42), and two keys to apply, because they say two different
 * things (upstream's note on k_kbd_hora_rot[]):
 *   "Set the clock"   WHAT time it is; nothing about the second;
 *   "On the minute"   WHEN: the tap is the minute's edge, hh:mm:00 now.
 * Both put hh:mm:00 in the RTC at the tap, as upstream's rtc_pon_hora()
 * does; the second one also says the second is good, and from then the
 * keypad's unit slot shows it ticking (upstream's kbd_segundero_hora()),
 * ":--" until then. The date is not the keypad's: it stays what the RTC
 * holds, as upstream's. Only four digits apply, and an impossible time
 * (25:70) is refused by rtc_hw_set() - said on the console here.
 *
 * AND THE DATE - step 63, this port's own, asked by the owner (upstream
 * has no date keypad: its date comes from a radio clock or RDS CT, and
 * this radio's went with the battery). The key upstream leaves empty,
 * bottom left, is "Date": the same keypad then takes DDMMYY, shown
 * DD.MM.YY, the radio's own date in the hint line, and "Set the date"
 * writes it through rtc_hw_pon_fecha() - the time of day kept to the
 * 1/256 s, so a clock set On the minute stays so. The key reads "Time"
 * there and goes back; On the minute has nothing to say about a date
 * and is blank.
 */
#define HE_MAX_DIGITS  4U       /* upstream's TIME_ENTRY_MAX_DIGITS */
#define FE_DIGITS      6U       /* DDMMYY */

static uint8_t  s_kbd_hora;     /* the keypad open is the clock's */
static uint8_t  s_kbd_fecha;    /* ... and on its date */
static uint32_t s_he_value;
static uint8_t  s_he_digits;
static char     s_kbd_seg[4];
static char     s_kbd_pista[48];

static const texto_t k_kbd_hora_rot[UIK_KEYS] = {   /* upstream's */
    T("1","1"), T("2","2"), T("3","3"), T("Borrar","Delete"),
    T("4","4"), T("5","5"), T("6","6"), T("Vaciar","Clear"),
    T("7","7"), T("8","8"), T("9","9"), T("Volver","Back"),
    T("Fecha","Date"), T("0","0"), T("Poner en hora","Set the clock"), T("En punto","On the minute"),
};
static const uint8_t k_kbd_hora_tipo[UIK_KEYS] = {
    UIK_DIGITO, UIK_DIGITO, UIK_DIGITO, UIK_BORRA,
    UIK_DIGITO, UIK_DIGITO, UIK_DIGITO, UIK_BORRA,
    UIK_DIGITO, UIK_DIGITO, UIK_DIGITO, UIK_VUELVE,
    UIK_BORRA,  UIK_DIGITO, UIK_ACEPTA, UIK_ACEPTA,
};
/* The date's: the same grid, key 12 back to the time, 15 blank. */
static const texto_t k_kbd_fecha_rot[UIK_KEYS] = {
    T("1","1"), T("2","2"), T("3","3"), T("Borrar","Delete"),
    T("4","4"), T("5","5"), T("6","6"), T("Vaciar","Clear"),
    T("7","7"), T("8","8"), T("9","9"), T("Volver","Back"),
    T("Hora","Time"), T("0","0"), T("Poner fecha","Set the date"), T(0,0),
};
static const uint8_t k_kbd_fecha_tipo[UIK_KEYS] = {
    UIK_DIGITO, UIK_DIGITO, UIK_DIGITO, UIK_BORRA,
    UIK_DIGITO, UIK_DIGITO, UIK_DIGITO, UIK_BORRA,
    UIK_DIGITO, UIK_DIGITO, UIK_DIGITO, UIK_VUELVE,
    UIK_BORRA,  UIK_DIGITO, UIK_ACEPTA, UIK_NADA,
};

/* DD.MM.YY from the digits typed, dashes for the rest - the time's rule:
 * "2","6" must not read as a whole date. */
static void fecha_lectura(void)
{
    uint8_t i;

    s_kbd.lectura = s_kbd_lectura;
    if (s_he_digits == 0U) {
        s_kbd_lectura[0] = '\0';
    } else {
        uint32_t div = 1U;

        for (i = 1U; i < s_he_digits; i++) { div *= 10U; }
        for (i = 0U; i < FE_DIGITS; i++) {
            uint8_t slot = (uint8_t)(i + i / 2U);          /* 2 and 5 are '.' */

            if (i < s_he_digits) {
                s_kbd_lectura[slot] = (char)('0' + (char)((s_he_value / div) % 10U));
                div /= 10U;
            } else {
                s_kbd_lectura[slot] = '-';
            }
        }
        s_kbd_lectura[2] = '.';
        s_kbd_lectura[5] = '.';
        s_kbd_lectura[8] = '\0';
    }
    s_kbd.unidad = 0;
}

static void hora_lectura(void)
{
    static const uint16_t k_pot10[HE_MAX_DIGITS] = { 1U, 10U, 100U, 1000U };
    uint8_t i;

    if (s_kbd_fecha) { fecha_lectura(); return; }
    s_kbd.lectura = s_kbd_lectura;
    if (s_he_digits == 0U) {
        s_kbd_lectura[0] = '\0';
    } else {
        for (i = 0U; i < HE_MAX_DIGITS; i++) {
            uint8_t slot = (i < 2U) ? i : (uint8_t)(i + 1U);    /* 2 is ':' */

            if (i < s_he_digits) {
                uint16_t div = k_pot10[s_he_digits - 1U - i];

                s_kbd_lectura[slot] = (char)('0' + (char)((s_he_value / div) % 10U));
            } else {
                s_kbd_lectura[slot] = '-';
            }
        }
        s_kbd_lectura[2] = ':';
        s_kbd_lectura[5] = '\0';
    }
    s_kbd_seg[0] = ':';
    if (!hora_anclada() || rtc_hw_lxtal_failed()) {
        s_kbd_seg[1] = '-'; s_kbd_seg[2] = '-';
    } else {
        rtc_hw_datetime_t dt;

        rtc_hw_get(&dt);
        s_kbd_seg[1] = (char)('0' + (char)(dt.second / 10U));
        s_kbd_seg[2] = (char)('0' + (char)(dt.second % 10U));
    }
    s_kbd_seg[3] = '\0';
    s_kbd.unidad = s_kbd_seg;
}

static void hora_acepta(uint8_t en_punto)
{
    rtc_hw_datetime_t dt;
    uint8_t hh, mm;
    uint32_t seq;

    if (s_he_digits != HE_MAX_DIGITS) { return; }       /* upstream's rule */
    hh = (uint8_t)(s_he_value / 100U);
    mm = (uint8_t)(s_he_value % 100U);
    if (rtc_hw_lxtal_failed()) {
        console_printf("  reloj: %02u:%02u no se pone - el cristal de 32.768 Hz no va\n",
                       (uint32_t)hh, (uint32_t)mm);
        menu_close();
        return;
    }
    rtc_hw_get(&dt);
    dt.hour = hh; dt.minute = mm; dt.second = 0U;
    seq = rtc_hw_get_set_seq();
    /* On the minute is an edge a person timed - within ~0.3 s (0.18
     * measured over SWD, 24/11/2026): good enough to teach the crystal
     * over a day (src/rtc_hw.c). Set the clock says nothing of the second. */
    if (en_punto) { rtc_hw_pon_anclado(&dt, 0U, 300U); }
    else          { rtc_hw_set(&dt); }
    if (rtc_hw_get_set_seq() == seq) {
        console_printf("  reloj: %02u:%02u no existe - no se pone\n", (uint32_t)hh, (uint32_t)mm);
        return;                                         /* stays open to retype */
    }
    hora_anclada_pon(en_punto);
    console_printf("  reloj: puesto a %02u:%02u:00%s\n", (uint32_t)hh, (uint32_t)mm,
                   en_punto ? ", en punto (el segundo vale)" : "");
    radio_reloj_repinta();
    menu_close();
}

/* The keypad on the time (0) or the date (1): titles, hint, keys, and
 * what was typed for the other forgotten. */
static void hora_modo(uint8_t fecha)
{
    uint8_t i;

    s_kbd_fecha = fecha;
    s_he_value  = 0U;
    s_he_digits = 0U;
    if (fecha) {
        rtc_hw_datetime_t dt;
        const char *a = tr("DDMMAA. Ahora: ", "DDMMYY. Now: ");
        uint8_t n = 0U;

        rtc_hw_get(&dt);
        while (a[n] != '\0' && n < (uint8_t)(sizeof s_kbd_pista - 12U)) {
            s_kbd_pista[n] = a[n]; n++;
        }
        s_kbd_pista[n++] = (char)('0' + dt.day / 10U);
        s_kbd_pista[n++] = (char)('0' + dt.day % 10U);
        s_kbd_pista[n++] = '.';
        s_kbd_pista[n++] = (char)('0' + dt.month / 10U);
        s_kbd_pista[n++] = (char)('0' + dt.month % 10U);
        s_kbd_pista[n++] = '.';
        s_kbd_pista[n++] = (char)('0' + (dt.year % 100U) / 10U);
        s_kbd_pista[n++] = (char)('0' + dt.year % 10U);
        s_kbd_pista[n]   = '\0';
        s_kbd.titulo = tr("Fecha", "Date");
        s_kbd.pista  = s_kbd_pista;
    } else {
        s_kbd.titulo = tr("Hora", "Time");
        s_kbd.pista  = tr("HHMM. En punto: el toque es el cambio de minuto",
                          "HHMM. On the minute: the tap is the minute change");
    }
    for (i = 0U; i < UIK_KEYS; i++) {
        const texto_t *t = fecha ? &k_kbd_fecha_rot[i] : &k_kbd_hora_rot[i];

        s_kbd.tecla[i] = (*t)[idioma()];
        s_kbd.tipo[i]  = fecha ? k_kbd_fecha_tipo[i] : k_kbd_hora_tipo[i];
    }
    s_kbd.pressed = -1;
    hora_lectura();
    if (s_open == MENU_TECLADO) {
        ui_kbd_draw(&s_kbd);
        console_printf("  menu -> Teclado de la %s\n", fecha ? "fecha" : "hora");
    }
}

/* "Set the date": six digits, DDMMYY, 20YY. An impossible date (31.02)
 * is refused by rtc_hw_pon_fecha() and the keypad stays open to retype. */
static void fecha_acepta(void)
{
    uint8_t dd, mm, aa;

    if (s_he_digits != FE_DIGITS) { return; }
    dd = (uint8_t)(s_he_value / 10000U);
    mm = (uint8_t)((s_he_value / 100U) % 100U);
    aa = (uint8_t)(s_he_value % 100U);
    if (rtc_hw_lxtal_failed()) {
        console_printf("  reloj: la fecha no se pone - el cristal de 32.768 Hz no va\n");
        menu_close();
        return;
    }
    if (!rtc_hw_pon_fecha((uint16_t)(2000U + aa), mm, dd)) {
        console_printf("  reloj: %02u.%02u.%02u no existe - no se pone\n",
                       (uint32_t)dd, (uint32_t)mm, (uint32_t)aa);
        return;
    }
    {
        rtc_hw_datetime_t dt;

        rtc_hw_get(&dt);
        console_printf("  reloj: fecha puesta, %04u-%02u-%02u %02u:%02u:%02u\n",
                       (uint32_t)dt.year, (uint32_t)dt.month, (uint32_t)dt.day,
                       (uint32_t)dt.hour, (uint32_t)dt.minute, (uint32_t)dt.second);
    }
    radio_reloj_repinta();
    menu_close();
}

static void hora_apply(uint8_t i)
{
    uint8_t d = k_kbd_digito[i];

    if (d != 0xFFU) {
        if (s_he_digits < (s_kbd_fecha ? FE_DIGITS : HE_MAX_DIGITS)) {
            s_he_value = s_he_value * 10U + d;
            s_he_digits++;
            hora_lectura();
            ui_kbd_draw_lectura(&s_kbd);
        }
        return;
    }
    switch (i) {
    case 3U:
        if (s_he_digits > 0U) { s_he_value /= 10U; s_he_digits--; }
        hora_lectura(); ui_kbd_draw_lectura(&s_kbd);
        break;
    case 7U:
        s_he_value = 0U; s_he_digits = 0U;
        hora_lectura(); ui_kbd_draw_lectura(&s_kbd);
        break;
    case 11U: menu_close();      break;
    case 12U: hora_modo((uint8_t)!s_kbd_fecha); break;
    case 14U:
        if (s_kbd_fecha) { fecha_acepta(); } else { hora_acepta(0U); }
        break;
    case 15U:
        if (!s_kbd_fecha) { hora_acepta(1U); }
        break;
    default:                     break;
    }
}

void menu_hora_open(void)
{
    suelta_hora();
    s_det       = DET_NINGUNO;
    s_pressed   = -1;
    s_he_value  = 0U;
    s_he_digits = 0U;
    s_kbd_hora  = 1U;
    memset(&s_kbd, 0, sizeof s_kbd);
    s_kbd.cursor  = -1;
    hora_modo(0U);                      /* titles, hint, keys: the time's */
    s_open = MENU_TECLADO;
    ui_kbd_draw(&s_kbd);
    radio_act_refresh();
    console_printf("  menu -> Teclado de la hora\n");
}

/* Once a second from the main loop: the keypad's ticking second. */
void menu_hora_tic(void)
{
    if (s_open != MENU_TECLADO || !s_kbd_hora || s_kbd_fecha || !hora_anclada()) { return; }
    hora_lectura();
    ui_kbd_draw_lectura(&s_kbd);
}

static void kbd_apply(uint8_t i)
{
    uint8_t d = k_kbd_digito[i];

    if (s_kbd_hora) { hora_apply(i); return; }
    if (d != 0xFFU) { kbd_digit(d); return; }
    switch (i) {
    case 3U:  kbd_del();            break;
    case 7U:  kbd_clr();            break;
    case 11U: menu_close();         break;
    case 12U: kbd_point();          break;
    case 14U: kbd_accept(1000U);    break;
    case 15U: kbd_accept(1000000U); break;
    default:                        break;
    }
}

/* ------------------------------------------------------------------ */

menu_t menu_open_id(void) { return s_open; }

static void dibuja(void)
{
    if (s_open == MENU_HORA)         { hora_dibuja(); return; }
    if (s_open == MENU_QTH)          { qth_dibuja(); return; }
    if (s_open == MENU_PASO || s_open == MENU_INFO) { ui_grid_draw(&s_grid); }
    else if (s_open == MENU_TECLADO) { ui_kbd_draw(&s_kbd); }
    else                             { ui_cfg_draw(&s_cfg); }
}

static void menu_dibuja(void) { dibuja(); }

/* Leaving the radio clock gives the radio back as it was: mode, filter,
 * dial (upstream's hora_suelta()) - whichever way it is left. */
static void suelta_hora(void)
{
    if (s_open == MENU_HORA) { hora_suelta(); }
}

void menu_close(void)
{
    s_upd_arma = 0U;
    if (s_open == MENU_NONE) { return; }
    suelta_hora();
    s_open    = MENU_NONE;
    s_pressed = -1;
    radio_screen_restore();
    radio_act_refresh();
}

void menu_toggle(menu_t m)
{
    /* From a detail page, its own button goes back to the grid - the ATT
     * chip's page too: the button asks for the settings. */
    if (s_open == MENU_AJUSTES && m == MENU_AJUSTES && s_det != DET_NINGUNO) {
        s_det_chip = 0U;
        det_close();
        return;
    }
    s_det = DET_NINGUNO;
    if (s_open == m) { menu_close(); return; }
    suelta_hora();

    s_pressed = -1;
    switch (m) {
    case MENU_TECLADO: menu_teclado_open(); return;
    case MENU_MODO:   s_modo_fam = modo_fam_actual(); modos_rellena(); break;
    case MENU_BANDAS: bandas_familia_inicial(); bandas_rellena(); break;
    case MENU_PASO:   pasos_rellena(); break;
    case MENU_AJUSTES: ajustes_rellena(); break;
    case MENU_MEM:    mem_rellena(); break;
    default:          menu_close(); return;
    }
    s_open = m;
    dibuja();
    radio_act_refresh();
    console_printf("  menu -> %s\n", m == MENU_MODO ? "Modo"
                                   : m == MENU_BANDAS ? "Bandas"
                                   : m == MENU_PASO ? "Paso"
                                   : m == MENU_MEM ? "MEM" : "Ajustes");
}

/*
 * THE ATT CHIP'S TAP - step 82. Upstream's chips do exactly what the
 * settings cell of the same name does (its main.c, UI_TOP_HIT_ATT: "un
 * toque en un chip hace EXACTAMENTE lo mismo que la celda del menu"); the
 * ATT cell here is a detail page - the tuner's 0..59 dB are not upstream's
 * three positions - so the chip opens that page, on the Radio grid
 * underneath. Its Back (and the knob's press) go back to where the tap
 * came from, the main screen; the Ajustes button to the grid. A second tap
 * on the chip closes it.
 */
void menu_att_abre(void)
{
    if (s_open == MENU_AJUSTES && s_det == DET_ATT) { menu_close(); return; }
    suelta_hora();
    s_pressed = -1;
    s_aj_pag  = AJ_PAG_RADIO;
    ajustes_rellena();
    s_open = MENU_AJUSTES;
    radio_act_refresh();                /* the Ajustes button lit, as from a cell */
    det_open(DET_ATT);
    s_det_chip = 1U;
    console_printf("  menu -> Atenuador (chip)\n");
}

/*
 * A tap on the frequency. Opening it again over itself starts the entry
 * afresh, as upstream's kbd_show() does; over any other screen it takes
 * that screen's place, as upstream allows on purpose.
 */
void menu_teclado_open(void)
{
    uint8_t i;

    suelta_hora();
    s_det       = DET_NINGUNO;
    s_pressed   = -1;
    s_fe_value  = 0U;
    s_fe_digits = 0U;
    s_fe_point  = FE_NO_POINT;
    s_kbd_hora  = 0U;
    s_kbd_fecha = 0U;
    memset(&s_kbd, 0, sizeof s_kbd);
    s_kbd.titulo  = tr("Frecuencia", "Frequency");
    s_kbd.pista   = tr("teclea y elige la unidad", "type it and pick the unit");
    s_kbd.pressed = -1;
    s_kbd.cursor  = -1;
    for (i = 0U; i < UIK_KEYS; i++) {
        s_kbd.tecla[i] = k_kbd_rot[i][idioma()];
        s_kbd.tipo[i]  = k_kbd_tipo[i];
    }
    kbd_lectura();
    s_open = MENU_TECLADO;
    ui_kbd_draw(&s_kbd);
    radio_act_refresh();        /* no button of the bar is this screen's */
    console_printf("  menu -> Teclado\n");
}

int menu_touch_down(uint16_t x, uint16_t y, int nuevo)
{
    int8_t h;

    if (s_open == MENU_NONE) { return 0; }
    if (y < UIG_Y || y >= UIG_Y + UIG_H) { return 0; }
    if (s_open == MENU_HORA) {
        if (nuevo) { s_pressed = 0; hora_toque(x, y, 1U); }
        return 1;
    }
    if (s_open == MENU_QTH) {
        if (nuevo) { s_pressed = 0; qth_toque(x, y, 1U); }
        return 1;
    }
    if (!nuevo) { mem_largo_poll(); return 1; }

    /* Decided on the press and kept to the lift, as upstream's
     * kbd_touch(): the lift's coordinates are not to be trusted. */
    if (s_open == MENU_TECLADO) {
        h = ui_kbd_hit(x, y);
        if (h < 0 || s_kbd.tipo[h] == (uint8_t)UIK_NADA) { return 1; }
        s_kbd.pressed = h;
        ui_kbd_draw_one(&s_kbd, h);
        s_pressed = h;
        return 1;
    }

    if (s_open == MENU_AJUSTES && s_det != DET_NINGUNO) {
        h = ui_det_hit(x, y);
        /* Only what is drawn: no presets, and LO/HI on Escala's page only;
         * ui_det_hit() maps coordinates, not buttons (its comment) - so on
         * the others the footer's left half is VOLVER, as upstream
         * normalises it (det_touch(), 30/09/2026). */
        if (h == UID_HIT_ALT && !s_dst.alt) { h = UID_HIT_VOLVER; }
        if (h != UID_HIT_MENOS && h != UID_HIT_MAS && h != UID_HIT_VOLVER
            && h != UID_HIT_ALT) { return 1; }
        s_dst.pressed = h;
        ui_det_draw_one(&s_dst, h);
        s_pressed = h;
        return 1;
    }

    h = (s_open == MENU_PASO || s_open == MENU_INFO) ? ui_grid_hit(x, y) : ui_cfg_hit(x, y);
    if (h < 0) { return 1; }

    /* A cell beyond the ones in use is background, not a target. */
    if (s_open == MENU_INFO) {
        if (h < UIG_CELLS && h >= (int8_t)s_grid.n) { return 1; }
        if (h == UIG_HIT_PREV && !s_grid.nav_on[0]) { return 1; }
        if (h == UIG_HIT_NEXT && !s_grid.nav_on[1]) { return 1; }
        if (h > UIG_HIT_NEXT) { return 1; }
        s_grid.pressed = h;
        ui_grid_draw_one(&s_grid, h);
    } else if (s_open == MENU_PASO) {
        if (h < UIG_CELLS && h >= (int8_t)s_grid.n) { return 1; }
        if (h >= UIG_CELLS) { return 1; }        /* one page: nav is off */
        s_grid.pressed = h;
        ui_grid_draw_one(&s_grid, h);
    } else {
        if (h < UIC_HIT_CAT0 && h >= (int8_t)s_cfg.n) { return 1; }
        if (h >= UIC_HIT_CAT0 && h - UIC_HIT_CAT0 >= (int8_t)s_cfg.cats) { return 1; }
        s_cfg.pressed = h;
        ui_cfg_draw_one(&s_cfg, h);
    }
    s_pressed  = h;
    s_press_ms = board_millis();
    s_largo    = 0U;
    return 1;
}

static void elige(int8_t h);

void menu_touch_up(void)
{
    int8_t h = s_pressed;

    if (h < 0 || s_open == MENU_NONE) { return; }
    s_pressed = -1;

    if (s_open == MENU_HORA) { hora_toque(0U, 0U, 0U); return; }
    if (s_open == MENU_QTH)  { qth_toque(0U, 0U, 0U); return; }

    if (s_open == MENU_TECLADO) {
        s_kbd.pressed = -1;
        ui_kbd_draw_one(&s_kbd, h);
        kbd_apply((uint8_t)h);
        return;
    }

    /* A press that saved is done: the lift must not recall as well. */
    if (s_open == MENU_MEM && s_largo) {
        s_largo = 0U;
        s_cfg.pressed = -1;
        ui_cfg_draw_one(&s_cfg, h);
        return;
    }

    if (s_open == MENU_AJUSTES && s_det != DET_NINGUNO) {
        s_dst.pressed = -1;
        if (h == UID_HIT_ALT && !s_dst.alt) { h = UID_HIT_VOLVER; }
        if (h == UID_HIT_VOLVER) { det_close(); return; }
        if (h == UID_HIT_ALT) {
            s_esc_alto = (uint8_t)!s_esc_alto;
            det_fmt();
            ui_det_draw(&s_dst);        /* the title changes too */
            return;
        }
        ui_det_draw_one(&s_dst, h);
        det_add((h == UID_HIT_MAS) ? 1 : -1);
        return;
    }
    elige(h);
}

/*
 * What a cell, or a category, does - from a finger or from the knob.
 */
static void elige(int8_t h)
{
    if (s_open == MENU_INFO) {
        uint8_t pag = s_grid.pagina;
        int8_t  cur = s_grid.cursor;

        info_toca(h);
        if (s_open != MENU_INFO) { return; }        /* DFU does not come back anyway */
        info_rellena(&s_grid);
        if (s_grid.pagina == pag) { s_grid.cursor = cur; }
        ui_grid_draw(&s_grid);
        return;
    }
    if (s_open == MENU_PASO) {
        s_grid.pressed = -1;
        radio_step_set((uint32_t)h);
        console_printf("  menu: paso %s\n", paso_tabla[h].rotulo);
        menu_close();
        return;
    }

    s_cfg.pressed = -1;

    if (h >= UIC_HIT_CAT0) {
        /* Another family / page: the same screen with other cells. */
        if (s_open == MENU_BANDAS) {
            s_fam_sel = s_fam_of_cat[h - UIC_HIT_CAT0];
            bandas_rellena();
        } else if (s_open == MENU_AJUSTES) {
            s_aj_pag = (uint8_t)(h - UIC_HIT_CAT0);
            ajustes_rellena();
        } else if (s_open == MENU_MEM) {
            s_mem_bk = (uint8_t)(h - UIC_HIT_CAT0);
            mem_rellena();
        } else if (s_open == MENU_MODO) {
            s_modo_fam = (uint8_t)(h - UIC_HIT_CAT0);
            modos_rellena();
        }
        ui_cfg_draw(&s_cfg);
        return;
    }
    if (h >= (int8_t)s_cfg.n) { return; }

    if (s_open == MENU_MEM) {
        /* The last cell starts and stops the scan (step 69). */
        if (h == (int8_t)BANCO_MEM_N) { mem_scan_conmuta(s_mem_bk); return; }
        /* A memory closes the screen, as a band or a mode does; an empty
         * one says no and stays, for the finger to come back and save. */
        if (mem_recupera(s_mem_bk, (uint8_t)h, 1U)) { menu_close(); }
        else { bip_error(); ui_cfg_draw_one(&s_cfg, h); }
        return;
    }

    if (s_open == MENU_AJUSTES) {
        /* A setting stays open after a change, as upstream's does: the
         * value just changed is the thing to look at. */
        uint8_t id = k_aj[s_aj_of_cel[h]].id;
        int8_t  cur = s_cfg.cursor;

        aj_toca(id);
        if (id == AJ_TEMA || id == AJ_IDIOMA || id == AJ_HORA || id == AJ_QTH || id == AJ_REPOSO
            || id == AJ_INFO || id == AJ_MALAHIT || id == AJ_VOLVER   /* another page (85) */
            || s_det != DET_NINGUNO) { return; }  /* drawn already */
        s_cfg.cel[h].valor = aj_valor(id);
        s_cfg.cursor = cur;
        ui_cfg_draw_one(&s_cfg, h);
        console_printf("  ajuste: %s -> %s\n", k_aj[s_aj_of_cel[h]].nombre[IDIOMA_ES],
                       s_cfg.cel[h].valor);
        return;
    }

    if (s_open == MENU_MODO) {
        radio_mode_set(k_modos[s_modo_of_cel[h]].mode);
        console_printf("  menu: modo %s\n", k_modos[s_modo_of_cel[h]].n);
        menu_close();
        return;
    }

    if (s_open == MENU_BANDAS) {
        int k = s_band_of_cel[h];
        int m = modo_de(banda[k].modo);

        s_band_last = k;
        /* The band's own step too, as upstream's band button does. */
        if (banda[k].paso >= 0 && banda[k].paso < N_PASOS) {
            radio_step_set((uint32_t)banda[k].paso);
        }
        if (!radio_band_go((uint32_t)banda[k].hz, m, banda[k].nombre)) {
            console_printf("  menu: banda %s - el dial no llega a %u Hz\n",
                           banda[k].nombre, (uint32_t)banda[k].hz);
        } else {
            console_printf("  menu: banda %s, %u Hz, %s%s\n", banda[k].nombre,
                           (uint32_t)banda[k].hz, banda[k].modo,
                           m < 0 ? " (no disponible: el modo no cambia)" : "");
        }
        menu_close();
    }
}

/*
 * THE KNOB IN A MENU - upstream's cursor: the thick outline both engines
 * already draw for `cursor`, distinct from the tinted "this is the one in
 * force" cell. Turning moves it; on the band screen it runs on into the
 * next family and back, so every band is reachable without a finger.
 * Pressing the knob chooses what it points at.
 */
static int8_t cursor_ini(void)
{
    if (s_open == MENU_PASO || s_open == MENU_INFO) {
        return (s_grid.marcada != 0xFFU) ? (int8_t)s_grid.marcada : 0;
    }
    return (s_cfg.marcada != 0xFFU) ? (int8_t)s_cfg.marcada : 0;
}

void menu_knob(int32_t d)
{
    int8_t was, now;

    if (s_open == MENU_NONE || d == 0) { return; }
    if (s_open == MENU_TECLADO) { return; }         /* upstream's: no knob */
    if (s_open == MENU_HORA) { hora_knob(d); return; }
    if (s_open == MENU_QTH)  { qth_knob(d); return; }
    if (s_open == MENU_AJUSTES && s_det != DET_NINGUNO) { det_add(d); return; }

    if (s_open == MENU_PASO || s_open == MENU_INFO) {
        was = s_grid.cursor;
        now = (int8_t)((was < 0 ? cursor_ini() : was + d));
        if (now < 0) { now = 0; }
        if (now >= (int8_t)s_grid.n) { now = (int8_t)(s_grid.n - 1U); }
        s_grid.cursor = now;
        if (was >= 0 && was != now) { ui_grid_draw_one(&s_grid, was); }
        ui_grid_draw_one(&s_grid, now);
        return;
    }

    was = s_cfg.cursor;
    {
        int32_t t = (was < 0) ? cursor_ini() : (int32_t)was + d;

        if ((s_open == MENU_BANDAS || s_open == MENU_MEM || s_open == MENU_MODO)
            && (t >= (int32_t)s_cfg.n || t < 0)
            && s_cfg.cats > 1U) {
            uint8_t c = s_cfg.cat_sel;

            if (t >= (int32_t)s_cfg.n && c + 1U < s_cfg.cats)   { c++; t = 0; }
            else if (t < 0 && c > 0U)                          { c--; t = 999; }
            if (c != s_cfg.cat_sel) {
                if (s_open == MENU_MEM) { s_mem_bk = c; mem_rellena(); }
                else if (s_open == MENU_MODO) { s_modo_fam = c; modos_rellena(); }
                else { s_fam_sel = s_fam_of_cat[c]; bandas_rellena(); }
                if (t > (int32_t)s_cfg.n - 1) { t = (int32_t)s_cfg.n - 1; }
                s_cfg.cursor = (int8_t)t;
                ui_cfg_draw(&s_cfg);
                return;
            }
        }
        if (t < 0) { t = 0; }
        if (t >= (int32_t)s_cfg.n) { t = (int32_t)s_cfg.n - 1; }
        now = (int8_t)t;
    }
    s_cfg.cursor = now;
    if (was >= 0 && was != now) { ui_cfg_draw_one(&s_cfg, was); }
    ui_cfg_draw_one(&s_cfg, now);
}

void menu_knob_press(void)
{
    int8_t c;

    if (s_open == MENU_NONE || s_open == MENU_TECLADO) { return; }
    if (s_open == MENU_HORA) { hora_knob_press(); return; }
    if (s_open == MENU_QTH)  { qth_knob_press(); return; }
    if (s_open == MENU_AJUSTES && s_det == DET_ESCALA) {
        /* upstream's: on Escala the knob's press is LO / HI */
        s_esc_alto = (uint8_t)!s_esc_alto;
        det_fmt();
        ui_det_draw(&s_dst);
        return;
    }
    if (s_open == MENU_AJUSTES && s_det != DET_NINGUNO) { det_close(); return; }
    c = (s_open == MENU_PASO || s_open == MENU_INFO) ? s_grid.cursor : s_cfg.cursor;
    if (c < 0) { c = cursor_ini(); }
    elige(c);
}
