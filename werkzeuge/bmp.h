/* Schreibt ein Bild als BMP-Datei, damit man Ergebnisse ansehen kann. */
#ifndef BMP_H
#define BMP_H

/* punkte: je Punkt eine Farbnummer, zeilenweise ab links oben.
   farben: je Farbe Rot, Grün, Blau. faktor: Vergrößerung.
   Ergebnis 0 = geschrieben, 1 = Fehler (mit Meldung). */
int bmp_schreiben(const char *name, const unsigned char *punkte, int breite, int hoehe, int faktor,
                  const unsigned char farben[][3]);

#endif
