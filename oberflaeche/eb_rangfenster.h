/* Fenster "Rangliste": alle Firmen im Vergleich und der Verlauf ihrer Werte.
   Am 1. Januar des Zieljahrs erscheint es von selbst als Auswertung. */
#ifndef EB_RANGFENSTER_H
#define EB_RANGFENSTER_H

#include "eb_blatt.h"

void eb_rangfenster_klick(eb_spiel *s);
void eb_rangfenster_zeichnen(const eb_blatt *b);

/* Auswertung: Die Zeit steht, bis sie geschlossen ist. s->fenster_davor muss
   schon gesetzt sein. */
void eb_ziel_oeffnen(eb_spiel *s);
void eb_ziel_schliessen(eb_spiel *s);
void eb_ziel_klick(eb_spiel *s);

#endif
