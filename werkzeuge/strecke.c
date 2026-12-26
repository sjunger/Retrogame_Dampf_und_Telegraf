#include "strecke.h"

#include "eb_bau.h"

uint8_t eb_strecke_weiter[EB_KARTE_FELDER] = {0};

/* Würde ein schräges Gleisstück ein vorhandenes kreuzen? */
static uint8_t kreuzt(const eb_karte *karte, uint16_t feld, uint8_t r)
{
    const uint16_t a = eb_karte_nachbar(feld, (uint8_t)((r + 7) & 7));

    return (uint8_t)((r & 1) != 0 && a != EB_KEIN_FELD
                     && ((karte->gleise[a] >> ((r + 2) & 7)) & 1) != 0);
}

void eb_strecke_suchen(const eb_welt *welt, uint16_t start, uint16_t ziel)
{
    static int32_t preis[EB_KARTE_FELDER];
    static uint16_t schlange[EB_KARTE_FELDER];
    static uint8_t wartet[EB_KARTE_FELDER];
    uint32_t erster = 0, anzahl = 1;
    uint32_t i;
    uint8_t r;

    for (i = 0; i < EB_KARTE_FELDER; i++) {
        preis[i] = 2000000000L;
        wartet[i] = 0;
    }
    /* Vom Ziel aus rückwärts, dann zeigt weiter[] vom Start zum Ziel */
    preis[ziel] = 0;
    schlange[0] = ziel;
    while (anzahl > 0) {
        const uint16_t feld = schlange[erster];

        erster = (erster + 1) % EB_KARTE_FELDER;
        anzahl--;
        wartet[feld] = 0;
        for (r = 0; r < 8; r++) {
            const uint16_t n = eb_karte_nachbar(feld, r);
            int32_t neu;

            /* Fremde Städte umfahren */
            if (n == EB_KEIN_FELD || (eb_karte_art(&welt->karte, n) == EB_STADT && n != start)
                || kreuzt(&welt->karte, feld, r)) {
                continue;
            }
            /* Vorhandenes Gleis mitbenutzen */
            neu = preis[feld];
            if (((welt->karte.gleise[feld] >> r) & 1) == 0) {
                neu += eb_bau_gleiskosten(welt, feld, r);
            }
            if (neu < preis[n]) {
                preis[n] = neu;
                eb_strecke_weiter[n] = (uint8_t)((r + 4) & 7);
                if (!wartet[n]) {
                    wartet[n] = 1;
                    schlange[(erster + anzahl) % EB_KARTE_FELDER] = n;
                    anzahl++;
                }
            }
        }
    }
}

uint8_t eb_wagen_waehlen(const eb_welt *welt, uint8_t a, uint8_t b, uint8_t *liste)
{
    const eb_stadt *sa = &welt->staedte[a];
    const eb_stadt *sb = &welt->staedte[b];
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < welt->daten->anzahl_waren && anzahl < 6; i++) {
        if ((sa->angebot[i] != 0 && sb->bedarf[i] != 0)
            || (sb->angebot[i] != 0 && sa->bedarf[i] != 0)) {
            liste[anzahl++] = i;
        }
    }
    return anzahl;
}
