/* Börse: Aktien, Kurse und Dividenden.

   Jede Firma hat 100 Aktien. Was keiner Firma gehört, ist frei zu haben. Der
   Kurs folgt einmal im Monat dem Firmenwert. Je weniger Aktien frei sind,
   desto teurer ist die nächste. Kurse stehen in jeder Zeitung, deshalb kennen
   alle Firmen sie sofort, anders als die Preise der Städte.

   Wer mehr als die Hälfte hat, darf die Firma übernehmen (eb_uebernahme.h).
   Eigene Aktien schützen davor, mehr als die Hälfte ist nicht erlaubt. */
#ifndef EB_BOERSE_H
#define EB_BOERSE_H

#include <stdint.h>

#include "eb_welt.h"

/* Zum 1. Januar, nach eb_geld_jahreswechsel: Dividenden */
void eb_boerse_neujahr(eb_welt *welt);

/* Einmal im Monat je Firma der neue Kurs */
void eb_boerse_tick(eb_welt *welt);
void eb_boerse_kurs(eb_welt *welt, uint8_t firma);

/* So viele Aktien dieser Firma gehören niemandem */
uint8_t eb_boerse_frei(const eb_welt *welt, uint8_t firma);

/* Was die nächste freie Aktie kostet, ohne Spesen */
int32_t eb_boerse_preis(const eb_welt *welt, uint8_t firma);

/* Was alle Aktien wert sind, die eine Firma von anderen hat */
int32_t eb_boerse_besitz(const eb_welt *welt, uint8_t firma);

/* betrag * anzahl, höchstens EB_BETRAG_MAX. betrag ist nie negativ. */
int32_t eb_boerse_mal(int32_t betrag, uint8_t anzahl);

/* Die Firma gibt es nicht mehr: Ihre Aktien verfallen, die anderen sind frei */
void eb_boerse_aufloesen(eb_welt *welt, uint8_t firma);

/* Für EB_BEFEHL_AKTIEN_KAUFEN und EB_BEFEHL_AKTIEN_VERKAUFEN. kosten ist
   negativ, wenn die Firma Geld bekommt. */
uint8_t eb_boerse_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten);
/* Ohne die Buchung, nur nach erfolgreicher Planung */
void eb_boerse_ausfuehren(eb_welt *welt, const eb_befehl *befehl);

#endif
