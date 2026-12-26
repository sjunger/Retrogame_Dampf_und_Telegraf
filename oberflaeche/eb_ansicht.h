/* Kartenausschnitt, Maus und Leisten. Gemeinsam für alle Plattformen,
   enthält nichts über Farben, Fenster oder Hardware. */
#ifndef EB_ANSICHT_H
#define EB_ANSICHT_H

#include <stdint.h>

#include "eb_text.h"

#define EB_KACHEL 16      /* Punkte je Feld in der größten Stufe */
#define EB_LEISTE_HOEHE 13 /* oben und unten */

/* Ergebnis eines Mausklicks */
#define EB_AKTION_KEINE 0
#define EB_AKTION_SPRACHE 1

typedef struct {
    int16_t breite; /* Bildschirm in Punkten */
    int16_t hoehe;
    int16_t karte_x; /* linker oberer Punkt des Ausschnitts auf der Karte */
    int16_t karte_y;
    int16_t maus_x;
    int16_t maus_y;
    uint8_t stufe; /* Punkte je Feld als Zweierpotenz: 4, 3 oder 2 (16, 8, 4) */
    uint8_t zieht; /* 1, solange die Karte mit der Maus verschoben wird */
} eb_ansicht;

#define EB_STUFE_NAH 4
#define EB_STUFE_WEIT 2

/* Beginnt in der Mitte der Karte, Maus in der Mitte des Bildschirms */
void eb_ansicht_start(eb_ansicht *a, int16_t breite, int16_t hoehe);

/* Verschiebt den Ausschnitt, höchstens bis zum Kartenrand */
void eb_ansicht_schieben(eb_ansicht *a, int16_t dx, int16_t dy);

/* Eine Stufe näher (1) oder weiter weg (0). Was unter der Maus liegt, bleibt
   dort. Ist sie nicht über der Karte, gilt die Bildmitte. */
void eb_ansicht_zoom(eb_ansicht *a, uint8_t naeher);

/* Holt ein Feld in die Bildmitte, soweit der Kartenrand es zulässt */
void eb_ansicht_zentrieren(eb_ansicht *a, uint8_t feld_x, uint8_t feld_y);

/* Karte mit der Maus greifen (1), wenn sie über der Karte ist, oder loslassen (0) */
void eb_ansicht_ziehen(eb_ansicht *a, uint8_t gedrueckt);

/* Maus steht jetzt bei x, y. Verschiebt die Karte, wenn sie gezogen wird. */
void eb_ansicht_maus(eb_ansicht *a, int16_t x, int16_t y);

/* Linke Maustaste gedrückt (1) oder losgelassen (0). Ergebnis: EB_AKTION_... */
uint8_t eb_ansicht_taste(eb_ansicht *a, const eb_texte *texte, uint8_t gedrueckt);

/* Feld unter der Maus. Ergebnis 0, wenn die Maus nicht über der Karte ist. */
uint8_t eb_ansicht_feld(const eb_ansicht *a, uint8_t *feld_x, uint8_t *feld_y);

/* Linker Rand des Knopfs zum Sprachwechsel, er reicht bis zum rechten Bildrand */
int16_t eb_ansicht_sprachknopf(const eb_ansicht *a, const eb_texte *texte);

#endif
