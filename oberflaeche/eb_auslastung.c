#include "eb_auslastung.h"

void eb_auslastung_start(eb_auslastung *a)
{
    uint32_t i;

    for (i = 0; i < EB_STELLEN; i++) {
        a->stelle[i] = 0;
    }
    a->anzahl = 0;
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        a->laenge[i] = 0;
        a->bis[i] = EB_KEIN_FELD;
    }
    a->monate = 0;
    a->dieser_monat = 0;
}

/* Stelle, an der ein Stück steht oder stehen müsste. Mindestens die Hälfte der
   Stellen ist frei, die Suche endet also immer. */
static uint16_t suchen(const eb_auslastung *a, uint16_t feld, uint8_t richtung)
{
    const uint32_t kennzahl = ((uint32_t)feld << 2) | richtung;
    uint16_t i = (uint16_t)((kennzahl * 0x9E3779B1UL & 0xFFFFFFFFUL) >> 19);

    while (a->stelle[i] != 0) {
        const uint16_t nummer = (uint16_t)(a->stelle[i] - 1);

        if (a->feld[nummer] == feld && a->richtung[nummer] == richtung) {
            break;
        }
        i = (uint16_t)((i + 1) & (EB_STELLEN - 1));
    }
    return i;
}

/* Jedes Stück hat zwei Enden, gezählt wird es bei dem mit Richtung 0 bis 3 */
static uint16_t stueck(const eb_auslastung *a, uint16_t *feld, uint8_t *richtung)
{
    if (*richtung >= 4) {
        *feld = eb_netz_schritt(*feld, *richtung);
        *richtung = (uint8_t)(*richtung - 4);
    }
    return suchen(a, *feld, *richtung);
}

/* Nummer eines Stücks, ein neues wird eingetragen. EB_STUECKE = kein Platz mehr */
static uint16_t eintragen(eb_auslastung *a, uint16_t feld, uint8_t richtung)
{
    const uint16_t i = stueck(a, &feld, &richtung);

    if (a->stelle[i] == 0) {
        if (a->anzahl == EB_STUECKE) {
            return EB_STUECKE;
        }
        a->feld[a->anzahl] = feld;
        a->richtung[a->anzahl] = richtung;
        a->prozent[a->anzahl] = 0;
        a->tage[a->anzahl] = 0;
        a->anzahl++;
        a->stelle[i] = a->anzahl;
    }
    return (uint16_t)(a->stelle[i] - 1);
}

/* Wirft Stücke hinaus, auf denen lange nichts mehr fuhr. Nur nach einem
   abgeschlossenen Monat, dann ist tage überall 0. */
static void aufraeumen(eb_auslastung *a)
{
    uint16_t *neu = a->stelle; /* solange die Tabelle leer ist: neue Nummern plus 1 */
    uint16_t i, k;
    uint16_t n = 0;

    for (i = 0; i < EB_STELLEN; i++) {
        neu[i] = 0;
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        for (k = 0; k < a->laenge[i]; k++) {
            neu[a->pfad[i][k]] = 1;
        }
    }
    for (i = 0; i < a->anzahl; i++) {
        if (neu[i] != 0 || a->prozent[i] != 0) {
            a->feld[n] = a->feld[i];
            a->richtung[n] = a->richtung[i];
            a->prozent[n] = a->prozent[i];
            a->tage[n] = 0;
            neu[i] = ++n;
        }
    }
    a->anzahl = n;
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        for (k = 0; k < a->laenge[i]; k++) {
            a->pfad[i][k] = (uint16_t)(neu[a->pfad[i][k]] - 1);
        }
    }
    for (i = 0; i < EB_STELLEN; i++) {
        a->stelle[i] = 0;
    }
    for (i = 0; i < n; i++) {
        a->stelle[suchen(a, a->feld[i], a->richtung[i])] = (uint16_t)(i + 1);
    }
}

/* Der Kern merkt sich auf jedem belegten Feld, wie es dort weitergeht */
static void abschnitt_merken(eb_auslastung *a, const eb_welt *welt, uint8_t nummer)
{
    const eb_zug *zug = &welt->zuege[nummer];
    uint16_t feld = zug->feld;
    uint8_t richtung = zug->richtung;
    uint16_t n = 0;
    uint16_t schritte;

    for (schritte = 0; schritte < EB_PFAD; schritte++) {
        const uint16_t i = eintragen(a, feld, richtung);

        if (i < EB_STUECKE) {
            a->pfad[nummer][n++] = i;
        }
        feld = eb_netz_schritt(feld, richtung);
        if (feld == zug->bis || !eb_karte_belegt(&welt->karte, feld)) {
            break;
        }
        richtung = eb_karte_wegrichtung(&welt->karte, feld);
    }
    a->laenge[nummer] = n;
    a->bis[nummer] = zug->bis;
}

static void monat_abschliessen(eb_auslastung *a)
{
    uint16_t i;

    for (i = 0; i < a->anzahl; i++) {
        const uint16_t neu = (uint16_t)((uint16_t)a->tage[i] * 100 / a->dieser_monat);

        /* Neue Monate zählen ein Viertel, so folgt die Farbe einem Umbau bald */
        a->prozent[i] =
            (uint8_t)(a->monate == 0 ? neu : (uint16_t)((uint16_t)a->prozent[i] * 3 + neu) / 4);
        a->tage[i] = 0;
    }
    a->dieser_monat = 0;
    if (a->monate < 255) {
        a->monate++;
    }
    if (a->anzahl > EB_STUECKE / 4 * 3) {
        aufraeumen(a);
    }
}

void eb_auslastung_tick(eb_auslastung *a, const eb_welt *welt)
{
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *zug = &welt->zuege[i];

        if (zug->besitzer == 0 || zug->zustand != EB_ZUG_FAEHRT) {
            a->laenge[i] = 0;
            a->bis[i] = EB_KEIN_FELD;
        } else if (a->bis[i] != zug->bis) {
            abschnitt_merken(a, welt, i);
        }
    }
    if (welt->datum.viertel != 0) {
        return;
    }
    a->dieser_monat++;
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        uint16_t k;

        for (k = 0; k < a->laenge[i]; k++) {
            uint8_t *tage = &a->tage[a->pfad[i][k]];

            /* An Weichen können sich zwei Abschnitte berühren */
            if (*tage < a->dieser_monat) {
                (*tage)++;
            }
        }
    }
    if (welt->datum.tag == EB_TAGE_PRO_MONAT) {
        monat_abschliessen(a);
    }
}

uint8_t eb_auslastung_stueck(const eb_auslastung *a, uint16_t feld, uint8_t richtung)
{
    uint16_t i = a->stelle[stueck(a, &feld, &richtung)];

    if (i == 0) {
        return 0;
    }
    i--;
    if (a->monate == 0) {
        return a->dieser_monat == 0
                   ? (uint8_t)0
                   : (uint8_t)((uint16_t)a->tage[i] * 100 / a->dieser_monat);
    }
    return a->prozent[i];
}

uint8_t eb_auslastung_feld(const eb_auslastung *a, const eb_karte *karte, uint16_t feld)
{
    uint8_t hoechste = 0;
    uint8_t r;

    for (r = 0; r < 8; r++) {
        if (((karte->gleise[feld] >> r) & 1) != 0) {
            const uint8_t wert = eb_auslastung_stueck(a, feld, r);

            hoechste = wert > hoechste ? wert : hoechste;
        }
    }
    return hoechste;
}
