/* Aufbau der Bildspeicher im Spiel auf dem Amiga: Alle Bitplanes einer Zeile liegen
   hintereinander. Vor den 40 sichtbaren Byte liegen unsichtbare: Dort landet beim
   Verschieben, was links aus dem Bild ragt. AGA holt 8 Byte auf einmal, deshalb
   müssen die sichtbaren dort auf einem Vielfachen von 8 beginnen. */
#ifndef EB_AMIGA_BILD_H
#define EB_AMIGA_BILD_H

#define EB_BILD_BREITE 320
#define EB_BILD_HOEHE 256
#if EB_EBENEN > 5
#define EB_BILD_RAND 8
#else
#define EB_BILD_RAND 2
#endif
#define EB_BILD_EBENE (EB_BILD_RAND + EB_BILD_BREITE / 8) /* Byte je Zeile und Bitplane */
#define EB_BILD_ZEILE (EB_BILD_EBENE * EB_EBENEN) /* Byte */
/* Die Karte kann waagerecht nur auf Vielfachen davon stehen */
#define EB_BILD_RASTER 1

#endif
