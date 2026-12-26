#include "eb_ansicht.h"

#include "eb_karte.h"

static int16_t begrenzen(int16_t wert, int16_t hoechstens)
{
    if (wert > hoechstens) {
        wert = hoechstens;
    }
    return wert < 0 ? 0 : wert;
}

static int16_t fenster_hoehe(const eb_ansicht *a)
{
    return (int16_t)(a->hoehe - 2 * EB_LEISTE_HOEHE);
}

static uint8_t ueber_karte(const eb_ansicht *a)
{
    return (uint8_t)(a->maus_y >= EB_LEISTE_HOEHE && a->maus_y < a->hoehe - EB_LEISTE_HOEHE);
}

void eb_ansicht_start(eb_ansicht *a, int16_t breite, int16_t hoehe)
{
    a->breite = breite;
    a->hoehe = hoehe;
    a->stufe = EB_STUFE_NAH;
    a->karte_x = (int16_t)((EB_KARTE_BREITE * EB_KACHEL - breite) / 2);
    a->karte_y = (int16_t)((EB_KARTE_HOEHE * EB_KACHEL - fenster_hoehe(a)) / 2);
    a->maus_x = (int16_t)(breite / 2);
    a->maus_y = (int16_t)(hoehe / 2);
    a->zieht = 0;
}

void eb_ansicht_schieben(eb_ansicht *a, int16_t dx, int16_t dy)
{
    a->karte_x = begrenzen((int16_t)(a->karte_x + dx), (int16_t)((EB_KARTE_BREITE << a->stufe) - a->breite));
    a->karte_y = begrenzen((int16_t)(a->karte_y + dy), (int16_t)((EB_KARTE_HOEHE << a->stufe) - fenster_hoehe(a)));
}

void eb_ansicht_maus(eb_ansicht *a, int16_t x, int16_t y)
{
    x = begrenzen(x, (int16_t)(a->breite - 1));
    y = begrenzen(y, (int16_t)(a->hoehe - 1));
    if (a->zieht) {
        eb_ansicht_schieben(a, (int16_t)(a->maus_x - x), (int16_t)(a->maus_y - y));
    }
    a->maus_x = x;
    a->maus_y = y;
}

void eb_ansicht_ziehen(eb_ansicht *a, uint8_t gedrueckt)
{
    a->zieht = (uint8_t)(gedrueckt && ueber_karte(a));
}

void eb_ansicht_zoom(eb_ansicht *a, uint8_t naeher)
{
    /* Punkt im Kartenfenster, der stehen bleibt */
    const int16_t x = ueber_karte(a) ? a->maus_x : (int16_t)(a->breite / 2);
    const int16_t y = ueber_karte(a) ? (int16_t)(a->maus_y - EB_LEISTE_HOEHE)
                                     : (int16_t)(fenster_hoehe(a) / 2);

    if (naeher ? a->stufe >= EB_STUFE_NAH : a->stufe <= EB_STUFE_WEIT) {
        return;
    }
    if (naeher) {
        a->stufe++;
        a->karte_x = (int16_t)((a->karte_x + x) * 2 - x);
        a->karte_y = (int16_t)((a->karte_y + y) * 2 - y);
    } else {
        a->stufe--;
        a->karte_x = (int16_t)((a->karte_x + x) / 2 - x);
        a->karte_y = (int16_t)((a->karte_y + y) / 2 - y);
    }
    eb_ansicht_schieben(a, 0, 0);
}

void eb_ansicht_zentrieren(eb_ansicht *a, uint8_t feld_x, uint8_t feld_y)
{
    a->karte_x = (int16_t)(((int16_t)feld_x << a->stufe) - a->breite / 2);
    a->karte_y = (int16_t)(((int16_t)feld_y << a->stufe) - fenster_hoehe(a) / 2);
    eb_ansicht_schieben(a, 0, 0);
}

uint8_t eb_ansicht_taste(eb_ansicht *a, const eb_texte *texte, uint8_t gedrueckt)
{
    eb_ansicht_ziehen(a, gedrueckt);
    if (gedrueckt && a->maus_y < EB_LEISTE_HOEHE && a->maus_x >= eb_ansicht_sprachknopf(a, texte)) {
        return EB_AKTION_SPRACHE;
    }
    return EB_AKTION_KEINE;
}

uint8_t eb_ansicht_feld(const eb_ansicht *a, uint8_t *feld_x, uint8_t *feld_y)
{
    if (!ueber_karte(a)) {
        return 0;
    }
    *feld_x = (uint8_t)((uint16_t)(a->karte_x + a->maus_x) >> a->stufe);
    *feld_y = (uint8_t)((uint16_t)(a->karte_y + a->maus_y - EB_LEISTE_HOEHE) >> a->stufe);
    return 1;
}

int16_t eb_ansicht_sprachknopf(const eb_ansicht *a, const eb_texte *texte)
{
    return (int16_t)(a->breite - eb_text_breite(eb_text(texte, TXT_SPRACHE_WECHSELN)) - 8);
}
