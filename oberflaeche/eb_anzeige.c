#include "eb_anzeige.h"

#include "eb_kacheln.h"
#include "eb_zeichnen.h"

#define RAND 4
#define TEXT_Y 2

static void leiste(const eb_ansicht *a, int16_t y)
{
    eb_zeichne_flaeche(0, y, a->breite, EB_LEISTE_HOEHE, EB_FARBE_LEISTE);
}

void eb_anzeige_oben(const eb_ansicht *a, const eb_texte *texte)
{
    const int16_t knopf = eb_ansicht_sprachknopf(a, texte);

    leiste(a, 0);
    eb_zeichne_flaeche(0, EB_LEISTE_HOEHE - 1, a->breite, 1, EB_FARBE_TEXT);
    eb_zeichne_text(RAND, TEXT_Y, eb_text(texte, TXT_TITEL), EB_FARBE_TEXT);
    eb_zeichne_flaeche(knopf, 0, (int16_t)(a->breite - knopf), EB_LEISTE_HOEHE - 1,
                       EB_FARBE_PAPIER);
    eb_zeichne_flaeche(knopf, 0, 1, EB_LEISTE_HOEHE - 1, EB_FARBE_TEXT);
    eb_zeichne_text((int16_t)(knopf + RAND), TEXT_Y, eb_text(texte, TXT_SPRACHE_WECHSELN),
                    EB_FARBE_TEXT);
}

void eb_anzeige_unten(const eb_ansicht *a, const eb_texte *texte, const eb_karte *karte)
{
    /* Reihenfolge wie EB_EBENE bis EB_STADT */
    static const uint8_t namen[EB_GELAENDE_ARTEN] = {TXT_EBENE, TXT_WALD,  TXT_HUEGEL,
                                                     TXT_BERG,  TXT_FLUSS, TXT_STADT};
    const int16_t y = (int16_t)(a->hoehe - EB_LEISTE_HOEHE);
    const int16_t text_y = (int16_t)(y + TEXT_Y + 1);
    const uint8_t *const hilfe = eb_text(texte, TXT_KARTE_SCHIEBEN);
    const int16_t hilfe_x = (int16_t)(a->breite - eb_text_breite(hilfe) - RAND);
    int16_t ende = RAND;
    uint8_t feld_x, feld_y;

    leiste(a, y);
    eb_zeichne_flaeche(0, y, a->breite, 1, EB_FARBE_TEXT);
    if (eb_ansicht_feld(a, &feld_x, &feld_y)) {
        uint8_t zahl_x[8];
        uint8_t zahl_y[8];
        uint8_t zeile[40];
        const uint8_t *werte[2];
        const uint8_t art = eb_karte_art(karte, eb_karte_feld(feld_x, feld_y));

        eb_text_zahl(texte, feld_x, zahl_x, sizeof(zahl_x));
        eb_text_zahl(texte, feld_y, zahl_y, sizeof(zahl_y));
        werte[0] = zahl_x;
        werte[1] = zahl_y;
        eb_text_einsetzen(eb_text(texte, TXT_ORT), werte, 2, zeile, sizeof(zeile));
        eb_zeichne_text(RAND, text_y, zeile, EB_FARBE_TEXT);
        /* Feste Spalte, damit der Name beim Bewegen nicht springt */
        eb_zeichne_text(RAND + 90, text_y, eb_text(texte, namen[art]), EB_FARBE_TEXT);
        ende = RAND + 90 + 60;
    }
    /* Auf schmalen Bildschirmen entfällt der Hinweis, solange das Feld angezeigt wird */
    if (hilfe_x >= ende) {
        eb_zeichne_text(hilfe_x, text_y, hilfe, EB_FARBE_TEXT);
    }
}
