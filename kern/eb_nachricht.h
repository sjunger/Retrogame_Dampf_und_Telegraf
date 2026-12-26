/* Kenntnisstand: Jede Firma kennt die Preise einer Stadt nur so aktuell wie
   die letzte Nachricht von dort. Angebot und Bedarf sind immer bekannt.

   Nachrichten bringen
   - ein eigener Zug: Er nimmt bei der Abfahrt die Preise der Stadt mit und
     gibt sie am nächsten Halt in einer anderen Stadt ab.
   - die Postkutsche: Sie fährt zum nächsten eigenen Bahnhof in einer anderen
     Stadt. Kommt sie an, fährt die nächste los.

   Hängt die Stadt am Draht, sind ihre Preise immer aktuell, siehe
   eb_telegraf.h.

   Der Bahnhof der Stadt selbst zählt für die Kutsche nur, wenn die Firma
   keinen anderen hat. Sonst wären die Preise dort ohne Telegraf immer frisch.

   Oberfläche und Gegner fragen nur hier nach Preisen, nie bei der Stadt. */
#ifndef EB_NACHRICHT_H
#define EB_NACHRICHT_H

#include <stdint.h>

#include "eb_welt.h"

/* Neues Spiel: Keine Firma weiß etwas, keine Kutsche ist unterwegs */
void eb_nachricht_anlegen(eb_welt *welt);

/* Bei der Gründung kennt die Firma alle Preise vom selben Tag */
void eb_nachricht_gruenden(eb_welt *welt, uint8_t firma);

/* Rechnet welt->kutsche_tage der Firma neu aus. Nötig, wenn ein Bahnhof
   entstanden oder verschwunden oder ein Spielstand geladen ist. */
void eb_nachricht_wege(eb_welt *welt, uint8_t firma);

/* Je Tick eine Firma: Kutschen ankommen und abfahren lassen */
void eb_nachricht_tick(eb_welt *welt);

/* Der Zug steht im Bahnhof dieser Stadt oder EB_KEINE_STADT */
void eb_nachricht_abliefern(eb_welt *welt, eb_zug *zug, uint8_t stadt);
void eb_nachricht_mitnehmen(const eb_welt *welt, eb_zug *zug, uint8_t stadt);

/* Was die Firma weiß: Taler je Wagenladung und wie viele Tage das her ist */
uint16_t eb_nachricht_preis(const eb_welt *welt, uint8_t firma, uint8_t stadt, uint8_t ware);
uint16_t eb_nachricht_alter(const eb_welt *welt, uint8_t firma, uint8_t stadt);

#endif
