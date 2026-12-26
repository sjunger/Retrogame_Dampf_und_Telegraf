/* Startmenü und die Fenster zum Speichern und Laden. Solange eines davon
   offen ist, steht die Zeit. */
#ifndef EB_MENUE_H
#define EB_MENUE_H

#include <stdint.h>

#include "eb_blatt.h"
#include "eb_spiel.h"

/* Beim Programmstart: Es läuft noch kein Spiel, die Welt ist nur Hintergrund */
void eb_menue_start(eb_spiel *s);

/* art: EB_FENSTER_MENUE, EB_FENSTER_SPEICHERN oder EB_FENSTER_LADEN */
void eb_menue_oeffnen(eb_spiel *s, uint8_t art);

/* Esc oder Kreuz */
void eb_menue_zurueck(eb_spiel *s);

void eb_menue_klick(eb_spiel *s);
void eb_menue_zeichnen(const eb_blatt *b);

/* Das Programm soll enden. Speichert vorher. Ergebnis 0 = Das ging nicht, der
   Spieler soll es sehen. Beim zweiten Mal ist es immer 1. */
uint8_t eb_menue_beenden(eb_spiel *s);

#endif
