/* Großes Streckennetz für Tests und Zeitmessung: 4 Firmen, 96 Bahnhöfe,
   64 Züge mit je 8 Wagen. Braucht den festen Datensatz aus tests/daten. */
#ifndef PRUEFNETZ_H
#define PRUEFNETZ_H

#include "eb_wegsuche.h"
#include "eb_welt.h"

/* Baut das Netz in eine frisch angelegte Welt. Ergebnis 0 = etwas wurde
   abgelehnt. */
int pruefnetz_bauen(eb_welt *welt, uint8_t lokart);

/* Kurzform für einen Befehl im aktuellen Tick, ohne Zugangaben */
uint8_t pruefnetz_befehl(eb_welt *welt, uint8_t firma, uint8_t art, uint8_t x, uint8_t y,
                         uint8_t richtung, uint8_t laenge);

/* Sucht acht Wege zwischen Städten auf der freien Karte 1838. felder: so viele
   hat die Suche abgesucht. Ergebnis ist eine Prüfsumme über die Wege, sie muss
   auf jeder Plattform gleich sein. */
#define PRUEFNETZ_WEGE 0x4950A5E4UL
#define PRUEFNETZ_WEGE_FELDER 4091UL
#define PRUEFNETZ_SUCHEN 8
uint32_t pruefnetz_wege(const eb_welt *welt, eb_wegsuche *suche, uint32_t *felder);

/* Nach pruefnetz_bauen mit vier Firmen: Den Computer lenkt ab jetzt Firma 1. Sie
   verkauft vier Züge, damit sie wieder etwas zu planen hat. Rechnet dabei
   einige Ticks weiter. Ergebnis 0 = ging nicht */
uint8_t pruefnetz_gegner(eb_welt *welt);

#endif
