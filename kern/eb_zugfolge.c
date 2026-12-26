#include "eb_zugfolge.h"

#include "eb_kreuzung.h"

/* Wie eb_kreuzung_leitung, für die Felder, über die der Zug fährt: Außer auf
   Kreuzungen gehören sie seiner Firma. Spart auf dem 68000 den Aufruf. */
static inline uint8_t leitung_da(const eb_welt *welt, uint16_t feld, uint8_t firma)
{
    return (welt->karte.besitz[feld] & EB_BIT_BESITZER) == EB_KREUZUNG
               ? eb_kreuzung_leitung(welt, feld, firma)
               : eb_karte_leitung(&welt->karte, feld);
}

/* Der Zug, dessen hinterstes belegtes Feld dieses ist und dem noch keiner folgt */
static eb_zug *vordermann(eb_welt *welt, uint16_t feld)
{
    eb_zug *z = welt->zuege;
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++, z++) {
        if (z->feld == feld && z->besitzer != 0 && z->zustand == EB_ZUG_FAEHRT && z->belegt) {
            return z->hinten == 0 ? z : 0;
        }
    }
    return 0;
}

uint8_t eb_zugfolge_beginnen(eb_welt *welt, eb_zug *zug, uint8_t ab, uint16_t feld,
                             uint8_t richtung, uint8_t bahnhof, uint16_t ziel)
{
    const eb_karte *karte = &welt->karte;
    const uint16_t erstes = feld;
    const uint8_t firma = (uint8_t)(zug->besitzer - 1);
    uint16_t abstand = 1; /* Felder von hier bis zu ihm */
    uint16_t n;
    eb_zug *vorn;

    /* Kommt er entgegen? Dann zeigt sein Weg hierher zurück. */
    if (eb_karte_wegrichtung(karte, feld) == ((richtung + 4) & 7)) {
        return 0;
    }
    for (feld = eb_netz_schritt(zug->feld, ab); feld != erstes; abstand++) {
        if (!leitung_da(welt, feld, firma)) {
            return 0;
        }
        feld = eb_netz_schritt(feld, eb_karte_wegrichtung(karte, feld));
    }
    if (abstand <= welt->daten->telegraf_abstand) {
        return 0;
    }
    vorn = vordermann(welt, feld);
    if (vorn == 0 || vorn->besitzer != zug->besitzer) {
        return 0;
    }
    /* Will er den ganzen Rest genauso fahren? */
    for (n = 0; !eb_karte_halteplatz(karte, feld); n++) {
        const uint8_t weiter = eb_netz_weiter(karte->gleise[feld], richtung);

        richtung = weiter != 0 ? (uint8_t)(weiter - 1)
                               : eb_netz_abzweig(&welt->netz, karte, feld, richtung, bahnhof, ziel);
        if (!eb_karte_belegt(karte, feld) || !leitung_da(welt, feld, firma)
            || eb_karte_wegrichtung(karte, feld) != richtung || n >= EB_KARTE_FELDER) {
            return 0;
        }
        feld = eb_netz_schritt(feld, richtung);
    }
    if (feld != vorn->bis || !leitung_da(welt, feld, firma)) {
        return 0;
    }
    zug->bis = feld;
    zug->abstand = abstand;
    zug->vorn = (uint8_t)(vorn - welt->zuege + 1);
    vorn->hinten = (uint8_t)(zug - welt->zuege + 1);
    return 1;
}

void eb_zugfolge_weiter(eb_welt *welt, eb_zug *zug)
{
    if (zug->hinten != 0) {
        welt->zuege[zug->hinten - 1].abstand++; /* Das Feld braucht er noch */
    } else if (zug->belegt) {
        eb_karte_freigeben(&welt->karte, zug->feld);
    }
    if (zug->vorn != 0) {
        zug->abstand--;
    }
}

uint8_t eb_zugfolge_zu_dicht(const eb_welt *welt, const eb_zug *zug)
{
    return (uint8_t)(zug->vorn != 0 && zug->abstand <= welt->daten->telegraf_abstand);
}

void eb_zugfolge_beenden(eb_welt *welt, eb_zug *zug)
{
    if (zug->hinten != 0) {
        welt->zuege[zug->hinten - 1].vorn = 0;
        zug->hinten = 0;
    }
    if (zug->vorn != 0) {
        welt->zuege[zug->vorn - 1].hinten = 0;
        zug->vorn = 0;
    }
}
