/* Felder, die sich zwei Firmen teilen.

   Ein Feld mit Gleis oder Telegrafenleitung gehört einer Firma. Eine andere
   darf es mit eigenem Gleis oder eigener Leitung gerade überqueren, wenn dort
   weder Weiche noch Gleisende noch Halteplatz ist. Umsteigen auf das fremde
   Gleis geht nicht: Züge fahren immer geradeaus weiter.

   Auf der Karte steht dann EB_KREUZUNG als Besitzer, wem was gehört, steht in
   welt->kreuzungen. Alle Funktionen hier gelten auch für gewöhnliche Felder.
   firma ist die Firmennummer ohne + 1. */
#ifndef EB_KREUZUNG_H
#define EB_KREUZUNG_H

#include <stdint.h>

#include "eb_welt.h"

/* Gleise dieser Firma auf dem Feld, je Richtung ein Bit */
uint8_t eb_kreuzung_gleise(const eb_welt *welt, uint16_t feld, uint8_t firma);

/* Wem gehört das Gleisstück, das von hier in diese Richtung führt?
   Firmennummer + 1, 0 = dort liegt keins */
uint8_t eb_kreuzung_besitzer(const eb_welt *welt, uint16_t feld, uint8_t richtung);

/* 1 = Die Firma hat hier eine Leitung */
uint8_t eb_kreuzung_leitung(const eb_welt *welt, uint16_t feld, uint8_t firma);

/* 1 = Das Feld gehört nicht oder nicht allein dieser Firma. Freie Felder: 0 */
uint8_t eb_kreuzung_fremd(const eb_welt *welt, uint16_t feld, uint8_t firma);

/* Prüft für Bau von Gleis oder Leitung alle fremden Felder auf dem Weg.
   Ergebnis EB_OK oder der Grund der Ablehnung */
uint8_t eb_kreuzung_pruefen(const eb_welt *welt, const eb_befehl *befehl);

/* Setzen (an = 1) und Entfernen. Trägt Besitzer und Kreuzung passend ein. Die
   Regeln müssen vorher geprüft sein. */
void eb_kreuzung_gleis_setzen(eb_welt *welt, uint16_t feld, uint8_t firma, uint8_t gleise,
                              uint8_t an);
void eb_kreuzung_leitung_setzen(eb_welt *welt, uint16_t feld, uint8_t firma, uint8_t an);

/* Alles Gleis und alle Leitungen der Firma von gehören jetzt nach. Danach
   muss das Streckennetz neu aufgebaut werden. */
void eb_kreuzung_uebertragen(eb_welt *welt, uint8_t von, uint8_t nach);

/* Nach dem Laden: Passen Liste und Karte zusammen? */
uint8_t eb_kreuzung_gueltig(const eb_welt *welt);

#endif
