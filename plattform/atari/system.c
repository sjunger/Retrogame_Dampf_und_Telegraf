#include "system.h"

#include <mint/osbind.h>

#include "eingaben.h"
#include "ton_st.h"

#define BYTE_REG(a) (*(volatile uint8_t *)(a))
#define WORT_REG(a) (*(volatile uint16_t *)(a))
#define LANG_REG(a) (*(volatile uint32_t *)(a))

#define VBL_ZAEHLER LANG_REG(0x466)
#define UHR_200HZ LANG_REG(0x4BA)
#define VEKTOR_ACIA LANG_REG(0x118)
#define BILD_HOCH BYTE_REG(0xFFFF8201UL)
#define BILD_MITTE BYTE_REG(0xFFFF8203UL)
#define BILD_FREQUENZ BYTE_REG(0xFFFF820AUL)
#define PALETTE ((volatile uint16_t *)0xFFFF8240UL)
#define MFP_FERTIG BYTE_REG(0xFFFFFA11UL)
#define TASTATUR_STATUS BYTE_REG(0xFFFFFC00UL)
#define TASTATUR_DATEN BYTE_REG(0xFFFFFC02UL)
#define MIDI_STATUS BYTE_REG(0xFFFFFC04UL)
#define MIDI_DATEN BYTE_REG(0xFFFFFC06UL)

/* Der Soundchip: Register wählen und lesen, Wert schreiben */
#define YM_WAHL BYTE_REG(0xFFFF8800UL)
#define YM_WERT BYTE_REG(0xFFFF8802UL)
/* Programme, die TOS bei jedem Bildanfang aufruft */
#define BILD_PLAETZE WORT_REG(0x454)
#define BILD_LISTE (*(volatile uint32_t *volatile *)0x456)

#define TASTE_HOCH 0x48
#define TASTE_LINKS 0x4B
#define TASTE_RECHTS 0x4D
#define TASTE_RUNTER 0x50

/* Tastencodes des Atari. Sie nennen den Platz auf der Tastatur, nicht das
   Zeichen: Wo sich deutsche und amerikanische Tastatur unterscheiden, gelten
   beide Plätze. */
static const uint8_t tastenplaetze[][2] = {
    {0x01, EB_TASTE_ABBRECHEN},
    {0x22, EB_TASTE_WERKZEUG + EB_WERKZEUG_GLEIS},
    {0x30, EB_TASTE_WERKZEUG + EB_WERKZEUG_BAHNHOF},
    {0x1E, EB_TASTE_WERKZEUG + EB_WERKZEUG_AUSWEICHE},
    {0x2D, EB_TASTE_WERKZEUG + EB_WERKZEUG_ABRISS},
    {0x20, EB_TASTE_WERKZEUG + EB_WERKZEUG_TELEGRAF},
    {0x1F, EB_TASTE_SPEICHERN}, {0x24, EB_TASTE_ZEITUNG},   {0x25, EB_TASTE_OVERLAY},
    {0x11, EB_TASTE_WARE},      {0x21, EB_TASTE_BANK},      {0x13, EB_TASTE_RANG},
    {0x12, EB_TASTE_AUFGABEN},  {0x32, EB_TASTE_TON},       {0x18, EB_TASTE_BOERSE},
    {0x14, EB_TASTE_ZUEGE},     {0x26, EB_TASTE_SPRACHE},   {0x39, EB_TASTE_PAUSE},
    {0x15, EB_TASTE_RUECKGAENGIG}, {0x2C, EB_TASTE_RUECKGAENGIG}, /* Z und Y */
    {0x61, EB_TASTE_RUECKGAENGIG},                                /* Undo */
    {0x02, EB_TASTE_TEMPO_1},     {0x6D, EB_TASTE_TEMPO_1},
    {0x03, EB_TASTE_TEMPO_1 + 1}, {0x6E, EB_TASTE_TEMPO_1 + 1},
    {0x1B, EB_TASTE_NAEHER}, {0x0D, EB_TASTE_NAEHER}, {0x4E, EB_TASTE_NAEHER},
    {0x35, EB_TASTE_WEITER}, {0x0C, EB_TASTE_WEITER}, {0x4A, EB_TASTE_WEITER}};

#define EINFARBIG 2 /* 640 x 400, kann nur der Schwarzweiß-Monitor */

static uint32_t alter_stapel;
static uint32_t alter_vektor;
static uint16_t alte_palette[16];
static uint8_t altes_bild_hoch, altes_bild_mitte, alte_frequenz;
static int16_t alte_aufloesung;

/* Vom Interrupt gefüllt */
static volatile uint8_t uhr_antwort;
static uint8_t paket;       /* Art des laufenden Pakets, 0 = keins */
static uint8_t paket_rest;  /* noch fehlende Bytes */

static uint16_t sperren(void)
{
    uint16_t sr;

    __asm__ volatile("move.w %%sr,%0\n\tori.w #0x0700,%%sr" : "=d"(sr) : : "cc", "memory");
    return sr;
}

static void entsperren(uint16_t sr)
{
    __asm__ volatile("move.w %0,%%sr" : : "d"(sr) : "cc", "memory");
}

void eb_system_tastaturbyte(uint8_t byte)
{
    /* Länge der Pakete 0xF6 bis 0xFF nach dem ersten Byte */
    static const uint8_t laengen[10] = {7, 5, 2, 2, 2, 2, 6, 2, 1, 1};
    static int8_t dx;
    const uint8_t gedrueckt = (uint8_t)((byte & 0x80) == 0);
    uint8_t pfeil = 0;
    uint8_t i;

    if (paket_rest > 0) {
        paket_rest--;
        if (paket >= 0xF8 && paket <= 0xFB) {
            if (paket_rest == 1) {
                dx = (int8_t)byte;
            } else if (dx != 0 || byte != 0) {
                eb_eingaben_maus(dx, (int8_t)byte);
            }
        } else if (paket == 0xFC && paket_rest == 0) {
            uhr_antwort = 1;
        }
        return;
    }
    if (byte >= 0xF6) {
        paket = byte;
        paket_rest = laengen[byte - 0xF6];
        if (byte >= 0xF8 && byte <= 0xFB) {
            (void)eb_eingaben_knoepfe((uint8_t)(byte & 3));
        }
        return;
    }
    switch (byte & 0x7F) {
    case TASTE_HOCH:
        pfeil = EB_PFEIL_HOCH;
        break;
    case TASTE_RUNTER:
        pfeil = EB_PFEIL_RUNTER;
        break;
    case TASTE_LINKS:
        pfeil = EB_PFEIL_LINKS;
        break;
    case TASTE_RECHTS:
        pfeil = EB_PFEIL_RECHTS;
        break;
    default:
        break;
    }
    if (pfeil != 0) {
        eb_eingaben_pfeil(pfeil, gedrueckt);
        return;
    }
    for (i = 0; gedrueckt && i < sizeof(tastenplaetze) / sizeof(tastenplaetze[0]); i++) {
        if (tastenplaetze[i][0] == byte) {
            eb_eingaben_taste(tastenplaetze[i][1]);
            return;
        }
    }
}

/* Tastatur und MIDI teilen sich einen Interrupt */
static void __attribute__((interrupt_handler)) acia_interrupt(void)
{
    uint8_t status;

    while (((status = TASTATUR_STATUS) & 0x80) != 0) {
        (void)status;
        eb_system_tastaturbyte(TASTATUR_DATEN);
    }
    while ((MIDI_STATUS & 0x80) != 0) {
        (void)MIDI_DATEN;
    }
    MFP_FERTIG = (uint8_t)~0x40;
}

static void tastatur_senden(uint8_t byte)
{
    while ((TASTATUR_STATUS & 2) == 0) {
    }
    TASTATUR_DATEN = byte;
}

uint8_t eb_system_uebernehmen(void)
{
    uint8_t i;
    uint16_t sr;

    alte_aufloesung = (int16_t)Getrez();
    if (alte_aufloesung > EINFARBIG) {
        return 0;
    }
    if (alte_aufloesung == 1) {
        Setscreen(-1L, -1L, 0);
    }
    alter_stapel = (uint32_t)Super(0L);
    eb_system_bildanfang();
    altes_bild_hoch = BILD_HOCH;
    altes_bild_mitte = BILD_MITTE;
    alte_frequenz = BILD_FREQUENZ;
    for (i = 0; i < 16; i++) {
        alte_palette[i] = PALETTE[i];
    }
    if (alte_aufloesung != EINFARBIG) {
        BILD_FREQUENZ = 2; /* 50 Hz, auch auf amerikanischen Geräten */
    }
    tastatur_senden(0x08); /* Maus meldet Bewegungen */
    sr = sperren();
    alter_vektor = VEKTOR_ACIA;
    VEKTOR_ACIA = (uint32_t)acia_interrupt;
    entsperren(sr);
    return 1;
}

void eb_system_freigeben(void)
{
    const uint16_t sr = sperren();
    uint8_t i;

    VEKTOR_ACIA = alter_vektor;
    entsperren(sr);
    eb_system_bildanfang();
    BILD_HOCH = altes_bild_hoch;
    BILD_MITTE = altes_bild_mitte;
    BILD_FREQUENZ = alte_frequenz;
    for (i = 0; i < 16; i++) {
        PALETTE[i] = alte_palette[i];
    }
    SuperToUser(alter_stapel);
    if (alte_aufloesung == 1) {
        Setscreen(-1L, -1L, alte_aufloesung);
    }
}

void eb_system_farben(const uint16_t farben[16])
{
    uint8_t i;

    for (i = 0; i < 16; i++) {
        PALETTE[i] = farben[i];
    }
}

void eb_system_bildschirm(const void *adresse)
{
    const uint32_t a = (uint32_t)adresse;
    const uint16_t sr = sperren();

    BILD_HOCH = (uint8_t)(a >> 16);
    BILD_MITTE = (uint8_t)(a >> 8);
    entsperren(sr);
}

void eb_system_bildanfang(void)
{
    const uint32_t vorher = VBL_ZAEHLER;

    while (VBL_ZAEHLER == vorher) {
    }
}

uint32_t eb_system_bild(void)
{
    return VBL_ZAEHLER;
}

uint8_t eb_system_am_bildanfang(void (*bei_bildanfang)(void))
{
    static volatile uint32_t *platz;
    volatile uint32_t *liste = BILD_LISTE;
    uint16_t i;

    if (platz != 0) {
        *platz = 0;
        platz = 0;
    }
    if (bei_bildanfang == 0) {
        return 1;
    }
    for (i = 0; i < BILD_PLAETZE; i++) {
        if (liste[i] == 0) {
            platz = &liste[i];
            *platz = (uint32_t)bei_bildanfang;
            return 1;
        }
    }
    return 0;
}

/* Auch das Betriebssystem benutzt den Chip, für das Diskettenlaufwerk. Zwischen
   Wählen und Schreiben darf deshalb nichts dazwischenkommen */
void eb_ym_schreiben(uint8_t reg, uint8_t wert)
{
    const uint16_t sr = sperren();

    YM_WAHL = reg;
    if (reg == 7) {
        wert = (uint8_t)((YM_WAHL & 0xC0) | wert);
    }
    YM_WERT = wert;
    entsperren(sr);
}

uint8_t eb_ym_lesen(uint8_t reg)
{
    const uint16_t sr = sperren();
    uint8_t wert;

    YM_WAHL = reg;
    wert = YM_WAHL;
    entsperren(sr);
    return wert;
}

uint8_t eb_system_bilder(void)
{
    return alte_aufloesung == EINFARBIG ? 71 : 50;
}

uint32_t eb_system_zaehler(void)
{
    return VBL_ZAEHLER;
}

uint32_t eb_system_uhr(void)
{
    return UHR_200HZ;
}

uint8_t eb_system_tastatur_antwortet(void)
{
    uint8_t i;

    uhr_antwort = 0;
    tastatur_senden(0x1C);
    for (i = 0; i < 40 && !uhr_antwort; i++) {
        eb_system_bildanfang();
    }
    return uhr_antwort;
}
