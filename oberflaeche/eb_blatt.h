/* Hilfen zum Zeichnen in einem Fenster. Alle Orte zählen ab der linken
   oberen Ecke des Fensters. */
#ifndef EB_BLATT_H
#define EB_BLATT_H

#include <stdint.h>

#include "eb_spiel.h"

#define EB_TITEL_HOEHE 13
#define EB_SCHLUSS_BREITE 14 /* Kreuz rechts im Titel */
#define EB_KNOPFHOEHE 13

typedef struct {
    const eb_spiel *s;
    int16_t x;
    int16_t y;
} eb_blatt;

const uint8_t *eb_blatt_txt(const eb_blatt *b, uint16_t nummer);
void eb_blatt_text(const eb_blatt *b, int16_t x, int16_t y, const uint8_t *t, uint8_t farbe);
/* x ist der rechte Rand */
void eb_blatt_rechts(const eb_blatt *b, int16_t x, int16_t y, const uint8_t *t, uint8_t farbe);
void eb_blatt_zahl(const eb_blatt *b, int16_t x, int16_t y, int32_t wert, uint8_t farbe);
void eb_blatt_flaeche(const eb_blatt *b, int16_t x, int16_t y, int16_t breite, int16_t hoehe,
                      uint8_t farbe);
/* Doppelt so große Schrift mit geglätteten Kanten. Mitte ist x */
void eb_blatt_text_gross(const eb_blatt *b, int16_t x, int16_t y, const uint8_t *t, uint8_t farbe);
/* Ein Schild mit Rand in dieser Farbe, für Hinweise und Preise */
void eb_schild(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint8_t farbe);
/* Rand, Titelleiste mit Kreuz und leere Fläche */
void eb_blatt_rahmen(const eb_blatt *b, int16_t breite, int16_t hoehe, const uint8_t *titel);
/* Reiter in der Titelleiste, aktiv = 1: gehört zum offenen Blatt */
void eb_blatt_reiter(const eb_blatt *b, int16_t x, int16_t breite, const uint8_t *t, uint8_t aktiv);
/* Beschrifteter Knopf. geht = 0: grau */
void eb_blatt_knopf(const eb_blatt *b, int16_t x, int16_t y, int16_t breite, int16_t hoehe,
                    const uint8_t *t, uint8_t geht);

/* --- Knöpfe eines Fensters: eine Liste für Zeichnen und Anklicken --- */

#define EB_ZEILENKNOPF 0xFFFF /* ganze Zeile anklickbar, wird nicht gezeichnet */
#define EB_MAX_KNOEPFE 40

typedef struct {
    int16_t x;
    int16_t y;
    int16_t breite;
    int16_t hoehe;
    uint16_t text;
    uint8_t aktion; /* Bedeutung legt das Fenster fest */
    uint8_t wert;
    uint8_t geht;
} eb_knopf;

typedef struct {
    eb_knopf k[EB_MAX_KNOEPFE];
    uint8_t anzahl;
} eb_knopfliste;

eb_knopf *eb_knopf_neu(eb_knopfliste *l, int16_t x, int16_t y, int16_t breite, uint16_t text,
                       uint8_t aktion, uint8_t wert);
/* Knopf unter der Maus oder 0 (NULL) */
const eb_knopf *eb_knopf_getroffen(const eb_spiel *s, const eb_knopfliste *l);
/* Dasselbe beim Anklicken: merkt auch das Geräusch vor */
const eb_knopf *eb_knopf_klick(eb_spiel *s, const eb_knopfliste *l);
void eb_knoepfe_zeichnen(const eb_blatt *b, const eb_knopfliste *l);

#endif
