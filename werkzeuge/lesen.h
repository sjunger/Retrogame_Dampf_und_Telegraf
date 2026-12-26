/* Textdateien lesen und Fehler melden, gemeinsam für die Werkzeuge. */
#ifndef LESEN_H
#define LESEN_H

#include <stdio.h>

#define ZEILE_MAX 1024

extern int fehler_anzahl;

/* Meldet einen Fehler mit Datei und Zeile (0 = ohne Zeile) und zählt ihn */
void fehler(const char *datei, int zeile, const char *format, ...);

/* Öffnet eine Datei oder beendet das Programm */
FILE *oeffnen(const char *name, const char *art);

/* Liest eine Zeile ohne Zeilenende. Ergebnis 0 am Dateiende.
   puffer hat ZEILE_MAX Zeichen, nummer zählt mit. */
int zeile_lesen(FILE *datei, const char *name, int *nummer, char *puffer);

FILE *ziel_oeffnen(const char *ordner, const char *name, const char *art);
void ziel_schliessen(FILE *datei);

#endif
