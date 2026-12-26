/* Misst die Rechenzeit der Simulation. Bild und Bedienung prüft spieltest.c. */
#include <mint/osbind.h>
#include <stdio.h>

#include "eb_pruefdaten.h"
#include "eb_welt.h"
#include "pruefnetz.h"
#include "leinwand_sw.h"
#include "system.h"

#define TICKS 1000
#define EINHEIT 5000
#define UHR eb_system_uhr

static eb_welt speicher;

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
    const uint32_t frei = (uint32_t)Malloc(-1L);
    uint32_t ram;

    if (eb_welt_anlegen(&speicher, (uint32_t)sizeof(speicher), 1838, &eb_pruefdaten) == NULL
        || !eb_system_uebernehmen()) {
        return 1;
    }
    ram = *(volatile uint32_t *)0x42E; /* Ende des Speichers laut Betriebssystem */
    simulation_messen();
    eb_system_freigeben();

    printf("\r\nSpeicher des Geraets: %lu Byte\r\n", (unsigned long)ram);
    printf("Neben dem Programm frei: %lu Byte\r\n", (unsigned long)frei);
    printf("Simulation: %lu Mikrosekunden je Tick\r\n", (unsigned long)tick_mittel);
    printf("Wegsuche: %lu Mikrosekunden je Feld, %lu Felder je Weg, Beginn %lu ms, Wege: %s\r\n",
           (unsigned long)((suche_dauer - suche_start) / suche_felder),
           (unsigned long)(suche_felder / PRUEFNETZ_SUCHEN),
           (unsigned long)(suche_start / PRUEFNETZ_SUCHEN / 1000),
           suche_gut ? "in Ordnung" : "FEHLER");
    printf("Mit Gegner: %lu Mikrosekunden je Tick, laengster %lu ms\r\n",
           (unsigned long)gegner_mittel, (unsigned long)(gegner_max / 1000));
    printf("Laengster Tick: %lu ms, nach einem Umbau: %lu ms, Pruefnetz: %s\r\n",
           (unsigned long)(tick_max / 1000), (unsigned long)(tick_umbau / 1000),
           netz_gebaut ? "in Ordnung" : "FEHLER");
    printf("Muster fuer Schwarzweiss: %s\r\n", eb_sw_pruefen() ? "in Ordnung" : "FEHLER");
    printf("fertig\r\n");
    return 0;
}
