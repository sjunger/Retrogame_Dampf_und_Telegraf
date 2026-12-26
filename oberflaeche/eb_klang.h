/* Welche Geräusche sind fällig? Die Oberfläche merkt sie nur vor, erzeugt und
   abgespielt werden sie von der Plattform, siehe ton/. */
#ifndef EB_KLANG_H
#define EB_KLANG_H

#include <stdint.h>

#include "eb_spiel.h"

#define EB_KLANG_KLICK 0    /* Knopf */
#define EB_KLANG_GLEIS 1    /* Hammer auf Stahl */
#define EB_KLANG_BAHNHOF 2  /* auch Ausweichstelle */
#define EB_KLANG_ABRISS 3
#define EB_KLANG_NEIN 4     /* geht nicht */
#define EB_KLANG_TELEGRAF 5 /* Leitung gebaut, Hinweis eingetroffen */
#define EB_KLANG_KASSE 6    /* gekauft oder verkauft */
#define EB_KLANG_ERLOES 7   /* ein Zug im Bild hat Geld verdient */
#define EB_KLANG_PFIFF 8    /* ein Zug im Bild fährt ab */
#define EB_KLANG_ZEITUNG 9
#define EB_KLANG_GLOCKE 10  /* Aufgabe erledigt. Hinweis, solange es keinen Telegrafen gibt */
#define EB_KLANG_MELODIE 11 /* Startmenü */
#define EB_KLAENGE 12

#define EB_LAUTSTAERKEN 5 /* 0 = aus */

void eb_klang(eb_spiel *s, uint8_t klang);

/* Beginn eines Spiels: Was die Züge bis jetzt taten, ist nicht zu hören */
void eb_klang_start(eb_spiel *s);

/* Nach jedem Tick: Abfahrt und Ankunft eigener Züge im Bild */
void eb_klang_tick(eb_spiel *s);

/* Fahrgeräusch der eigenen Züge im Bild: 0 bis 255, am lautesten nah in der Mitte */
uint8_t eb_klang_fahrt(const eb_spiel *s);

/* Seit dem letzten Mal vorgemerkt, ein Bit je Geräusch */
uint16_t eb_klang_abholen(eb_spiel *s);

/* Aus und wieder an */
void eb_klang_stumm(eb_spiel *s);

#endif
