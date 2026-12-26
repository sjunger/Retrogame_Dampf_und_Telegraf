/* Aufbau der Bildspeicher auf dem Atari ST: Je 16 Punkte stehen vier Worte
   hintereinander, eins je Bitplane. */
#ifndef EB_ATARI_BILD_H
#define EB_ATARI_BILD_H

#define EB_BILD_BREITE 320
#define EB_BILD_HOEHE 200
#define EB_BILD_ZEILE 160 /* Byte */
/* Die Karte kann waagerecht nur auf Vielfachen davon stehen */
#define EB_BILD_RASTER 16

#endif
