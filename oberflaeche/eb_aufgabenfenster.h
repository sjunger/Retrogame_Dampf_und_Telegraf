/* Fenster "Aufgaben": die drei Etappen des Szenarios mit Stand und Punkten. Am
   Ende einer Etappe erscheint es von selbst, solange steht die Zeit. */
#ifndef EB_AUFGABENFENSTER_H
#define EB_AUFGABENFENSTER_H

#include "eb_blatt.h"

/* 1 = der Spieler spielt das Szenario */
uint8_t eb_aufgaben_vorhanden(const eb_spiel *s);

/* Am Ende einer Etappe und zu Beginn des Szenarios */
void eb_etappe_oeffnen(eb_spiel *s);
void eb_etappe_schliessen(eb_spiel *s);

void eb_aufgabenfenster_klick(eb_spiel *s);
void eb_aufgabenfenster_zeichnen(const eb_blatt *b);

/* "Köln und Dortmund verbinden" */
void eb_aufgabe_text(const eb_spiel *s, uint8_t aufgabe, uint8_t *ziel, uint16_t groesse);

#endif
