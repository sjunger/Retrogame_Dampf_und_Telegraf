/* Spielt das Szenario am Desktop bis nach dem Ende und schreibt alle Befehle des
   rechnenden Spielers mit, dazu eine Prüfsumme je Jahr. Der rechnende Spieler
   selbst braucht zu viel Speicher für Amiga und Atari ST. Dort spielt
   plattform/alt/dauerlauf.c die Befehle nach und vergleicht die Prüfsummen.

   Aufruf: mitschnitt Datei

   Aufbau der Datei, Zahlen Big Endian: 16 Bit Ticks seit dem vorigen Eintrag,
   8 Bit Art. Art 0 = Prüfsumme (32 Bit), 255 = Ende, sonst ein Befehl mit x, y,
   richtung, laenge, nummer, wert, anzahl und der Liste. */
#include <stdio.h>

#include "eb_spielstand.h"
#include "eb_standarddaten.h"
#include "eb_szenario.h"
#include "eb_welt.h"
#include "eb_zeichnen.h"

#define ART_SUMME 0
#define ART_ENDE 255

static uint8_t mitschreiben(eb_welt *w, const eb_befehl *b);

/* Der rechnende Spieler gibt alle Befehle über diese eine Funktion. Ausweichgleise
   baut für ihn der Kern. Damit auch diese Befehle hier ankommen, steckt davon eine
   zweite Fassung unter eigenen Namen in diesem Programm. */
#define eb_welt_befehl mitschreiben
#define eb_ausweiche_nebengleis mitschnitt_nebengleis
#define eb_ausweiche_planen mitschnitt_planen
#define eb_ausweiche_braucht mitschnitt_braucht
#define eb_ausweiche_bauen mitschnitt_bauen
#define eb_ausweiche_kosten mitschnitt_kosten
#define bauen ausweiche_befehl
#include "../kern/eb_ausweiche.c"
#undef bauen
#include "rechner.c"
#undef eb_welt_befehl

/* Gezeichnet wird hier nichts */
void eb_zeichne_flaeche(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint8_t farbe)
{
    (void)x, (void)y, (void)breite, (void)hoehe, (void)farbe;
}

void eb_zeichne_text(int16_t x, int16_t y, const uint8_t *text, uint8_t farbe)
{
    (void)x, (void)y, (void)text, (void)farbe;
}

uint8_t eb_zeichne_schmuck(uint8_t art, int16_t x, int16_t y, int16_t breite, int16_t hoehe,
                           uint16_t wert)
{
    (void)art, (void)x, (void)y, (void)breite, (void)hoehe, (void)wert;
    return 0;
}

static const rechner_art spieler = {"Netz", 50, 0, EB_MAX_ZUEGE, 12, 8, 0, 1, 1};
static eb_welt welt;
static FILE *datei;
static uint32_t letzter;
static unsigned long befehle, groesse;

static void byte(uint32_t b)
{
    (void)fputc((int)(b & 255), datei);
    groesse++;
}

static void eintrag(uint8_t art)
{
    const uint32_t abstand = welt.tick - letzter;

    byte(abstand >> 8);
    byte(abstand);
    byte(art);
    letzter = welt.tick;
}

static uint8_t mitschreiben(eb_welt *w, const eb_befehl *b)
{
    const uint8_t ergebnis = eb_welt_befehl(w, b);
    uint8_t i;

    /* Abgelehnte ändern nichts, und Pläne probiert er erst an einer Kopie aus */
    if (w == &welt && ergebnis == EB_OK) {
        eintrag(b->art);
        byte(b->x);
        byte(b->y);
        byte(b->richtung);
        byte(b->laenge);
        byte(b->nummer);
        byte(b->wert);
        byte(b->anzahl);
        for (i = 0; i < b->anzahl && i < EB_MAX_LISTE; i++) {
            byte(b->liste[i]);
        }
        befehle++;
    }
    return ergebnis;
}

int main(int argc, char *argv[])
{
    uint16_t ende;
    int gut;

    if (argc != 2 || (datei = fopen(argv[1], "wb")) == NULL) {
        fprintf(stderr, "Aufruf: mitschnitt Datei\n");
        return 1;
    }
    /* Wie das Spiel auf den alten Geräten: drei Gegner, Stufe Leicht */
    eb_spielstand_neue_welt(&welt, &eb_standarddaten, 0, 3, EB_STUFE_LEICHT);
    eb_spielstand_szenario(&welt, 0);
    ende = eb_szenario_zieljahr(&welt);
    rechner_beginnen();
    for (;;) {
        if (welt.tick % EB_TICKS_PRO_JAHR == 0) {
            const uint32_t summe = eb_welt_pruefsumme(&welt);

            eintrag(ART_SUMME);
            byte(summe >> 24);
            byte(summe >> 16);
            byte(summe >> 8);
            byte(summe);
        }
        if (welt.datum.jahr > ende) {
            break;
        }
        rechner_zug(&welt, &spieler, ende);
        eb_welt_tick(&welt);
    }
    eintrag(ART_ENDE);
    gut = !ferror(datei);
    gut = fclose(datei) == 0 && gut;
    printf("Mitschnitt: %lu Ticks, %lu Befehle, %lu Byte, %u Punkte, Platz %u, Prüfsumme %08lX\n",
           (unsigned long)welt.tick, befehle, groesse, (unsigned)eb_szenario_punkte(&welt),
           (unsigned)welt.firmen[0].platz, (unsigned long)eb_welt_pruefsumme(&welt));
    return gut ? 0 : 1;
}
