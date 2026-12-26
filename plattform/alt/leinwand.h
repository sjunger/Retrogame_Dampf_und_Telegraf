/* Was der Bildaufbau (spielbild.c) von einem Gerät braucht. Jedes Gerät hat dafür
   vier Speicher:
   - den Ring: Karte in Zellen, etwas größer als der sichtbare Ausschnitt
   - das Deckbild: Leisten und Fenster an ihren Stellen auf dem Bildschirm
   - zwei Bildschirme, die abwechselnd zu sehen sind
   Größen und Aufbau stehen in bild.h des Geräts. */
#ifndef EB_LEINWAND_H
#define EB_LEINWAND_H

#include <stdint.h>

#include "bild.h"
#include "eb_ansicht.h"
#include "zelle.h"

/* Rechts und unten zählt nicht mehr dazu */
typedef struct {
    int16_t links, oben, rechts, unten;
} eb_rechteck;

/* Vor der Übernahme der Hardware, nach eb_zelle_start. Ergebnis 0 = zu wenig
   Speicher */
uint8_t eb_leinwand_start(void);
uint32_t eb_leinwand_speicher(void); /* belegte Byte */

uint8_t *eb_leinwand_schirm(uint8_t nr); /* 0 oder 1 */
uint8_t *eb_leinwand_deckbild(void);
/* Ring und Deckbild als ein Stück Speicher, zum Ausleihen. Danach muss alles neu
   gezeichnet werden. Ergebnis 0 = es gibt sie gerade nicht */
uint8_t *eb_leinwand_puffer(uint16_t *groesse);

/* Eine Zelle der Karte: erst den Speicher holen und füllen, dann an Stelle x, y
   in den Ring setzen */
uint16_t (*eb_leinwand_zelle(void))[EB_EBENEN];
void eb_leinwand_zelle_setzen(int16_t x, int16_t y);

/* Dasselbe mit einer fertigen Kachel aus gelaende.h */
void eb_leinwand_kachel_setzen(int16_t x, int16_t y, uint8_t kachel);

/* Kopiert Karte aus dem Ring. karte_x, karte_y: Stelle links oben im Ausschnitt.
   von, bis: Spalten zu 16 Punkten auf dem Bildschirm, oben, unten: Zeilen auf
   dem Bildschirm, ohne die Leisten */
void eb_leinwand_karte(uint8_t *schirm, int16_t karte_x, int16_t karte_y, int16_t von, int16_t bis,
                       int16_t oben, int16_t unten);

/* Dateiname des Titelbilds, das zu Gerät und Monitor passt */
const char *eb_leinwand_titelbild(void);

/* Füllt einen Bildschirm oder das Deckbild mit einem ganzen Bild aus einer Datei. Wie
   es aufgebaut ist, steht in werkzeuge/altgrafik.c (titelbild) */
void eb_leinwand_bild(uint8_t *ziel, const uint8_t *daten);

/* Kopiert ein Rechteck aus dem Deckbild an dieselbe Stelle */
void eb_leinwand_decke(uint8_t *schirm, eb_rechteck r);

/* Merkt sich das Bild mit dieser Nummer */
void eb_leinwand_fahrzeugbild(uint8_t nr, const eb_fahrzeugbild *b);

/* Zeichnet Zeilen eines Fahrzeugs: ab der ersten in seinem Bild, ab oben auf dem
   Bildschirm. Links und rechts darf es überstehen */
void eb_leinwand_fahrzeug(uint8_t *schirm, const eb_fahrzeug *f, int16_t oben, uint8_t erste,
                          uint8_t zeilen);

/* Mauszeiger. Ergebnis: bemalte Stelle, leer bei einem Zeiger der Hardware */
eb_rechteck eb_leinwand_zeiger(uint8_t *schirm, const eb_ansicht *a);

/* Zeigt diesen Bildschirm ab dem nächsten Bildanfang, wartet aber nicht darauf */
void eb_leinwand_zeigen(uint8_t nr);

/* Wartet, bis der zuletzt gezeigte Bildschirm zu sehen ist. Vorher darf niemand in
   den anderen zeichnen. Solange lässt sich schon etwas anderes tun */
void eb_leinwand_bereit(void);

/* Wohin eb_zeichne_flaeche und eb_zeichne_text zeichnen: ein Bildschirm oder das
   Deckbild */
void eb_leinwand_ziel(uint8_t *bild);
/* Eine Bildzeile in dasselbe Ziel: je Wort von bis bis (dabei) die Maske, danach ein
   Wort je Bitplane. Zählt nicht zum Umriss, denn ganze Worte reichen über den Rand
   eines Fensters hinaus: Darunter muss schon eine Fläche liegen */
void eb_leinwand_worte(int16_t y, int16_t von, int16_t bis, uint16_t (*worte)[1 + EB_EBENEN]);
#if EB_EBENEN == 8
/* Wie eb_zeichne_flaeche, aber mit einem Muster statt einer Farbe: 320 Punkte breit und
   am Bild fest, die erste Zeile gehört zu y. Muss ganz im Bild liegen */
void eb_leinwand_muster(int16_t x, int16_t y, int16_t breite, int16_t zeilen,
                        const uint32_t (*muster)[EB_BILD_BREITE / 32][EB_EBENEN]);
#endif
/* Was seitdem bemalt wurde. Leer, wenn links nicht kleiner als rechts ist */
eb_rechteck eb_leinwand_umriss(void);

uint8_t eb_leinwand_punkt(const uint8_t *schirm, int16_t x, int16_t y);
/* Leert alles, was im Speicher eines Bildschirms steht, aber nie zu sehen ist */
void eb_leinwand_rand_leeren(uint8_t *schirm);

#endif
