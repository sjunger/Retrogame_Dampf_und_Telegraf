/* Bilder für Fenster, Zeitung und Startmenü */
#ifndef EB_SZENE_H
#define EB_SZENE_H

#include "eb_grafik.h"

/* Landschaft mit Gleis, x, y, breite, hoehe innerhalb der Fläche */
void eb_szene_landschaft(const eb_flaeche *f, int x, int y, int breite, int hoehe);
#define EB_SZENE_SCHIENE 8 /* so weit liegt die Schiene über dem unteren Rand */

/* Bild in den Brauntönen der Zeitung. motiv wie bei EB_SCHMUCK_DRUCK */
void eb_szene_druck(const eb_flaeche *f, int x, int y, int breite, int hoehe, int motiv);

/* Titelbild, füllt 640 x 360 Punkte */
#define EB_TITELBILD_BREITE 640
#define EB_TITELBILD_HOEHE 360
void eb_szene_titelbild(uint8_t *punkte);

/* Lok unter Telegrafendrähten, quadratisch: das Erkennungsbild des Spiels */
#define EB_ERKENNUNGSBILD_SEITE 100
void eb_szene_erkennungsbild(uint8_t *punkte);

#endif
