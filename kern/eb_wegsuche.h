/* Wegsuche für neue Strecken der Gegner: der günstigste Weg für ein Gleis
   zwischen zwei Feldern. Sparsam und in kleinen Portionen, damit sie neben dem
   laufenden Spiel auch auf dem Atari ST geht.

   Gesucht wird nur in einem Fenster von 64 x 64 Feldern um Start und Ziel.
   Wer weiter bauen will, muss es in Etappen tun. Der gefundene Weg ist nur ein
   Plan: Bis zum Bau kann sich die Karte ändern, der Baubefehl prüft alles.
   Die Struktur eb_wegsuche steht in eb_welt.h, weil sie zur Spielwelt gehört. */
#ifndef EB_WEGSUCHE_H
#define EB_WEGSUCHE_H

#include <stdint.h>

#include "eb_welt.h"

/* Beginnt eine Suche. Ergebnis 0 = Start und Ziel passen nicht ins Fenster
   oder gehören einer anderen Firma */
uint8_t eb_wegsuche_start(eb_wegsuche *suche, const eb_welt *welt, uint8_t firma, uint16_t start,
                          uint16_t ziel);

/* Rechnet höchstens so viele Felder weiter und gibt den Zustand zurück */
uint8_t eb_wegsuche_weiter(eb_wegsuche *suche, const eb_welt *welt, uint16_t felder);

/* Nach EB_SUCHE_FERTIG: Richtung ab diesem Feld zum Ziel, EB_KEINE_RICHTUNG,
   wenn das Feld nicht auf dem Weg liegt. Fremdes Gleis wird gerade überquert,
   dort also die Richtung beibehalten. */
uint8_t eb_wegsuche_richtung(const eb_wegsuche *suche, uint16_t feld);

/* Nach dem Laden: rechnet die Tabellen aus den Spieldaten neu aus */
void eb_wegsuche_tabellen(eb_wegsuche *suche, const eb_spieldaten *daten);

/* Nach dem Laden: Sind die Werte erlaubt? */
uint8_t eb_wegsuche_gueltig(const eb_wegsuche *suche);

#endif
