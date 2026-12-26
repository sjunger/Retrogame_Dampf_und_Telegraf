/* Schreibt ein Bild als PNG-Datei, für das Handbuch. Ohne Kompression, dafür
   ohne Bibliothek. */
#ifndef PNG_H
#define PNG_H

/* punkte: je Punkt eine Farbnummer, zeilenweise ab links oben.
   zeile: Abstand zweier Zeilen in punkte. farben: anzahl mal Rot, Grün, Blau, höchstens 256.
   deckkraft: je Farbe 0 = durchsichtig bis 255 = deckend, NULL = alles deckt.
   farben = NULL: je Punkt 4 Byte Rot, Grün, Blau, Deckkraft, zeile zählt dann Bytes.
   Höchstens 1024 Punkte breit. Ergebnis 0 = geschrieben, 1 = Fehler (mit Meldung). */
int png_schreiben(const char *name, const unsigned char *punkte, int zeile, int breite, int hoehe,
                  const unsigned char farben[][3], int anzahl, const unsigned char *deckkraft);

#endif
