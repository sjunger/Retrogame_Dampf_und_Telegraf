#include "eb_kreuzung.h"

/* Stelle in der Liste, anzahl_kreuzungen = nicht gefunden */
static uint8_t suchen(const eb_welt *welt, uint16_t feld)
{
    uint8_t i = 0;

    while (i < welt->anzahl_kreuzungen && welt->kreuzungen[i].feld != feld) {
        i++;
    }
    return i;
}

/* 0 oder 1, 2 = Die Firma ist nicht beteiligt */
static uint8_t seite(const eb_kreuzung *k, uint8_t firma)
{
    return (uint8_t)(k->firma[0] == firma + 1 ? 0 : k->firma[1] == firma + 1 ? 1 : 2);
}

/* Genau zwei Gleise, die sich gegenüberliegen */
static uint8_t gerade(uint8_t gleise)
{
    return (uint8_t)(gleise == 0x11 || gleise == 0x22 || gleise == 0x44 || gleise == 0x88);
}

uint8_t eb_kreuzung_gleise(const eb_welt *welt, uint16_t feld, uint8_t firma)
{
    const uint8_t besitzer = eb_karte_besitzer(&welt->karte, feld);

    if (besitzer == EB_KREUZUNG) {
        const eb_kreuzung *k = &welt->kreuzungen[suchen(welt, feld)];
        const uint8_t s = seite(k, firma);

        return s < 2 ? k->gleise[s] : 0;
    }
    return besitzer == firma + 1 ? welt->karte.gleise[feld] : 0;
}

uint8_t eb_kreuzung_besitzer(const eb_welt *welt, uint16_t feld, uint8_t richtung)
{
    const uint8_t besitzer = eb_karte_besitzer(&welt->karte, feld);

    if (((welt->karte.gleise[feld] >> richtung) & 1) == 0) {
        return 0;
    }
    if (besitzer == EB_KREUZUNG) {
        const eb_kreuzung *k = &welt->kreuzungen[suchen(welt, feld)];

        return k->firma[((k->gleise[0] >> richtung) & 1) != 0 ? 0 : 1];
    }
    return besitzer;
}

uint8_t eb_kreuzung_leitung(const eb_welt *welt, uint16_t feld, uint8_t firma)
{
    const uint8_t besitzer = eb_karte_besitzer(&welt->karte, feld);

    if (!eb_karte_leitung(&welt->karte, feld)) {
        return 0;
    }
    if (besitzer == EB_KREUZUNG) {
        const eb_kreuzung *k = &welt->kreuzungen[suchen(welt, feld)];
        const uint8_t s = seite(k, firma);

        return s < 2 ? k->leitung[s] : 0;
    }
    return (uint8_t)(besitzer == firma + 1);
}

uint8_t eb_kreuzung_fremd(const eb_welt *welt, uint16_t feld, uint8_t firma)
{
    const uint8_t besitzer = eb_karte_besitzer(&welt->karte, feld);

    return (uint8_t)(besitzer != 0 && besitzer != firma + 1);
}

/* Darf eine Linie dieser Firma in dieser Richtung über das fremde Feld? */
static uint8_t ueberquerbar(const eb_welt *welt, uint16_t feld, uint8_t firma, uint8_t richtung,
                            uint8_t mit_gleis)
{
    const uint8_t linie = (uint8_t)(0x11U << (richtung & 3));
    uint8_t andere = welt->karte.gleise[feld];

    if (eb_karte_halteplatz(&welt->karte, feld)) {
        return 0;
    }
    if (eb_karte_besitzer(&welt->karte, feld) == EB_KREUZUNG) {
        const eb_kreuzung *k = &welt->kreuzungen[suchen(welt, feld)];
        const uint8_t s = seite(k, firma);

        if (s == 2 || (mit_gleis && k->gleise[s] != 0 && k->gleise[s] != linie)) {
            return 0;
        }
        andere = k->gleise[1 - s];
    }
    return (uint8_t)(andere == 0 || (gerade(andere) && andere != linie));
}

/* Liegt alles schon, was der Befehl auf diesem Feld bauen würde? */
static uint8_t liegt_schon(const eb_welt *welt, const eb_befehl *b, uint16_t feld, uint16_t i)
{
    uint8_t noetig = 0;

    if (b->art != EB_BEFEHL_GLEIS) {
        return eb_kreuzung_leitung(welt, feld, b->firma);
    }
    if (i < b->laenge) {
        noetig = (uint8_t)(1U << b->richtung);
    }
    if (i > 0) {
        noetig = (uint8_t)(noetig | (1U << ((b->richtung + 4) & 7)));
    }
    return (uint8_t)((eb_kreuzung_gleise(welt, feld, b->firma) & noetig) == noetig);
}

uint8_t eb_kreuzung_pruefen(const eb_welt *welt, const eb_befehl *b)
{
    const uint8_t mit_gleis = (uint8_t)(b->art == EB_BEFEHL_GLEIS);
    uint16_t feld = eb_karte_feld(b->x, b->y);
    uint16_t neue = 0;
    uint8_t davor = 1; /* 1 = Das vorige Feld ist fremd oder fehlt */
    uint16_t i;

    for (i = 0; i <= b->laenge; i++) {
        const uint16_t naechstes = eb_karte_nachbar(feld, b->richtung);
        const uint8_t fremd = eb_kreuzung_fremd(welt, feld, b->firma);

        if (fremd && !liegt_schon(welt, b, feld, i)) {
            if (i == 0 || i == b->laenge) {
                return EB_FREMDER_BESITZ;
            }
            if (naechstes == EB_KEIN_FELD) {
                return EB_AUSSERHALB;
            }
            if (davor || eb_kreuzung_fremd(welt, naechstes, b->firma)
                || !ueberquerbar(welt, feld, b->firma, b->richtung, mit_gleis)) {
                return EB_NUR_QUER;
            }
            if (eb_karte_besitzer(&welt->karte, feld) != EB_KREUZUNG) {
                neue++;
                if (welt->anzahl_kreuzungen + neue > EB_MAX_KREUZUNGEN) {
                    return EB_ZU_VIELE_KREUZUNGEN;
                }
            }
        }
        if (naechstes == EB_KEIN_FELD) {
            break; /* meldet der Aufrufer, wenn es noch weitergehen sollte */
        }
        davor = fremd;
        feld = naechstes;
    }
    return EB_OK;
}

/* Macht aus einem fremden Feld eine Kreuzung. Ergebnis: die Seite der Firma */
static eb_kreuzung *beteiligen(eb_welt *welt, uint16_t feld, uint8_t firma, uint8_t *s)
{
    eb_karte *karte = &welt->karte;
    eb_kreuzung *k = &welt->kreuzungen[suchen(welt, feld)];

    if (eb_karte_besitzer(karte, feld) != EB_KREUZUNG) {
        k->feld = feld;
        k->firma[0] = eb_karte_besitzer(karte, feld);
        k->firma[1] = (uint8_t)(firma + 1);
        k->gleise[0] = karte->gleise[feld];
        k->gleise[1] = 0;
        k->leitung[0] = eb_karte_leitung(karte, feld);
        k->leitung[1] = 0;
        welt->anzahl_kreuzungen++;
        eb_karte_besitzer_setzen(karte, feld, EB_KREUZUNG);
    }
    *s = seite(k, firma);
    return k;
}

/* Überträgt die Kreuzung auf die Karte. Hat eine Firma nichts mehr darauf,
   gehört das Feld wieder der anderen allein. */
static void abgleichen(eb_welt *welt, eb_kreuzung *k)
{
    eb_karte *karte = &welt->karte;
    const uint16_t feld = k->feld;
    uint8_t s;

    karte->gleise[feld] = (uint8_t)(k->gleise[0] | k->gleise[1]);
    eb_karte_leitung_setzen(karte, feld, (uint8_t)(k->leitung[0] | k->leitung[1]));
    for (s = 0; s < 2; s++) {
        if (k->gleise[s] == 0 && !k->leitung[s]) {
            eb_karte_besitzer_setzen(karte, feld, k->firma[1 - s]);
            welt->anzahl_kreuzungen--;
            *k = welt->kreuzungen[welt->anzahl_kreuzungen];
            return;
        }
    }
}

/* Ein Feld ohne Gleis und Leitung gehört niemandem mehr */
static void besitz_eintragen(eb_karte *karte, uint16_t feld, uint8_t firma)
{
    const uint8_t leer =
        (uint8_t)(karte->gleise[feld] == 0 && !eb_karte_leitung(karte, feld));

    eb_karte_besitzer_setzen(karte, feld, leer ? 0 : (uint8_t)(firma + 1));
}

void eb_kreuzung_gleis_setzen(eb_welt *welt, uint16_t feld, uint8_t firma, uint8_t gleise,
                              uint8_t an)
{
    uint8_t *ziel = &welt->karte.gleise[feld];
    eb_kreuzung *k = 0;
    uint8_t s;

    if (eb_kreuzung_fremd(welt, feld, firma)) {
        k = beteiligen(welt, feld, firma, &s);
        ziel = &k->gleise[s];
    }
    *ziel = (uint8_t)(an ? *ziel | gleise : *ziel & ~gleise);
    if (k != 0) {
        abgleichen(welt, k);
    } else {
        besitz_eintragen(&welt->karte, feld, firma);
    }
}

void eb_kreuzung_leitung_setzen(eb_welt *welt, uint16_t feld, uint8_t firma, uint8_t an)
{
    if (eb_kreuzung_fremd(welt, feld, firma)) {
        uint8_t s;
        eb_kreuzung *k = beteiligen(welt, feld, firma, &s);

        k->leitung[s] = an;
        abgleichen(welt, k);
    } else {
        eb_karte_leitung_setzen(&welt->karte, feld, an);
        besitz_eintragen(&welt->karte, feld, firma);
    }
}

void eb_kreuzung_uebertragen(eb_welt *welt, uint8_t von, uint8_t nach)
{
    eb_karte *karte = &welt->karte;
    uint16_t feld;
    uint8_t i = 0;

    for (feld = 0; feld < EB_KARTE_FELDER; feld++) {
        if ((karte->besitz[feld] & EB_BIT_BESITZER) == von + 1) {
            eb_karte_besitzer_setzen(karte, feld, (uint8_t)(nach + 1));
        }
    }
    while (i < welt->anzahl_kreuzungen) {
        eb_kreuzung *k = &welt->kreuzungen[i];
        const uint8_t s = seite(k, von);

        if (s < 2 && k->firma[1 - s] == nach + 1) {
            /* Beide Gleise gehören jetzt derselben Firma */
            eb_karte_besitzer_setzen(karte, k->feld, (uint8_t)(nach + 1));
            welt->anzahl_kreuzungen--;
            *k = welt->kreuzungen[welt->anzahl_kreuzungen];
            continue;
        }
        if (s < 2) {
            k->firma[s] = (uint8_t)(nach + 1);
        }
        i++;
    }
}

uint8_t eb_kreuzung_gueltig(const eb_welt *welt)
{
    const eb_karte *karte = &welt->karte;
    uint16_t anzahl = 0;
    uint16_t feld;
    uint8_t i, s;

    if (welt->anzahl_kreuzungen > EB_MAX_KREUZUNGEN) {
        return 0;
    }
    for (i = 0; i < welt->anzahl_kreuzungen; i++) {
        const eb_kreuzung *k = &welt->kreuzungen[i];

        if (k->feld >= EB_KARTE_FELDER || suchen(welt, k->feld) != i
            || eb_karte_besitzer(karte, k->feld) != EB_KREUZUNG
            || eb_karte_halteplatz(karte, k->feld) || k->firma[0] == k->firma[1]
            || (k->gleise[0] & k->gleise[1]) != 0
            || (k->gleise[0] | k->gleise[1]) != karte->gleise[k->feld]
            || (k->leitung[0] | k->leitung[1]) != eb_karte_leitung(karte, k->feld)) {
            return 0;
        }
        for (s = 0; s < 2; s++) {
            if (k->firma[s] == 0 || k->firma[s] > EB_MAX_FIRMEN || k->leitung[s] > 1
                || (k->gleise[s] == 0 ? !k->leitung[s] : !gerade(k->gleise[s]))) {
                return 0;
            }
        }
    }
    for (feld = 0; feld < EB_KARTE_FELDER; feld++) {
        anzahl = (uint16_t)(anzahl + (eb_karte_besitzer(karte, feld) == EB_KREUZUNG));
    }
    return (uint8_t)(anzahl == welt->anzahl_kreuzungen);
}
