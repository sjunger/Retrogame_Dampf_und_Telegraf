#include "eb_nachricht.h"

#include "eb_geld.h"

static void leeren(eb_nachricht *n)
{
    uint8_t i;

    n->tag = 0;
    for (i = 0; i < EB_MAX_WAREN; i++) {
        n->preis[i] = 0;
    }
}

/* Die Preise der Stadt von heute. Läuft oft, deshalb mit Zeigern. */
static void aufschreiben(const eb_welt *welt, eb_nachricht *n, uint8_t stadt, uint16_t heute)
{
    const uint16_t *von = welt->staedte[stadt].preis;
    const uint16_t *ende = von + EB_MAX_WAREN;
    uint16_t *nach = n->preis;

    n->tag = heute;
    do {
        *nach++ = *von++;
    } while (von != ende);
}

/* Eine ältere Nachricht ersetzt keine neuere */
static void lesen(eb_welt *welt, uint8_t firma, uint8_t stadt, const eb_nachricht *n,
                  uint16_t heute)
{
    eb_nachricht *bekannt = &welt->bekannt[firma][stadt];

    if ((uint16_t)(heute - n->tag) <= (uint16_t)(heute - bekannt->tag)) {
        *bekannt = *n;
    }
}

void eb_nachricht_anlegen(eb_welt *welt)
{
    uint8_t f, i;

    for (f = 0; f < EB_MAX_FIRMEN; f++) {
        for (i = 0; i < EB_MAX_STAEDTE; i++) {
            leeren(&welt->bekannt[f][i]);
            leeren(&welt->kutsche[f][i].nachricht);
            welt->ankunft[f][i] = 0;
            welt->kutsche[f][i].unterwegs = 0;
            welt->kutsche_tage[f][i] = 0;
            welt->am_draht[f][i] = 0;
            welt->draht_plan[f][i] = 0;
        }
        welt->kutschen_neu[f] = 0;
    }
}

void eb_nachricht_gruenden(eb_welt *welt, uint8_t firma)
{
    const uint16_t heute = eb_welt_heute(welt);
    uint8_t i;

    for (i = 0; i < welt->anzahl_staedte; i++) {
        aufschreiben(welt, &welt->bekannt[firma][i], i, heute);
    }
}

void eb_nachricht_wege(eb_welt *welt, uint8_t firma)
{
    uint8_t s, b;

    for (s = 0; s < welt->anzahl_staedte; s++) {
        uint16_t andere = 0; /* Felder bis zum nächsten Bahnhof, 0 = keiner */
        uint16_t eigene = 0;
        uint16_t felder;

        for (b = 0; b < EB_MAX_BAHNHOEFE; b++) {
            const eb_bahnhof *bahnhof = &welt->bahnhoefe[b];
            uint16_t *bisher = bahnhof->stadt == s ? &eigene : &andere;
            eb_ort ort;

            if (bahnhof->besitzer != firma + 1) {
                continue;
            }
            ort.x = (uint8_t)(bahnhof->feld & 255);
            ort.y = (uint8_t)(bahnhof->feld >> 8);
            felder = eb_geld_entfernung(&welt->staedte[s].ort, &ort);
            if (felder == 0) {
                felder = 1; /* mitten in der Stadt */
            }
            if (*bisher == 0 || felder < *bisher) {
                *bisher = felder;
            }
        }
        felder = andere != 0 ? andere : eigene;
        welt->kutsche_tage[firma][s] = (uint16_t)(felder * welt->daten->postkutsche);
    }
    welt->kutschen_neu[firma] = 1;
}

/* Nimmt die Preise von heute mit. Ohne Bahnhof fährt keine. */
static void losfahren(eb_welt *welt, uint8_t firma, uint8_t stadt, uint16_t heute)
{
    eb_kutsche *k = &welt->kutsche[firma][stadt];
    const uint16_t tage = welt->kutsche_tage[firma][stadt];

    k->unterwegs = 0;
    if (tage != 0) {
        aufschreiben(welt, &k->nachricht, stadt, heute);
        welt->ankunft[firma][stadt] = (uint16_t)(heute + tage);
        k->unterwegs = 1;
    }
}

/* Nach einer Änderung an Bahnhöfen oder Leitungen: Was am Draht hängt, gilt
   jetzt. Wo noch keine Kutsche unterwegs ist oder eine neue schneller da wäre
   als die alte, fährt eine los. Ein zweiter Aufruf ändert nichts, deshalb darf
   er nach dem Laden wiederholt werden. */
static void alle_losschicken(eb_welt *welt, uint8_t firma)
{
    const uint16_t heute = eb_welt_heute(welt);
    uint8_t i;

    for (i = 0; i < welt->anzahl_staedte; i++) {
        const uint16_t tage = welt->kutsche_tage[firma][i];

        if (welt->am_draht[firma][i] && !welt->draht_plan[firma][i]) {
            /* Abgerissen: Das Wissen von heute bleibt */
            aufschreiben(welt, &welt->bekannt[firma][i], i, heute);
        }
        welt->am_draht[firma][i] = welt->draht_plan[firma][i];
        if (tage != 0
            && (!welt->kutsche[firma][i].unterwegs
                || (uint16_t)(welt->ankunft[firma][i] - heute) > tage)) {
            losfahren(welt, firma, i, heute);
        }
    }
}

void eb_nachricht_tick(eb_welt *welt)
{
    const uint8_t firma = (uint8_t)(welt->tick & 3); /* so viele, wie es Firmen gibt */
    const uint16_t heute = eb_welt_heute(welt);
    const uint16_t *anfang = welt->ankunft[firma];
    const uint16_t *ende = anfang + EB_MAX_STAEDTE;
    const uint16_t *a = anfang;

    if (!welt->firmen[firma].aktiv) {
        return;
    }
    /* Jeden Tag für jede Stadt, deshalb nur ein Vergleich */
    do {
        if (*a++ == heute) {
            const uint8_t stadt = (uint8_t)(a - anfang - 1);
            const eb_kutsche *k = &welt->kutsche[firma][stadt];

            if (k->unterwegs) {
                lesen(welt, firma, stadt, &k->nachricht, heute);
                losfahren(welt, firma, stadt, heute);
            }
        }
    } while (a != ende);
    if (welt->kutschen_neu[firma]) {
        welt->kutschen_neu[firma] = 0;
        alle_losschicken(welt, firma);
    }
}

void eb_nachricht_abliefern(eb_welt *welt, eb_zug *zug, uint8_t stadt)
{
    if (zug->nachricht_stadt != EB_KEINE_STADT && zug->nachricht_stadt != stadt) {
        lesen(welt, (uint8_t)(zug->besitzer - 1), zug->nachricht_stadt, &zug->nachricht,
              eb_welt_heute(welt));
        zug->nachricht_stadt = EB_KEINE_STADT;
    }
}

void eb_nachricht_mitnehmen(const eb_welt *welt, eb_zug *zug, uint8_t stadt)
{
    if (stadt != EB_KEINE_STADT) {
        aufschreiben(welt, &zug->nachricht, stadt, eb_welt_heute(welt));
        zug->nachricht_stadt = stadt;
    }
}

uint16_t eb_nachricht_preis(const eb_welt *welt, uint8_t firma, uint8_t stadt, uint8_t ware)
{
    return welt->am_draht[firma][stadt]
               ? welt->staedte[stadt].preis[ware]
               : welt->bekannt[firma][stadt].preis[ware];
}

uint16_t eb_nachricht_alter(const eb_welt *welt, uint8_t firma, uint8_t stadt)
{
    return welt->am_draht[firma][stadt]
               ? 0
               : (uint16_t)(eb_welt_heute(welt) - welt->bekannt[firma][stadt].tag);
}
