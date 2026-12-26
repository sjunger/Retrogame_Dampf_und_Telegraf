#include "eb_wegsuche.h"

#include "eb_netz.h"

#define RANDFELD 255 /* Rand des Fensters, wird nie betreten */
#define TEUERSTES 250 /* so viel kostet das teuerste Gelände in der Suche */
#define STELLE 4095

/* Zur Nachbarstelle im Fenster, Überlauf gewollt */
static const uint16_t versatz[8] = {65472, 65473, 1, 65, 64, 63, 65535, 65471};
/* Richtung zurück, schon an ihrem Platz im Eintrag */
static const uint16_t zurueck[8] = {0x4000, 0x5000, 0x6000, 0x7000, 0, 0x1000, 0x2000, 0x3000};

static uint16_t kartenfeld(const eb_wegsuche *s, uint16_t stelle)
{
    return (uint16_t)(s->ecke + ((stelle & 0x0FC0) << 2) + (stelle & 63));
}

static uint16_t kleiner(uint16_t a, uint16_t b)
{
    return a < b ? a : b;
}

/* Kosten bis zum Start, wenn überall Ebene wäre */
static uint16_t schaetzen(const eb_wegsuche *s, uint16_t stelle)
{
    const uint16_t x1 = (uint16_t)(stelle & 63);
    const uint16_t y1 = (uint16_t)(stelle >> 6);
    const uint16_t dx = (uint16_t)(x1 > s->start_x ? x1 - s->start_x : s->start_x - x1);
    const uint16_t dy = (uint16_t)(y1 > s->start_y ? y1 - s->start_y : s->start_y - y1);

    return dx > dy ? (uint16_t)(s->gerade[dx] + s->zuschlag[dy])
                   : (uint16_t)(s->gerade[dy] + s->zuschlag[dx]);
}

/* --- Haufen --- */

static void ablegen(eb_wegsuche *s, uint32_t eintrag)
{
    uint16_t i = s->anzahl;

    if (i < EB_SUCHE_OFFEN) {
        s->anzahl++;
    } else {
        /* Voll: Der letzte Eintrag gehört zu den teuren. Er weicht, wenn der
           neue günstiger ist. Der Weg wird dadurch selten etwas teurer. */
        i--;
        if (s->offen[i] <= eintrag) {
            return;
        }
    }
    while (i > 0) {
        const uint16_t oben = (uint16_t)((i - 1) >> 1);

        if (s->offen[oben] <= eintrag) {
            break;
        }
        s->offen[i] = s->offen[oben];
        i = oben;
    }
    s->offen[i] = eintrag;
}

static uint32_t kleinsten_holen(eb_wegsuche *s)
{
    const uint32_t ergebnis = s->offen[0];
    const uint32_t letzter = s->offen[--s->anzahl];
    uint16_t i = 0;
    uint16_t kind = 1;

    while (kind < s->anzahl) {
        if (kind + 1 < s->anzahl && s->offen[kind + 1] < s->offen[kind]) {
            kind++;
        }
        if (letzter <= s->offen[kind]) {
            break;
        }
        s->offen[i] = s->offen[kind];
        i = kind;
        kind = (uint16_t)(2 * i + 1);
    }
    s->offen[i] = letzter;
    return ergebnis;
}

/* --- Suche --- */

void eb_wegsuche_tabellen(eb_wegsuche *s, const eb_spieldaten *daten)
{
    const uint16_t *preise = daten->gleis;
    uint16_t teuerstes = 1;
    uint16_t x, y, i, k;

    for (i = 0; i < EB_GELAENDE_ARTEN; i++) {
        if (preise[i] > teuerstes) {
            teuerstes = preise[i];
        }
    }
    for (i = 0; i < 8; i++) {
        for (k = 0; k < 8; k++) {
            const uint32_t beide = (uint32_t)preise[i < EB_GELAENDE_ARTEN ? i : 0]
                                 + (uint32_t)preise[k < EB_GELAENDE_ARTEN ? k : 0];

            s->kosten[0][i][k] = (uint16_t)(1 + beide * TEUERSTES / 2 / teuerstes);
            s->kosten[1][i][k] = (uint16_t)(1 + beide * TEUERSTES * 7 / 10 / teuerstes);
        }
    }
    x = 0;
    y = 0;
    for (i = 0; i < EB_SUCHFENSTER; i++) {
        s->gerade[i] = x;
        s->zuschlag[i] = y;
        x = (uint16_t)(x + s->kosten[0][EB_EBENE][EB_EBENE]);
        y = (uint16_t)(y + s->kosten[1][EB_EBENE][EB_EBENE] - s->kosten[0][EB_EBENE][EB_EBENE]);
    }
}

uint8_t eb_wegsuche_start(eb_wegsuche *s, const eb_welt *welt, uint8_t firma, uint16_t start,
                          uint16_t ziel)
{
    const uint16_t x1 = kleiner(start & 255, ziel & 255);
    const uint16_t y1 = kleiner(start >> 8, ziel >> 8);
    const uint16_t breit = (uint16_t)((start & 255) + (ziel & 255) - 2 * x1);
    const uint16_t hoch = (uint16_t)((start >> 8) + (ziel >> 8) - 2 * y1);
    uint8_t b1, b2;
    uint16_t x, y, i;

    s->firma = firma;
    s->anzahl = 0;
    s->zustand = EB_SUCHE_OHNE_WEG;
    if (breit > EB_SUCHFENSTER - 2 * EB_SUCHE_RAND || hoch > EB_SUCHFENSTER - 2 * EB_SUCHE_RAND
        || start >= EB_KARTE_FELDER || ziel >= EB_KARTE_FELDER) {
        return 0;
    }
    b1 = eb_karte_besitzer(&welt->karte, start);
    b2 = eb_karte_besitzer(&welt->karte, ziel);
    if ((b1 != 0 && b1 != firma + 1) || (b2 != 0 && b2 != firma + 1)) {
        return 0;
    }
    /* Beide in die Mitte, aber nicht über den Kartenrand */
    x = (uint16_t)((EB_SUCHFENSTER - breit) / 2);
    y = (uint16_t)((EB_SUCHFENSTER - hoch) / 2);
    x = kleiner(x1 > x ? (uint16_t)(x1 - x) : 0, EB_KARTE_BREITE - EB_SUCHFENSTER);
    y = kleiner(y1 > y ? (uint16_t)(y1 - y) : 0, EB_KARTE_HOEHE - EB_SUCHFENSTER);
    s->ecke = (uint16_t)((y << 8) + x);
    s->start = (uint16_t)((((start >> 8) - y) << 6) + (start & 255) - x);
    s->start_x = (uint16_t)(s->start & 63);
    s->start_y = (uint16_t)(s->start >> 6);
    s->ziel = (uint16_t)((((ziel >> 8) - y) << 6) + (ziel & 255) - x);

    eb_wegsuche_tabellen(s, welt->daten);
    for (i = 0; i < EB_SUCHFENSTER * EB_SUCHFENSTER; i++) {
        s->feld[i] = 0;
    }
    for (i = 0; i < EB_SUCHFENSTER; i++) {
        s->feld[i] = RANDFELD;
        s->feld[(EB_SUCHFENSTER - 1) * EB_SUCHFENSTER + i] = RANDFELD;
        s->feld[i * EB_SUCHFENSTER] = RANDFELD;
        s->feld[i * EB_SUCHFENSTER + EB_SUCHFENSTER - 1] = RANDFELD;
    }
    /* Felder ganz außen auf der Karte kann die Suche nicht erreichen */
    if (s->feld[s->start] == RANDFELD || s->feld[s->ziel] == RANDFELD) {
        return 0;
    }
    s->zustand = EB_SUCHE_LAEUFT;
    ablegen(s, ((uint32_t)schaetzen(s, s->ziel) << 16) | s->ziel);
    return 1;
}

/* Gleis einer anderen Firma lässt sich nur quer und gerade überqueren, nicht an
   Weichen, Enden und Halteplätzen */
static uint8_t ueberquerbar(const eb_karte *karte, uint16_t feld, uint8_t r)
{
    const uint8_t gleise = karte->gleise[feld];

    return (uint8_t)(!eb_karte_halteplatz(karte, feld) && ((gleise >> r) & 1) == 0
                     && (karte->besitz[feld] & EB_BIT_BESITZER) != EB_KREUZUNG
                     && (gleise == 0 || gleise == 0x11 || gleise == 0x22 || gleise == 0x44
                         || gleise == 0x88));
}

static void nachbarn_ablegen(eb_wegsuche *s, const eb_welt *welt, uint16_t stelle, uint16_t bisher)
{
    const eb_karte *karte = &welt->karte;
    const uint16_t hier = kartenfeld(s, stelle);
    const uint8_t gleise = karte->gleise[hier];
    const uint8_t eigen = (uint8_t)(s->firma + 1);
    uint8_t r;

    for (r = 0; r < 8; r++) {
        const uint8_t schraeg = (uint8_t)(r & 1);
        uint16_t n = (uint16_t)(stelle + versatz[r]);
        uint16_t feld = eb_netz_schritt(hier, r);
        uint8_t art = (uint8_t)(karte->gelaende[hier] & 7);
        uint32_t neu = bisher;
        uint8_t besitzer;

        /* Rand oder schon erledigt. Fremdes Gleis ist nie erledigt */
        if (s->feld[n] != 0) {
            continue;
        }
        if (((gleise >> r) & 1) != 0) {
            neu++; /* Eigenes Gleis liegt schon */
            while ((karte->besitz[feld] & EB_BIT_BESITZER) == EB_KREUZUNG) {
                n = (uint16_t)(n + versatz[r]); /* dort geht es nur geradeaus */
                if (s->feld[n] != 0) {
                    break;
                }
                feld = eb_netz_schritt(feld, r);
            }
            if (s->feld[n] != 0) {
                continue;
            }
        } else {
            uint8_t art2 = (uint8_t)(karte->gelaende[feld] & 7);

            /* Schräge Gleise dürfen sich nicht zwischen den Feldern kreuzen */
            if (schraeg
                && ((karte->gleise[eb_netz_schritt(hier, (uint8_t)(r - 1))] >> ((r + 2) & 7)) & 1)
                       != 0) {
                continue;
            }
            neu += s->kosten[schraeg][art][art2];
            besitzer = (uint8_t)(karte->besitz[feld] & EB_BIT_BESITZER);
            if (besitzer != 0 && besitzer != eigen) {
                /* Drüber hinweg, dahinter muss es weitergehen */
                if (!ueberquerbar(karte, feld, r)) {
                    continue;
                }
                art = art2;
                n = (uint16_t)(n + versatz[r]);
                if (s->feld[n] != 0
                    || (schraeg
                        && ((karte->gleise[eb_netz_schritt(feld, (uint8_t)(r - 1))]
                             >> ((r + 2) & 7)) & 1) != 0)) {
                    continue;
                }
                feld = eb_netz_schritt(feld, r);
                besitzer = (uint8_t)(karte->besitz[feld] & EB_BIT_BESITZER);
                if (besitzer != 0 && besitzer != eigen) {
                    continue;
                }
                art2 = (uint8_t)(karte->gelaende[feld] & 7);
                neu += s->kosten[schraeg][art][art2];
            }
            /* Um andere Städte herum, dort wird der Platz für Bahnhöfe gebraucht */
            if (art2 == EB_STADT && n != s->start) {
                continue;
            }
        }
        neu += schaetzen(s, n);
        if (neu < 65536UL) {
            ablegen(s, (neu << 16) | (uint16_t)(zurueck[r] | n));
        }
    }
}

uint8_t eb_wegsuche_weiter(eb_wegsuche *s, const eb_welt *welt, uint16_t felder)
{
    while (felder > 0 && s->zustand == EB_SUCHE_LAEUFT) {
        uint32_t eintrag;
        uint16_t stelle;

        if (s->anzahl == 0) {
            s->zustand = EB_SUCHE_OHNE_WEG;
            break;
        }
        eintrag = kleinsten_holen(s);
        stelle = (uint16_t)(eintrag & STELLE);
        if (s->feld[stelle] != 0) {
            continue; /* war schon günstiger erreichbar */
        }
        s->feld[stelle] = (uint8_t)(((uint16_t)eintrag >> 12) + 1);
        if (stelle == s->start) {
            s->zustand = EB_SUCHE_FERTIG;
            break;
        }
        nachbarn_ablegen(s, welt, stelle,
                         (uint16_t)((uint16_t)(eintrag >> 16) - schaetzen(s, stelle)));
        felder--;
    }
    return s->zustand;
}

uint8_t eb_wegsuche_richtung(const eb_wegsuche *s, uint16_t feld)
{
    const uint16_t x = (uint16_t)((feld & 255) - (s->ecke & 255));
    const uint16_t y = (uint16_t)((feld >> 8) - (s->ecke >> 8));
    uint16_t stelle;

    if (s->zustand != EB_SUCHE_FERTIG || x >= EB_SUCHFENSTER || y >= EB_SUCHFENSTER) {
        return EB_KEINE_RICHTUNG;
    }
    stelle = (uint16_t)((y << 6) + x);
    if (s->feld[stelle] == 0 || s->feld[stelle] == RANDFELD || stelle == s->ziel) {
        return EB_KEINE_RICHTUNG;
    }
    return (uint8_t)(s->feld[stelle] - 1);
}

uint8_t eb_wegsuche_gueltig(const eb_wegsuche *s)
{
    uint16_t i;

    if ((s->ecke & 255) > EB_KARTE_BREITE - EB_SUCHFENSTER
        || (s->ecke >> 8) > EB_KARTE_HOEHE - EB_SUCHFENSTER || s->start > STELLE
        || s->ziel > STELLE || s->anzahl > EB_SUCHE_OFFEN || s->firma >= EB_MAX_FIRMEN
        || s->zustand > EB_SUCHE_OHNE_WEG) {
        return 0;
    }
    for (i = 0; i <= STELLE; i++) {
        const uint16_t x = (uint16_t)(i & 63);
        const uint16_t y = (uint16_t)(i >> 6);
        const uint8_t rand = (uint8_t)(x == 0 || y == 0 || x == EB_SUCHFENSTER - 1
                                       || y == EB_SUCHFENSTER - 1);

        if (rand ? s->feld[i] != RANDFELD : s->feld[i] > 8) {
            return 0;
        }
    }
    return 1;
}
