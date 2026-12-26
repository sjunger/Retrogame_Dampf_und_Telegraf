/* Streckennetz: Knoten sind Bahnhöfe, Ausweichstellen, Weichen und Enden.
   Alles hier ist aus der Karte abgeleitet und gehört deshalb weder in die
   Prüfsumme noch in den Spielstand. Bei gleich langen Wegen gewinnt die
   kleinere Richtung, damit das Ergebnis nur von der Karte abhängt. Liegen zwei
   Gleise nebeneinander, wird rechts gefahren. */
#ifndef EB_NETZ_H
#define EB_NETZ_H

#include <stdint.h>

#include "eb_karte.h"

#define EB_MAX_BAHNHOEFE 96
#define EB_MAX_KNOTEN 384
#define EB_KEINE_RICHTUNG 15
#define EB_NETZ_MERKEN 512 /* Zweierpotenz */

/* Gleis von einem Knoten zum nächsten */
typedef struct {
    /* Knoten am anderen Ende * 8 + Richtung, in der es dort zurückgeht. Darüber
       vier Bits: die Richtung, in der ein Zug von dort tatsächlich losfährt, und
       ob zwei Gleise nebeneinander dorthin führen. */
    uint16_t ziel;
    uint16_t laenge; /* gerade 5, schräg 7 je Stück */
} eb_kante;

/* Was beim Fahren gebraucht wird, steht in den ersten 32 KB, das erreicht der
   68000 ohne Rechnen */
typedef struct {
    uint16_t anzahl;
    uint8_t kanten_gueltig;
    uint8_t weg_gueltig[EB_MAX_BAHNHOEFE];
    uint16_t feld[EB_MAX_KNOTEN]; /* aufsteigend sortiert */
    uint8_t bis[EB_MAX_KNOTEN];   /* letzte Richtung mit einer Kante + 1 */
    /* Je Knoten und Richtung ein Bit, gepflegt von eb_zug.c: Das Gleis dorthin ist
       vielleicht belegt. Ist es 0, ist es sicher frei. Erspart das Nachsehen auf
       der Karte. */
    uint8_t belegt[EB_MAX_KNOTEN];
    /* Wo ein Feld zuletzt in der Liste stand. Erspart dem 68000 das Suchen, ob
       es noch stimmt, zeigt die Liste selbst. */
    uint16_t gemerkt[EB_NETZ_MERKEN];
    /* Je Richtung, in der sie hier beginnt, laenge 0 = dort liegt kein Gleis */
    eb_kante kanten[EB_MAX_KNOTEN][8];
    /* Je Zielbahnhof und Knoten die Richtung, zwei Knoten je Byte */
    uint8_t weg[EB_MAX_BAHNHOEFE][EB_MAX_KNOTEN / 2];
    /* Zwischenspeicher der Wegsuche, zu groß für den Stapel auf dem Amiga */
    uint32_t abstand[EB_MAX_KNOTEN];
    uint16_t schlange[EB_MAX_KNOTEN];
    uint8_t wartet[EB_MAX_KNOTEN];
    uint8_t richtung[EB_MAX_KNOTEN];
} eb_netz;

/* Tabellen für das Ablaufen von Gleisen, ohne Rechnen je Feld */
extern const uint16_t eb_netz_versatz[8]; /* zum Nachbarfeld, Überlauf gewollt */
extern const int16_t eb_netz_sprung[8];   /* dasselbe mit Vorzeichen, für Zeiger */
extern const uint8_t eb_netz_ohne[8];     /* alle Gleise außer dem, von dem man kommt */
extern const uint8_t eb_netz_gerade[8];   /* Gleise eines Feldes, über das es geradeaus geht */
extern const uint8_t eb_netz_bitrichtung[256]; /* Richtung + 1, 0 = nicht genau ein Bit */

void eb_netz_leeren(eb_netz *netz);

/* Wäre das Feld mit diesen Gleisen ein Knoten? */
uint8_t eb_netz_ist_knoten(uint8_t gleise, uint8_t halteplatz);

/* Kreuzen sich dort Gleise zweier Firmen, ist es keiner */
uint8_t eb_netz_feld_ist_knoten(const eb_karte *karte, uint16_t feld);

/* Nach jeder Änderung an Gleis oder Bebauung eines Feldes aufrufen */
void eb_netz_feld_geaendert(eb_netz *netz, const eb_karte *karte, uint16_t feld);

/* Baut das Netz aus der Karte neu auf, zum Beispiel nach dem Laden.
   Ergebnis 0 = zu viele Knoten */
uint8_t eb_netz_aufbauen(eb_netz *netz, const eb_karte *karte);

/* Richtung vom Knotenfeld zum Bahnhof mit dieser Nummer, sonst
   EB_KEINE_RICHTUNG. Rechnet den Weg nur beim ersten Mal aus. */
uint8_t eb_netz_richtung(eb_netz *netz, const eb_karte *karte, uint16_t feld, uint8_t bahnhof,
                         uint16_t bahnhofsfeld);

/* Dasselbe in Schritten, für Aufrufer, die mehrere Knoten brauchen: erst
   vorbereiten, dann gelten eb_netz_knoten und eb_netz_weg bis zum nächsten Umbau */
void eb_netz_rechnen(eb_netz *netz, const eb_karte *karte, uint8_t bahnhof,
                     uint16_t bahnhofsfeld);

static inline void eb_netz_vorbereiten(eb_netz *netz, const eb_karte *karte, uint8_t bahnhof,
                                       uint16_t bahnhofsfeld)
{
    if (!netz->kanten_gueltig || !netz->weg_gueltig[bahnhof]) {
        eb_netz_rechnen(netz, karte, bahnhof, bahnhofsfeld);
    }
}

static inline uint8_t eb_netz_weg(const eb_netz *netz, uint16_t knoten, uint8_t bahnhof)
{
    const uint8_t paar = netz->weg[bahnhof][knoten >> 1];

    return (uint8_t)((knoten & 1) != 0 ? paar >> 4 : paar & 15);
}

uint16_t eb_netz_knoten_suchen(eb_netz *netz, uint16_t feld);

static inline uint16_t *eb_netz_merkplatz(eb_netz *netz, uint16_t feld)
{
    return &netz->gemerkt[(uint16_t)(feld ^ (feld >> 7)) & (EB_NETZ_MERKEN - 1)];
}

static inline uint16_t eb_netz_knoten(eb_netz *netz, uint16_t feld)
{
    const uint16_t nr = *eb_netz_merkplatz(netz, feld);

    return nr < netz->anzahl && netz->feld[nr] == feld ? nr : eb_netz_knoten_suchen(netz, feld);
}

/* Kante, die von diesem Knoten in dieser Richtung beginnt */
static inline const eb_kante *eb_netz_kante(const eb_netz *netz, uint16_t knoten,
                                            uint8_t richtung)
{
    return &netz->kanten[knoten][richtung];
}

/* Führen zwei Gleise nebeneinander von einem Halteplatz zum anderen, das längere
   höchstens doppelt so lang? Dann nennt eb_netz_richtung immer das in
   Fahrtrichtung rechte, und kein Zug kommt darauf entgegen. */
static inline uint8_t eb_kante_zweigleisig(const eb_kante *kante)
{
    return (uint8_t)(kante->ziel >> 15);
}

static inline uint16_t eb_kante_knoten(const eb_kante *kante)
{
    return (uint16_t)((kante->ziel >> 3) & 511);
}

static inline uint8_t eb_kante_zurueck(const eb_kante *kante)
{
    return (uint8_t)(kante->ziel & 7);
}

/* Wohin auf einem Feld mit mehr als zwei Gleisen, wenn man in dieser Richtung
   ankommt? Über Kreuzungen geradeaus, an Weichen wie eb_netz_richtung.
   Absichtlich eine eigene Funktion: In der Schleife der Züge kostet die
   Abfrage auf dem 68000 eine halbe Millisekunde je Tick. */
uint8_t eb_netz_abzweig(eb_netz *netz, const eb_karte *karte, uint16_t feld, uint8_t richtung,
                        uint8_t bahnhof, uint16_t bahnhofsfeld);

/* Nur entlang vorhandener Gleise, die führen nie aus der Karte */
static inline uint16_t eb_netz_schritt(uint16_t feld, uint8_t richtung)
{
    return (uint16_t)(feld + eb_netz_versatz[richtung]);
}

/* Wie es nach der Ankunft aus dieser Richtung weitergeht: Richtung + 1,
   oder 0 an einer Weichen- oder Endstelle */
static inline uint8_t eb_netz_weiter(uint8_t gleise, uint8_t richtung)
{
    return eb_netz_bitrichtung[gleise & eb_netz_ohne[richtung]];
}

#endif
