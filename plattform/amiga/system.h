/* Übernimmt die Amiga-Hardware und gibt sie wieder frei. */
#ifndef EB_AMIGA_SYSTEM_H
#define EB_AMIGA_SYSTEM_H

#include <hardware/cia.h>
#include <hardware/custom.h>
#include <stdint.h>

#include "eb_steuerung.h"

#define HARDWARE (*(volatile struct Custom *)0xDFF000)
#define CIA_A (*(volatile struct CIA *)0xBFE001)

/* So viel Chip-RAM am Stück holt sich die Fassung mit 256 Farben beim Start.
   Das Startprogramm sieht vorher nach, leinwand_amiga.c prüft die Zahl */
#define EB_AGA_CHIP_RAM (430L * 1024)

/* Tastencodes des Amiga */
#define TASTE_L 0x28
#define TASTE_ESC 0x45
#define TASTE_HOCH 0x4C
#define TASTE_RUNTER 0x4D
#define TASTE_RECHTS 0x4E
#define TASTE_LINKS 0x4F

/* Ergebnis 1 = Hardware übernommen. Danach keine Aufrufe des Betriebssystems. */
uint8_t eb_system_uebernehmen(void);
void eb_system_freigeben(void);

/* Schaltet das Betriebssystem für Dateizugriffe ein (1) und wieder ab (0) */
void eb_system_dateien(uint8_t an);

/* Wartet auf den nächsten Bildanfang */
void eb_system_bildanfang(void);

/* Zählt Bilder des Monitors, 50 pro Sekunde, auch ohne Betriebssystem */
uint32_t eb_system_zaehler(void);

/* Aktuelle Rasterzeile, 0 bis 312 */
uint16_t eb_system_rasterzeile(void);

/* Holt ein Byte von der Tastatur. Bit 0 = losgelassen, darüber der Tastencode.
   Ergebnis 0 = keins da */
uint8_t eb_system_taste(uint8_t *code);

void eb_system_eingabe(eb_eingabe *e); /* nur für die Testkarte */

#endif
