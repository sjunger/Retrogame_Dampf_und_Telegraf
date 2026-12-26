/* Dateien auf Diskette oder Festplatte, für Amiga und Atari ST. Es ist immer nur
   eine offen.

   Gepuffert wird im Bildspeicher (Ring und Deckbild): Dort hat ein ganzer
   Spielstand Platz, ohne dass er an anderer Stelle fehlt. Das sichtbare Bild
   bleibt dabei stehen, danach entsteht alles neu. */
#ifndef EB_DATEI_H
#define EB_DATEI_H

#include <stdint.h>

/* --- Gemeinsam, datei.c --- */

/* Betriebssystem für Dateien einschalten (1) und wieder abschalten (0). Mehrfach
   schadet nicht, Ergebnis 0 = es war schon so */
uint8_t eb_geraet_dateien(uint8_t an);

uint8_t eb_geraet_oeffnen(const char *name, uint8_t zum_schreiben);
uint16_t eb_geraet_lesen(void *wo, uint8_t *daten, uint16_t laenge);
uint8_t eb_geraet_schreiben(void *wo, const uint8_t *daten, uint16_t laenge);
/* Ergebnis 0 = Fehler. Auf der Diskette steht alles erst nach
   eb_geraet_dateien(0) */
uint8_t eb_geraet_schliessen(void);
/* 1 = die zuletzt gelesene Datei steht noch ganz im Puffer. Beginnt wieder vorn */
uint8_t eb_geraet_noch_einmal(void);
/* Liest eine Datei dieser Länge. Ergebnis: der Puffer, gültig bis zum nächsten
   Zugriff. 0 = sie fehlt oder ist anders lang */
const uint8_t *eb_geraet_ganz(const char *name, uint16_t laenge);
/* neu heißt danach alt. Gibt es alt schon, wird es ersetzt */
uint8_t eb_geraet_ersetzen(const char *neu, const char *alt);

/* --- Je Gerät, datei_amiga.c und datei_st.c --- */

/* Einmal beim Start, noch mit Betriebssystem */
void eb_laufwerk_start(void);
void eb_laufwerk_ende(void);
/* 1 = Festplatte: genug Platz und schnell genug, um automatisch zu speichern */
uint8_t eb_laufwerk_festplatte(void);

void eb_laufwerk_an(void);
void eb_laufwerk_aus(void); /* danach steht alles auf der Diskette */
uint8_t eb_laufwerk_oeffnen(const char *name, uint8_t zum_schreiben);
uint16_t eb_laufwerk_lesen(uint8_t *ziel, uint16_t laenge);
uint8_t eb_laufwerk_schreiben(const uint8_t *quelle, uint16_t laenge);
uint8_t eb_laufwerk_schliessen(void);
void eb_laufwerk_loeschen(const char *name);
uint8_t eb_laufwerk_umbenennen(const char *alt, const char *neu);

#endif
