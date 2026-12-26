/* Szenario: Aufgaben in drei Etappen und geschichtliche Ereignisse. Beides
   steht in daten/karte/szenario.txt. Ohne den Befehl EB_BEFEHL_SZENARIO ist es
   ein freies Spiel, dann geschieht hier nichts.

   Eine Aufgabe ist erledigt, sobald sie einmal erfüllt war. Geprüft wird jeden
   Monat und zum letzten Mal am 1. Januar, an dem ihre Etappe endet. */
#ifndef EB_SZENARIO_H
#define EB_SZENARIO_H

#include <stdint.h>

#include "eb_welt.h"

#define EB_KEIN_EREIGNIS 255

void eb_szenario_anlegen(eb_welt *welt);

/* Für EB_BEFEHL_SZENARIO */
uint8_t eb_szenario_planen(const eb_welt *welt);
void eb_szenario_beginnen(eb_welt *welt, uint8_t firma);

/* Zum 1. Januar: Neue Betriebe entstehen */
void eb_szenario_ereignisse(eb_welt *welt);

/* Diese Stufe der Konjunktur gibt die Geschichte vor, sonst EB_KEINE_VORGABE */
uint8_t eb_szenario_konjunktur(const eb_welt *welt);

/* Zum 1. Januar, wenn Werte und Plätze feststehen */
void eb_szenario_neujahr(eb_welt *welt);

/* Jeden Tick, prüft einmal im Monat */
void eb_szenario_tick(eb_welt *welt);

/* An diesem 1. Januar steht das Ergebnis des Spiels fest */
uint16_t eb_szenario_zieljahr(const eb_welt *welt);

/* Endet an diesem 1. Januar eine Etappe? */
uint8_t eb_szenario_etappenende(const eb_welt *welt);

/* Ereignis, das die Zeitung vom 1. Januar dieses Jahres meldet */
uint8_t eb_szenario_ereignis(const eb_welt *welt);

/* Wie weit ist die Aufgabe? Städte, Taler oder 0 und 1 */
int32_t eb_szenario_stand(eb_welt *welt, uint8_t aufgabe);

/* Punkte für alles, was erledigt ist, und was es höchstens gibt */
uint16_t eb_szenario_punkte(const eb_welt *welt);
uint16_t eb_szenario_punkte_alle(const eb_szenario *szenario);

/* Nach dem Laden: Sind die Werte erlaubt? */
uint8_t eb_szenario_gueltig(const eb_welt *welt);

#endif
