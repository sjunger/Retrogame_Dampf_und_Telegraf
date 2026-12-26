/* Fenster über der Karte, höchstens eines gleichzeitig. Hier stehen Stadt und
   Bahnhof, die Züge in eb_zugfenster.c. Entworfen für 320 x 200. */
#ifndef EB_FENSTER_H
#define EB_FENSTER_H

#include <stdint.h>

#include "eb_spiel.h"

#define EB_FENSTER_BREITE 300
#define EB_FENSTER_HOEHE 167
#define EB_FAHRPLAN_HOEHE 57
#define EB_BILD_ABSTAND 4    /* zwischen Fenster und großem Bild */
#define EB_BILDHOEHE 62
#define EB_BILDHOEHE_KLEIN 52
#define EB_ZEITUNG_OBEN 40   /* so weit ragt die Zeitung mit Platz für Bilder hinaus */
#define EB_ZEITUNG_UNTEN 72

/* 1 = Der Bildschirm ist hoch genug für große Bilder neben den Fenstern. Sonst
   stehen kleinere dort, wo in den Fenstern Platz ist. */
uint8_t eb_fenster_mit_bild(const eb_spiel *s);
/* Höhe des Bilds unter dem offenen Fenster, 0 = dort ist kein Platz */
int16_t eb_fenster_bildhoehe(const eb_spiel *s);
/* Abstand dazwischen. Das kleine Bild schließt direkt an: Amiga und Atari ST kopieren
   Fenster und Bild als ein Rechteck, in einer Lücke stünden Reste */
int16_t eb_fenster_bildabstand(const eb_spiel *s);

/* Öffnet das Fenster. Mit stadt = EB_KEINE_STADT gibt es nur den Reiter
   Bahnhof, mit bahnhof = EB_MAX_BAHNHOEFE nur den Reiter Stadt. */
void eb_fenster_oeffnen(eb_spiel *s, uint8_t art, uint8_t stadt, uint8_t bahnhof);
void eb_fenster_schliessen(eb_spiel *s);

/* Nach Bau und Abriss: Den Bahnhof kann es nicht mehr geben */
void eb_fenster_pruefen(eb_spiel *s);

/* 1 = die Maus ist über dem offenen Fenster */
uint8_t eb_fenster_getroffen(const eb_spiel *s);

/* Linksklick auf das Fenster */
void eb_fenster_klick(eb_spiel *s);

void eb_fenster_zeichnen(const eb_spiel *s);

/* Linker oberer Punkt */
int16_t eb_fenster_x(const eb_spiel *s);
int16_t eb_fenster_y(const eb_spiel *s);
int16_t eb_fenster_hoehe(const eb_spiel *s);

/* Ab so vielen Tagen gelten Preise als alt und werden blasser gezeigt. Die
   Städte rechnen einmal im Monat ab. */
#define EB_ALTE_PREISE 30
uint8_t eb_fenster_preis_alt(const eb_spiel *s, uint8_t stadt);

/* Welche Stadt mit eigenem Bahnhof bringt für diese Ware am meisten?
   Geschätzt für einen vollen Wagen mit der schnellsten Lok, die es gibt,
   auf direktem Weg, mit den zuletzt bekannten Preisen. Ergebnis EB_KEINE_STADT, wenn sie nirgends gebraucht wird. */
uint8_t eb_fenster_bestes_ziel(const eb_spiel *s, uint8_t von, uint8_t ware, int32_t *erloes);

#endif
