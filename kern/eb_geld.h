/* Geld: Erlöse, Unterhalt, Alterung und Jahresabschluss.

   Jede Buchung geht über eb_geld_buchen. Dadurch ist die Änderung der Kasse
   in einem Jahr immer genau die Summe der Posten dieses Jahres. */
#ifndef EB_GELD_H
#define EB_GELD_H

#include <stdint.h>

#include "eb_welt.h"

#define EB_BETRAG_MAX ((int32_t)2000000000)

/* In Feldern. Schräge Wege zählen etwas länger, ohne Wurzel zu rechnen */
uint16_t eb_geld_entfernung(const eb_ort *a, const eb_ort *b);

/* Addiert und bleibt zwischen -EB_BETRAG_MAX und EB_BETRAG_MAX */
int32_t eb_geld_addieren(int32_t a, int32_t b);

/* Bucht einen Betrag, Einnahmen positiv. posten: EB_POSTEN_... */
void eb_geld_buchen(eb_firma *firma, uint8_t posten, int32_t betrag);

/* Erlös in Taler für eine Lieferung zwischen zwei Städten:
   Preis am Zielort je Wagenladung, Menge in Hundertsteln, Tage unterwegs */
int32_t eb_geld_erloes(const eb_welt *welt, uint8_t ware, uint8_t menge, uint8_t von,
                       uint8_t nach, uint16_t tage, uint16_t preis);

/* Unterhalt eines Zuges in Taler für ein Jahr, nach dem Alter der Lok */
uint32_t eb_geld_zugunterhalt(const eb_welt *welt, const eb_zug *zug);

/* Was der Verkauf eines Zuges jetzt bringt */
int32_t eb_geld_zugwert(const eb_welt *welt, const eb_zug *zug);

/* Bucht den Monatsunterhalt der Firma, die in diesem Tick an der Reihe ist */
void eb_geld_tick(eb_welt *welt);

/* Zum 1. Januar: Das laufende Jahr wird zum Vorjahr. Wer Schulden hat, bekommt
   ein Minusjahr, nach EB_PLEITE_JAHRE in Folge ist die Firma pleite. */
void eb_geld_jahreswechsel(eb_welt *welt);

#endif
