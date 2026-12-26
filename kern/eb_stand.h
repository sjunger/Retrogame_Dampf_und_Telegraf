/* Spielstand speichern und laden.

   Der Kern kennt keine Dateien. Er gibt die Bytes über eine Funktion aus und
   holt sie über eine Funktion, die die Plattform stellt. Das Format ist auf
   allen Plattformen Byte für Byte gleich:

     4 Byte  "EBSP"
     2 Byte  Fassung des Formats
     2 Byte  Regelstand
     4 Byte  Kennung der Spieldaten
     ...     alle Felder der Welt, Big Endian, die Karte gepackt
     4 Byte  CRC32 über alles davor

   Laden in zwei Schritten: Erst eb_stand_pruefen, dabei ändert sich nichts.
   Ist das Ergebnis EB_STAND_OK, die Datei wieder von vorn lesen und
   eb_stand_laden aufrufen. So bleibt bei einer beschädigten Datei das
   laufende Spiel erhalten, ohne dass zwei Welten in den Speicher passen
   müssen. */
#ifndef EB_STAND_H
#define EB_STAND_H

#include <stdint.h>

#include "eb_welt.h"

#define EB_STAND_OK 0
#define EB_STAND_FREMD 1        /* kein Spielstand */
#define EB_STAND_FASSUNG 2      /* von einer anderen Version des Spiels */
#define EB_STAND_ANDERE_DATEN 3 /* mit anderen Waren, Loks oder Kosten */
#define EB_STAND_BESCHAEDIGT 4
#define EB_STAND_SCHREIBFEHLER 5

/* Schreibt laenge Byte. Ergebnis 0 = Fehler, zum Beispiel Diskette voll */
typedef uint8_t (*eb_stand_schreiber)(void *wo, const uint8_t *daten, uint16_t laenge);

/* Liest bis zu laenge Byte. Ergebnis: wie viele es waren, 0 = Ende */
typedef uint16_t (*eb_stand_leser)(void *wo, uint8_t *daten, uint16_t laenge);

uint8_t eb_stand_speichern(const eb_welt *welt, eb_stand_schreiber schreiben, void *wo);

uint8_t eb_stand_pruefen(const eb_spieldaten *daten, eb_stand_leser lesen, void *wo);

/* Lädt in den Speicherblock der Welt. Er muss nicht angelegt sein. Bei jedem
   anderen Ergebnis als EB_STAND_OK ist sein Inhalt danach unbrauchbar. */
uint8_t eb_stand_laden(eb_welt *welt, const eb_spieldaten *daten, eb_stand_leser lesen, void *wo);

#endif
