/* Jahresabschluss als Zeitungsseite. Erscheint zum 1. Januar von selbst,
   solange sie offen ist, steht die Zeit. */
#ifndef EB_ZEITUNG_H
#define EB_ZEITUNG_H

#include <stdint.h>

#include "eb_blatt.h"
#include "eb_spiel.h"

/* 1 = Die eigene Firma ist pleite, das Spiel ist zu Ende */
uint8_t eb_zeitung_pleite(const eb_spiel *s);

/* 1 = Es gibt schon einen Abschluss zu lesen */
uint8_t eb_zeitung_vorhanden(const eb_spiel *s);

/* 1 = Im letzten Jahr ist etwas geschehen, das in der Zeitung steht */
uint8_t eb_zeitung_lohnt(const eb_spiel *s);

/* Legt die Zeitung über das offene Fenster */
void eb_zeitung_oeffnen(eb_spiel *s);

/* Zurück zum Fenster davor, nach einer Pleite ins Startmenü */
void eb_zeitung_schliessen(eb_spiel *s);

void eb_zeitung_klick(eb_spiel *s);
void eb_zeitung_zeichnen(const eb_blatt *b);

#endif
