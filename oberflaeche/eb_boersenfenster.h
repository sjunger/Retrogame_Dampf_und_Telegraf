/* Fenster "Börse": Kurse, Aktien kaufen und verkaufen, Firmen übernehmen.
   Es teilt sich die Titelleiste mit der Bank. */
#ifndef EB_BOERSENFENSTER_H
#define EB_BOERSENFENSTER_H

#include "eb_blatt.h"

void eb_boersenfenster_klick(eb_spiel *s);
void eb_boersenfenster_zeichnen(const eb_blatt *b);

/* Reiter für Bank, Börse und Rangliste. Ergebnis 1 = Der Klick galt einem davon. */
uint8_t eb_boersenreiter_klick(eb_spiel *s);
void eb_boersenreiter_zeichnen(const eb_blatt *b);

#endif
