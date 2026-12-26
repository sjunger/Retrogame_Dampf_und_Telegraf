/* Pleite eines Gegners und Übernahme seiner Strecken.

   Ist ein Gegner pleite, verschwinden seine Züge und Schulden, seine Firma
   gibt es nicht mehr. Gleise, Bahnhöfe und Leitungen bleiben liegen, bis
   jemand das ganze Netz mit EB_BEFEHL_UEBERNEHMEN kauft.

   Mit mehr als der Hälfte der Aktien lässt sich auch eine Firma übernehmen,
   die noch fährt. Dann gehen Kasse, Züge, Anleihen und Aktien mit über. Das
   gilt für alle, auch für die Firma des Spielers. */
#ifndef EB_UEBERNAHME_H
#define EB_UEBERNAHME_H

#include <stdint.h>

#include "eb_welt.h"

/* Nach dem Jahresabschluss: löst Gegner auf, die pleite sind */
void eb_uebernahme_neujahr(eb_welt *welt);

/* 1 = Diese Firma gibt es nicht mehr, ihre Strecken sind zu haben */
uint8_t eb_uebernahme_moeglich(const eb_welt *welt, uint8_t firma);

/* Für EB_BEFEHL_UEBERNEHMEN, nummer = Firma, deren Strecken gekauft werden */
uint8_t eb_uebernahme_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten);
/* Ohne die Buchung, nur nach erfolgreicher Planung */
void eb_uebernahme_ausfuehren(eb_welt *welt, const eb_befehl *befehl);

#endif
