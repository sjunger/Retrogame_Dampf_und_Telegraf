/* Städte und Waren. Mengen zählen in Hundertsteln einer Wagenladung.

   Je Ware hat eine Stadt:
   - Angebot: hier erzeugt, wartet auf Abholung durch einen Zug
   - Vorrat:  für den Verbrauch in der Stadt und ihren Betrieben
   - Bedarf:  was sie bei voller Versorgung im Monat verbraucht
   - Preis:   aus Vorrat (mit eigenen Erzeugnissen) und Bedarf. Ohne Bedarf 0, dann kauft sie nichts.

   Einmal im Monat rechnet jede Stadt ab: verbrauchen, herstellen, wachsen.
   Die Städte sind über den Monat verteilt, höchstens eine je Tick. */
#ifndef EB_STADT_H
#define EB_STADT_H

#include <stdint.h>

#include "eb_welt.h"

#define EB_LADUNG 100 /* eine volle Wagenladung */

/* Setzt Betriebe und Anfangsvorräte. Orte und Einwohner stehen schon fest. */
void eb_stadt_anlegen(eb_welt *welt);

/* Rechnet die Stadt ab, die in diesem Tick an der Reihe ist */
void eb_stadt_tick(eb_welt *welt);

/* Stadt, deren Einzugsgebiet das Feld enthält, sonst EB_KEINE_STADT */
uint8_t eb_stadt_nahe(const eb_welt *welt, uint16_t feld);

/* Nimmt bis zu hoechstens aus dem Angebot. Ergebnis: die Menge */
uint8_t eb_stadt_abholen(eb_welt *welt, uint8_t stadt, uint8_t ware, uint8_t hoechstens);

/* Liefert in den Vorrat und passt den Preis an. Ergebnis 0: Die Stadt
   braucht diese Ware nicht, nichts geändert. */
uint8_t eb_stadt_liefern(eb_welt *welt, uint8_t stadt, uint8_t ware, uint8_t menge);

/* Taler je Wagenladung. Bei einem Monatsbedarf im Vorrat genau der Preis aus
   waren.txt, ohne Vorrat das Doppelte, mindestens ein Viertel. */
uint16_t eb_stadt_preis(uint16_t grundpreis, uint16_t vorrat, uint16_t bedarf);

#endif
