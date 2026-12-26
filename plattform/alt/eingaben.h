/* Warteschlange für Eingaben. Die Interrupts von Maus und Tastatur füllen sie,
   das Spiel leert sie einmal je Bild. */
#ifndef EB_EINGABEN_H
#define EB_EINGABEN_H

#include <stdint.h>

#include "ablauf.h"

/* Für die Interrupts */
void eb_eingaben_maus(int16_t dx, int16_t dy);
/* Bit 1 links, Bit 0 rechts. Ergebnis 0 = kein Platz, später noch einmal melden */
uint8_t eb_eingaben_knoepfe(uint8_t knoepfe);
void eb_eingaben_pfeil(uint8_t pfeil, uint8_t gedrueckt); /* EB_PFEIL_... */
void eb_eingaben_taste(uint8_t taste);                    /* EB_TASTE_... */

/* Für das Spiel. Ergebnis 0 = es gibt nichts Neues */
uint8_t eb_eingaben_holen(eb_handgriff *e);
uint8_t eb_eingaben_da(void);
uint8_t eb_eingaben_pfeile(void);
/* Vergisst Klicks und Tasten, die während eines Dateizugriffs kamen. Bewegungen
   und losgelassene Maustasten bleiben. */
void eb_eingaben_verwerfen(void);

#endif
