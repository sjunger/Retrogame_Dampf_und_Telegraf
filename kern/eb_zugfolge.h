/* Zugfolge auf Strecken mit Telegraf.

   Ohne Telegraf fährt zwischen zwei Halteplätzen nur ein Zug. Liegt auf dem
   ganzen Abschnitt eine Leitung, darf ein zweiter hinterher, sobald der erste
   weit genug weg ist, ein dritter hinter dem zweiten und so weiter. Alle haben
   denselben Weg und dasselbe Ende. Die Felder bleiben belegt, bis der letzte
   durch ist: Deshalb kommt nie einer entgegen oder von der Seite.

   In einer eigenen Datei, damit die Fahrschleife in eb_zug.c auf dem 68000
   schnell bleibt. */
#ifndef EB_ZUGFOLGE_H
#define EB_ZUGFOLGE_H

#include <stdint.h>

#include "eb_welt.h"

/* Der Zug will in Richtung ab los. Bis feld ist der Weg für ihn belegt, dort
   fährt schon ein anderer. Ergebnis 1: Er darf ihm folgen. */
uint8_t eb_zugfolge_beginnen(eb_welt *welt, eb_zug *zug, uint8_t ab, uint16_t feld,
                             uint8_t richtung, uint8_t bahnhof, uint16_t ziel);

/* Der Zug verlässt sein Feld */
void eb_zugfolge_weiter(eb_welt *welt, eb_zug *zug);

/* 1 = Er muss warten, bis der vordere weiter weg ist */
uint8_t eb_zugfolge_zu_dicht(const eb_welt *welt, const eb_zug *zug);

/* Am Ende des Abschnitts */
void eb_zugfolge_beenden(eb_welt *welt, eb_zug *zug);

#endif
