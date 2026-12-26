#include "ablage.h"

#include <string.h>

#include "ablauf.h"
#include "datei.h"
#include "eb_kacheln.h"
#include "eb_schrift.h"
#include "eb_zeichnen.h"
#include "geraet.h"
#include "leinwand.h"

#define KASTEN_BREITE 160
#define KASTEN_HOEHE 28

static const char zwischen[] = "ZWISCHEN.TMP";
static char name[16];
static uint8_t schreibt;
static uint8_t offen;
static uint8_t gelesen = EB_PLAETZE; /* dieser Platz steht vielleicht noch im Puffer */

void eb_wartebild(uint8_t beim_schreiben)
{
    const eb_texte *texte = &eb_ablauf_spiel.texte;
    const uint8_t sichtbar = (uint8_t)(eb_spielbild_sichtbar() == eb_leinwand_schirm(1));
    const int16_t x = (EB_BILD_BREITE - KASTEN_BREITE) / 2;
    const int16_t y = (EB_BILD_HOEHE - KASTEN_HOEHE) / 2;
    const uint8_t *t;

    if (texte->daten == 0) {
        return; /* noch keine Sprache */
    }
    t = eb_text(texte, beim_schreiben ? TXT_SCHREIBT : TXT_LIEST);
    eb_leinwand_ziel(eb_leinwand_schirm(sichtbar));
    eb_zeichne_flaeche(x, y, KASTEN_BREITE, KASTEN_HOEHE, EB_FARBE_SCHWARZ);
    eb_zeichne_flaeche((int16_t)(x + 1), (int16_t)(y + 1), KASTEN_BREITE - 2, KASTEN_HOEHE - 2,
                       EB_FARBE_PAPIER);
    eb_zeichne_text((int16_t)((EB_BILD_BREITE - eb_text_breite(t)) / 2),
                    (int16_t)(y + (KASTEN_HOEHE - EB_SCHRIFT_HOEHE) / 2), t, EB_FARBE_TEXT);
}

static uint8_t oeffnen(void *wo, uint8_t platz, uint8_t zum_schreiben)
{
    const uint8_t von_hand = (uint8_t)(platz < EB_PLAETZE_HAND);
    uint16_t n;

    (void)wo;
    if (!zum_schreiben && platz == gelesen && eb_geraet_noch_einmal()) {
        offen = 0;
        schreibt = 0;
        return 1;
    }
    eb_wartebild(zum_schreiben);
    (void)eb_geraet_dateien(1);
    strcpy(name, von_hand ? "STAND" : "AUTO");
    n = (uint16_t)strlen(name);
    name[n] = (char)('1' + (von_hand ? platz : platz - EB_PLAETZE_HAND));
    strcpy(name + n + 1, ".SAV");
    schreibt = zum_schreiben;
    offen = eb_geraet_oeffnen(schreibt ? zwischen : name, schreibt);
    gelesen = offen && !schreibt ? platz : EB_PLAETZE;
    return offen;
}

/* Erst wenn die Zwischendatei vollständig ist, ersetzt sie den alten Stand */
static uint8_t schliessen(void *wo, uint8_t gut)
{
    (void)wo;
    if (offen) {
        gut = (uint8_t)(eb_geraet_schliessen() && gut);
        offen = 0;
    }
    if (schreibt) {
        gut = (uint8_t)(gut && eb_geraet_ersetzen(zwischen, name));
        if (!gut) {
            eb_laufwerk_loeschen(zwischen);
        }
    }
    return gut;
}

const eb_ablage *eb_ablage_alt(void)
{
    static eb_ablage a = {oeffnen, eb_geraet_lesen, eb_geraet_schreiben, schliessen, 0, 1, 1};

    a.ohne_auto = (uint8_t)!eb_laufwerk_festplatte();
    return &a;
}

/* --- Texte --- */

#define TEXTE_HOECHSTENS                                                                           \
    (EB_TEXTE_DE_GROESSE > EB_TEXTE_EN_GROESSE ? EB_TEXTE_DE_GROESSE : EB_TEXTE_EN_GROESSE)

const char *eb_textdatei(uint8_t englisch)
{
    return englisch ? "TEXTE_EN.DAT" : "TEXTE_DE.DAT";
}

/* Im Speicher liegt immer nur eine Sprache. Die alte bleibt, bis die neue
   vollständig gelesen ist. */
const uint8_t *eb_texte_quelle(uint8_t englisch, uint32_t *groesse)
{
    static uint8_t texte[TEXTE_HOECHSTENS];
    static uint8_t geladen = 2;
    const uint16_t laenge = (uint16_t)(englisch ? EB_TEXTE_EN_GROESSE : EB_TEXTE_DE_GROESSE);
    const uint8_t *neu;

    *groesse = laenge;
    if (geladen == englisch) {
        return texte;
    }
    eb_wartebild(0);
    (void)eb_geraet_dateien(1);
    gelesen = EB_PLAETZE;
    neu = eb_geraet_ganz(eb_textdatei(englisch), laenge);
    if (neu != 0) {
        eb_texte probe;

        if (eb_texte_oeffnen(&probe, neu, laenge)) {
            memcpy(texte, neu, laenge);
            geladen = englisch;
        }
    }
    return geladen == englisch ? texte : 0;
}
