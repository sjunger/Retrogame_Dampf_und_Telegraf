/* Telegraf: Leitungen auf der Karte und wer an welcher Leitung hängt.

   Eine Leitung belegt Felder. Benachbarte Felder derselben Firma, auch
   schräg, gehören zur selben Leitung. Entlang eigener Gleise ist sie billig,
   querfeldein teurer. Der Besitzer des Feldes steht wie beim Gleis auf der
   Karte.

   Eine Stadt hängt am Draht, wenn eine Leitung ihr Einzugsgebiet mit einem
   eigenen Bahnhof in einer anderen Stadt verbindet. Dann kennt die Firma ihre
   Preise immer sofort, siehe eb_nachricht.h. Eine Änderung an den Leitungen
   gilt, sobald die Zeit weiterläuft, spätestens nach einem Tag. */
#ifndef EB_TELEGRAF_H
#define EB_TELEGRAF_H

#include <stdint.h>

#include "eb_welt.h"

/* 1 = Den Telegrafen gibt es schon */
uint8_t eb_telegraf_vorhanden(const eb_welt *welt);

/* Für EB_BEFEHL_LEITUNG und EB_BEFEHL_LEITUNG_ABRISS */
uint8_t eb_telegraf_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten);
void eb_telegraf_ausfuehren(eb_welt *welt, const eb_befehl *befehl);

/* Sucht alle Leitungen ab und trägt welt->draht_plan ein. Nötig, wenn sich
   Leitungen oder Bahnhöfe geändert haben. Befehle setzen dafür nur
   welt->draht_alt, der nächste Tick ruft es auf. */
void eb_telegraf_verbinden(eb_welt *welt);

#endif
