/* Fenster rund um die Züge: Liste, Gewinn je Strecke, Kauf, einzelner Zug
   und Fahrplan. eb_fenster.c verteilt an diese Funktionen. */
#ifndef EB_ZUGFENSTER_H
#define EB_ZUGFENSTER_H

#include <stdint.h>

#include "eb_blatt.h"
#include "eb_spiel.h"

/* Alle Züge, die denselben Fahrplan haben. Wo er beginnt, ist egal. */
typedef struct {
    int32_t gewinn;  /* in diesem Jahr, ohne Unterhalt der Gleise */
    int32_t vorjahr;
    uint8_t zuege;
    uint8_t erster;  /* Nummer eines dieser Züge */
} eb_strecke;

/* Fasst die eigenen Züge zu Strecken zusammen. Ergebnis: Anzahl */
uint8_t eb_zugfenster_strecken(const eb_spiel *s, eb_strecke *liste);

/* Öffnet das Fenster eines Zuges. zeigen = 1 holt ihn auf der Karte ins Bild. */
void eb_zugfenster_zug(eb_spiel *s, uint8_t zug, uint8_t zeigen);

/* Bahnhof wurde angeklickt, während der Fahrplan offen ist */
void eb_zugfenster_halt(eb_spiel *s, uint8_t bahnhof);

/* Halte, die auf der Karte Nummern bekommen. Ergebnis: Anzahl */
uint8_t eb_zugfenster_halte(const eb_spiel *s, const uint8_t **halte);

/* Nach jedem Tick: Aufträge für Züge, die jetzt im Bahnhof halten */
void eb_zugfenster_auftraege(eb_spiel *s);

void eb_zugfenster_pruefen(eb_spiel *s);
void eb_zugfenster_klick(eb_spiel *s);
void eb_zugfenster_zeichnen(const eb_blatt *b);

/* Was der Zug unter der Maus gerade tut, für die untere Leiste.
   Ergebnis 0 = die Maus ist auf keiner Zeile */
uint8_t eb_zugfenster_hinweis(const eb_spiel *s, uint8_t *ziel, uint16_t groesse);

/* Beim Kauf: Lok in der Zeile unter der Maus, sonst die neueste. EB_KEINE_LOK, wenn
   es keine gibt */
#define EB_KEINE_LOK 255
uint8_t eb_zugfenster_lokwahl(const eb_spiel *s);

#endif
