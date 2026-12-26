/* Zeichnet die obere und untere Leiste mit den Funktionen aus eb_zeichnen.h */
#ifndef EB_ANZEIGE_H
#define EB_ANZEIGE_H

#include "eb_ansicht.h"
#include "eb_karte.h"

void eb_anzeige_oben(const eb_ansicht *a, const eb_texte *texte);
void eb_anzeige_unten(const eb_ansicht *a, const eb_texte *texte, const eb_karte *karte);

#endif
