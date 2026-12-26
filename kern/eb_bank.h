/* Bank: Konjunktur, Anleihen und Firmenwert.

   Die Konjunktur wechselt zum 1. Januar, höchstens um eine Stufe. In guten
   Jahren zahlen die Städte mehr und Anleihen sind billig, in schlechten ist es
   umgekehrt. Eine Anleihe behält den Zins, der bei der Ausgabe galt. */
#ifndef EB_BANK_H
#define EB_BANK_H

#include <stdint.h>

#include "eb_welt.h"

typedef struct {
    int32_t kasse;
    int32_t strecke;  /* Gleise und Bahnhöfe, ein Teil der Baukosten */
    int32_t zuege;    /* was ihr Verkauf brächte */
    int32_t ertrag;   /* Betriebsgewinn des Vorjahres, mehrfach, nie negativ */
    int32_t aktien;   /* von anderen Firmen, zum Kurs */
    int32_t anleihen; /* Schulden, positiv */
    int32_t summe;    /* alles zusammen, Anleihen abgezogen */
} eb_firmenwert;

/* Neues Spiel: normale Lage, es geht aufwärts */
void eb_bank_anlegen(eb_welt *welt);

/* Zum 1. Januar, nach eb_geld_jahreswechsel */
void eb_bank_jahreswechsel(eb_welt *welt);

/* So viel Prozent des üblichen Preises zahlen die Städte */
uint8_t eb_bank_preise(const eb_welt *welt);

/* Rechnet welt->grundpreis neu aus. Nötig, wenn sich die Konjunktur geändert
   hat oder ein Spielstand geladen ist. Spart dem 68000 viele Divisionen. */
void eb_bank_grundpreise(eb_welt *welt);

/* Zins für eine Anleihe, die jetzt ausgegeben wird, Prozent im Jahr */
uint8_t eb_bank_zins(const eb_welt *welt);

/* Zinsen einer Firma auf alle Anleihen, Taler im Jahr */
uint32_t eb_bank_jahreszins(const eb_welt *welt, const eb_firma *firma);

/* Betriebsgewinn des Vorjahres nach Zinsen, ohne Bau, Kauf und Aktien */
int32_t eb_bank_gewinn(const eb_firma *firma);

void eb_bank_wert(const eb_welt *welt, uint8_t firma, eb_firmenwert *wert);

/* So viele weitere Anleihen sind jetzt möglich */
uint8_t eb_bank_noch_moeglich(const eb_welt *welt, uint8_t firma);

/* Für EB_BEFEHL_ANLEIHE und EB_BEFEHL_ANLEIHE_ZURUECK. kosten ist negativ, wenn
   die Firma Geld bekommt. */
uint8_t eb_bank_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten);
/* Ohne die Buchung, nur nach erfolgreicher Planung */
void eb_bank_ausfuehren(eb_welt *welt, const eb_befehl *befehl);

#endif
