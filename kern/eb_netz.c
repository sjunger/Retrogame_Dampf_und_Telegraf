#include "eb_netz.h"

#define WEIT ((uint32_t)0xFFFFFFFF)
#define LAENGE_MAX ((uint16_t)65000)

/* Aufbau von eb_kante.ziel */
#define ZWEIGLEISIG ((uint16_t)0x8000)
#define KNOTEN(ziel) ((uint16_t)(((ziel) & 0x0FFF) >> 3))
#define FAHRT_AB 12 /* ab diesem Bit steht, wohin ein Zug dort losfährt */

const uint16_t eb_netz_versatz[8] = {0xFF00, 0xFF01, 0x0001, 0x0101,
                                     0x0100, 0x00FF, 0xFFFF, 0xFEFF};
const int16_t eb_netz_sprung[8] = {-256, -255, 1, 257, 256, 255, -1, -257};
const uint8_t eb_netz_ohne[8] = {0xEF, 0xDF, 0xBF, 0x7F, 0xFE, 0xFD, 0xFB, 0xF7};
const uint8_t eb_netz_gerade[8] = {0x11, 0x22, 0x44, 0x88, 0x11, 0x22, 0x44, 0x88};
const uint8_t eb_netz_bitrichtung[256] = {[1] = 1,  [2] = 2,  [4] = 3,  [8] = 4,
                                          [16] = 5, [32] = 6, [64] = 7, [128] = 8};

void eb_netz_leeren(eb_netz *netz)
{
    uint16_t i;

    netz->anzahl = 0;
    netz->kanten_gueltig = 0;
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        netz->weg_gueltig[i] = 0;
    }
    for (i = 0; i < EB_NETZ_MERKEN; i++) {
        netz->gemerkt[i] = 0;
    }
}

uint8_t eb_netz_ist_knoten(uint8_t gleise, uint8_t halteplatz)
{
    uint8_t rest;

    if (gleise == 0) {
        return 0;
    }
    if (halteplatz) {
        return 1;
    }
    rest = (uint8_t)(gleise & (gleise - 1)); /* ohne das unterste Bit */
    /* Kein Knoten nur bei genau zwei Gleisen */
    return (uint8_t)(rest == 0 || (rest & (rest - 1)) != 0);
}

uint8_t eb_netz_feld_ist_knoten(const eb_karte *karte, uint16_t feld)
{
    return (uint8_t)((karte->besitz[feld] & EB_BIT_BESITZER) != EB_KREUZUNG
                     && eb_netz_ist_knoten(karte->gleise[feld], eb_karte_halteplatz(karte, feld)));
}

/* Stelle des Feldes in der sortierten Liste, oder wo es hingehört */
static uint16_t stelle(const eb_netz *netz, uint16_t feld)
{
    uint16_t von = 0;
    uint16_t bis = netz->anzahl;

    while (von < bis) {
        const uint16_t mitte = (uint16_t)((von + bis) >> 1);

        if (netz->feld[mitte] < feld) {
            von = (uint16_t)(mitte + 1);
        } else {
            bis = mitte;
        }
    }
    return von;
}

uint16_t eb_netz_knoten_suchen(eb_netz *netz, uint16_t feld)
{
    const uint16_t nr = stelle(netz, feld);

    *eb_netz_merkplatz(netz, feld) = nr;
    return nr;
}

void eb_netz_feld_geaendert(eb_netz *netz, const eb_karte *karte, uint16_t feld)
{
    const uint8_t soll = eb_netz_feld_ist_knoten(karte, feld);
    const uint16_t nr = stelle(netz, feld);
    const uint8_t ist = (uint8_t)(nr < netz->anzahl && netz->feld[nr] == feld);
    uint16_t i;

    netz->kanten_gueltig = 0;
    if (soll && !ist && netz->anzahl < EB_MAX_KNOTEN) {
        for (i = netz->anzahl; i > nr; i--) {
            netz->feld[i] = netz->feld[i - 1];
        }
        netz->feld[nr] = feld;
        netz->anzahl++;
    } else if (!soll && ist) {
        netz->anzahl--;
        for (i = nr; i < netz->anzahl; i++) {
            netz->feld[i] = netz->feld[i + 1];
        }
    }
}

uint8_t eb_netz_aufbauen(eb_netz *netz, const eb_karte *karte)
{
    uint16_t feld;

    eb_netz_leeren(netz);
    for (feld = 0; feld < EB_KARTE_FELDER; feld++) {
        /* Aufsteigend, deshalb reicht Anhängen */
        if (eb_netz_feld_ist_knoten(karte, feld)) {
            if (netz->anzahl == EB_MAX_KNOTEN) {
                return 0;
            }
            netz->feld[netz->anzahl++] = feld;
        }
    }
    return 1;
}

static void kante_eintragen(eb_netz *netz, uint16_t von, uint8_t richtung, uint16_t nach,
                            uint8_t zurueck, uint16_t laenge)
{
    eb_kante *kante = &netz->kanten[von][richtung];

    kante->ziel = (uint16_t)((nach << 3) | zurueck | ((uint16_t)zurueck << FAHRT_AB));
    kante->laenge = laenge;
    /* wartet enthält hier die Gleise, die noch zu verfolgen sind */
    netz->wartet[von] = (uint8_t)(netz->wartet[von] & ~(1U << richtung));
}

/* Folgt dem Gleis vom Knoten aus bis zum nächsten Knoten und trägt die
   Kante an beiden Enden ein */
static void kante_verfolgen(eb_netz *netz, const eb_karte *karte, uint16_t knoten,
                            uint8_t ab)
{
    uint16_t feld = netz->feld[knoten];
    uint16_t laenge = 0;
    uint16_t ende;
    uint8_t richtung = ab;

    for (;;) {
        uint8_t weiter;

        feld = eb_netz_schritt(feld, richtung);
        if (laenge < LAENGE_MAX) {
            laenge = (uint16_t)(laenge + ((richtung & 1) != 0 ? 7 : 5));
        }
        weiter = eb_netz_weiter(karte->gleise[feld], richtung);
        if (weiter == 0 && (karte->besitz[feld] & EB_BIT_BESITZER) == EB_KREUZUNG) {
            continue; /* geradeaus über das fremde Gleis */
        }
        if (weiter == 0 || eb_karte_halteplatz(karte, feld)) {
            break;
        }
        richtung = (uint8_t)(weiter - 1);
    }
    ende = stelle(netz, feld);
    richtung = (uint8_t)((richtung + 4) & 7);
    kante_eintragen(netz, knoten, ab, ende, richtung, laenge);
    kante_eintragen(netz, ende, richtung, knoten, ab, laenge);
}

static void fahrt_setzen(eb_kante *kante, uint8_t richtung)
{
    kante->ziel = (uint16_t)((kante->ziel & 0x0FFF) | ((uint16_t)richtung << FAHRT_AB) | ZWEIGLEISIG);
}

/* Führt neben der ersten Kante von a nach b eine zweite dorthin? Dann fährt auf
   den beiden kürzesten jeder rechts. Rechts wird nur an einem Ende bestimmt, das
   andere nimmt das andere Gleis: So kommt nie einer entgegen. */
static void rechts_fahren(eb_netz *netz, uint16_t a, uint8_t erste)
{
    const uint16_t b = KNOTEN(netz->kanten[a][erste].ziel);
    eb_kante *hin[2] = {0, 0}; /* von a nach b, das kürzeste zuerst */
    eb_kante *her[2];          /* dasselbe Gleis von b nach a */
    uint8_t i, k, rechts;

    for (i = erste; i < netz->bis[a]; i++) {
        eb_kante *kante = &netz->kanten[a][i];

        if (kante->laenge == 0 || KNOTEN(kante->ziel) != b) {
            continue;
        }
        if (hin[0] == 0 || kante->laenge < hin[0]->laenge) {
            hin[1] = hin[0];
            hin[0] = kante;
        } else if (hin[1] == 0 || kante->laenge < hin[1]->laenge) {
            hin[1] = kante;
        }
    }
    if (hin[1] == 0 || hin[1]->laenge / 2 > hin[0]->laenge) {
        return;
    }
    for (i = 0; i < 2; i++) {
        her[i] = &netz->kanten[b][hin[i]->ziel & 7];
    }
    /* Von a aus gesehen liegt das zweite im Uhrzeigersinn neben dem ersten */
    rechts = (uint8_t)((((her[1]->ziel & 7) - (her[0]->ziel & 7)) & 7) <= 4);
    k = (uint8_t)(her[rechts]->ziel & 7);
    fahrt_setzen(her[0], k);
    fahrt_setzen(her[1], k);
    k = (uint8_t)(hin[1 - rechts]->ziel & 7);
    fahrt_setzen(hin[0], k);
    fahrt_setzen(hin[1], k);
}

static void kanten_bauen(eb_netz *netz, const eb_karte *karte)
{
    uint16_t i;
    uint8_t r;

    for (i = 0; i < netz->anzahl; i++) {
        const uint8_t gleise = karte->gleise[netz->feld[i]];

        netz->bis[i] = 0;
        for (r = 0; r < 8; r++) {
            netz->kanten[i][r].laenge = 0;
            if (((gleise >> r) & 1) != 0) {
                netz->bis[i] = (uint8_t)(r + 1);
            }
        }
        netz->belegt[i] = 0xFF; /* unbekannt */
        netz->wartet[i] = gleise;
    }
    for (i = 0; i < netz->anzahl; i++) {
        for (r = 0; netz->wartet[i] != 0; r++) {
            if ((netz->wartet[i] & (1U << r)) != 0) {
                kante_verfolgen(netz, karte, i, r);
            }
        }
    }
    for (i = 0; i < netz->anzahl; i++) {
        if (!eb_karte_halteplatz(karte, netz->feld[i])) {
            continue;
        }
        for (r = 0; r + 1 < netz->bis[i]; r++) {
            const uint16_t ziel = netz->kanten[i][r].ziel;

            if (netz->kanten[i][r].laenge != 0 && KNOTEN(ziel) > i && (ziel & ZWEIGLEISIG) == 0
                && eb_karte_halteplatz(karte, netz->feld[KNOTEN(ziel)])) {
                rechts_fahren(netz, i, r);
            }
        }
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        netz->weg_gueltig[i] = 0;
    }
    netz->kanten_gueltig = 1;
}

/* Kürzeste Wege aller Knoten zu einem Ziel. Merkt sich dabei je Knoten
   gleich die Richtung, bei gleich langen Wegen die kleinere. */
static void wege_suchen(eb_netz *netz, uint8_t bahnhof, uint16_t ziel)
{
    uint8_t *paar = netz->weg[bahnhof];
    uint16_t erster = 0;
    uint16_t anzahl = 1;
    uint16_t i;

    for (i = 0; i < netz->anzahl; i++) {
        netz->abstand[i] = WEIT;
        netz->wartet[i] = 0;
        netz->richtung[i] = 0xFF;
    }
    netz->abstand[ziel] = 0;
    netz->schlange[0] = ziel;
    while (anzahl > 0) {
        const uint16_t k = netz->schlange[erster];
        const uint32_t bisher = netz->abstand[k];
        const eb_kante *kante = netz->kanten[k];
        uint8_t rest;

        erster++;
        if (erster == EB_MAX_KNOTEN) {
            erster = 0;
        }
        anzahl--;
        netz->wartet[k] = 0;
        for (rest = netz->bis[k]; rest > 0; rest--, kante++) {
            uint32_t neu;
            uint16_t n;
            uint8_t zurueck, beides;

            if (kante->laenge == 0) {
                continue;
            }
            neu = bisher + kante->laenge;
            n = KNOTEN(kante->ziel);
            zurueck = (uint8_t)(kante->ziel & 7);
            /* Unten der Weg, oben, wohin der Zug losfährt */
            beides = (uint8_t)(((kante->ziel >> (FAHRT_AB - 4)) & 0x70) | zurueck);
            if (neu < netz->abstand[n]) {
                netz->abstand[n] = neu;
                netz->richtung[n] = beides;
                if (!netz->wartet[n]) {
                    uint16_t ende = (uint16_t)(erster + anzahl);

                    if (ende >= EB_MAX_KNOTEN) {
                        ende = (uint16_t)(ende - EB_MAX_KNOTEN);
                    }
                    netz->schlange[ende] = n;
                    netz->wartet[n] = 1;
                    anzahl++;
                }
            } else if (neu == netz->abstand[n] && zurueck < (netz->richtung[n] & 15)) {
                netz->richtung[n] = beides;
            }
        }
    }

    for (i = 0; i < netz->anzahl; i = (uint16_t)(i + 2)) {
        /* Bei ungerader Anzahl ist der zweite Eintrag ohne Bedeutung */
        *paar++ = (uint8_t)((netz->richtung[i] >> 4) | (netz->richtung[i + 1] & 0xF0));
    }
    netz->weg_gueltig[bahnhof] = 1;
}

void eb_netz_rechnen(eb_netz *netz, const eb_karte *karte, uint8_t bahnhof,
                     uint16_t bahnhofsfeld)
{
    if (!netz->kanten_gueltig) {
        kanten_bauen(netz, karte);
    }
    if (!netz->weg_gueltig[bahnhof]) {
        wege_suchen(netz, bahnhof, stelle(netz, bahnhofsfeld));
    }
}

uint8_t eb_netz_richtung(eb_netz *netz, const eb_karte *karte, uint16_t feld, uint8_t bahnhof,
                         uint16_t bahnhofsfeld)
{
    eb_netz_vorbereiten(netz, karte, bahnhof, bahnhofsfeld);
    return eb_netz_weg(netz, eb_netz_knoten(netz, feld), bahnhof);
}

uint8_t eb_netz_abzweig(eb_netz *netz, const eb_karte *karte, uint16_t feld, uint8_t richtung,
                        uint8_t bahnhof, uint16_t bahnhofsfeld)
{
    if ((karte->besitz[feld] & EB_BIT_BESITZER) == EB_KREUZUNG) {
        return richtung;
    }
    return eb_netz_richtung(netz, karte, feld, bahnhof, bahnhofsfeld);
}
