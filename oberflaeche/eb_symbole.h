/* Kleine Zeichen für Betriebe, 7 x 7 Punkte, in den 16 Farben aus eb_kacheln.h */
#ifndef EB_SYMBOLE_H
#define EB_SYMBOLE_H

#include <stdint.h>

#define EB_SYMBOL_SEITE 7

/* 7 Zeilen, Bit 6 ist der linke Punkt. Reihenfolge wie in daten/spiel/betriebe.txt,
   für weitere Betriebe gibt es ein gemeinsames Zeichen. */
const uint8_t *eb_symbol_betrieb(uint8_t nummer);

/* Werkzeuge der Bauleiste, 11 x 11 Punkte, Bit 10 ist der linke Punkt.
   Reihenfolge wie EB_WERKZEUG_..., danach "Rückgängig", "Züge", "Bank",
   "Overlays" und "Menü" */
#define EB_WERKZEUGBILD_SEITE 11
const uint16_t *eb_symbol_werkzeug(uint8_t nummer);

#endif
