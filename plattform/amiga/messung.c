/* Misst Bildrate und Speicher und schreibt sie nach messung.txt. Benutzt
   denselben Bildaufbau wie das Spiel. Im Emulator wird auch die Bedienung
   geprüft und der Emulator am Ende beendet. Auf echten Geräten entfällt das. */
#include <exec/memory.h>
#include <hardware/intbits.h>
#include <proto/exec.h>
#include <stdio.h>
#include <string.h>

#include "anzeige.h"
#include "testbild.h"
#include "eb_pruefdaten.h"
#include "eb_steuerung.h"
#include "eb_welt.h"
#include "pruefnetz.h"
#include "system.h"

#define BILDER 250
#define TICKS 1000
#define EINHEIT 20000
#define UHR eb_system_zaehler
#define BILDZEILEN 313

typedef struct {
    const char *name;
    int16_t dx, dy; /* Punkte je Bild */
    uint32_t dauer; /* in Monitorbildern */
    uint16_t zeilen_mittel, zeilen_max;
} fahrt;

static fahrt fahrten[] = {
    {"waagerecht 4", 4, 0, 0, 0, 0}, {"senkrecht 4", 0, 4, 0, 0, 0},
    {"schraeg 4", -4, -4, 0, 0, 0},  {"schraeg 8", 8, 8, 0, 0, 0},
    {"schraeg 16", -16, -16, 0, 0, 0}};
#define FAHRTEN (sizeof(fahrten) / sizeof(fahrten[0]))

static eb_welt speicher;

/* Schnittstelle zum Emulator (UAE), auf echten Geräten nicht vorhanden */
typedef uint32_t (*uae_funktion)(uint32_t, ...);
static uae_funktion uae;

/* Vor der Übernahme der Hardware aufrufen */
static void uae_suchen(void)
{
    struct Library *quelle = OpenResource((CONST_STRPTR) "uae.resource");

    if (quelle != NULL) {
        register struct Library *a6 __asm("a6") = quelle;
        register const char *a0 __asm("a0") = "uaelib_demux";
        register uint32_t d0 __asm("d0");

        __asm volatile("jsr -6(%%a6)" : "=r"(d0), "+r"(a0) : "r"(a6) : "d1", "a1", "cc", "memory");
        uae = (uae_funktion)d0;
    }
}

static void uae_befehl(const char *befehl)
{
    static char antwort[64];

    uae(82, (uint32_t)-1, befehl, (uint32_t)strlen(befehl) + 1, antwort,
        (uint32_t)sizeof(antwort));
}

static eb_steuerung steuerung;
static eb_eingabe eingabe = {0, 0, 0, 0, 0, 0, 0, 0, 0};

/* Lässt den Emulator etwas eingeben und die Steuerung 10 Bilder lang laufen */
static void eingeben(const char *befehl)
{
    uint8_t i;

    uae_befehl(befehl);
    for (i = 0; i < 10; i++) {
        eb_system_bildanfang();
        eb_system_eingabe(&eingabe);
        eb_steuerung_schritt(&steuerung, &eingabe, 1);
    }
}

/* Bedient die echte Steuerung des Spiels mit Tasten und Maus aus dem Emulator.
   Ergebnis: je bestandener Prüfung ein Bit, alles richtig = 63 */
#define BEDIENUNG_ALLES 63
static uint8_t bedienung_pruefen(void)
{
    const eb_ansicht *a = &steuerung.ansicht;
    int16_t x, y, maus_x;
    uint8_t gut = 0;

    x = a->karte_x;
    eingeben("KEY_RAW_DOWN 0x4E"); /* Pfeil rechts */
    if (a->karte_x > x) {
        gut |= 1;
    }
    eingeben("KEY_RAW_UP 0x4E");
    x = a->karte_x;
    eingeben("KEY_RAW_DOWN 0x28"); /* L */
    if (steuerung.englisch && a->karte_x == x) {
        gut |= 2;
    }
    eingeben("KEY_RAW_UP 0x28");

    y = a->karte_y;
    maus_x = a->maus_x;
    eingeben("MOUSE1_HORIZ 20"); /* ohne Knopf nur der Zeiger, bis zum Rand */
    if (a->maus_x > maus_x && a->karte_x == x && a->karte_y == y) {
        gut |= 4;
    }
    eingeben("JOY1_FIRE_BUTTON 1");
    eingeben("MOUSE1_HORIZ -20"); /* mit Knopf folgt die Karte */
    if (a->zieht && a->karte_x > x) {
        gut |= 8;
    }
    eingeben("JOY1_FIRE_BUTTON 0");
    x = a->karte_x;
    maus_x = a->maus_x;
    eingeben("MOUSE1_HORIZ 20"); /* losgelassen: wieder nur der Zeiger */
    if (!a->zieht && a->maus_x > maus_x && a->karte_x == x && steuerung.laeuft) {
        gut |= 16;
    }
    eingeben("KEY_RAW_DOWN 0x45"); /* Esc */
    if (!steuerung.laeuft) {
        gut |= 32;
    }
    eingeben("KEY_RAW_UP 0x45");
    return gut;
}

static void messen(fahrt *f, eb_ansicht *a, const eb_texte *texte)
{
    uint32_t summe = 0;
    uint32_t anfang;
    uint16_t i;

    eb_bild_zeichnen(a, texte, &speicher.karte);
    eb_system_bildanfang();
    eb_bild_zeiger();
    anfang = eb_system_zaehler();
    for (i = 0; i < BILDER; i++) {
        uint32_t zeilen;

        /* Merker löschen: Ist er danach gesetzt, hat ein neues Bild begonnen */
        HARDWARE.intreq = INTF_VERTB;
        eb_ansicht_schieben(a, f->dx, f->dy);
        eb_bild_zeichnen(a, texte, &speicher.karte);
        zeilen = eb_system_rasterzeile();
        if ((HARDWARE.intreqr & INTF_VERTB) != 0) {
            zeilen = eb_system_rasterzeile() + BILDZEILEN;
        }
        summe += zeilen;
        if (zeilen > f->zeilen_max) {
            f->zeilen_max = (uint16_t)zeilen;
        }
        eb_system_bildanfang();
        eb_bild_zeiger();
    }
    f->dauer = eb_system_zaehler() - anfang;
    f->zeilen_mittel = (uint16_t)(summe / BILDER);
}

/* 64 Züge mit der schnellsten Lok im großen Prüfnetz. Uhr in Einheiten von
   EINHEIT Mikrosekunden. */
#define GEGNER_TICKS 1600
static uint32_t tick_mittel, tick_max, tick_umbau;
static uint32_t gegner_mittel, gegner_max;
static uint8_t netz_gebaut;

/* Wegsuche der Gegner auf der freien Karte */
static eb_wegsuche suche;
static uint32_t suche_felder, suche_dauer, suche_start;
static uint8_t suche_gut;

static void simulation_messen(void)
{
    uint32_t vorher, dauer, summe = 0;
    uint16_t i;

    vorher = UHR();
    suche_gut = (uint8_t)(pruefnetz_wege(&speicher, &suche, &suche_felder) == PRUEFNETZ_WEGE);
    suche_dauer = (UHR() - vorher) * EINHEIT;
    /* Der Beginn einer Suche leert das Fenster und passt nicht in Portionen */
    vorher = UHR();
    for (i = 0; i < PRUEFNETZ_SUCHEN; i++) {
        eb_wegsuche_start(&suche, &speicher, 0, eb_karte_feld(100, 80), eb_karte_feld(140, 110));
    }
    suche_start = (UHR() - vorher) * EINHEIT;

    speicher.datum.jahr = 1900;
    netz_gebaut = (uint8_t)pruefnetz_bauen(&speicher, 4);
    /* Anlaufen lassen, dabei werden alle Wege einmal gesucht */
    for (i = 0; i < 1000; i++) {
        eb_welt_tick(&speicher);
    }
    for (i = 0; i < TICKS; i++) {
        vorher = UHR();
        eb_welt_tick(&speicher);
        dauer = UHR() - vorher;
        summe += dauer;
        if (dauer > tick_max) {
            tick_max = dauer;
        }
    }
    tick_mittel = summe * EINHEIT / TICKS;
    tick_max *= EINHEIT;

    /* Ein neues Gleis macht alle Wege ungültig, der nächste Tag rechnet neu */
    pruefnetz_befehl(&speicher, 0, EB_BEFEHL_GLEIS, 5, 10, 0, 1);
    for (i = 0; i < 40; i++) {
        vorher = UHR();
        eb_welt_tick(&speicher);
        dauer = UHR() - vorher;
        if (dauer > tick_umbau) {
            tick_umbau = dauer;
        }
    }
    tick_umbau *= EINHEIT;

    /* Zuletzt mit einem Gegner, der plant, Wege sucht und baut */
    netz_gebaut = (uint8_t)(netz_gebaut && pruefnetz_gegner(&speicher));
    summe = 0;
    for (i = 0; i < GEGNER_TICKS; i++) {
        vorher = UHR();
        eb_welt_tick(&speicher);
        dauer = UHR() - vorher;
        summe += dauer;
        if (dauer > gegner_max) {
            gegner_max = dauer;
        }
    }
    gegner_mittel = summe * EINHEIT / GEGNER_TICKS;
    gegner_max *= EINHEIT;
}

int main(void)
{
    eb_ansicht ansicht;
    eb_texte texte;
    uint32_t chip_vorher, rest_vorher, start;
    uint32_t aufbau;
    FILE *datei;
    uint16_t i;
    uint8_t bedienung = 0;

    uae_suchen();
    start = eb_system_zaehler();
    if (eb_welt_anlegen(&speicher, (uint32_t)sizeof(speicher), 1838, &eb_pruefdaten) == NULL
        || !eb_texte_oeffnen(&texte, eb_texte_de, EB_TEXTE_DE_GROESSE)
        || !eb_steuerung_start(&steuerung, EB_BILD_BREITE, EB_BILD_HOEHE)) {
        return 20;
    }
    aufbau = eb_system_zaehler() - start;
    chip_vorher = AvailMem(MEMF_CHIP);
    rest_vorher = AvailMem(MEMF_FAST);
    if (!eb_bild_anfordern()) {
        printf("FEHLER: zu wenig Chip-RAM, frei %lu\n", (unsigned long)chip_vorher);
    } else if (eb_system_uebernehmen()) {
        eb_ansicht_start(&ansicht, EB_BILD_BREITE, EB_BILD_HOEHE);
        eb_bild_start();
        eb_ansicht_schieben(&ansicht, (int16_t)((62 - 128) * 16), (int16_t)((50 - 96) * 16));
        for (i = 0; i < FAHRTEN; i++) {
            messen(&fahrten[i], &ansicht, &texte);
        }
        /* Noch ein Bild auf Englisch, Maus mit gedrückter Taste */
        eb_texte_oeffnen(&texte, eb_texte_en, EB_TEXTE_EN_GROESSE);
        eb_bild_leisten_neu();
        eb_ansicht_taste(&ansicht, &texte, 1);
        eb_ansicht_maus(&ansicht, 61, 73);
        eb_bild_zeichnen(&ansicht, &texte, &speicher.karte);
        eb_system_bildanfang();
        eb_bild_zeiger();
        for (i = 0; i < 100; i++) {
            eb_system_bildanfang();
        }
        if (uae != 0) {
            bedienung = bedienung_pruefen();
        }
        simulation_messen();
        eb_system_freigeben();
        eb_bild_freigeben();

        datei = fopen("messung.txt", "w");
        if (datei != NULL) {
            fprintf(datei, "Bitplanes: %d\n", EB_EBENEN);
            fprintf(datei, "Karte erzeugen: %lu ms\n", (unsigned long)aufbau * 20);
            fprintf(datei, "Grafikspeicher (Chip-RAM): %lu Byte\n",
                    (unsigned long)eb_bild_speicher());
            fprintf(datei, "Chip-RAM frei davor: %lu Byte\n", (unsigned long)chip_vorher);
            fprintf(datei, "Anderes RAM frei davor: %lu Byte\n", (unsigned long)rest_vorher);
            fprintf(datei, "Programm liegt bei %06lX, Karte bei %06lX\n",
                    (unsigned long)&eb_bild_zeichnen, (unsigned long)&speicher);
            for (i = 0; i < FAHRTEN; i++) {
                const fahrt *f = &fahrten[i];

                fprintf(datei, "%s: %lu Bilder/s, Rechenzeit %u%% im Mittel, %u%% hoechstens\n",
                        f->name, (unsigned long)(BILDER * 50UL / f->dauer),
                        (unsigned)(f->zeilen_mittel * 100UL / BILDZEILEN),
                        (unsigned)(f->zeilen_max * 100UL / BILDZEILEN));
            }
            if (uae != 0) {
                fprintf(datei, "Bedienung: %s (%u)\n",
                        bedienung == BEDIENUNG_ALLES ? "in Ordnung" : "FEHLER",
                        (unsigned)bedienung);
            }
            fprintf(datei, "Simulation: %lu Mikrosekunden je Tick\n", (unsigned long)tick_mittel);
            fprintf(datei, "Wegsuche: %lu Mikrosekunden je Feld, %lu Felder je Weg, Beginn %lu ms, Wege: %s\n",
                           (unsigned long)((suche_dauer - suche_start) / suche_felder),
                           (unsigned long)(suche_felder / PRUEFNETZ_SUCHEN),
                           (unsigned long)(suche_start / PRUEFNETZ_SUCHEN / 1000),
                           suche_gut ? "in Ordnung" : "FEHLER");
            fprintf(datei, "Mit Gegner: %lu Mikrosekunden je Tick, laengster %lu ms\n",
                   (unsigned long)gegner_mittel, (unsigned long)(gegner_max / 1000));
            fprintf(datei, "Laengster Tick: %lu ms, nach einem Umbau: %lu ms, Pruefnetz: %s\n",
                    (unsigned long)(tick_max / 1000), (unsigned long)(tick_umbau / 1000),
                    netz_gebaut ? "in Ordnung" : "FEHLER");
            fprintf(datei, "fertig\n");
            fclose(datei);
        }
    }
    if (uae != 0) {
        uae(13);
    }
    return 0;
}
