#include "kartenbild.h"

#include <string.h>

#include "eb_kacheln.h"
#include "eb_kreuzung.h"
#include "eb_overlay.h"
#include "eb_schrift.h"
#include "eb_symbole.h"
#include "eb_zugfenster.h"

uint16_t eb_kartenbild_kennung[EB_AUSSCHNITT_Y][EB_AUSSCHNITT_X];

/* Was im Ausschnitt steht, in der Reihenfolge, in der es gezeichnet wird. Orte
   sind Punkte auf der ganzen Karte, rechts und unten zählt nicht mehr dazu. */
#define ART_KREIS 0     /* wert = Radius */
#define ART_BAHNHOF 1
#define ART_NAME 2      /* wert = Stadt */
#define ART_RAHMEN 3
#define ART_NUMMER 4    /* wert = Ziffer */
#define ART_HALTEPUNKT 5 /* Bahnhof ohne Platz für das Gebäude daneben, oder weit */
#define ART_BETRIEB 6   /* wert = Art */
#define ART_STADT 7     /* Häuser, wert = Stadt */
typedef struct {
    int16_t links, oben, rechts, unten;
    uint8_t art, farbe, wert;
} objekt;
#define OBJEKTE 250
static objekt objekte[OBJEKTE];
static uint8_t anzahl_objekte;
/* Je Zeile und je Spalte von Zellen ein Bit für jedes Objekt, das hineinragt. So
   findet jede Zelle ihre Objekte, ohne alle durchzugehen */
#define BITWORTE ((OBJEKTE + 31) / 32)
static uint32_t in_zeile[EB_AUSSCHNITT_Y][BITWORTE], in_spalte[EB_AUSSCHNITT_X][BITWORTE];

/* Felder der Bauvorschau */
typedef struct {
    uint8_t x, y, richtungen;
} schritt;
#define SCHRITTE 256
static schritt schritte[SCHRITTE];
static uint16_t anzahl_schritte;
static uint8_t planfarbe;

static int16_t erste_x, erste_y; /* Ausschnitt in Zellen */

/* Zellen im Ausschnitt, x1 und y1 gehören dazu */
typedef struct {
    int16_t x0, y0, x1, y1;
} zellbereich;

/* Name einer Stadt mit hellem Rand, darunter Betriebe oder die Zahl des
   Overlays. Fertig ausgerechnet für die Stelle, an der er auf der Karte steht. */
#define NAME_WORTE 8
#define NAME_ZEILEN 23
#define NAME_UNTEN 10 /* ab dieser Zeile gilt die zweite Farbe */
typedef struct {
    int16_t x, y; /* x ist durch 16 teilbar */
    uint16_t kennung;
    uint8_t farbe_unten;
    uint8_t gueltig;
    uint16_t hell[NAME_ZEILEN][NAME_WORTE];
    uint16_t dunkel[NAME_ZEILEN][NAME_WORTE];
} stadtname;
static stadtname namen[EB_MAX_STAEDTE];

/* Halbe Breite eines Kreises je Radius und Abstand von der Mitte */
#define RADIEN 25
static uint8_t kreisbreite[RADIEN][RADIEN];

/* Viertel: Ein Feld einer Stadt mit seinen Häusern. Von der Mitte nach außen hat
   jedes Feld im Umkreis einen Rang. Je mehr Einwohner, desto mehr Ränge sind
   bebaut. Gleise, Bahnhöfe und Flüsse bleiben frei. */
#define UMKREIS 4
#define STADTSEITE (2 * UMKREIS + 1)
#define RAENGE (STADTSEITE * STADTSEITE)
#define VIERTEL_HOECHSTENS 60
static uint8_t rang[STADTSEITE][STADTSEITE];
static uint8_t rang_ort[RAENGE]; /* Zeile * 16 + Spalte */
static uint8_t viertel[EB_MAX_STAEDTE]; /* so viele Ränge sind bebaut */

typedef struct {
    uint8_t x, y; /* Feld links oben, immer 2 x 2 Felder */
} betriebsort;
typedef struct {
    uint8_t gueltig, anzahl_betriebe;
    uint8_t kirche; /* ihr Rang: der erste freie neben der Mitte */
#if EB_EBENEN == 8
    uint8_t grenze; /* bis zu diesem Rang stehen Häuser, verbaute Felder nicht mitgezählt */
#endif
    betriebsort betriebe[EB_MAX_BETRIEBSARTEN];
    uint8_t arten[EB_MAX_BETRIEBSARTEN];
} stadtbild;
static stadtbild stadtbilder[EB_MAX_STAEDTE];

static void raenge_ordnen(void)
{
    uint8_t entfernung[RAENGE];
    uint8_t n = 0;
    uint8_t x, y, j;

    for (y = 0; y < STADTSEITE; y++) {
        for (x = 0; x < STADTSEITE; x++) {
            const int8_t dx = (int8_t)(x - UMKREIS);
            const int8_t dy = (int8_t)(y - UMKREIS);
            /* Etwas Unruhe, damit der Stadtrand kein Kreis wird */
            const uint8_t weit = (uint8_t)(4 * (dx * dx + dy * dy) + (5 * x + 3 * y + x * y) % 7);

            for (j = n++; j > 0 && entfernung[j - 1] > weit; j--) {
                entfernung[j] = entfernung[j - 1];
                rang_ort[j] = rang_ort[j - 1];
            }
            entfernung[j] = weit;
            rang_ort[j] = (uint8_t)((y << 4) | x);
        }
    }
    for (j = 0; j < RAENGE; j++) {
        rang[rang_ort[j] >> 4][rang_ort[j] & 15] = j;
    }
}

void eb_kartenbild_start(void)
{
    uint8_t r, d;

    raenge_ordnen();

    for (r = 0; r < RADIEN; r++) {
        const uint16_t grenze = (uint16_t)(r * r + r);
        uint8_t halb = r;

        for (d = 0; d <= r; d++) {
            while ((uint16_t)(halb * halb + d * d) > grenze) {
                halb--;
            }
            kreisbreite[r][d] = halb;
        }
    }
}

/* --- Sammeln --- */

static uint16_t mischen(uint16_t summe, uint16_t wert)
{
    summe = (uint16_t)((uint16_t)((summe << 3) | (summe >> 13)) + wert);
    return summe != 0 ? summe : 1;
}

/* Beim Verschieben: Diese Zellen stehen schon richtig im Bild, es zählt nur, was
   darüber hinausragt */
static uint8_t nur_rand;
static int16_t fertig_x0, fertig_y0, fertig_x1, fertig_y1;

/* Wie merken, nur ohne die Kennungen */
static uint8_t eintragen(uint8_t art, int16_t links, int16_t oben, int16_t breite, int16_t hoehe,
                         uint8_t farbe, uint8_t wert, zellbereich *r)
{
    const uint8_t wort = (uint8_t)(anzahl_objekte >> 5);
    const uint32_t bit = (uint32_t)1 << (anzahl_objekte & 31);
    objekt *o;
    int16_t i;

    r->x0 = (int16_t)((links >> 4) - erste_x);
    r->y0 = (int16_t)((oben >> 4) - erste_y);
    r->x1 = (int16_t)(((links + breite - 1) >> 4) - erste_x);
    r->y1 = (int16_t)(((oben + hoehe - 1) >> 4) - erste_y);
    if (r->x1 < 0 || r->y1 < 0 || r->x0 >= EB_AUSSCHNITT_X || r->y0 >= EB_AUSSCHNITT_Y
        || (nur_rand && r->x0 >= fertig_x0 && r->x1 <= fertig_x1 && r->y0 >= fertig_y0
            && r->y1 <= fertig_y1)
        || anzahl_objekte == OBJEKTE) {
        return 0;
    }
    r->x0 = r->x0 < 0 ? 0 : r->x0;
    r->y0 = r->y0 < 0 ? 0 : r->y0;
    r->x1 = r->x1 >= EB_AUSSCHNITT_X ? EB_AUSSCHNITT_X - 1 : r->x1;
    r->y1 = r->y1 >= EB_AUSSCHNITT_Y ? EB_AUSSCHNITT_Y - 1 : r->y1;
    o = &objekte[anzahl_objekte++];
    o->links = links;
    o->oben = oben;
    o->rechts = (int16_t)(links + breite);
    o->unten = (int16_t)(oben + hoehe);
    o->art = art;
    o->farbe = farbe;
    o->wert = wert;
    for (i = r->y0; i <= r->y1; i++) {
        in_zeile[i][wort] |= bit;
    }
    for (i = r->x0; i <= r->x1; i++) {
        in_spalte[i][wort] |= bit;
    }
    return 1;
}

static void kennung_mischen(const zellbereich *r, uint16_t summe)
{
    int16_t x, y;

    for (y = r->y0; y <= r->y1; y++) {
        uint16_t *k = &eb_kartenbild_kennung[y][r->x0];

        for (x = r->x0; x <= r->x1; x++, k++) {
            *k = mischen(*k, summe);
        }
    }
}

/* Ergebnis 0 = außerhalb des Ausschnitts */
static uint8_t merken(uint8_t art, int16_t links, int16_t oben, int16_t breite, int16_t hoehe,
                      uint8_t farbe, uint8_t wert, uint16_t inhalt)
{
    zellbereich r;
    uint16_t summe;

    if (!eintragen(art, links, oben, breite, hoehe, farbe, wert, &r)) {
        return 0;
    }
    summe = mischen(mischen((uint16_t)links, (uint16_t)oben), inhalt);
    summe = mischen(summe, (uint16_t)((art << 12) ^ (farbe << 8) ^ wert));
    summe = mischen(summe, (uint16_t)breite);
    kennung_mischen(&r, summe);
    return 1;
}

static void name_punkt(uint16_t worte[NAME_ZEILEN][NAME_WORTE], int16_t x, int16_t y)
{
    if (x >= 0 && x < NAME_WORTE * 16 && y >= 0 && y < NAME_ZEILEN) {
        worte[y][x >> 4] = (uint16_t)(worte[y][x >> 4] | (0x8000U >> (x & 15)));
    }
}

/* Schreibt Text dunkel und darum einen hellen Rand von einem Punkt */
static void name_text(stadtname *n, int16_t x, int16_t y, const uint8_t *text)
{
    int16_t zeile;
    uint8_t z, i;

    for (; *text != 0; text++) {
        const uint8_t nr = (uint8_t)(*text - EB_SCHRIFT_ERSTES);

        if (*text < EB_SCHRIFT_ERSTES || nr >= EB_SCHRIFT_ANZAHL) {
            continue;
        }
        for (z = 0; z < EB_SCHRIFT_HOEHE && x >= 0 && x < NAME_WORTE * 16; z++) {
            const uint32_t punkte = ((uint32_t)eb_schrift_muster[nr][z] << 24) >> (x & 15);
            uint16_t *worte = &n->dunkel[y + z][x >> 4];

            worte[0] |= (uint16_t)(punkte >> 16);
            if ((uint16_t)punkte != 0 && x < (NAME_WORTE - 1) * 16) {
                worte[1] |= (uint16_t)punkte;
            }
        }
        x = (int16_t)(x + eb_schrift_breite[nr]);
    }
    for (zeile = (int16_t)(y - 1); zeile <= y + EB_SCHRIFT_HOEHE; zeile++) {
        uint16_t davor = 0;
        uint16_t hier = 0;

        for (i = 0; i <= NAME_WORTE; i++) {
            uint16_t danach = 0;

            /* Diese Zeile und die beiden Nachbarn, soweit sie zum Text gehören */
            for (z = 0; z < 3 && i < NAME_WORTE; z++) {
                const int16_t k = (int16_t)(zeile + z - 1);

                if (k >= y && k < y + EB_SCHRIFT_HOEHE) {
                    danach |= n->dunkel[k][i];
                }
            }
            if (i > 0) {
                n->hell[zeile][i - 1] |= (uint16_t)(hier | (hier >> 1) | (hier << 1) | (davor << 15)
                                                    | (danach >> 15));
            }
            davor = hier;
            hier = danach;
        }
    }
}

static void name_betriebe(stadtname *n, int16_t mitte, uint16_t betriebe)
{
    int16_t anzahl = 0;
    int16_t x;
    uint8_t i, zx, zy;

    for (i = 0; i < EB_MAX_BETRIEBSARTEN; i++) {
        anzahl = (int16_t)(anzahl + ((betriebe >> i) & 1));
    }
    x = (int16_t)(mitte - anzahl * 11 / 2);
    for (i = 0; i < EB_MAX_BETRIEBSARTEN; i++) {
        const uint8_t *symbol = eb_symbol_betrieb(i);

        if (((betriebe >> i) & 1) == 0) {
            continue;
        }
        for (zy = 0; zy < 11; zy++) {
            for (zx = 0; zx < 11; zx++) {
                const uint8_t rand = (uint8_t)(zx == 0 || zy == 0 || zx == 10 || zy == 10);
                const uint8_t innen = (uint8_t)(zx >= 2 && zy >= 2 && zx < 9 && zy < 9
                                                && (symbol[zy - 2] & (0x40 >> (zx - 2))) != 0);

                name_punkt(rand || innen ? n->dunkel : n->hell, (int16_t)(x + zx),
                           (int16_t)(12 + zy));
            }
        }
        x = (int16_t)(x + 10); /* Rand gemeinsam */
    }
}

/* Steht auf dem Feld ein Betrieb dieser Stadt? */
static uint8_t im_betrieb(const stadtbild *b, uint8_t x, uint8_t y)
{
    uint8_t k;

    for (k = 0; k < b->anzahl_betriebe; k++) {
        if ((uint8_t)(x - b->betriebe[k].x) < 2 && (uint8_t)(y - b->betriebe[k].y) < 2) {
            return 1;
        }
    }
    return 0;
}

/* Kein Gleis, Bahnhof oder Fluss */
static uint8_t bauplatz(const eb_karte *karte, uint16_t feld)
{
    return (uint8_t)(karte->gleise[feld] == 0 && (karte->besitz[feld] & EB_BIT_BAHNHOF) == 0
                     && (karte->gelaende[feld] & 7) != EB_FLUSS);
}

/* Wie viele Felder sind bebaut? Rund ein Viertel der Wurzel aus einem 16tel der
   Einwohner, das sind etwa so viele Häuser wie am Desktop */
static uint8_t viertel_zaehlen(uint8_t nr, int32_t einwohner)
{
    uint8_t v = viertel[nr];

    while (v < VIERTEL_HOECHSTENS && (int32_t)((uint16_t)(v * v)) << 8 <= einwohner) {
        v++;
    }
    while (v > 1 && (int32_t)((uint16_t)((v - 1) * (v - 1))) << 8 > einwohner) {
        v--;
    }
    viertel[nr] = v;
    return v;
}

static void betriebe_verteilen(const eb_spiel *s, uint8_t nr, stadtbild *b)
{
    static const int8_t orte[10][2] = {{2, -1}, {1, 2}, {-1, 2}, {-3, 1}, {-3, -1},
                                       {-2, -3}, {0, -3}, {2, -3}, {3, 1}, {-3, 3}};
    const eb_stadt *stadt = &s->welt->staedte[nr];
    const eb_karte *karte = &s->welt->karte;
    uint16_t offen = stadt->betriebe;
    uint8_t platz = (uint8_t)(nr % 10);
    uint8_t art, versuch;

    b->anzahl_betriebe = 0;
    for (art = 0, versuch = 0; offen != 0 && versuch < 10; art++, offen = (uint16_t)(offen >> 1)) {
        while ((offen & 1) != 0 && versuch < 10) {
            const int16_t x = (int16_t)(stadt->ort.x + orte[platz][0]);
            const int16_t y = (int16_t)(stadt->ort.y + orte[platz][1]);

            platz = (uint8_t)(platz < 7 ? platz + 3 : platz - 7);
            versuch++;
            if (x >= 0 && y >= 0 && x < EB_KARTE_BREITE - 1 && y < EB_KARTE_HOEHE - 1) {
                const uint16_t feld = (uint16_t)(((uint16_t)y << 8) | (uint16_t)x);

                if (bauplatz(karte, feld) && bauplatz(karte, (uint16_t)(feld + 1))
                    && bauplatz(karte, (uint16_t)(feld + 256))
                    && bauplatz(karte, (uint16_t)(feld + 257))) {
                    b->betriebe[b->anzahl_betriebe].x = (uint8_t)x;
                    b->betriebe[b->anzahl_betriebe].y = (uint8_t)y;
                    b->arten[b->anzahl_betriebe++] =
                        (uint8_t)(art < EB_AG_BETRIEBE ? art : EB_AG_BETRIEBE - 1);
                    break;
                }
            }
        }
    }
}

/* Betriebe und Kirche suchen sich freie Felder */
static void stadt_planen(const eb_spiel *s, uint8_t nr, uint8_t anzahl)
{
    const eb_stadt *stadt = &s->welt->staedte[nr];
    stadtbild *b = &stadtbilder[nr];
    uint8_t i;

    betriebe_verteilen(s, nr, b);
    b->gueltig = 1;
    b->kirche = 0;
    for (i = 1; i < anzahl && b->kirche == 0; i++) {
        const int16_t x = (int16_t)(stadt->ort.x - UMKREIS + (rang_ort[i] & 15));
        const int16_t y = (int16_t)(stadt->ort.y - UMKREIS + (rang_ort[i] >> 4));

        if (x >= 0 && y >= 0 && x < EB_KARTE_BREITE && y < EB_KARTE_HOEHE
            && bauplatz(&s->welt->karte, (uint16_t)(((uint16_t)y << 8) | (uint16_t)x))
            && !im_betrieb(b, (uint8_t)x, (uint8_t)y)) {
            b->kirche = i;
        }
    }
#if EB_EBENEN == 8
    /* Wie am Desktop: Wo ein Gleis liegt, weicht das Haus nach außen aus */
    for (i = 0; i < RAENGE && anzahl > 0; i++) {
        const uint8_t x = (uint8_t)(stadt->ort.x - UMKREIS + (rang_ort[i] & 15));
        const uint8_t y = (uint8_t)(stadt->ort.y - UMKREIS + (rang_ort[i] >> 4));

        if (y < EB_KARTE_HOEHE && bauplatz(&s->welt->karte, (uint16_t)(((uint16_t)y << 8) | x))
            && !im_betrieb(b, x, y)) {
            anzahl--;
        }
    }
    b->grenze = i;
#endif
}

void eb_kartenbild_vergessen(void)
{
    uint8_t i;

    for (i = 0; i < EB_MAX_STAEDTE; i++) {
        stadtbilder[i].gueltig = 0;
    }
}

/* verschoben = 1: Die Karte wird gerade gezogen, da ist keine Zeit, die Stadt neu
   zu planen */
static void haeuser_sammeln(const eb_spiel *s, uint8_t nr, uint8_t verschoben)
{
    const uint8_t stufe = s->ansicht.stufe;
    const eb_stadt *stadt = &s->welt->staedte[nr];
    stadtbild *b = &stadtbilder[nr];
    const int16_t links = (int16_t)(stadt->ort.x - UMKREIS);
    const int16_t oben = (int16_t)(stadt->ort.y - UMKREIS);
    uint8_t anzahl, i;
    uint16_t kennung;
    zellbereich r;

    if (!eintragen(ART_STADT, (int16_t)(links * (1 << stufe)), (int16_t)(oben * (1 << stufe)),
                   (int16_t)(STADTSEITE << stufe), (int16_t)(STADTSEITE << stufe), 0, nr, &r)) {
        return;
    }
    anzahl = viertel_zaehlen(nr, stadt->einwohner);
    if (!verschoben || !b->gueltig) {
        stadt_planen(s, nr, anzahl);
    }
#if EB_EBENEN == 8
    anzahl = b->grenze;
#endif
    /* Wächst die Stadt, wird innen aus kleinen Häusern ein großes, deshalb gehört
       ihre Größe zu jeder Zelle */
    kennung = (uint16_t)((nr << 8) + (uint16_t)(b->kirche << 6) + anzahl);
#if EB_EBENEN == 8
    kennung = (uint16_t)(kennung + ((uint16_t)b->kirche << 9)); /* anzahl braucht 7 Bit */
#endif
    if (stufe != EB_STUFE_NAH) {
        kennung_mischen(&r, kennung);
    }
    for (i = 0; stufe == EB_STUFE_NAH && i < anzahl; i++) { /* nah nur die bebauten Felder */
        const int16_t zx = (int16_t)(links + (rang_ort[i] & 15) - erste_x);
        const int16_t zy = (int16_t)(oben + (rang_ort[i] >> 4) - erste_y);

        if (zx >= 0 && zy >= 0 && zx < EB_AUSSCHNITT_X && zy < EB_AUSSCHNITT_Y) {
            eb_kartenbild_kennung[zy][zx] = mischen(eb_kartenbild_kennung[zy][zx], kennung);
        }
    }
    for (i = 0; i < b->anzahl_betriebe; i++) {
        (void)merken(ART_BETRIEB, (int16_t)((int16_t)b->betriebe[i].x << stufe),
                     (int16_t)((int16_t)b->betriebe[i].y << stufe), (int16_t)(2 << stufe),
                     (int16_t)(2 << stufe), 0, b->arten[i], 0);
    }
}

/* Das Gebäude steht neben dem Feld, auf der Seite mit den wenigsten Gleisen.
   Ergebnis: Richtung oder 255 = nirgends Platz */
static uint8_t bahnhofsseite(const eb_karte *karte, uint16_t feld)
{
    static const uint8_t seiten[4] = {0, 4, 6, 2}; /* Norden, Süden, Westen, Osten */
    const uint8_t gleise = karte->gleise[feld];
    uint8_t bester = 6;
    uint8_t wahl = 255;
    uint8_t i;

    for (i = 0; i < 4; i++) {
        const uint8_t r = seiten[i];
        const uint16_t n = eb_karte_nachbar(feld, r);
        const uint8_t last = (uint8_t)(4 * ((gleise >> r) & 1) + ((gleise >> ((r + 1) & 7)) & 1)
                                       + ((gleise >> ((r + 7) & 7)) & 1));

        if (last < bester && n != EB_KEIN_FELD && bauplatz(karte, n)) {
            bester = last;
            wahl = r;
        }
    }
    return wahl;
}

static void bahnhof_sammeln(const eb_spiel *s, const eb_bahnhof *b)
{
    const uint8_t stufe = s->ansicht.stufe;
    const uint8_t farbe = eb_farbe_16(EB_FARBE_FIRMA((uint8_t)(b->besitzer - 1)));
    const int16_t rand = stufe == EB_STUFE_WEIT ? 1 : 0;
    const uint8_t weit = (uint8_t)(4 - stufe);
    uint16_t feld = b->feld;
    /* Zelle im Ausschnitt */
    const int16_t zx = (int16_t)((int16_t)((feld & 255) >> weit) - erste_x);
    const int16_t zy = (int16_t)((int16_t)((feld >> 8) >> weit) - erste_y);
    uint8_t art = ART_HALTEPUNKT;

    /* Das Gebäude steht höchstens ein Feld daneben. Die Seite zu suchen dauert,
       deshalb nur für Bahnhöfe im Bild */
    if (zx < -1 || zy < -1 || zx > EB_AUSSCHNITT_X || zy > EB_AUSSCHNITT_Y) {
        return;
    }
    if (stufe != EB_STUFE_WEIT) {
        const uint8_t seite = bahnhofsseite(&s->welt->karte, feld);

        if (seite != 255) {
            feld = eb_karte_nachbar(feld, seite);
            art = ART_BAHNHOF;
        }
    }
    (void)merken(art, (int16_t)(((int16_t)(feld & 255) << stufe) - rand),
                 (int16_t)(((int16_t)(feld >> 8) << stufe) - rand),
                 (int16_t)((1 << stufe) + 2 * rand), (int16_t)((1 << stufe) + 2 * rand), farbe, 0, 0);
}

static void stadt_sammeln(const eb_spiel *s, uint8_t nr)
{
    const uint8_t stufe = s->ansicht.stufe;
    const eb_stadt *stadt = &s->welt->staedte[nr];
    const int16_t mitte = (int16_t)(((int16_t)(2 * stadt->ort.x + 1) << stufe) / 2);
    const int16_t oben = (int16_t)(((int16_t)(stadt->ort.y + 1) << stufe) + 1);
    const uint8_t mit_kreis = (uint8_t)(s->overlay != EB_OVERLAY_KEINES);
    stadtname *n = &namen[nr];
    eb_kreis kreis;
    uint16_t kennung;
    const uint8_t *p;
    uint8_t i;

    /* Weit außerhalb: gar nicht erst anfangen */
    if (mitte < erste_x * 16 - 70 || mitte > (erste_x + EB_AUSSCHNITT_X) * 16 + 70
        || oben < erste_y * 16 - 50 || oben > (erste_y + EB_AUSSCHNITT_Y) * 16 + 30) {
        return;
    }
    if (nur_rand && mitte - 70 >= (erste_x + fertig_x0) * 16
        && mitte + 70 < (erste_x + fertig_x1 + 1) * 16 && oben - 50 >= (erste_y + fertig_y0) * 16
        && oben + 30 < (erste_y + fertig_y1 + 1) * 16) {
        return; /* steht schon da */
    }
    kennung = (uint16_t)((stufe << 8) | (s->englisch << 1) | mit_kreis);
    kreis.radius = 0;
    kreis.zahl[0] = 0;
    kreis.zahlfarbe = EB_FARBE_SCHWARZ;
    if (mit_kreis) {
        eb_overlay_stadt(s, nr, &kreis);
        for (p = kreis.zahl; *p != 0; p++) {
            /* Nicht mit mischen: Dort wäre 21 dasselbe wie 19 */
            kennung = (uint16_t)(kennung * 31U + *p);
        }
        if (kreis.radius > 0) {
            const uint8_t r = (uint8_t)(kreis.radius + 1);

            (void)merken(ART_KREIS, (int16_t)(mitte - r),
                         (int16_t)(oben - 1 - (1 << stufe >> 1) - r), (int16_t)(2 * r + 1),
                         (int16_t)(2 * r + 1), kreis.farbe, r, 0);
        }
    } else if (stufe != EB_STUFE_WEIT) {
        kennung = mischen(kennung, stadt->betriebe);
    }
    /* Der Name gehört zur Stadt: Nach dem Laden kann es eine andere sein */
    for (p = eb_spiel_stadtname(s, nr); *p != 0; p++) {
        kennung = mischen(kennung, *p);
    }
    kennung = mischen(mischen(kennung, (uint16_t)mitte), (uint16_t)oben);
    if (!n->gueltig || n->kennung != kennung) {
        const uint8_t *text = eb_spiel_stadtname(s, nr);
        const int16_t breite = (int16_t)eb_text_breite(text);

        n->x = (int16_t)((mitte - (breite > 60 ? breite : 60) / 2 - 1) & ~15);
        n->y = oben;
        n->kennung = kennung;
        n->gueltig = 1;
        for (i = 0; i < NAME_ZEILEN; i++) {
            uint8_t k;

            for (k = 0; k < NAME_WORTE; k++) {
                n->hell[i][k] = 0;
                n->dunkel[i][k] = 0;
            }
        }
        name_text(n, (int16_t)(mitte - breite / 2 - n->x), 1, text);
        if (mit_kreis) {
            name_text(n, (int16_t)(mitte - eb_text_breite(kreis.zahl) / 2 - n->x), 11, kreis.zahl);
        } else if (stufe != EB_STUFE_WEIT) {
            name_betriebe(n, (int16_t)(mitte - n->x), stadt->betriebe);
        }
    }
    n->farbe_unten = kreis.zahlfarbe;
    (void)merken(ART_NAME, n->x, n->y, NAME_WORTE * 16, NAME_ZEILEN, n->farbe_unten, nr, kennung);
}

static void rahmen_merken(const eb_spiel *s, int16_t x, int16_t y, int16_t seite, int16_t rand,
                          uint8_t farbe)
{
    const uint8_t stufe = s->ansicht.stufe;

    (void)merken(ART_RAHMEN, (int16_t)((x << stufe) - rand), (int16_t)((y << stufe) - rand),
                 (int16_t)((seite << stufe) + 2 * rand), (int16_t)((seite << stufe) + 2 * rand),
                 farbe, 0, 0);
}

static void schritt_merken(const eb_spiel *s, int16_t x, int16_t y, uint8_t richtungen)
{
    const uint8_t weit = (uint8_t)(4 - s->ansicht.stufe);
    const int16_t zx = (int16_t)((x >> weit) - erste_x);
    const int16_t zy = (int16_t)((y >> weit) - erste_y);

    if (zx < 0 || zy < 0 || zx >= EB_AUSSCHNITT_X || zy >= EB_AUSSCHNITT_Y
        || anzahl_schritte == SCHRITTE) {
        return;
    }
    schritte[anzahl_schritte].x = (uint8_t)x;
    schritte[anzahl_schritte].y = (uint8_t)y;
    schritte[anzahl_schritte].richtungen = richtungen;
    anzahl_schritte++;
    eb_kartenbild_kennung[zy][zx] =
        mischen(mischen(eb_kartenbild_kennung[zy][zx], (uint16_t)((y << 8) | x)),
                (uint16_t)((richtungen << 4) | planfarbe));
}

/* Was ein Klick jetzt täte: weiß, wenn es geht, sonst rot. Auf dem
   Schwarzweiß-Monitor schwarz oder gestreift mit weißem Rand */
static void plan_sammeln(const eb_spiel *s)
{
    static const int8_t dx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    static const int8_t dy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
    uint8_t i, k;

    planfarbe = s->plan.ergebnis != EB_OK ? EB_FARBE_DACH
                                             : eb_einfarbig ? EB_FARBE_SCHWARZ : EB_FARBE_WEISS;
    if (s->werkzeug == EB_WERKZEUG_HAND || !s->ziel_gueltig || s->ansicht.zieht) {
        return;
    }
    for (i = 0; i < s->plan.anzahl; i++) {
        const eb_befehl *b = &s->plan.befehle[i];
        int16_t x = b->x;
        int16_t y = b->y;

        if (b->art != EB_BEFEHL_GLEIS && b->art != EB_BEFEHL_GLEIS_ABRISS
            && b->art != EB_BEFEHL_LEITUNG && b->art != EB_BEFEHL_LEITUNG_ABRISS) {
            continue;
        }
        for (k = 0; k <= b->laenge; k++) {
            schritt_merken(s, x, y,
                           (uint8_t)((k < b->laenge ? 1 << b->richtung : 0)
                                     | (k > 0 ? 1 << ((b->richtung + 4) & 7) : 0)));
            x = (int16_t)(x + dx[b->richtung]);
            y = (int16_t)(y + dy[b->richtung]);
        }
    }
    if (s->werkzeug == EB_WERKZEUG_BAHNHOF) {
        const int16_t weite = (int16_t)s->welt->daten->einzugsgebiet;

        rahmen_merken(s, (int16_t)(s->ziel.x - weite), (int16_t)(s->ziel.y - weite),
                      (int16_t)(2 * weite + 1), 0, EB_FARBE_PAPIER);
    }
    rahmen_merken(s, s->ziel.x, s->ziel.y, 1, 0, planfarbe);
}

/* Zum offenen Zugfenster: Nummern an den Halten, Rahmen um eigene Bahnhöfe */
static void fahrplan_sammeln(const eb_spiel *s)
{
    const uint8_t *halte = 0;
    const uint8_t anzahl = eb_zugfenster_halte(s, &halte);
    const uint8_t stufe = s->ansicht.stufe;
    uint8_t i, k;

    for (i = 0; s->fenster == EB_FENSTER_FAHRPLAN && i < EB_MAX_BAHNHOEFE; i++) {
        const eb_bahnhof *b = &s->welt->bahnhoefe[i];

        if (b->besitzer == s->firma + 1) {
            rahmen_merken(s, (int16_t)(b->feld & 255), (int16_t)(b->feld >> 8), 1, 2,
                          EB_FARBE_WEISS);
            rahmen_merken(s, (int16_t)(b->feld & 255), (int16_t)(b->feld >> 8), 1, 3,
                          EB_FARBE_SCHWARZ);
        }
    }
    for (i = 0; i < anzahl; i++) {
        const uint16_t feld = s->welt->bahnhoefe[halte[i]].feld;
        int16_t x = (int16_t)((((feld & 255) + 1) << stufe) + 2);

        for (k = 0; k < i; k++) {
            x = (int16_t)(x + (halte[k] == halte[i] ? 10 : 0)); /* mehrmals im Fahrplan */
        }
        (void)merken(ART_NUMMER, x, (int16_t)(((feld >> 8) << stufe) - 6), 11, 11, 0,
                     (uint8_t)(i + 1), 0);
    }
}

/* Städte, von denen Häuser oder Namen im Ausschnitt liegen können, großzügig
   gerechnet. Ergebnis: Anzahl */
static uint8_t staedte_suchen(const eb_spiel *s, uint8_t liste[EB_MAX_STAEDTE])
{
    const uint8_t stufe = s->ansicht.stufe;
    const uint8_t weit = (uint8_t)(4 - stufe);
    const int16_t rand = (int16_t)((80 >> stufe) + UMKREIS);
    const int16_t links = (int16_t)(((uint16_t)erste_x << weit) - rand);
    const int16_t oben = (int16_t)(((uint16_t)erste_y << weit) - rand);
    const int16_t rechts = (int16_t)(((uint16_t)(erste_x + EB_AUSSCHNITT_X) << weit) + rand);
    const int16_t unten = (int16_t)(((uint16_t)(erste_y + EB_AUSSCHNITT_Y) << weit) + rand);
    const eb_stadt *stadt = s->welt->staedte;
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < s->welt->anzahl_staedte; i++, stadt++) {
        if (stadt->ort.x >= links && stadt->ort.x <= rechts && stadt->ort.y >= oben
            && stadt->ort.y <= unten) {
            liste[anzahl++] = i;
        }
    }
    return anzahl;
}

void eb_kartenbild_sammeln(const eb_spiel *s, int16_t zx, int16_t zy, uint8_t rand)
{
    uint16_t *k = eb_kartenbild_kennung[0];
    const uint8_t verschoben = (uint8_t)(zx != erste_x || zy != erste_y);
    uint8_t nahe[EB_MAX_STAEDTE];
    uint16_t zellen;
    uint8_t anzahl, i;

    for (zellen = EB_AUSSCHNITT_X * EB_AUSSCHNITT_Y; zellen > 0; zellen--) {
        *k++ = 0;
    }
    memset(in_zeile, 0, sizeof(in_zeile));
    memset(in_spalte, 0, sizeof(in_spalte));
    anzahl_objekte = 0;
    anzahl_schritte = 0;
    nur_rand = rand;
    fertig_x0 = (int16_t)(erste_x - zx);
    fertig_y0 = (int16_t)(erste_y - zy);
    fertig_x1 = (int16_t)(fertig_x0 + EB_AUSSCHNITT_X - 1);
    fertig_y1 = (int16_t)(fertig_y0 + EB_AUSSCHNITT_Y - 1);
    erste_x = zx;
    erste_y = zy;
    anzahl = staedte_suchen(s, nahe);
    for (i = 0; s->overlay == EB_OVERLAY_KEINES && i < anzahl; i++) {
        haeuser_sammeln(s, nahe[i], verschoben);
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        if (s->welt->bahnhoefe[i].besitzer != 0) {
            bahnhof_sammeln(s, &s->welt->bahnhoefe[i]);
        }
    }
    for (i = 0; i < anzahl; i++) {
        stadt_sammeln(s, nahe[i]);
    }
    fahrplan_sammeln(s);
    plan_sammeln(s);
}

/* --- Felder --- */

typedef uint32_t __attribute__((may_alias)) doppelwort;
typedef uint16_t __attribute__((may_alias)) wort;

#if EB_EBENEN == 8
#define NACH_RECHTS 0x00CCU /* Bits für NO und SO in belegung */
#define NACH_LINKS 0xCC00U  /* SW und NW */

/* Wie stark die Gleise eines Felds belegt sind: je Richtung zwei Bits, 0 = kein
   Gleis, 1 = frei, 2 = mittel, 3 = voll */
static uint16_t belegung(const eb_spiel *s, uint16_t feld)
{
    const uint8_t gruen = eb_overlay_gleisfarbe(0), rot = eb_overlay_gleisfarbe(100);
    uint8_t gleise = s->welt->karte.gleise[feld];
    uint16_t ergebnis = 0;
    uint8_t r;

    for (r = 0; gleise != 0; r++, gleise = (uint8_t)(gleise >> 1)) {
        if ((gleise & 1) != 0) {
            const uint8_t farbe = eb_overlay_gleisfarbe(eb_auslastung_stueck(s->auslastung, feld, r));

            ergebnis = (uint16_t)(ergebnis | (farbe == gruen ? 1U : farbe == rot ? 3U : 2U) << (2 * r));
        }
    }
    return ergebnis;
}

/* Dasselbe für Feld fx neben oder in einer Zelle ab kx. Von den Feldern links und
   rechts daneben ragen nur schräge Gleise herein */
static uint16_t belegung_bei(const eb_spiel *s, uint8_t kx, uint8_t y, int16_t fx, uint8_t felder)
{
    const int16_t x = (int16_t)(kx + fx);
    uint16_t b;

    if (x < 0 || x >= EB_KARTE_BREITE) {
        return 0;
    }
    b = belegung(s, (uint16_t)(((uint16_t)y << 8) | (uint16_t)x));
    return fx < 0 ? (uint16_t)(b & NACH_RECHTS) : fx >= felder ? (uint16_t)(b & NACH_LINKS) : b;
}

/* Kennzahl für die Farben der Gleise in einer Zelle */
static uint16_t belegt_kennung(const eb_spiel *s, int16_t x, int16_t y)
{
    const uint8_t weit = (uint8_t)(4 - s->ansicht.stufe);
    const uint8_t felder = (uint8_t)(1 << weit);
    uint16_t summe = 0;
    uint8_t fy;
    int16_t fx;

    for (fy = 0; fy < felder; fy++) {
        for (fx = -1; fx <= felder; fx++) {
            summe = (uint16_t)((uint16_t)(summe << 3) | (summe >> 13));
            summe = (uint16_t)(summe + belegung_bei(s, (uint8_t)(x << weit), (uint8_t)((y << weit) + fy),
                                                    fx, felder));
        }
    }
    return summe;
}
#endif

static uint16_t felder_kennung(const eb_spiel *s, int16_t x, int16_t y)
{
    const eb_karte *karte = &s->welt->karte;
    const uint8_t weit = (uint8_t)(4 - s->ansicht.stufe);
    const uint8_t seite = (uint8_t)(1 << weit);
    const uint8_t links = (uint8_t)(x << weit);
    uint16_t feld = (uint16_t)(((uint16_t)(uint8_t)(y << weit) << 8) | links);
    const uint8_t zeile = (uint8_t)(feld >> 8);
    const uint8_t *draht;
    uint32_t summe = 0;
    uint8_t i, von, bis;

    if (weit == 0) {
        /* Der häufigste Fall beim Verschieben, deshalb kurz gerechnet */
        const uint8_t *d = &karte->leitung[(feld >> 3) - (zeile > 0 ? 32 : 0)];
        const uint8_t stelle = (uint8_t)(links & 7);
        uint16_t kurz = (uint16_t)(karte->gleise[feld] | ((karte->besitz[feld] & 0x17U) << 8)
                                   | ((karte->gelaende[feld] & 0x08U) << 12));

        for (i = (uint8_t)(zeile > 0 ? 3 : 2); i > 0; i--, d += 32) {
            kurz = (uint16_t)(((kurz << 3) | (kurz >> 13)) + d[0]);
            if (stelle == 0 && links > 0) {
                kurz = (uint16_t)(kurz + ((uint16_t)d[-1] << 8));
            } else if (stelle == 7 && links < 255) {
                kurz = (uint16_t)(kurz + ((uint16_t)d[1] << 8));
            }
            if (i == 2 && zeile + 1 == EB_KARTE_HOEHE) {
                break;
            }
        }
        /* Schräge Gleise der Nachbarn führen über die Ecken dieses Felds */
        if (zeile > 0 && (karte->gleise[feld - 256] & 0x28) != 0) {
            kurz = (uint16_t)(kurz * 5 + (karte->gleise[feld - 256] & 0x28)
                              + ((uint16_t)(karte->besitz[feld - 256] & 7) << 8));
        }
        if (zeile + 1 < EB_KARTE_HOEHE && (karte->gleise[feld + 256] & 0x82) != 0) {
            kurz = (uint16_t)(kurz * 3 + (karte->gleise[feld + 256] & 0x82)
                              + ((uint16_t)(karte->besitz[feld + 256] & 7) << 8));
        }
        return kurz;
    }
    for (i = seite; i > 0; i--, feld = (uint16_t)(feld + 256)) {
        uint32_t gleise, besitz, art;

        if (weit == 2) {
            gleise = *(const doppelwort *)(const void *)&karte->gleise[feld];
            besitz = *(const doppelwort *)(const void *)&karte->besitz[feld];
            art = *(const doppelwort *)(const void *)&karte->gelaende[feld];
        } else if (weit == 1) {
            gleise = *(const wort *)(const void *)&karte->gleise[feld];
            besitz = *(const wort *)(const void *)&karte->besitz[feld];
            art = *(const wort *)(const void *)&karte->gelaende[feld];
        } else {
            gleise = karte->gleise[feld];
            besitz = karte->besitz[feld];
            art = karte->gelaende[feld];
        }
        /* Ohne die Bits, die fahrende Züge ändern */
        summe = ((summe << 5) | (summe >> 27)) + gleise;
        summe = ((summe << 5) | (summe >> 27)) + (besitz & 0x17171717UL);
        summe = ((summe << 5) | (summe >> 27)) + (art & 0x08080808UL);
    }
    if (weit == 2 && s->overlay != EB_OVERLAY_TELEGRAF) {
        return (uint16_t)(summe ^ (summe >> 16)); /* so klein sind keine Leitungen zu sehen */
    }
    /* Drähte hängen auch vom Nachbarfeld ab, deshalb ein Feld weiter ringsum */
    von = (uint8_t)((links > 0 ? links - 1 : 0) >> 3);
    bis = (uint8_t)((links + seite < 256 ? links + seite : 255) >> 3);
    draht = &karte->leitung[(uint16_t)(zeile > 0 ? zeile - 1 : 0) << 5];
    for (i = (uint8_t)(zeile > 0 ? zeile - 1 : 0); i <= zeile + seite && i < EB_KARTE_HOEHE;
         i++, draht += 32) {
        summe = ((summe << 3) | (summe >> 29)) + draht[von];
        if (bis != von) {
            summe = ((summe << 3) | (summe >> 29)) + draht[bis];
        }
    }
    return (uint16_t)(summe ^ (summe >> 16));
}

uint16_t eb_kartenbild_felder(const eb_spiel *s, int16_t x, int16_t y)
{
    const uint16_t summe = felder_kennung(s, x, y);

#if EB_EBENEN == 8
    if (s->overlay == EB_OVERLAY_AUSLASTUNG) {
        return (uint16_t)(summe * 3 + belegt_kennung(s, x, y));
    }
#endif
    return summe;
}

/* --- Zeichnen --- */

static uint16_t (*z)[EB_EBENEN]; /* die Zelle und ihr linker oberer Punkt */
static int16_t z_links, z_oben;

/* Punkte von bis bis - 1 einer Zeile, gezählt ab der Zelle */
static void spanne(uint8_t zeile, int16_t von, int16_t bis, uint8_t farbe)
{
    if (von < 0) {
        von = 0;
    }
    if (bis > EB_ZELLE) {
        bis = EB_ZELLE;
    }
    if (von < bis) {
        eb_zelle_faerben(z[zeile],
                         (uint16_t)((0xFFFFU >> von) & (0xFFFFU << (EB_ZELLE - bis))), farbe);
    }
}

static void kasten(int16_t links, int16_t oben, int16_t breite, int16_t hoehe, uint8_t farbe)
{
    int16_t von = (int16_t)(oben - z_oben);
    int16_t bis = (int16_t)(von + hoehe);

    links = (int16_t)(links - z_links);
    if (links >= EB_ZELLE || links + breite <= 0) {
        return;
    }
    von = von < 0 ? 0 : von;
    bis = bis > EB_ZELLE ? EB_ZELLE : bis;
    for (; von < bis; von++) {
        spanne((uint8_t)von, links, (int16_t)(links + breite), farbe);
    }
}

static void kreis_zeichnen(const objekt *o)
{
    const uint8_t r = o->wert;
    const int16_t mx = (int16_t)(o->links + r - z_links);
    const int16_t my = (int16_t)(o->oben + r - z_oben);
    uint8_t i;

    for (i = 0; i < EB_ZELLE; i++) {
        const uint8_t d = (uint8_t)(i > my ? i - my : my - i);

        if (d <= r) {
            const int16_t halb = kreisbreite[r][d];

            spanne(i, (int16_t)(mx - halb), (int16_t)(mx + halb + 1), EB_FARBE_SCHWARZ);
            if (d < r) {
                const int16_t innen = kreisbreite[r - 1][d];

                spanne(i, (int16_t)(mx - innen), (int16_t)(mx + innen + 1), o->farbe);
            }
        }
    }
}

/* Ein kleines Haus, das Dach in der Farbe der Firma */
static void haltepunkt_zeichnen(const objekt *o)
{
    const int16_t seite = (int16_t)(o->rechts - o->links);
    const int16_t breit = (int16_t)(seite == 6 ? 6 : 8);
    const int16_t halb = (int16_t)(breit / 2 - 1);
    const int16_t x = (int16_t)(o->links + (seite - breit) / 2);
    const int16_t y = (int16_t)(o->oben + (seite - breit) / 2);

    kasten(x, y, breit, breit, EB_FARBE_SCHWARZ);
    kasten((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(breit - 2), halb, o->farbe);
    kasten((int16_t)(x + 1), (int16_t)(y + 1 + halb), (int16_t)(breit - 2), halb, EB_FARBE_WEISS);
}

static void bahnhof_zeichnen(const objekt *o)
{
    const uint8_t nah = (uint8_t)(o->rechts - o->links == 16);

    eb_zelle_stueck(z, (uint16_t)(nah ? EB_AG_BAHNHOF_NAH : EB_AG_BAHNHOF_MITTEL),
                    (int16_t)(o->links - z_links), (int16_t)(o->oben - z_oben));
    if (nah) {
        kasten((int16_t)(o->links + 1), (int16_t)(o->oben + 5), 14, 2, o->farbe);
    } else {
        kasten((int16_t)(o->links + 1), (int16_t)(o->oben + 1), 6, 3, o->farbe);
    }
}

static void betrieb_zeichnen(const objekt *o)
{
    const int16_t dx = (int16_t)(o->links - z_links);
    const int16_t dy = (int16_t)(o->oben - z_oben);

    if (o->rechts - o->links == 32) {
        eb_zelle_stueck(z, (uint16_t)(EB_AG_BETRIEB_NAH + 2 * o->wert + (dx < 0)),
                        (int16_t)(dx < 0 ? dx + 16 : dx), dy);
    } else if (o->rechts - o->links == 16) {
        eb_zelle_stueck(z, (uint16_t)(EB_AG_BETRIEB_MITTEL + o->wert), dx, dy);
    } else {
        kasten((int16_t)(o->links + 2), (int16_t)(o->oben + 3), 4, 2, EB_FARBE_TEXT);
        kasten((int16_t)(o->links + 2), (int16_t)(o->oben + 5), 4, 1, 9); /* Holz */
    }
}

#if EB_EBENEN == 8
/* Wo gebaut wird, ist gerodet, sonst stehen die Häuser auf den Bäumen. seiten:
   1 und 2 = links und rechts, 4 und 8 = oben und unten abgerundet */
static void roden(const eb_karte *karte, uint16_t feld, uint8_t stufe, uint8_t fx, uint8_t fy,
                  uint8_t seiten)
{
    static const uint8_t rand[8] = {5, 3, 2, 1, 1, 0, 0, 0};
    const uint8_t art = karte->gelaende[feld] & 7;
    const uint8_t farbe = art == EB_WALD ? EB_AG_F_WIESE : EB_AG_F_HANG;
    const uint8_t seite = (uint8_t)(1 << stufe);
    const int16_t links = (int16_t)(fx << stufe);
    uint8_t i;

    if (stufe == EB_STUFE_WEIT || art < EB_WALD || art > EB_BERG) {
        return;
    }
    for (i = 0; i < seite; i++) {
        const uint8_t oben = (uint8_t)(2 * i < seite);
        const uint8_t r = (uint8_t)(rand[(oben ? i : seite - 1 - i) << (4 - stufe)] >> (4 - stufe));
        const uint8_t rund = (seiten & (oben ? 4 : 8)) != 0 ? r : 0;

        spanne((uint8_t)((fy << stufe) + i), (int16_t)(links + ((seiten & 1) != 0 ? rund : 0)),
               (int16_t)(links + seite - ((seiten & 2) != 0 ? rund : 0)), farbe);
    }
}
#endif

/* Häuser einer Stadt in dieser Zelle */
static void haeuser_zeichnen(const eb_spiel *s, uint8_t kx, uint8_t ky, uint8_t nr)
{
    static const uint16_t erstes[3] = {EB_AG_HAUS_WEIT, EB_AG_HAUS_MITTEL, EB_AG_HAUS_NAH};
    const eb_karte *karte = &s->welt->karte;
    const uint8_t stufe = s->ansicht.stufe;
    const uint8_t felder = (uint8_t)(1 << (4 - stufe));
    const stadtbild *b = &stadtbilder[nr];
    const eb_stadt *stadt = &s->welt->staedte[nr];
#if EB_EBENEN == 8
    const uint8_t anzahl = b->grenze;
#else
    const uint8_t anzahl = viertel[nr];
#endif
    /* Lage der Zelle im Umkreis der Stadt */
    const int16_t links = (int16_t)(kx - stadt->ort.x + UMKREIS);
    const int16_t oben = (int16_t)(ky - stadt->ort.y + UMKREIS);
    uint8_t fx, fy;

#if EB_EBENEN == 8
    for (fx = 0; fx < b->anzahl_betriebe; fx++) {
        for (fy = 0; fy < 4; fy++) { /* 2 x 2 Felder */
            const uint8_t x = (uint8_t)(b->betriebe[fx].x + (fy & 1));
            const uint8_t y = (uint8_t)(b->betriebe[fx].y + (fy >> 1));

            if ((uint8_t)(x - kx) < felder && (uint8_t)(y - ky) < felder) {
                roden(karte, (uint16_t)((uint16_t)y << 8 | x), stufe, (uint8_t)(x - kx), (uint8_t)(y - ky),
                      (uint8_t)(((fy & 1) != 0 ? 2 : 1) | (fy >= 2 ? 8 : 4)));
            }
        }
    }
#endif
    for (fy = (uint8_t)(oben < 0 ? -oben : 0); fy < felder && oben + fy < STADTSEITE; fy++) {
        const uint8_t y = (uint8_t)(oben + fy);
        const uint8_t *raenge = rang[y];

        for (fx = (uint8_t)(links < 0 ? -links : 0); fx < felder && links + fx < STADTSEITE; fx++) {
            const uint8_t x = (uint8_t)(links + fx);
            const uint8_t r = raenge[x];
            uint8_t haus;

            if (r >= anzahl
                || !bauplatz(karte, (uint16_t)(((uint16_t)(ky + fy) << 8) | (uint8_t)(kx + fx)))
                || im_betrieb(b, (uint8_t)(kx + fx), (uint8_t)(ky + fy))) {
                continue;
            }
#if EB_EBENEN == 8
            roden(karte, (uint16_t)(((uint16_t)(ky + fy) << 8) | (uint8_t)(kx + fx)), stufe, fx, fy, 15);
#endif
            /* Große Städte wachsen innen in die Höhe */
            haus = (uint8_t)(r == b->kirche ? 0
                             : r + 9 < anzahl ? 8 + ((x + 2 * y) & 3)
                                              : 1 + (3 * x + 5 * y + nr) % 7);
            eb_zelle_stueck(z, (uint16_t)(erstes[stufe - EB_STUFE_WEIT] + haus),
                            (int16_t)(fx << stufe), (int16_t)(fy << stufe));
        }
    }
}

/* Weiß hat in allen Ebenen eine 1, Schwarz überall eine 0 */
static void name_zeichnen(const objekt *o)
{
    const stadtname *n = &namen[o->wert];
    const uint8_t spalte = (uint8_t)((z_links - n->x) >> 4);
    const int16_t versatz = (int16_t)(n->y - z_oben);
    uint8_t i, e;

    for (i = (uint8_t)(versatz < 0 ? -versatz : 0); i < NAME_ZEILEN && versatz + i < EB_ZELLE; i++) {
        const uint16_t hell = n->hell[i][spalte];
        const uint16_t dunkel = n->dunkel[i][spalte];
        uint16_t *worte = z[versatz + i];

        if ((hell | dunkel) == 0) {
            continue;
        }
        for (e = 0; e < EB_EBENEN; e++) {
            /* Eine fünfte Ebene (Amiga) braucht dieselben 16 Farben */
            worte[e] = (uint16_t)(e < 4 ? (worte[e] | hell) & (uint16_t)~dunkel
                                        : worte[e] & (uint16_t)~(hell | dunkel));
        }
        if (i >= NAME_UNTEN && n->farbe_unten != EB_FARBE_SCHWARZ && dunkel != 0) {
            eb_zelle_faerben(worte, dunkel, n->farbe_unten);
        }
    }
}

static void rahmen_zeichnen(const objekt *o)
{
    const int16_t breite = (int16_t)(o->rechts - o->links);
    const int16_t hoehe = (int16_t)(o->unten - o->oben);

    kasten(o->links, o->oben, breite, 1, o->farbe);
    kasten(o->links, (int16_t)(o->unten - 1), breite, 1, o->farbe);
    kasten(o->links, o->oben, 1, hoehe, o->farbe);
    kasten((int16_t)(o->rechts - 1), o->oben, 1, hoehe, o->farbe);
}

static void nummer_zeichnen(const objekt *o)
{
    const uint8_t *muster = eb_schrift_muster['0' + o->wert - EB_SCHRIFT_ERSTES];
    const int16_t x = (int16_t)(o->links + 3 - z_links);
    const int16_t y = (int16_t)(o->oben + 1 - z_oben);
    uint8_t i;

    kasten(o->links, o->oben, 11, 11, EB_FARBE_TEXT);
    kasten((int16_t)(o->links + 1), (int16_t)(o->oben + 1), 9, 9, EB_FARBE_WEISS);
    for (i = 0; i < EB_SCHRIFT_HOEHE; i++) {
        if (y + i >= 0 && y + i < EB_ZELLE && x > -8 && x < EB_ZELLE) {
            const uint16_t m = (uint16_t)(x >= 0 ? (uint16_t)(muster[i] << 8) >> x
                                                 : muster[i] << (8 - x));

            eb_zelle_faerben(z[y + i], m, EB_FARBE_TEXT);
        }
    }
}

/* Führt vom Feld eine Leitung in diese Richtungen? firma 255 = irgendeine */
static uint8_t draht_da(const eb_welt *welt, uint16_t feld, uint8_t firma)
{
    return firma == 255 ? eb_karte_leitung(&welt->karte, feld)
                        : eb_kreuzung_leitung(welt, feld, firma);
}

static uint8_t draehte(const eb_welt *welt, uint16_t feld, uint8_t firma)
{
    uint8_t da = 0;
    uint8_t r;

    for (r = 0; r < 8; r++) {
        const uint16_t n = eb_karte_nachbar(feld, r);

        if (n != EB_KEIN_FELD && draht_da(welt, n, firma)) {
            da = (uint8_t)(da | (1 << r));
        }
    }
    /* Schräg nur, wo es nicht auch gerade um die Ecke geht */
    for (r = 1; r < 8; r += 2) {
        if ((da & ((1 << (r - 1)) | (1 << ((r + 1) & 7)))) != 0) {
            da = (uint8_t)(da & ~(1 << r));
        }
    }
    return da;
}

static void leitungen_zeichnen(const eb_spiel *s, uint8_t kx, uint8_t ky)
{
    const eb_welt *welt = s->welt;
    const uint8_t stufe = s->ansicht.stufe;
    const uint8_t felder = (uint8_t)(1 << (4 - stufe));
    const uint8_t overlay = (uint8_t)(s->overlay == EB_OVERLAY_TELEGRAF);
    uint8_t fx, fy;

    if (!overlay && stufe == EB_STUFE_WEIT) {
        return;
    }
    for (fy = 0; fy < felder; fy++) {
        const uint16_t zeile = (uint16_t)((uint16_t)(ky + fy) << 8);
        uint8_t bits = (uint8_t)(welt->karte.leitung[(zeile | kx) >> 3] >> (kx & 7));

        if ((bits & (uint8_t)((1U << felder) - 1)) == 0) {
            continue;
        }
        for (fx = 0; fx < felder; fx++, bits = (uint8_t)(bits >> 1)) {
            const uint16_t feld = (uint16_t)(zeile | (uint8_t)(kx + fx));
            const int16_t x = (int16_t)(z_links + (fx << stufe) + (3 << stufe >> 2));
            const int16_t y = (int16_t)(z_oben + (fy << stufe));
            uint8_t da;

            if ((bits & 1) == 0) {
                continue;
            }
            if (overlay) {
                if (eb_kreuzung_leitung(welt, feld, s->firma)) {
                    da = draehte(welt, feld, s->firma);
                    da = da != 0 ? da : 0x44;
                    eb_zelle_strecke(z, stufe, fx, fy, da, 1, EB_FARBE_SCHWARZ);
                    eb_zelle_strecke(z, stufe, fx, fy, da, 0, 12); /* Blau */
                }
                continue;
            }
            if (stufe != EB_STUFE_NAH) {
                kasten(x, y, 1, 3, EB_FARBE_TEXT);
                continue;
            }
            da = draehte(welt, feld, 255);
            if ((da & 0x04) != 0) {
                kasten(x, (int16_t)(y + 1), 4, 1, EB_FARBE_TEXT);
            }
            if ((da & 0x40) != 0) {
                kasten((int16_t)(x - 12), (int16_t)(y + 1), 12, 1, EB_FARBE_TEXT);
            }
            if ((da & 0x01) != 0) {
                kasten(x, y, 1, 2, EB_FARBE_TEXT);
            }
            if ((da & 0x10) != 0) {
                kasten(x, (int16_t)(y + 1), 1, 15, EB_FARBE_TEXT);
            }
            kasten(x, y, 1, 8, EB_FARBE_SCHWARZ);
            kasten((int16_t)(x - 2), (int16_t)(y + 1), 5, 1, EB_FARBE_SCHWARZ);
        }
    }
}

#if EB_EBENEN == 8
/* Punkte von bis bis - 1 in Zeilen einer Maske. versatz: So weit rückt jede weiter */
static void band(uint16_t maske[EB_ZELLE], int16_t oben, int16_t zeilen, int16_t von, int16_t bis,
                 int16_t versatz)
{
    for (; zeilen > 0; zeilen--, oben++, von = (int16_t)(von + versatz), bis = (int16_t)(bis + versatz)) {
        const int16_t a = von < 0 ? 0 : von;
        const int16_t e = bis > EB_ZELLE ? EB_ZELLE : bis;

        if (oben >= 0 && oben < EB_ZELLE && a < e) {
            maske[oben] = (uint16_t)(maske[oben] | (0xFFFFU >> a & ~(0xFFFFU >> e)));
        }
    }
}

/* Halbes Gleisstück von der Mitte x, y eines Felds bis zu dessen Rand. dick und
   schraeg: halbe Breite, gerade und waagerecht durch ein schräges Stück */
static void halbes_stueck(uint16_t maske[EB_ZELLE], int16_t x, int16_t y, uint8_t r, int16_t halb,
                          int16_t dick, int16_t schraeg)
{
    const int16_t oben = (int16_t)(r == 7 || r < 2 ? y - halb : y);

    /* In der Mitte abgerundet, dort treffen sich die Stücke */
    band(maske, (int16_t)(y - dick), 1, (int16_t)(x - dick + 1), (int16_t)(x + dick - 1), 0);
    band(maske, (int16_t)(y - dick + 1), (int16_t)(2 * dick - 2), (int16_t)(x - dick), (int16_t)(x + dick), 0);
    band(maske, (int16_t)(y + dick - 1), 1, (int16_t)(x - dick + 1), (int16_t)(x + dick - 1), 0);
    switch (r) {
    case 0:
    case 4:
        band(maske, oben, halb, (int16_t)(x - dick), (int16_t)(x + dick), 0);
        break;
    case 2:
        band(maske, (int16_t)(y - dick), (int16_t)(2 * dick), x, (int16_t)(x + halb), 0);
        break;
    case 6:
        band(maske, (int16_t)(y - dick), (int16_t)(2 * dick), (int16_t)(x - halb), x, 0);
        break;
    case 3: /* nach rechts unten und links oben */
        band(maske, oben, halb, (int16_t)(x - schraeg), (int16_t)(x + schraeg + 1), 1);
        break;
    case 7:
        band(maske, oben, halb, (int16_t)(x - halb - schraeg), (int16_t)(x - halb + schraeg + 1), 1);
        break;
    case 1:
        band(maske, oben, halb, (int16_t)(x + halb - schraeg - 1), (int16_t)(x + halb + schraeg), -1);
        break;
    default:
        band(maske, oben, halb, (int16_t)(x - schraeg - 1), (int16_t)(x + schraeg), -1);
        break;
    }
}

/* Gleise in der Farbe ihrer Auslastung mit dunklem Rand, wie am Desktop */
static void auslastung_zeichnen(const eb_spiel *s, uint8_t kx, uint8_t ky)
{
    static const uint8_t dicken[3][4] = {{1, 1, 2, 2}, {2, 2, 3, 4}, {3, 4, 4, 5}};
    const uint8_t stufe = s->ansicht.stufe;
    const uint8_t *d = dicken[stufe - EB_STUFE_WEIT];
    const uint8_t felder = (uint8_t)(1 << (4 - stufe));
    const int16_t halb = (int16_t)(1 << stufe >> 1);
    uint16_t masken[4][EB_ZELLE]; /* 0 = der Rand, sonst wie in belegung */
    uint8_t da = 0;
    uint8_t fy, r;
    int16_t fx;

    for (fy = 0; fy < felder; fy++) {
        for (fx = -1; fx <= felder; fx++) {
            uint16_t b = belegung_bei(s, kx, (uint8_t)(ky + fy), fx, felder);
            const int16_t x = (int16_t)(fx * (1 << stufe) + halb);
            const int16_t y = (int16_t)((fy << stufe) + halb);

            for (r = 0; b != 0; r++, b = (uint16_t)(b >> 2)) {
                if ((b & 3) != 0) {
                    if (da == 0) {
                        memset(masken, 0, sizeof(masken));
                    }
                    da = (uint8_t)(da | 1 << (b & 3));
                    halbes_stueck(masken[b & 3], x, y, r, halb, d[0], d[1]);
                    halbes_stueck(masken[0], x, y, r, halb, d[2], d[3]);
                }
            }
        }
    }
    if (da == 0) {
        return;
    }
    /* Der Rand zuerst, sonst schneidet er an Weichen in die Farbe */
    eb_zelle_maske(z, masken[0], EB_FARBE_SCHWARZ);
    for (r = 1; r < 4; r++) {
        if ((da >> r & 1) != 0) {
            eb_zelle_maske(z, masken[r], eb_overlay_gleisfarbe(r == 1 ? 0 : r == 2 ? 50 : 100));
        }
    }
}
#endif

static void plan_zeichnen(const eb_spiel *s, uint8_t kx, uint8_t ky)
{
    const uint8_t stufe = s->ansicht.stufe;
    const uint8_t felder = (uint8_t)(1 << (4 - stufe));
    uint8_t breit;
    uint16_t i;

    /* Erst alle dunklen Ränder, sonst schneiden sie an Ecken in die Farbe */
    for (breit = stufe != EB_STUFE_WEIT; breit < 2; breit--) {
        for (i = 0; i < anzahl_schritte; i++) {
            const uint8_t fx = (uint8_t)(schritte[i].x - kx);
            const uint8_t fy = (uint8_t)(schritte[i].y - ky);

            if (fx < felder && fy < felder) {
                /* In der weiten Stufe das ganze Feld, sonst geht es unter */
                eb_zelle_strecke(z, stufe, fx, fy, schritte[i].richtungen,
                                (uint8_t)(breit || stufe == EB_STUFE_WEIT),
                                !breit ? planfarbe : eb_einfarbig ? EB_FARBE_WEISS : EB_FARBE_SCHWARZ);
            }
        }
    }
}

uint8_t eb_kartenbild_boden(const eb_spiel *s, int16_t x, int16_t y)
{
    const eb_karte *karte = &s->welt->karte;
    const uint16_t feld = (uint16_t)(((uint16_t)(uint8_t)y << 8) | (uint8_t)x);

    /* Am Kartenrand ist keine Kachel fertig, deshalb gibt es darüber und darunter
       immer ein Feld */
    if (s->ansicht.stufe != EB_STUFE_NAH || karte->gleise[feld] != 0 || eb_kartenbild_kennung[y - erste_y][x - erste_x] != 0
        || ((karte->leitung[feld >> 3] >> (x & 7)) & 1) != 0 || y == 0 || y == EB_KARTE_HOEHE - 1
        || (karte->gleise[feld - 256] & 0x28) != 0 || (karte->gleise[feld + 256] & 0x82) != 0) {
        return EB_KEINE_KACHEL;
    }
    if (s->overlay != EB_OVERLAY_KEINES) {
#if EB_EBENEN == 8
        /* Der Rand schräger Gleise ragt nach links und rechts über */
        if (s->overlay == EB_OVERLAY_AUSLASTUNG
            && ((x > 0 && (karte->gleise[feld - 1] & 0x0A) != 0)
                || (x + 1 < EB_KARTE_BREITE && (karte->gleise[feld + 1] & 0xA0) != 0))) {
            return EB_KEINE_KACHEL;
        }
#endif
        return eb_gelaende_kachel_blass(karte, (uint8_t)x, (uint8_t)y);
    }
    return eb_gelaende_kachel(karte, (uint8_t)x, (uint8_t)y);
}

static void objekt_zeichnen(const objekt *o)
{
    switch (o->art) {
    case ART_KREIS:
        kreis_zeichnen(o);
        break;
    case ART_BAHNHOF:
        bahnhof_zeichnen(o);
        break;
    case ART_HALTEPUNKT:
        haltepunkt_zeichnen(o);
        break;
    case ART_BETRIEB:
        betrieb_zeichnen(o);
        break;
    case ART_NAME:
        name_zeichnen(o);
        break;
    case ART_RAHMEN:
        rahmen_zeichnen(o);
        break;
    case ART_NUMMER:
        nummer_zeichnen(o);
        break;
    default:
        break; /* Häuser stehen schon da */
    }
}

/* Nummern aller Objekte in einer Zelle des Ausschnitts. Ergebnis: Anzahl */
static uint8_t objekte_finden(uint8_t zx, uint8_t zy, uint8_t *liste)
{
    uint8_t anzahl = 0;
    uint8_t w;

    for (w = 0; w << 5 < anzahl_objekte; w++) {
        uint32_t bits = in_zeile[zy][w] & in_spalte[zx][w];
        uint8_t nr = (uint8_t)(w << 5);

        while (bits != 0) {
            if ((bits & 0xFF) == 0) {
                bits >>= 8;
                nr = (uint8_t)(nr + 8);
                continue;
            }
            if ((bits & 1) != 0) {
                liste[anzahl++] = nr;
            }
            bits >>= 1;
            nr++;
        }
    }
    return anzahl;
}

void eb_kartenbild_zelle(const eb_spiel *s, int16_t x, int16_t y,
                         uint16_t ziel[EB_ZELLE][EB_EBENEN])
{
    static uint8_t liste[OBJEKTE];
    const uint8_t weit = (uint8_t)(4 - s->ansicht.stufe);
    const uint8_t kx = (uint8_t)(x << weit);
    const uint8_t ky = (uint8_t)(y << weit);
    uint8_t anzahl = 0;
    uint8_t i;

    z = ziel;
    z_links = (int16_t)(x << 4);
    z_oben = (int16_t)(y << 4);
    eb_gelaende_zelle(&s->welt->karte, s->ansicht.stufe, x, y,
                      (uint8_t)(s->overlay != EB_OVERLAY_KEINES), ziel);
    if (eb_kartenbild_kennung[y - erste_y][x - erste_x] != 0) {
        anzahl = objekte_finden((uint8_t)(x - erste_x), (uint8_t)(y - erste_y), liste);
    }
    for (i = 0; i < anzahl; i++) {
        if (objekte[liste[i]].art == ART_STADT) {
            haeuser_zeichnen(s, kx, ky, objekte[liste[i]].wert);
        }
    }
#if EB_EBENEN == 8
    if (s->overlay == EB_OVERLAY_AUSLASTUNG) {
        auslastung_zeichnen(s, kx, ky);
    } else
#endif
    {
        eb_zelle_gleise(s->welt, s->firma, s->ansicht.stufe, x, y, ziel);
    }
    leitungen_zeichnen(s, kx, ky);
    for (i = 0; i < anzahl; i++) {
        objekt_zeichnen(&objekte[liste[i]]);
    }
    if (anzahl_schritte > 0) {
        plan_zeichnen(s, kx, ky);
    }
}
