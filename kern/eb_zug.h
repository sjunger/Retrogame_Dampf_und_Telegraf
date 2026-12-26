/* Züge: kaufen, Wagen und Fahrplan ändern, fahren.

   Bahnhöfe und Ausweichstellen sind Halteplätze, dort haben beliebig viele
   Züge Platz und können sich begegnen. Dazwischen ist die Strecke
   eingleisig: Ein Zug fährt erst los, wenn der ganze Weg bis zum nächsten
   Halteplatz frei ist, und belegt ihn dann. Jedes Feld wird frei, sobald er
   es verlassen hat. Weil ein wartender Zug nie Strecke belegt, können sich
   Züge nicht gegenseitig festfahren. */
#ifndef EB_ZUG_H
#define EB_ZUG_H

#include <stdint.h>

#include "eb_welt.h"

/* Wie eb_bau_planen und eb_bau_ausfuehren, für die Zugbefehle. Negative
   Kosten sind eine Gutschrift. */
uint8_t eb_zug_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten);
void eb_zug_ausfuehren(eb_welt *welt, const eb_befehl *befehl);

/* Setzt einen Platz in der Zugliste auf "frei" */
void eb_zug_leeren(eb_zug *zug);

/* Nur für Züge mit schwanz: in die Liste ihrer Weiche eintragen, zum Beispiel nach
   dem Laden, und wieder herausnehmen, bevor es den Zug nicht mehr gibt */
void eb_zug_anhaengen(eb_welt *welt, uint8_t nummer);
void eb_zug_abhaengen(eb_welt *welt, uint8_t nummer);

/* Steht ein Zug auf dem Halteplatz oder ist er dorthin unterwegs? */
uint8_t eb_zug_am_halteplatz(const eb_welt *welt, uint16_t feld);

/* Steht der Bahnhof in einem Fahrplan? */
uint8_t eb_zug_faehrt_an(const eb_welt *welt, uint8_t bahnhof);

/* Tempo in km/h mit dieser Last (Tonnen), wenn es um stufen Höhenstufen
   aufwärts geht */
uint8_t eb_zug_tempo(const eb_spieldaten *daten, const eb_lokart *lok, uint16_t last,
                     uint8_t stufen);

/* Alle Züge einen Tick weiter */
void eb_zug_tick(eb_welt *welt);

/* So viele Züge darf die Firma haben. Firma 0 ist der Spieler: Er bekommt,
   was die gegründeten Gegner übrig lassen. */
uint8_t eb_zug_hoechstens(const eb_welt *welt, uint8_t firma);

#endif
