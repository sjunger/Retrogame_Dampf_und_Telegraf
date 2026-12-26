#include "eb_telegraf.h"

#include "eb_kreuzung.h"


#define KEIN_BAHNHOF 254 /* EB_KEINE_STADT heißt: Bahnhof ohne Stadt */
#define STADTBYTES (EB_MAX_STAEDTE / 8)

uint8_t eb_telegraf_vorhanden(const eb_welt *welt)
{
    return (uint8_t)(welt->datum.jahr >= welt->daten->telegraf_ab);
}

/* --- Befehle --- */

/* Beim zweiten Stück eines Auftrags (nummer = 1) gehört das erste Feld schon
   zum vorigen und wird nicht noch einmal gezählt. */
static uint8_t zaehlt(const eb_befehl *b, uint16_t i)
{
    return (uint8_t)(i > 0 || b->nummer != 1);
}

uint8_t eb_telegraf_planen(const eb_welt *welt, const eb_befehl *b, int32_t *kosten)
{
    const eb_karte *karte = &welt->karte;
    const uint8_t bau = (uint8_t)(b->art == EB_BEFEHL_LEITUNG);
    uint16_t feld = eb_karte_feld(b->x, b->y);
    uint8_t gefunden = 0;
    uint8_t fremde = 0; /* 1 = Leitung einer anderen Firma auf dem Weg */
    uint16_t i;

    if (b->richtung > 7) {
        return EB_FALSCHER_WERT;
    }
    if (bau && !eb_telegraf_vorhanden(welt)) {
        return EB_NOCH_NICHT;
    }
    if (bau) {
        const uint8_t kreuzungen = eb_kreuzung_pruefen(welt, b);

        if (kreuzungen != EB_OK) {
            return kreuzungen;
        }
    }
    for (i = 0; i <= b->laenge; i++) {
        const uint8_t da = eb_kreuzung_leitung(welt, feld, b->firma);

        if (!bau && !da && eb_karte_leitung(karte, feld)) {
            fremde = 1;
        }
        if (da != bau && zaehlt(b, i)) {
            gefunden = 1;
            if (bau) {
                *kosten += eb_kreuzung_gleise(welt, feld, b->firma) != 0
                               ? welt->daten->leitung_gleis
                                                    : welt->daten->leitung_feld;
            }
        }
        if (i < b->laenge) {
            feld = eb_karte_nachbar(feld, b->richtung);
            if (feld == EB_KEIN_FELD) {
                return EB_AUSSERHALB;
            }
        }
    }
    return gefunden ? EB_OK : fremde ? EB_FREMDER_BESITZ : EB_NICHTS_ZU_TUN;
}

void eb_telegraf_ausfuehren(eb_welt *welt, const eb_befehl *b)
{
    const uint8_t bau = (uint8_t)(b->art == EB_BEFEHL_LEITUNG);
    uint16_t feld = eb_karte_feld(b->x, b->y);
    uint16_t i;

    for (i = 0; i <= b->laenge; i++) {
        if (zaehlt(b, i) && eb_kreuzung_leitung(welt, feld, b->firma) != bau) {
            eb_kreuzung_leitung_setzen(welt, feld, b->firma, bau);
        }
        if (i < b->laenge) {
            feld = eb_karte_nachbar(feld, b->richtung);
        }
    }
}

/* --- Wer hängt woran? ---

   Die Karte wird einmal zeilenweise gelesen. Jedes Feld mit Leitung bekommt
   die Nummer des Drahtes, zu dem es gehört. Treffen sich zwei Drähte, werden
   sie zu einem. Es reicht, die vorige Zeile zu kennen: Reicht ein Draht nicht
   in die aktuelle, ist er fertig. */

static uint8_t neuer_draht(eb_drahtplan *p, uint8_t firma)
{
    uint8_t i, k;

    for (i = 0; i < EB_MAX_DRAEHTE; i++) {
        eb_draht *d = &p->draht[i];

        if (d->firma == 0) {
            d->firma = firma;
            d->bahnhof = KEIN_BAHNHOF;
            d->mehrere = 0;
            for (k = 0; k < STADTBYTES; k++) {
                d->staedte[k] = 0;
            }
            return (uint8_t)(i + 1);
        }
    }
    return 0; /* So viele getrennte Drähte nebeneinander: der Rest zählt nicht */
}

static void bahnhof_anhaengen(eb_draht *d, uint8_t stadt)
{
    if (d->bahnhof == KEIN_BAHNHOF) {
        d->bahnhof = stadt;
    } else if (d->bahnhof != stadt) {
        d->mehrere = 1;
    }
}

/* Beide Nummern gehören zu derselben Firma. Ergebnis: die gemeinsame */
static uint8_t vereinen(eb_drahtplan *p, uint8_t a, uint8_t b)
{
    eb_draht *behalten, *weg;
    uint16_t x;
    uint8_t k;

    if (a == b || b == 0) {
        return a;
    }
    if (a == 0) {
        return b;
    }
    behalten = &p->draht[a - 1];
    weg = &p->draht[b - 1];
    for (k = 0; k < STADTBYTES; k++) {
        behalten->staedte[k] = (uint8_t)(behalten->staedte[k] | weg->staedte[k]);
    }
    if (weg->bahnhof != KEIN_BAHNHOF) {
        bahnhof_anhaengen(behalten, weg->bahnhof);
    }
    behalten->mehrere = (uint8_t)(behalten->mehrere | weg->mehrere);
    weg->firma = 0;
    for (x = 0; x < EB_KARTE_BREITE; x++) {
        for (k = 0; k < 4; k++) {
            uint8_t *nummer = &p->zeile[k >> 1][k & 1][x];

            if (*nummer == b) {
                *nummer = a;
            }
        }
    }
    return a;
}

/* Der Draht eines Nachbarfelds, wenn er derselben Firma gehört */
static uint8_t von_dort(const eb_drahtplan *p, uint8_t zeile, int16_t x, uint8_t firma)
{
    uint8_t lage;

    if (x < 0 || x >= EB_KARTE_BREITE) {
        return 0;
    }
    for (lage = 0; lage < 2; lage++) {
        const uint8_t nummer = p->zeile[zeile][lage][x];

        if (nummer != 0 && p->draht[nummer - 1].firma == firma) {
            return nummer;
        }
    }
    return 0;
}

/* Feld mit Leitung dieser Firma. Ergebnis 0: kein Platz für noch einen Draht */
static uint8_t anknuepfen(eb_drahtplan *p, uint8_t dran, uint8_t lage, int16_t x, uint8_t y,
                          uint8_t firma)
{
    const uint8_t davor = (uint8_t)(1 - dran);
    uint8_t nummer = von_dort(p, dran, (int16_t)(x - 1), firma);

    nummer = vereinen(p, nummer, von_dort(p, davor, (int16_t)(x - 1), firma));
    nummer = vereinen(p, nummer, von_dort(p, davor, x, firma));
    nummer = vereinen(p, nummer, von_dort(p, davor, (int16_t)(x + 1), firma));
    if (nummer == 0) {
        nummer = neuer_draht(p, firma);
    }
    if (nummer != 0) {
        p->draht[nummer - 1].zeile = y;
        p->zeile[dran][lage][x] = nummer;
    }
    return nummer;
}

/* Trägt die Städte ein, die an diesem Draht hängen */
static void fertig(eb_draht *d, uint8_t (*verbunden)[STADTBYTES])
{
    const uint8_t firma = (uint8_t)(d->firma - 1);
    uint8_t k;

    d->firma = 0;
    if (d->bahnhof == KEIN_BAHNHOF) {
        return;
    }
    if (!d->mehrere && d->bahnhof != EB_KEINE_STADT) {
        /* Der eigene Bahnhof der Stadt genügt nicht */
        d->staedte[d->bahnhof >> 3] =
            (uint8_t)(d->staedte[d->bahnhof >> 3] & ~(1U << (d->bahnhof & 7)));
    }
    for (k = 0; k < STADTBYTES; k++) {
        verbunden[firma][k] = (uint8_t)(verbunden[firma][k] | d->staedte[k]);
    }
}

/* Nummern für eine Zeile. Ergebnis 0: Hier ist keine Leitung */
static uint8_t zeile_lesen(eb_welt *welt, uint8_t y, uint8_t dran)
{
    eb_drahtplan *p = &welt->drahtplan;
    const uint8_t *bits = &welt->karte.leitung[(uint16_t)y * (EB_KARTE_BREITE / 8)];
    uint8_t gefunden = 0;
    uint8_t byte, bit;

    if (p->benutzt[dran]) {
        uint16_t i;

        for (i = 0; i < EB_KARTE_BREITE; i++) {
            p->zeile[dran][0][i] = 0;
            p->zeile[dran][1][i] = 0;
        }
    }
    for (byte = 0; byte < EB_KARTE_BREITE / 8; byte++) {
        if (bits[byte] == 0) {
            continue;
        }
        for (bit = 0; bit < 8; bit++) {
            const int16_t x = (int16_t)(byte * 8 + bit);
            uint16_t feld;
            uint8_t besitzer, f;
            uint8_t lage = 0;

            if (((bits[byte] >> bit) & 1) == 0) {
                continue;
            }
            feld = eb_karte_feld((uint8_t)x, y);
            besitzer = eb_karte_besitzer(&welt->karte, feld);
            if (besitzer != EB_KREUZUNG) {
                gefunden |= anknuepfen(p, dran, 0, x, y, besitzer);
                continue;
            }
            for (f = 0; f < EB_MAX_FIRMEN; f++) {
                if (eb_kreuzung_leitung(welt, feld, f)) {
                    gefunden |= anknuepfen(p, dran, lage, x, y, (uint8_t)(f + 1));
                    lage = 1;
                }
            }
        }
    }
    p->benutzt[dran] = gefunden;
    return (uint8_t)(gefunden != 0);
}

/* Welche Städte und Bahnhöfe berühren die Leitungen dieser Zeile? */
static void anschliessen(eb_welt *welt, uint8_t y, const uint8_t (*jetzt)[EB_KARTE_BREITE])
{
    eb_drahtplan *p = &welt->drahtplan;
    const int16_t weit = (int16_t)welt->daten->einzugsgebiet;
    uint8_t i;

    for (i = 0; i < welt->anzahl_staedte; i++) {
        const eb_ort *ort = &welt->staedte[i].ort;
        int16_t x;

        if ((int16_t)y > ort->y + weit || (int16_t)y < ort->y - weit) {
            continue;
        }
        for (x = (int16_t)(ort->x - weit); x <= ort->x + weit; x++) {
            uint8_t lage;

            for (lage = 0; lage < 2; lage++) {
                if (x >= 0 && x < EB_KARTE_BREITE && jetzt[lage][x] != 0) {
                    eb_draht *d = &p->draht[jetzt[lage][x] - 1];

                    d->staedte[i >> 3] = (uint8_t)(d->staedte[i >> 3] | (1U << (i & 7)));
                }
            }
        }
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        const eb_bahnhof *b = &welt->bahnhoefe[i];

        if (b->besitzer != 0 && (uint8_t)(b->feld >> 8) == y && jetzt[0][b->feld & 255] != 0) {
            bahnhof_anhaengen(&p->draht[jetzt[0][b->feld & 255] - 1], b->stadt);
        }
    }
}

void eb_telegraf_verbinden(eb_welt *welt)
{
    eb_drahtplan *p = &welt->drahtplan;
    uint8_t verbunden[EB_MAX_FIRMEN][STADTBYTES];
    uint8_t dran = 0;
    uint8_t aktiv = 0; /* 1 = In der vorigen Zeile war eine Leitung */
    uint8_t f, i, y;

    for (f = 0; f < EB_MAX_FIRMEN; f++) {
        for (i = 0; i < STADTBYTES; i++) {
            verbunden[f][i] = 0;
        }
    }
    for (i = 0; i < EB_MAX_DRAEHTE; i++) {
        p->draht[i].firma = 0;
    }
    for (i = 0; i < 2; i++) {
        uint16_t x;

        for (x = 0; x < EB_KARTE_BREITE; x++) {
            p->zeile[i][0][x] = 0;
            p->zeile[i][1][x] = 0;
        }
        p->benutzt[i] = 0;
    }
    for (y = 0; y < EB_KARTE_HOEHE; y++) {
        const uint8_t gefunden = zeile_lesen(welt, y, dran);

        if (gefunden) {
            anschliessen(welt, y, (const uint8_t(*)[EB_KARTE_BREITE])p->zeile[dran]);
        }
        for (i = 0; aktiv && i < EB_MAX_DRAEHTE; i++) {
            if (p->draht[i].firma != 0 && p->draht[i].zeile != y) {
                fertig(&p->draht[i], verbunden);
            }
        }
        aktiv = gefunden;
        dran = (uint8_t)(1 - dran);
    }
    for (i = 0; i < EB_MAX_DRAEHTE; i++) {
        if (p->draht[i].firma != 0) {
            fertig(&p->draht[i], verbunden);
        }
    }
    for (f = 0; f < EB_MAX_FIRMEN; f++) {
        for (i = 0; i < welt->anzahl_staedte; i++) {
            welt->draht_plan[f][i] = (uint8_t)((verbunden[f][i >> 3] >> (i & 7)) & 1);
        }
        welt->kutschen_neu[f] = 1;
    }
    welt->draht_alt = 0;
}
