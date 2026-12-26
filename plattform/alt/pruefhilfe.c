#include "pruefhilfe.h"

#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "ablage.h"
#include "ablauf.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_menue.h"
#include "geraet.h"
#include "tastencodes.h"

#define s (&eb_ablauf_spiel)

static char bericht[6000];
static uint16_t laenge;
uint8_t gut = 1;
static uint8_t tasten; /* gedrückte Maustasten: 2 links, 1 rechts */

void melden(const char *form, ...)
{
    va_list werte;

    if (laenge < sizeof(bericht) - 160) {
        va_start(werte, form);
        laenge = (uint16_t)(laenge + vsprintf(bericht + laenge, form, werte));
        va_end(werte);
    }
}

uint8_t pruefen(uint8_t bedingung, const char *was)
{
    if (!bedingung) {
        gut = 0;
        melden("FEHLER: %s\n", was);
    }
    return bedingung;
}

/* --- Eingaben --- */

static uint8_t unterwegs; /* 1 = Mausbytes sind geschickt, aber noch nicht gelesen */

uint8_t schritt(uint8_t anzahl)
{
    uint8_t weiter = 1;

    for (; anzahl > 0 && weiter; anzahl--) {
        weiter = eb_ablauf_schritt();
        unterwegs = 0;
    }
    return weiter;
}

void paket(int8_t dx, int8_t dy)
{
    eb_geraet_maus_melden(dx, dy, tasten);
}

static int8_t stueck(int16_t weg)
{
    return (int8_t)(weg > 100 ? 100 : weg < -100 ? -100 : weg);
}

/* Nur die Bytes, das Spiel sieht sie erst beim nächsten Schritt. Bis dahin
   merkt sich der Test, wo die Maus stehen wird */
static int16_t wird_x, wird_y;

void maus_zu(int16_t x, int16_t y)
{
    int16_t dx = (int16_t)(x - (unterwegs ? wird_x : s->ansicht.maus_x));
    int16_t dy = (int16_t)(y - (unterwegs ? wird_y : s->ansicht.maus_y));

    unterwegs = 1;
    wird_x = x;
    wird_y = y;

    while (dx != 0 || dy != 0) {
        const int8_t a = stueck(dx);
        const int8_t b = stueck(dy);

        paket(a, b);
        dx = (int16_t)(dx - a);
        dy = (int16_t)(dy - b);
    }
}

void maustaste(uint8_t neu)
{
    tasten = neu;
    paket(0, 0);
}

/* Drücken und Loslassen kommen zusammen an, wie bei einem kurzen Klick */
void klicken(int16_t x, int16_t y)
{
    maus_zu(x, y);
    maustaste(2);
    maustaste(0);
    (void)schritt(1);
}

void taste(uint8_t code)
{
    eb_geraet_taste_melden(code, 1);
    eb_geraet_taste_melden(code, 0);
    (void)schritt(1);
}

void im_fenster(int16_t x, int16_t y)
{
    klicken((int16_t)(eb_fenster_x(s) + x), (int16_t)(eb_fenster_y(s) + y));
}

void platz_klicken(uint8_t platz)
{
    im_fenster(150, (int16_t)(35 + 10 * platz));
}

/* Lädt über das Menü. Ist etwas ungesichert, fragt das Spiel auf einer Diskette
   vorher nach, von einer Festplatte aus speichert es automatisch */
void laden(uint8_t platz, uint8_t ungesichert)
{
    taste(T_ESC);
    pruefen((uint8_t)(s->fenster == EB_FENSTER_MENUE), "Menue zum Laden");
    im_fenster(150, 106);
    pruefen((uint8_t)(s->fenster == EB_FENSTER_LADEN), "Fenster Laden");
    platz_klicken(platz);
    if (ungesichert && !eb_laufwerk_festplatte()) {
        pruefen((uint8_t)(s->meldung == TXT_UNGESICHERT && s->fenster == EB_FENSTER_LADEN),
                "Nachfrage vor dem Laden");
        platz_klicken(platz);
    }
    pruefen((uint8_t)(s->fenster == EB_FENSTER_KEINES), "Laden schliesst das Fenster");
}

uint32_t summe(void)
{
    return eb_welt_pruefsumme(s->welt);
}

void bericht_schreiben(const char *name)
{
    (void)eb_geraet_dateien(1);
    if (eb_geraet_oeffnen(name, 1)) {
        (void)eb_geraet_schreiben(0, (const uint8_t *)bericht, laenge);
        (void)eb_geraet_schliessen();
    }
    (void)eb_geraet_dateien(0);
}
