/* Prüfprogramm: rechnet ein Spiel ohne Bedienung und gibt Prüfsummen aus.
   Läuft auf allen Plattformen, auch auf Amiga und Atari ST ohne Grafik.

   Aufruf: pruefsumme [Startwert] [Ticks] [Schritt]
   Ohne Angaben: 1838 14400 1440, also zehn Jahre mit einer Zeile je Jahr.
   Mit Schritt 1 erscheint jeder Tick.
   Gerechnet wird mit dem festen Datensatz aus tests/daten. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "eb_crc32.h"
#include "eb_gegner.h"
#include "eb_kern.h"
#include "eb_pruefdaten.h"
#include "eb_welt.h"
#include "eb_stand.h"
#include "pruefnetz.h"

/* Zehn Jahre. Auf dem Atari ST gibt es keine Aufrufwerte, dort setzt das
   Makefile für die Abnahme 50 Jahre ein. */
#ifndef EB_PRUEF_TICKS
#define EB_PRUEF_TICKS 14400
#endif

/* Als eb_welt angelegt, damit die Ausrichtung sicher stimmt */
static eb_welt speicher;

/* --- Zur Halbzeit einmal speichern, alles löschen und wieder laden ---

   Die Zeile "spielstand" zeigt Größe und Prüfsumme der Datei. Sie muss auf
   jeder Plattform gleich sein. Danach geht es mit der geladenen Welt weiter. */
static uint8_t datei[120000];
static uint32_t datei_laenge;
static uint32_t datei_stelle;

static uint8_t schreiben(void *wo, const uint8_t *daten, uint16_t laenge)
{
    (void)wo;
    if (datei_laenge + laenge > sizeof(datei)) {
        return 0;
    }
    memcpy(datei + datei_laenge, daten, laenge);
    datei_laenge += laenge;
    return 1;
}

static uint16_t lesen(void *wo, uint8_t *daten, uint16_t laenge)
{
    (void)wo;
    if (laenge > datei_laenge - datei_stelle) {
        laenge = (uint16_t)(datei_laenge - datei_stelle);
    }
    memcpy(daten, datei + datei_stelle, laenge);
    datei_stelle += laenge;
    return laenge;
}

static int speichern_und_laden(eb_welt *welt)
{
    datei_laenge = datei_stelle = 0;
    if (eb_stand_speichern(welt, schreiben, NULL) != EB_STAND_OK) {
        return 0;
    }
    printf("spielstand %lu %08lX\n", (unsigned long)datei_laenge,
           (unsigned long)eb_crc32_ende(eb_crc32_bytes(EB_CRC32_START, datei, datei_laenge)));
    memset(welt, 0xAA, sizeof(*welt));
    if (eb_stand_pruefen(&eb_pruefdaten, lesen, NULL) != EB_STAND_OK) {
        return 0;
    }
    datei_stelle = 0;
    return eb_stand_laden(welt, &eb_pruefdaten, lesen, NULL) == EB_STAND_OK;
}

static void ausgeben(const char *name, const eb_welt *welt)
{
    printf("%s %lu %02u.%02u.%u %08lX\n", name, (unsigned long)welt->tick,
           (unsigned)welt->datum.tag, (unsigned)welt->datum.monat, (unsigned)welt->datum.jahr,
           (unsigned long)eb_welt_pruefsumme(welt));
}

/* Rechenarten, bei denen sich Compiler unterscheiden könnten: Vorzeichen,
   Division, Rest, Umwandlung zwischen 8, 16 und 32 Bit. Die Werte sind
   zufällig, damit der Compiler nichts vorab ausrechnen kann. */
static uint32_t rechenprobe(uint32_t startwert)
{
    uint32_t crc = EB_CRC32_START;
    eb_zufall z;
    uint16_t i;

    eb_zufall_start(&z, startwert);
    for (i = 0; i < 1000; i++) {
        const uint32_t wurf = eb_zufall_naechste(&z);
        const int32_t a = (int32_t)(wurf & 0xFFFFF) - (int32_t)0x80000;
        const int16_t b = (int16_t)((int32_t)eb_zufall_bis(&z, 4001) - (int32_t)2000);
        const int32_t teiler = b == 0 ? (int32_t)1 : (int32_t)b;
        const int8_t klein = (int8_t)(b / 16);

        crc = eb_crc32_i32(crc, a / teiler);
        crc = eb_crc32_i32(crc, a % teiler);
        crc = eb_crc32_i32(crc, a * (int32_t)b);
        crc = eb_crc32_i32(crc, (int32_t)klein * b - a);
        crc = eb_crc32_u32(crc, wurf / (uint16_t)(i + 1));
        crc = eb_crc32_u32(crc, wurf * (uint32_t)40503);
        crc = eb_crc32_u16(crc, (uint16_t)(wurf >> (i & 15)));
        crc = eb_crc32_u8(crc, (uint8_t)((a < b) | ((wurf > 0x80000000U) << 1)));
    }
    return eb_crc32_ende(crc);
}

/* Zufällige, aber immer gleiche Baubefehle: Jede Firma baut von ihrer
   Baustelle aus weiter, reißt manches ab, stößt an die anderen und ändert
   Fahrpläne. Dabei fahren die Züge des Prüfnetzes weiter. */
static eb_zufall bauleiter;
static uint16_t baustelle[EB_MAX_FIRMEN];

static void fahrplan_aendern(eb_welt *welt)
{
    eb_befehl b = {0};
    uint8_t i;

    b.tick = welt->tick;
    b.nummer = (uint8_t)eb_zufall_bis(&bauleiter, EB_MAX_ZUEGE);
    b.firma = (uint8_t)(b.nummer / (EB_MAX_ZUEGE / EB_MAX_FIRMEN));
    b.art = EB_BEFEHL_ZUG_FAHRPLAN;
    b.anzahl = (uint8_t)(2 + eb_zufall_bis(&bauleiter, 4));
    for (i = 0; i < b.anzahl && i < EB_MAX_HALTE; i++) {
        b.liste[i] = (uint8_t)(b.firma * 24 + eb_zufall_bis(&bauleiter, 24));
    }
    (void)eb_welt_befehl(welt, &b);
}

static void bauen(eb_welt *welt)
{
    static const uint8_t arten[16] = {
        EB_BEFEHL_GLEIS_ABRISS,   EB_BEFEHL_GLEIS_ABRISS, EB_BEFEHL_BAHNHOF,
        EB_BEFEHL_BAHNHOF_ABRISS, EB_BEFEHL_AUSWEICHE,    EB_BEFEHL_AUSWEICHE_ABRISS,
        EB_BEFEHL_AUSWEICHE,      EB_BEFEHL_GLEIS,        EB_BEFEHL_GLEIS,
        EB_BEFEHL_GLEIS,          EB_BEFEHL_GLEIS,        EB_BEFEHL_GLEIS,
        EB_BEFEHL_GLEIS,          EB_BEFEHL_LEITUNG,      EB_BEFEHL_LEITUNG,
        EB_BEFEHL_LEITUNG_ABRISS};
    const uint8_t firma = (uint8_t)eb_zufall_bis(&bauleiter, EB_MAX_FIRMEN);
    const uint8_t art = arten[eb_zufall_bis(&bauleiter, 16)];
    const uint8_t richtung = (uint8_t)eb_zufall_bis(&bauleiter, 8);
    uint8_t laenge = (uint8_t)(1 + eb_zufall_bis(&bauleiter, 8));
    uint16_t feld = baustelle[firma];

    if (pruefnetz_befehl(welt, firma, art, (uint8_t)(feld & 255), (uint8_t)(feld >> 8), richtung,
                         laenge)
            == EB_OK
        && art == EB_BEFEHL_GLEIS) {
        /* Am anderen Ende weiterbauen */
        for (; laenge > 0; laenge--) {
            feld = eb_karte_nachbar(feld, richtung);
        }
        baustelle[firma] = feld;
    }
}

/* Eine Firma baut quer über die obere Strecke der nächsten, mal Gleis, mal
   Leitung, oder reißt beides wieder ab. So fahren Züge über Kreuzungen. */
static void kreuzen(eb_welt *welt)
{
    static const uint8_t arten[5] = {EB_BEFEHL_GLEIS, EB_BEFEHL_GLEIS, EB_BEFEHL_LEITUNG,
                                     EB_BEFEHL_GLEIS_ABRISS, EB_BEFEHL_LEITUNG_ABRISS};
    eb_befehl b = {0};

    b.tick = welt->tick;
    b.firma = (uint8_t)eb_zufall_bis(&bauleiter, EB_MAX_FIRMEN);
    b.art = arten[eb_zufall_bis(&bauleiter, 5)];
    b.x = (uint8_t)(7 + 20 * eb_zufall_bis(&bauleiter, 12) + eb_zufall_bis(&bauleiter, 2));
    b.y = (uint8_t)(((b.firma + 1) & 3) * 48 + 8);
    b.richtung = 4;
    b.laenge = 4;
    (void)eb_welt_befehl(welt, &b);
}

/* Jeden zweiten Monat leiht eine andere Firma oder zahlt etwas zurück */
static void leihen(eb_welt *welt)
{
    eb_befehl b = {0};

    b.tick = welt->tick;
    b.firma = (uint8_t)eb_zufall_bis(&bauleiter, EB_MAX_FIRMEN);
    b.art = eb_zufall_bis(&bauleiter, 5) < 3 ? EB_BEFEHL_ANLEIHE : EB_BEFEHL_ANLEIHE_ZURUECK;
    b.nummer = (uint8_t)eb_zufall_bis(&bauleiter, 4);
    (void)eb_welt_befehl(welt, &b);
}

/* Jeden Tick kommt ein anderer Zug an die Reihe. Ist seine Lok 15 Jahre alt
   und steht er im Bahnhof, wird er verkauft und mit der neuesten Lok, den
   gleichen Wagen und dem gleichen Fahrplan neu gekauft. */
static void erneuern(eb_welt *welt)
{
    const uint8_t nummer = (uint8_t)(welt->tick % EB_MAX_ZUEGE);
    const eb_zug alt = welt->zuege[nummer];
    eb_befehl b = {0};
    uint8_t i;

    if (alt.besitzer == 0 || welt->datum.jahr - alt.kaufjahr < 15) {
        return;
    }
    b.tick = welt->tick;
    b.firma = (uint8_t)(alt.besitzer - 1);
    b.nummer = nummer;
    b.art = EB_BEFEHL_ZUG_VERKAUFEN;
    if (eb_welt_befehl(welt, &b) != EB_OK) {
        return; /* unterwegs, beim nächsten Mal */
    }
    for (i = 0; i < welt->daten->anzahl_lokarten; i++) {
        if (welt->daten->lokarten[i].ab_jahr <= welt->datum.jahr) {
            b.wert = i;
        }
    }
    b.art = EB_BEFEHL_ZUG_KAUFEN;
    b.x = (uint8_t)(alt.feld & 255);
    b.y = (uint8_t)(alt.feld >> 8);
    (void)eb_welt_befehl(welt, &b);
    b.art = EB_BEFEHL_ZUG_WAGEN;
    b.anzahl = alt.anzahl_wagen;
    memcpy(b.liste, alt.wagen, EB_MAX_WAGEN);
    (void)eb_welt_befehl(welt, &b);
    b.art = EB_BEFEHL_ZUG_FAHRPLAN;
    b.anzahl = alt.anzahl_halte;
    memcpy(b.liste, alt.halte, EB_MAX_HALTE);
    (void)eb_welt_befehl(welt, &b);
}

/* Darf an der Prüfsumme nichts ändern, muss aber auf jeder Plattform laufen */
static int bauen_und_zuruecknehmen(eb_welt *welt)
{
    const uint32_t vorher = eb_welt_pruefsumme(welt);
    const uint16_t feld = welt->bahnhoefe[welt->tick / 480 % EB_MAX_BAHNHOEFE].feld;
    eb_befehl b = {0};
    uint8_t gebaut = 0;

    b.tick = welt->tick;
    b.x = (uint8_t)(feld & 255);
    b.y = (uint8_t)(feld >> 8);
    b.firma = (uint8_t)(eb_karte_besitzer(&welt->karte, feld) - 1);
    b.laenge = 3;
    if (feld == 0) {
        return 1; /* Platz ist gerade frei */
    }
    for (b.richtung = 0; b.richtung < 8; b.richtung++) {
        b.nummer = gebaut;
        b.art = EB_BEFEHL_GLEIS;
        if (eb_welt_befehl(welt, &b) == EB_OK) {
            gebaut = 1;
        }
    }
    b.art = EB_BEFEHL_RUECKGAENGIG;
    return eb_welt_befehl(welt, &b) == (gebaut ? EB_OK : EB_NICHTS_ZU_TUN)
           && eb_welt_pruefsumme(welt) == vorher;
}

/* Firma 0 kauft in jedem Vierteljahr Aktien von Firma 2 und übernimmt sie,
   sobald sie die Mehrheit hat */
static void aktien_kaufen(eb_welt *welt)
{
    eb_befehl b = {0};

    b.tick = welt->tick;
    b.nummer = 2;
    b.art = EB_BEFEHL_UEBERNEHMEN;
    if (eb_welt_befehl(welt, &b) != EB_OK) {
        b.art = EB_BEFEHL_AKTIEN_KAUFEN;
        b.anzahl = 10;
        (void)eb_welt_befehl(welt, &b);
        b.nummer = 3;
        b.anzahl = 3;
        b.art = (welt->tick & 1024) != 0 ? EB_BEFEHL_AKTIEN_KAUFEN : EB_BEFEHL_AKTIEN_VERKAUFEN;
        (void)eb_welt_befehl(welt, &b);
    }
}

/* Zweites Spiel: Drei Computergegner spielen, die Firma 0 sieht zu. Einmal wird
   mitten in ihrer Wegsuche gespeichert und geladen. Drei Jahre vor
   Schluss ist das Geld des ersten weg, nach zwei Jahren ist er pleite, und
   Firma 0 übernimmt seine Strecken. In dieser Zeit kauft sie den zweiten auf. */
static int gegner_rechnen(uint32_t startwert, uint32_t ticks, uint32_t schritt)
{
    eb_welt *welt = eb_welt_anlegen(&speicher, (uint32_t)sizeof(speicher), startwert,
                                    &eb_pruefdaten);
    eb_befehl b = {0};
    uint8_t gespeichert = 0;

    if (welt == NULL || ticks < 4 * EB_TICKS_PRO_JAHR) {
        return welt != NULL;
    }
    b.art = EB_BEFEHL_GRUENDEN;
    (void)eb_welt_befehl(welt, &b);
    for (b.firma = 1; b.firma < EB_MAX_FIRMEN; b.firma++) {
        b.wert = b.firma;
        (void)eb_welt_befehl(welt, &b);
    }
    while (welt->tick < ticks) {
        if (!gespeichert && welt->tick > 2000 && eb_gegner_sucht(welt)) {
            gespeichert = 1;
            if (!speichern_und_laden(welt)) {
                return 0;
            }
        }
        if (welt->tick == ticks - 3 * EB_TICKS_PRO_JAHR) {
            welt->firmen[1].kasse = -9000000;
            welt->firmen[0].kasse = 9000000;
        }
        if (welt->tick > ticks - 3 * EB_TICKS_PRO_JAHR && welt->tick % 360 == 0) {
            aktien_kaufen(welt);
        }
        if (welt->tick == ticks - EB_TICKS_PRO_JAHR / 2) {
            b.tick = welt->tick;
            b.firma = 0;
            b.nummer = 1;
            b.art = EB_BEFEHL_UEBERNEHMEN;
            /* In langen Spielen hat ein anderer Gegner ihn oder die untätige
               Firma 0 manchmal schon gekauft */
            if (eb_welt_befehl(welt, &b) != EB_OK && !welt->firmen[1].uebernommen
                && !welt->firmen[0].uebernommen) {
                return 0;
            }
        }
        eb_welt_tick(welt);
        if (welt->tick % schritt == 0 || welt->tick == ticks) {
            ausgeben("gegner", welt);
        }
    }
    return gespeichert;
}

int main(int argc, char *argv[])
{
    const uint32_t startwert = argc > 1 ? (uint32_t)strtoul(argv[1], NULL, 10) : (uint32_t)1838;
    const uint32_t ticks = argc > 2 ? (uint32_t)strtoul(argv[2], NULL, 10) : (uint32_t)EB_PRUEF_TICKS;
    const uint32_t schritt = argc > 3 ? (uint32_t)strtoul(argv[3], NULL, 10) : EB_TICKS_PRO_JAHR;
    eb_welt *welt = eb_welt_anlegen(&speicher, (uint32_t)sizeof(speicher), startwert,
                                    &eb_pruefdaten);
    uint8_t i;

    if (welt == NULL || schritt == 0) {
        printf("FEHLER\n");
        return 1;
    }

    printf("regelstand %u\n", (unsigned)eb_kern_regelstand());
    printf("startwert %lu\n", (unsigned long)startwert);
    printf("rechnen 1000 %08lX\n", (unsigned long)rechenprobe(startwert));
    ausgeben("tick", welt);

    if (!pruefnetz_bauen(welt, 0)) {
        printf("FEHLER\n");
        return 1;
    }
    eb_zufall_start(&bauleiter, startwert + 1);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        baustelle[i] = welt->bahnhoefe[i * 24 + 5].feld;
    }
    while (welt->tick < ticks) {
        if (welt->tick % 10 == 0) {
            bauen(welt);
        }
        if (welt->tick % 100 == 50) {
            fahrplan_aendern(welt);
        }
        if (welt->tick % 240 == 70) {
            leihen(welt);
        }
        if (welt->tick % 120 == 30) {
            kreuzen(welt);
        }
        erneuern(welt);
        if (welt->tick % 4800 == 100 && !bauen_und_zuruecknehmen(welt)) {
            puts("FEHLER: Rueckgaengig stellt den alten Stand nicht her");
            return 1;
        }
        if (welt->tick == ticks / 2 && !speichern_und_laden(welt)) {
            printf("FEHLER\n");
            return 1;
        }
        eb_welt_tick(welt);
        if (welt->tick % schritt == 0 || welt->tick == ticks) {
            ausgeben("tick", welt);
        }
    }
    if (!gegner_rechnen(startwert, ticks, schritt)) {
        printf("FEHLER\n");
        return 1;
    }
    return 0;
}
