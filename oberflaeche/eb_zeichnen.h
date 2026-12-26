/* Grundfunktionen zum Zeichnen. Jede Plattform schreibt sie selbst, passend
   zu ihrem Bildaufbau. Alles außerhalb des Bildes wird abgeschnitten. */
#ifndef EB_ZEICHNEN_H
#define EB_ZEICHNEN_H

#include <stdint.h>

void eb_zeichne_flaeche(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint8_t farbe);

/* Eine Textzeile, x und y sind links oben */
void eb_zeichne_text(int16_t x, int16_t y, const uint8_t *text, uint8_t farbe);

/* Verzierte Fassung eines Bausteins, zum Beispiel ein Fensterrahmen oder ein
   Lokbild. Ergebnis 0 = die Plattform hat dafür nichts, dann zeichnet die
   Oberfläche die einfache Fassung aus Flächen. Orte und Größen sind dieselben. */
uint8_t eb_zeichne_schmuck(uint8_t art, int16_t x, int16_t y, int16_t breite, int16_t hoehe,
                           uint16_t wert);

/* Wo nichts anderes steht, ist wert ohne Bedeutung */
#define EB_SCHMUCK_LEISTE 0  /* dunkel, Text darauf in Weiß */
#define EB_SCHMUCK_FENSTER 1 /* Rahmen, dunkle Titelleiste, Kreuz und leere Fläche */
#define EB_SCHMUCK_KNOPF 2   /* 0 = geht nicht, 1 = geht, 2 = eingeschaltet */
#define EB_SCHMUCK_REITER 3  /* 1 = offen (hell), 0 = dunkel */
#define EB_SCHMUCK_SCHILD 4  /* Farbe des Rands */
#define EB_SCHMUCK_WERKZEUG 5 /* Bild wie eb_symbol_werkzeug, + 256: geht nicht */
#define EB_SCHMUCK_BETRIEB 6 /* Bild wie eb_symbol_betrieb */
#define EB_SCHMUCK_ZEITUNG 7 /* leere Zeitungsseite */
#define EB_SCHMUCK_DRUCK 8   /* Zeitungsbild: EB_DRUCK_... oder Lokart */
#define EB_SCHMUCK_SZENE 9   /* Bilderrahmen mit Landschaft und Gleis */
/* Fahrzeuge für die Szene. x ist der rechte Rand, y die Schiene. Ergebnis:
   Breite in Punkten */
#define EB_SCHMUCK_LOK 10   /* Lokart */
#define EB_SCHMUCK_WAGEN 11 /* Ware, + 256: leer */

#define EB_DRUCK_FAHRT 100
#define EB_DRUCK_BAU 101
#define EB_DRUCK_KRISE 102

#endif
