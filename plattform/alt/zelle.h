/* Kartenbild für Amiga und Atari ST in Zellen zu 16 x 16 Punkten. Je nach
   Zoomstufe zeigt eine Zelle 1, 4 oder 16 Felder, mit Gleisen. EB_EBENEN ist die
   Zahl der Bitplanes und kommt vom Aufruf des Compilers. */
#ifndef EB_ZELLE_H
#define EB_ZELLE_H

#include <stdint.h>

#include "eb_altgrafik.h"
#include "eb_spiel.h"

#define EB_ZELLE 16
#define EB_STUFE_HALB 3 /* zwischen EB_STUFE_NAH und EB_STUFE_WEIT */

/* Einmal vor allem anderen aufrufen */
void eb_zelle_start(void);

/* Zellen, die in dieser Zoomstufe in die Karte passen */
#define EB_ZELLEN_X(stufe) ((int16_t)(EB_KARTE_BREITE >> (4 - (stufe))))
#define EB_ZELLEN_Y(stufe) ((int16_t)(EB_KARTE_HOEHE >> (4 - (stufe))))

/* Eine Zelle sind 16 Zeilen mit je einem Wort je Bitplane. Sie wird in dieser
   Reihenfolge zusammengesetzt: Gelände (gelaende.h), Häuser (kartenbild.c),
   Gleise, alles Übrige (kartenbild.c). */

/* Setzt die Punkte der Maske auf eine Farbe */
void eb_zelle_faerben(uint16_t *worte, uint16_t maske, uint8_t farbe);
void eb_zelle_maske(uint16_t ziel[EB_ZELLE][EB_EBENEN], const uint16_t maske[EB_ZELLE], uint8_t farbe);

/* Setzt ein Stück aus eb_altgrafik ein, um dx, dy Punkte verschoben */
void eb_zelle_stueck(uint16_t ziel[EB_ZELLE][EB_EBENEN], uint16_t nr, int16_t dx, int16_t dy);

/* Linien, die alle Richtungen eines Felds verbinden, als Nummern der Masken in
   eb_altgrafik. gleis = 0: Fluss. Ergebnis: Anzahl */
#define EB_MAX_LINIEN 28
uint8_t eb_zelle_linien(uint8_t richtungen, uint8_t gleis, uint8_t *linien);

/* Dieselben Linien in der mittleren Stufe */
#define EB_LINIE_UFER 0
#define EB_LINIE_WASSER 1
#define EB_LINIE_BETT 2
#define EB_LINIE_SCHIENE 3
void eb_zelle_linien_klein(uint16_t ziel[EB_ZELLE][EB_EBENEN], uint8_t fx, uint8_t fy, uint8_t art,
                           const uint8_t *linien, uint8_t anzahl, uint8_t breit, uint8_t farbe);

/* Reihenfolge der Masken in eb_ag_ecke */
#define EB_ECKE_UFER 0
#define EB_ECKE_WASSER 1
#define EB_ECKE_BETT 2
#define EB_ECKE_SCHWELLE 3
#define EB_ECKE_SCHIENE 4

/* Eine Strecke in einer Farbe durch das Feld fx, fy der Zelle, für Vorschau und
   Overlay */
void eb_zelle_strecke(uint16_t ziel[EB_ZELLE][EB_EBENEN], uint8_t stufe, uint8_t fx, uint8_t fy,
                      uint8_t richtungen, uint8_t breit, uint8_t farbe);

/* Gleise, Bahnsteige und Ausweichstellen in Zelle x, y der Karte. Schienen
   anderer Firmen haben deren Farbe */
void eb_zelle_gleise(const eb_welt *welt, uint8_t ich, uint8_t stufe, int16_t x, int16_t y,
                     uint16_t ziel[EB_ZELLE][EB_EBENEN]);

/* 1 = der Monitor zeigt nur Schwarz und Weiß, die 16 Farben werden zu Mustern.
   Setzt eb_leinwand_start */
#if EB_EBENEN == 4
extern uint8_t eb_einfarbig;
#else
#define eb_einfarbig 0
#endif

/* Mit nur 16 Farben bekommen die Gegner die ähnlichsten davon */
static inline uint8_t eb_farbe_16(uint8_t farbe)
{
    if (EB_EBENEN > 4) {
        return farbe;
    }
    return (uint8_t)(farbe < 16 ? farbe : farbe == 16 ? 12 : farbe == 17 ? (eb_einfarbig ? 8 : 9) : 11);
}

/* --- Fahrzeuge --- */

typedef struct {
    uint16_t maske[EB_ZELLE];
    uint16_t punkte[EB_ZELLE][EB_EBENEN];
    uint8_t von, zeilen; /* nur diese Zeilen sind nicht leer */
} eb_fahrzeugbild;
/* Bilder einer Zoomstufe: Lok je Firma in 8 Richtungen, Wagen je Ladung in 4
   Achsen */
#define EB_FAHRZEUGBILDER (8 * EB_MAX_FIRMEN + 4 * EB_AG_LADUNGEN)
#define EB_BILD_AUSWAHL EB_FAHRZEUGBILDER /* roter Rahmen um einen Zug */
void eb_zelle_fahrzeugbild(uint8_t stufe, uint8_t nr, eb_fahrzeugbild *b);

typedef struct {
    int16_t x, y; /* links oben auf dem Bildschirm */
    uint8_t bild;
} eb_fahrzeug;
#define EB_FAHRZEUGE_HOECHSTENS 96

/* Alle Fahrzeuge im Bild, hinten zuerst. karte_x: So weit ist die Karte
   wirklich verschoben, das kann gröber sein als in der Ansicht.
   Ergebnis: Anzahl */
uint8_t eb_fahrzeuge(const eb_spiel *s, int16_t karte_x, eb_fahrzeug *liste);

#endif
