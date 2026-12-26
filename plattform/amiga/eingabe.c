#include "eingabe.h"

#include <exec/execbase.h>
#include <hardware/intbits.h>
#include <proto/exec.h>

#include "bild.h"
#include "eb_spiel.h"
#include "eingaben.h"
#include "system.h"
#include "tastencodes.h"

/* Tastencodes nennen den Platz auf der Tastatur, nicht das Zeichen: Wo sich
   deutsche und amerikanische Tastatur unterscheiden, gelten beide Plätze. */
static const uint8_t tastenplaetze[][2] = {
    {T_ESC, EB_TASTE_ABBRECHEN},
    {T_G, EB_TASTE_WERKZEUG + EB_WERKZEUG_GLEIS},
    {T_B, EB_TASTE_WERKZEUG + EB_WERKZEUG_BAHNHOF},
    {0x20, EB_TASTE_WERKZEUG + EB_WERKZEUG_AUSWEICHE}, /* A */
    {0x32, EB_TASTE_WERKZEUG + EB_WERKZEUG_ABRISS},    /* X */
    {0x22, EB_TASTE_WERKZEUG + EB_WERKZEUG_TELEGRAF},  /* D */
    {T_S, EB_TASTE_SPEICHERN},
    {0x26, EB_TASTE_ZEITUNG}, /* J */
    {T_K, EB_TASTE_OVERLAY},
    {T_W, EB_TASTE_WARE},
    {T_F, EB_TASTE_BANK},
    {T_R, EB_TASTE_RANG},
    {T_E, EB_TASTE_AUFGABEN},
    {0x37, EB_TASTE_TON}, /* M */
    {T_O, EB_TASTE_BOERSE},
    {T_T, EB_TASTE_ZUEGE},
    {T_L, EB_TASTE_SPRACHE},
    {T_LEER, EB_TASTE_PAUSE},
    {T_Z, EB_TASTE_RUECKGAENGIG}, {0x31, EB_TASTE_RUECKGAENGIG}, /* Z und Y */
    {T_EINS, EB_TASTE_TEMPO_1},     {0x1D, EB_TASTE_TEMPO_1},
    {T_ZWEI, EB_TASTE_TEMPO_1 + 1}, {0x1E, EB_TASTE_TEMPO_1 + 1},
    {T_DREI, EB_TASTE_TEMPO_1 + 2}, {0x1F, EB_TASTE_TEMPO_1 + 2}, /* nur mit 256 Farben */
    {T_PLUS, EB_TASTE_NAEHER},  {0x0C, EB_TASTE_NAEHER}, {0x5E, EB_TASTE_NAEHER},
    {T_MINUS, EB_TASTE_WEITER}, {0x0B, EB_TASTE_WEITER}, {0x4A, EB_TASTE_WEITER}};

volatile int16_t eb_eingabe_x, eb_eingabe_y;
volatile uint8_t eb_eingabe_taub;

static volatile uint32_t *vektor; /* Interrupt am Bildanfang */
static uint32_t alter_vektor;
static void (*bei_bildanfang)(void);
static volatile uint8_t bilder;
static uint16_t alte_maus;
static uint8_t alte_knoepfe;

static int16_t begrenzen(int16_t wert, int16_t hoechstens)
{
    return (int16_t)(wert < 0 ? 0 : wert > hoechstens ? hoechstens : wert);
}

void eb_eingabe_taste(uint8_t code, uint8_t gedrueckt)
{
    uint8_t pfeil = 0;
    uint8_t i;

    switch (code) {
    case T_HOCH:
        pfeil = EB_PFEIL_HOCH;
        break;
    case T_RUNTER:
        pfeil = EB_PFEIL_RUNTER;
        break;
    case T_LINKS:
        pfeil = EB_PFEIL_LINKS;
        break;
    case T_RECHTS:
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
        if (tastenplaetze[i][0] == code) {
            eb_eingaben_taste(tastenplaetze[i][1]);
            return;
        }
    }
}

static void bewegen(int16_t dx, int16_t dy)
{
    if (dx != 0 || dy != 0) {
        eb_eingaben_maus(dx, dy);
        eb_eingabe_x = begrenzen((int16_t)(eb_eingabe_x + dx), EB_BILD_BREITE - 1);
        eb_eingabe_y = begrenzen((int16_t)(eb_eingabe_y + dy), EB_BILD_HOEHE - 1);
    }
}

static void sperren(void)
{
    HARDWARE.intena = INTF_INTEN;
}

static void entsperren(void)
{
    HARDWARE.intena = INTF_SETCLR | INTF_INTEN;
}

void eb_eingabe_maus(int8_t dx, int8_t dy, uint8_t knoepfe)
{
    sperren();
    bewegen(dx, dy);
    (void)eb_eingaben_knoepfe(knoepfe);
    entsperren();
}

void eb_eingabe_abgleichen(int16_t x, int16_t y)
{
    sperren();
    if (!eb_eingaben_da()) {
        eb_eingabe_x = x;
        eb_eingabe_y = y;
    }
    entsperren();
}

/* Rechte Maustaste: Datenleitung von Anschluss 1. Der Ausgang bleibt immer auf
   1, sonst läse sich die Taste als gedrückt. */
#define RECHTS_FREI 0x0400
#define LEITUNGEN_AN 0xFF00

static void maus_abfragen(void)
{
    const uint16_t maus = HARDWARE.joy0dat;
    const uint8_t knoepfe = (uint8_t)(((CIA_A.ciapra & CIAF_GAMEPORT0) == 0 ? 2 : 0)
                                      | ((HARDWARE.potinp & RECHTS_FREI) == 0 ? 1 : 0));

    /* Zwei 8-Bit-Zähler, die überlaufen dürfen */
    bewegen((int8_t)(uint8_t)((maus & 0xFF) - (alte_maus & 0xFF)),
            (int8_t)(uint8_t)((maus >> 8) - (alte_maus >> 8)));
    alte_maus = maus;
    if (knoepfe != alte_knoepfe && eb_eingaben_knoepfe(knoepfe)) {
        alte_knoepfe = knoepfe;
    }
}

static void tastatur_abfragen(void)
{
    uint8_t code;

    if (eb_system_taste(&code)) {
        eb_eingabe_taste((uint8_t)(code >> 1), (uint8_t)((code & 1) == 0));
    }
}

static void __attribute__((interrupt)) bildanfang(void)
{
    if ((HARDWARE.intreqr & INTF_VERTB) != 0) {
        bei_bildanfang();
        bilder++;
        if (!eb_eingabe_taub) {
            maus_abfragen();
            tastatur_abfragen();
        }
    }
    /* Zweimal: Auf schnellen Prozessoren käme der Interrupt sonst sofort wieder */
    HARDWARE.intreq = INTF_VERTB | INTF_BLIT | INTF_COPER;
    HARDWARE.intreq = INTF_VERTB | INTF_BLIT | INTF_COPER;
}

/* Ab dem 68010 kann die Tabelle der Interrupts woanders stehen */
static uint32_t __attribute__((noinline)) tabelle_suchen(void)
{
    register uint32_t d0 __asm("d0") = 0;

    if ((SysBase->AttnFlags & AFF_68010) != 0) {
        register struct ExecBase *a6 __asm("a6") = SysBase;

        __asm volatile("move.l %%a5,-(%%sp)\n\t"
                       "lea 1f(%%pc),%%a5\n\t"
                       "jsr -30(%%a6)\n\t" /* Supervisor() */
                       "move.l (%%sp)+,%%a5\n\t"
                       "bra.s 2f\n"
                       "1:\t.dc.w 0x4E7A,0x0801\n\t" /* movec vbr,d0 */
                       "rte\n"
                       "2:"
                       : "+d"(d0) : "a"(a6) : "d1", "a0", "a1", "cc", "memory");
    }
    return d0;
}

void eb_eingabe_start(void)
{
    vektor = (volatile uint32_t *)(tabelle_suchen() + 0x6C);
}

void eb_eingabe_an(uint8_t an, void (*am_bildanfang)(void))
{
    if (an) {
        uint8_t code;

        bei_bildanfang = am_bildanfang;
        HARDWARE.potgo = LEITUNGEN_AN;
        alte_maus = HARDWARE.joy0dat;
        (void)eb_system_taste(&code); /* eine alte Taste verwerfen */
        alter_vektor = *vektor;
        *vektor = (uint32_t)bildanfang;
        HARDWARE.intreq = INTF_VERTB;
        HARDWARE.intena = INTF_SETCLR | INTF_INTEN | INTF_VERTB;
    } else {
        HARDWARE.intena = 0x7FFF;
        *vektor = alter_vektor;
    }
}

void eb_eingabe_bildanfang(void)
{
    const uint8_t vorher = bilder;

    while (bilder == vorher) {
    }
}

uint8_t eb_eingabe_bild(void)
{
    return bilder;
}
