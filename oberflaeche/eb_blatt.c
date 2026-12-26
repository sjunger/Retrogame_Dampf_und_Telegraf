#include "eb_blatt.h"

#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_klang.h"
#include "eb_schrift.h"
#include "eb_zeichnen.h"

const uint8_t *eb_blatt_txt(const eb_blatt *b, uint16_t nummer)
{
    return eb_text(&b->s->texte, nummer);
}

void eb_blatt_text(const eb_blatt *b, int16_t x, int16_t y, const uint8_t *t, uint8_t farbe)
{
    eb_zeichne_text((int16_t)(b->x + x), (int16_t)(b->y + y), t, farbe);
}

void eb_blatt_rechts(const eb_blatt *b, int16_t x, int16_t y, const uint8_t *t, uint8_t farbe)
{
    eb_blatt_text(b, (int16_t)(x - eb_text_breite(t)), y, t, farbe);
}

void eb_blatt_zahl(const eb_blatt *b, int16_t x, int16_t y, int32_t wert, uint8_t farbe)
{
    uint8_t zahl[16];

    eb_text_zahl(&b->s->texte, wert, zahl, sizeof(zahl));
    eb_blatt_rechts(b, x, y, zahl, farbe);
}

void eb_blatt_flaeche(const eb_blatt *b, int16_t x, int16_t y, int16_t breite, int16_t hoehe,
                      uint8_t farbe)
{
    eb_zeichne_flaeche((int16_t)(b->x + x), (int16_t)(b->y + y), breite, hoehe, farbe);
}

static uint8_t schriftpunkt(uint8_t zeichen, int16_t x, int16_t y)
{
    return (uint8_t)(x >= 0 && x < 8 && y >= 0 && y < EB_SCHRIFT_HOEHE
                     && (eb_schrift_muster[zeichen][y] & (0x80 >> x)) != 0);
}

void eb_blatt_text_gross(const eb_blatt *b, int16_t x, int16_t y, const uint8_t *t, uint8_t farbe)
{
    int16_t zx, zy;

    x = (int16_t)(x - (int16_t)eb_text_breite(t));
    for (; *t != 0; t++) {
        const uint8_t nr = (uint8_t)(*t - EB_SCHRIFT_ERSTES);

        if (*t < EB_SCHRIFT_ERSTES || nr >= EB_SCHRIFT_ANZAHL) {
            continue;
        }
        for (zy = 0; zy < 2 * EB_SCHRIFT_HOEHE; zy++) {
            for (zx = 0; zx < 16; zx++) {
                const int16_t px = (int16_t)(zx / 2), py = (int16_t)(zy / 2);
                const int16_t dx = (int16_t)((zx & 1) != 0 ? 1 : -1);
                const int16_t dy = (int16_t)((zy & 1) != 0 ? 1 : -1);
                const uint8_t neben = schriftpunkt(nr, (int16_t)(px + dx), py);
                uint8_t an = schriftpunkt(nr, px, py);

                /* Treppen an schrägen Linien füllen. Ecken bleiben scharf. */
                if (!an && neben && schriftpunkt(nr, px, (int16_t)(py + dy))
                    && !schriftpunkt(nr, (int16_t)(px - dx), py)
                    && !schriftpunkt(nr, px, (int16_t)(py - dy))
                    && !schriftpunkt(nr, (int16_t)(px + dx), (int16_t)(py + dy))) {
                    an = 1;
                }
                if (an) {
                    eb_blatt_flaeche(b, (int16_t)(x + zx), (int16_t)(y + zy), 1, 1, farbe);
                }
            }
        }
        x = (int16_t)(x + 2 * eb_schrift_breite[nr]);
    }
}

void eb_schild(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint8_t farbe)
{
    if (!eb_zeichne_schmuck(EB_SCHMUCK_SCHILD, x, y, breite, hoehe, farbe)) {
        eb_zeichne_flaeche(x, y, breite, hoehe, farbe);
        eb_zeichne_flaeche((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(breite - 2),
                           (int16_t)(hoehe - 2), EB_FARBE_WEISS);
    }
}

void eb_blatt_rahmen(const eb_blatt *b, int16_t breite, int16_t hoehe, const uint8_t *titel)
{
    uint8_t i;

    if (eb_zeichne_schmuck(EB_SCHMUCK_FENSTER, b->x, b->y, breite, hoehe, 0)) {
        eb_blatt_text(b, 5, 3, titel, EB_FARBE_WEISS);
        return;
    }
    eb_blatt_flaeche(b, 0, 0, breite, hoehe, EB_FARBE_TEXT);
    eb_blatt_flaeche(b, 1, 1, (int16_t)(breite - 2), EB_TITEL_HOEHE - 1, EB_FARBE_LEISTE);
    eb_blatt_flaeche(b, 1, EB_TITEL_HOEHE + 1, (int16_t)(breite - 2),
                     (int16_t)(hoehe - EB_TITEL_HOEHE - 2), EB_FARBE_PAPIER);
    eb_blatt_text(b, 5, 3, titel, EB_FARBE_TEXT);
    /* Kreuz zum Schließen */
    eb_blatt_flaeche(b, (int16_t)(breite - EB_SCHLUSS_BREITE), 1, 1, EB_TITEL_HOEHE - 1,
                     EB_FARBE_TEXT);
    for (i = 0; i < 7; i++) {
        eb_blatt_flaeche(b, (int16_t)(breite - 11 + i), (int16_t)(4 + i), 2, 1, EB_FARBE_TEXT);
        eb_blatt_flaeche(b, (int16_t)(breite - 5 - i), (int16_t)(4 + i), 2, 1, EB_FARBE_TEXT);
    }
}

void eb_blatt_reiter(const eb_blatt *b, int16_t x, int16_t breite, const uint8_t *t, uint8_t aktiv)
{
    const int16_t mitte = (int16_t)(x + (breite - (int16_t)eb_text_breite(t)) / 2);

    if (eb_zeichne_schmuck(EB_SCHMUCK_REITER, (int16_t)(b->x + x), (int16_t)(b->y + 1), breite,
                           EB_TITEL_HOEHE - 1, aktiv)) {
        eb_blatt_text(b, mitte, 3, t, aktiv ? EB_FARBE_TEXT : EB_FARBE_WEISS);
        return;
    }
    eb_blatt_flaeche(b, x, 1, 1, EB_TITEL_HOEHE - 1, EB_FARBE_TEXT);
    eb_blatt_flaeche(b, (int16_t)(x + 1), 1, (int16_t)(breite - 1),
                     (int16_t)(EB_TITEL_HOEHE - 1 + aktiv),
                     aktiv ? EB_FARBE_PAPIER : EB_FARBE_LEISTE);
    eb_blatt_text(b, mitte, 3, t, EB_FARBE_TEXT);
}

void eb_blatt_knopf(const eb_blatt *b, int16_t x, int16_t y, int16_t breite, int16_t hoehe,
                    const uint8_t *t, uint8_t geht)
{
    if (!eb_zeichne_schmuck(EB_SCHMUCK_KNOPF, (int16_t)(b->x + x), (int16_t)(b->y + y), breite,
                            hoehe, geht)) {
        eb_blatt_flaeche(b, x, y, breite, hoehe, geht ? EB_FARBE_TEXT : EB_FARBE_GRAU);
        eb_blatt_flaeche(b, (int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(breite - 2),
                         (int16_t)(hoehe - 2), geht ? EB_FARBE_WEISS : EB_FARBE_PAPIER);
    }
    eb_blatt_text(b, (int16_t)(x + (breite - (int16_t)eb_text_breite(t) + 1) / 2),
                  (int16_t)(y + (hoehe - 9) / 2), t, geht ? EB_FARBE_TEXT : EB_FARBE_GRAU);
}

eb_knopf *eb_knopf_neu(eb_knopfliste *l, int16_t x, int16_t y, int16_t breite, uint16_t text,
                       uint8_t aktion, uint8_t wert)
{
    eb_knopf *k = &l->k[l->anzahl < EB_MAX_KNOEPFE - 1 ? l->anzahl++ : l->anzahl];

    k->x = x;
    k->y = y;
    k->breite = breite;
    k->hoehe = EB_KNOPFHOEHE;
    k->text = text;
    k->aktion = aktion;
    k->wert = wert;
    k->geht = 1;
    return k;
}

const eb_knopf *eb_knopf_getroffen(const eb_spiel *s, const eb_knopfliste *l)
{
    const int16_t x = (int16_t)(s->ansicht.maus_x - eb_fenster_x(s));
    const int16_t y = (int16_t)(s->ansicht.maus_y - eb_fenster_y(s));
    uint8_t i;

    for (i = 0; i < l->anzahl; i++) {
        const eb_knopf *k = &l->k[i];

        if (x >= k->x && x < k->x + k->breite && y >= k->y && y < k->y + k->hoehe) {
            return k;
        }
    }
    return 0;
}

const eb_knopf *eb_knopf_klick(eb_spiel *s, const eb_knopfliste *l)
{
    const eb_knopf *k = eb_knopf_getroffen(s, l);

    if (k != 0) {
        eb_klang(s, k->geht ? EB_KLANG_KLICK : EB_KLANG_NEIN);
    }
    return k;
}

void eb_knoepfe_zeichnen(const eb_blatt *b, const eb_knopfliste *l)
{
    uint8_t i;

    for (i = 0; i < l->anzahl; i++) {
        const eb_knopf *k = &l->k[i];

        if (k->text != EB_ZEILENKNOPF) {
            eb_blatt_knopf(b, k->x, k->y, k->breite, k->hoehe, eb_blatt_txt(b, k->text), k->geht);
        }
    }
}
