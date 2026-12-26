/* Verzierte Leisten, Fenster und Bilder für Amiga OCS und Atari ST. Arten und Werte
   stehen in oberflaeche/eb_zeichnen.h. Vorbild ist grafik/eb_schmuck.c, hier ohne
   Schatten: Fenster werden als Rechteck auf die Karte kopiert. Holzmaserung und die
   Landschaft vom Desktop gibt es nur mit 256 Farben, sie kosten Speicher und Zeit. */
#include <string.h>

#include "eb_altgrafik.h"
#include "eb_kacheln.h"
#include "eb_zeichnen.h"
#include "leinwand.h"

#define TITEL 13 /* wie EB_TITEL_HOEHE */
#define SCHLUSS 14
#define flaeche eb_zeichne_flaeche
#if EB_EBENEN == 8
#define EB_AG_F_KNOPF EB_AG_F_STEIG
#define DRUCK_SCHIENE 9 /* so weit liegt im Zeitungsbild die Schiene über dem Rand */
#define F_DRUCK EB_AG_F_SEPIA
#define F_ZEITUNG EB_AG_F_SEPIA2
#define F_HOLZ_UNTEN EB_AG_F_DUNKEL
#else
#define EB_AG_F_KNOPF EB_FARBE_PAPIER
#define DRUCK_SCHIENE 7
#define F_DRUCK EB_AG_F_DUNKEL
#define F_ZEITUNG EB_AG_F_DUNKEL
#define F_HOLZ_UNTEN EB_AG_F_SCHWARZ
#endif

/* --- Gepackte Bilder --- */

static int16_t bild_oben; /* Zeilen darüber fallen weg */

/* Setzt höchstens 8 Punkte ab a, sie verteilen sich auf höchstens zwei Worte */
static inline void punkte_setzen(uint16_t (*zeile)[1 + EB_EBENEN], int16_t a, uint16_t muster,
                                 uint8_t farbe)
{
    const uint32_t bits = (uint32_t)muster << 16 >> (a & 15);
    const uint16_t vorn = (uint16_t)(bits >> 16);
    const uint16_t hinten = (uint16_t)bits;
    uint16_t *z = zeile[a >> 4];

    *z = (uint16_t)(*z | vorn);
    if (hinten != 0) {
        z[1 + EB_EBENEN] = (uint16_t)(z[1 + EB_EBENEN] | hinten);
    }
    for (z++; farbe != 0; z++, farbe = (uint8_t)(farbe >> 1)) {
        if ((farbe & 1) != 0) {
            *z = (uint16_t)(*z | vorn);
            z[1 + EB_EBENEN] = (uint16_t)(z[1 + EB_EBENEN] | hinten);
        }
    }
}

/* Zeichnet ein Bild, Bildpunkte vor links und ab rechts fallen weg. y ist sein Fuß.
   farben: andere Farbe je Farbe wie eb_ag_druck, 0 = unverändert */
static void bild(uint8_t nr, int16_t x, int16_t y, int16_t links, int16_t rechts,
                 const uint8_t *farben)
{
    static uint16_t zeile[EB_BILD_BREITE / 16 + 1][1 + EB_EBENEN]; /* dazwischen leer */
    const eb_ag_bild *b = &eb_ag_bilder[nr];
    const uint8_t *q = &eb_ag_gepackt[b->ab];
    const int16_t ende = (int16_t)(x + b->breite);
    int16_t von, bis;
    uint8_t zeilen;

    links = links < x ? x : links;
    links = links < 0 ? 0 : links;
    rechts = rechts > ende ? ende : rechts;
    rechts = rechts > EB_BILD_BREITE ? EB_BILD_BREITE : rechts;
    if (links >= rechts) {
        return;
    }
    von = (int16_t)(links >> 4);
    bis = (int16_t)((rechts - 1) >> 4);
    y = (int16_t)(y - b->hoch);
    for (zeilen = b->zeilen; zeilen > 0; zeilen--, y++) {
        int16_t p = x;

        while (p < ende) {
            const uint8_t w = *q++;
#if EB_EBENEN == 8
            uint8_t farbe = *q++;
            const uint8_t mehr = w;
#else
            uint8_t farbe = (uint8_t)(w & 31);
            const uint8_t mehr = (uint8_t)(w >> 5);
#endif
            int16_t a = p;

            p = (int16_t)(p + mehr + 1);
            if (farbe != EB_AG_DURCHSICHTIG && p > links && a < rechts) {
                const int16_t e = p > rechts ? rechts : p;
                uint16_t muster;

                a = a < links ? links : a;
                muster = (uint16_t)(0xFFFFU << (16 - (e - a)));
                if (farben != 0) {
#if EB_EBENEN == 8
                    const uint8_t zweite = farben[EB_AG_DRUCKFARBEN + farbe];

                    farbe = farben[farbe];
                    if (farbe != zweite) { /* jeder zweite Punkt */
                        const uint16_t gerade = ((a ^ y) & 1) != 0 ? 0x5555 : 0xAAAA;

                        if ((muster & (uint16_t)~gerade) != 0) {
                            punkte_setzen(zeile, a, (uint16_t)(muster & ~gerade), zweite);
                        }
                        muster = (uint16_t)(muster & gerade);
                    }
#else
                    farbe = farben[farbe];
#endif
                }
                punkte_setzen(zeile, a, muster, farbe);
            }
        }
        if (y >= bild_oben && y < EB_BILD_HOEHE) {
            eb_leinwand_worte(y, von, bis, &zeile[von]);
        }
        memset(zeile[von], 0, (size_t)(bis - von + 1) * sizeof(zeile[0]));
    }
}

/* --- Bausteine --- */

static void holz(int16_t x, int16_t y, int16_t breite, int16_t hoehe)
{
#if EB_EBENEN == 8
    /* Mit Maserung. Höher als die Leisten ist nichts aus Holz */
    eb_leinwand_muster(x, (int16_t)(y + 1), breite, (int16_t)(hoehe - 2), eb_ag_holz);
#else
    flaeche(x, y, breite, hoehe, EB_AG_F_HOLZ);
#endif
    flaeche(x, y, breite, 1, EB_AG_F_HOLZ_HELL);
    flaeche(x, (int16_t)(y + hoehe - 1), breite, 1, F_HOLZ_UNTEN);
}

static void papier(int16_t x, int16_t y, int16_t breite, int16_t hoehe)
{
    flaeche(x, y, breite, hoehe, EB_FARBE_PAPIER);
    flaeche(x, y, breite, 1, EB_FARBE_WEISS);
    flaeche(x, y, 1, hoehe, EB_FARBE_WEISS);
    flaeche(x, (int16_t)(y + hoehe - 1), breite, 1, EB_AG_F_PUTZ2);
    flaeche((int16_t)(x + breite - 1), y, 1, hoehe, EB_AG_F_PUTZ2);
}

static void fenster(int16_t x, int16_t y, int16_t breite, int16_t hoehe)
{
    uint8_t i;

    flaeche(x, y, breite, hoehe, EB_AG_F_SCHWARZ);
    holz((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(breite - 2), TITEL - 1);
    papier((int16_t)(x + 1), (int16_t)(y + TITEL + 1), (int16_t)(breite - 2),
           (int16_t)(hoehe - TITEL - 2));
    flaeche((int16_t)(x + breite - SCHLUSS), (int16_t)(y + 1), 1, TITEL - 1, EB_AG_F_SCHWARZ);
    x = (int16_t)(x + breite - 11);
    for (i = 0; i < 7; i++) { /* Kreuz */
        flaeche((int16_t)(x + i), (int16_t)(y + 4 + i), 2, 1, EB_FARBE_WEISS);
        flaeche((int16_t)(x + 6 - i), (int16_t)(y + 4 + i), 2, 1, EB_FARBE_WEISS);
    }
}

static void knopf(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint16_t wert)
{
    const int16_t b = (int16_t)(breite - 2);
    const int16_t h = (int16_t)(hoehe - 2);
    const uint8_t licht = wert == 2 ? EB_AG_F_PUTZ2 : EB_FARBE_WEISS;

    flaeche(x, y, breite, hoehe, wert == 0 ? EB_AG_F_PUTZ2 : EB_AG_F_DUNKEL);
    x++;
    y++;
    flaeche(x, y, b, h, wert == 2 ? EB_FARBE_WEISS : wert == 1 ? EB_AG_F_KNOPF : EB_FARBE_PAPIER);
    if (wert == 0) {
        return;
    }
    /* Licht oben, Schatten unten. Eingeschaltet ist er gedrückt */
    flaeche(x, y, b, 1, licht);
    flaeche(x, y, 1, h, licht);
    if (wert != 2) {
        flaeche(x, (int16_t)(y + h - 1), b, 1, EB_AG_F_PUTZ2);
        flaeche((int16_t)(x + b - 1), y, 1, h, EB_AG_F_PUTZ2);
    }
}

/* Himmel, Hügel und Gleis */
static void landschaft(int16_t x, int16_t y, int16_t breite, int16_t hoehe, const uint8_t *farben)
{
#if EB_EBENEN == 8
    /* Nur für die Zeitung, das Bild ist genau so groß wie dort */
    bild(EB_AG_B_SZENE, x, (int16_t)(y + hoehe - (DRUCK_SCHIENE - 1)), x, (int16_t)(x + breite), farben);
#else
    const int16_t rechts = (int16_t)(x + breite);
    const int16_t schiene = (int16_t)(y + hoehe - 6);
    int16_t i;

    if (hoehe > EB_AG_SZENE_HOCH + 6) {
        flaeche(x, y, breite, (int16_t)(hoehe - EB_AG_SZENE_HOCH - 6),
                farben != 0 ? farben[EB_AG_F_HIMMEL] : EB_AG_F_HIMMEL);
    }
    bild_oben = y;
    for (i = x; i < rechts; i = (int16_t)(i + eb_ag_bilder[EB_AG_B_SZENE].breite)) {
        bild(EB_AG_B_SZENE, i, schiene, x, rechts, farben);
    }
    bild_oben = 0;
#endif
}

static int16_t szene_links, szene_rechts; /* so breit ist das Bild, in dem Züge stehen */

/* Ergebnis: Breite */
static uint8_t fahrzeug(uint8_t nr, int16_t x, int16_t schiene, const uint8_t *farben)
{
    const uint8_t breite = eb_ag_bilder[nr].breite;

    bild(nr, (int16_t)(x - breite), schiene, szene_links, szene_rechts, farben);
    return breite;
}

#if EB_EBENEN == 8
static void niete(int16_t x, int16_t y)
{
    flaeche(x, y, 2, 2, EB_AG_F_MESSING);
    flaeche(x, y, 1, 1, EB_FARBE_WEISS);
}

/* Bilderrahmen mit der Landschaft vom Desktop. Ist er schmaler als sie, fehlt sie rechts */
static void szene(int16_t x, int16_t y, int16_t breite, int16_t hoehe)
{
    static uint16_t zeile[EB_BILD_BREITE / 16 + 1][1 + EB_EBENEN];
    const int16_t rechts = (int16_t)(x + breite), unten = (int16_t)(y + hoehe);
    const int16_t links = (int16_t)(x + 4), ende = (int16_t)(rechts - 4);
    const int16_t von = (int16_t)(links >> 4), bis = (int16_t)((ende - 1) >> 4);
    const uint8_t fein = (uint8_t)(links & 15);
    int16_t i, j;
    uint8_t e;

    flaeche(x, y, breite, hoehe, EB_AG_F_SCHWARZ);
    holz((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(breite - 2), 3);
    holz((int16_t)(x + 1), (int16_t)(unten - 4), (int16_t)(breite - 2), 3);
    flaeche((int16_t)(x + 1), (int16_t)(y + 1), 3, (int16_t)(hoehe - 2), EB_AG_F_HOLZ);
    flaeche(ende, (int16_t)(y + 1), 3, (int16_t)(hoehe - 2), EB_AG_F_HOLZ);
    niete((int16_t)(x + 1), (int16_t)(y + 1));
    niete((int16_t)(rechts - 3), (int16_t)(y + 1));
    niete((int16_t)(x + 1), (int16_t)(unten - 3));
    niete((int16_t)(rechts - 3), (int16_t)(unten - 3));
    for (i = von; i <= bis; i++) {
        zeile[i][0] = 0xFFFF;
    }
    zeile[von][0] = (uint16_t)(0xFFFFU >> fein);
    zeile[bis][0] = (uint16_t)(zeile[bis][0] & (0xFFFFU << (15 - ((ende - 1) & 15))));
    for (j = 0; j < EB_AG_RAHMEN_HOCH; j++) {
        for (e = 0; e < EB_EBENEN; e++) {
            const uint16_t *q = &eb_ag_rahmenbild[j][0][e];
            uint16_t *z = &zeile[von][1 + e];
            uint32_t w = 0;

            for (i = von; i <= bis; i++) {
                if (i - von < EB_AG_RAHMEN_WORTE) {
                    w = w << 16 | *q;
                    q += EB_EBENEN;
                } else {
                    w <<= 16;
                }
                *z = (uint16_t)(w >> fein & zeile[i][0]);
                z += 1 + EB_EBENEN;
            }
        }
        eb_leinwand_worte((int16_t)(y + 4 + j), von, bis, &zeile[von]);
    }
    szene_links = links;
    szene_rechts = ende;
}
#else
static void szene(int16_t x, int16_t y, int16_t breite, int16_t hoehe)
{
    flaeche(x, y, breite, hoehe, EB_AG_F_SCHWARZ);
    flaeche((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(breite - 2), (int16_t)(hoehe - 2),
            EB_AG_F_HOLZ);
    flaeche((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(breite - 2), 1, EB_AG_F_HOLZ_HELL);
    szene_links = (int16_t)(x + 3);
    szene_rechts = (int16_t)(x + breite - 3);
    landschaft(szene_links, (int16_t)(y + 3), (int16_t)(breite - 6), (int16_t)(hoehe - 6), 0);
}
#endif

/* Zeitungsbild in Brauntönen */
static void druck(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint16_t motiv)
{
    const uint8_t *f = eb_ag_druck;
    const int16_t schiene = (int16_t)(y + hoehe - DRUCK_SCHIENE);
    int16_t rechts;
    uint8_t i;

    flaeche(x, y, breite, hoehe, F_DRUCK);
    szene_links = (int16_t)(x + 1);
    szene_rechts = (int16_t)(x + breite - 1);
    rechts = (int16_t)(szene_rechts - 6);
    landschaft(szene_links, (int16_t)(y + 1), (int16_t)(breite - 2), (int16_t)(hoehe - 2), f);
    if (motiv == EB_DRUCK_KRISE) { /* stillgelegte Fabrik, davor ein leerer Wagen */
        bild(EB_AG_B_FABRIK, (int16_t)(x + 8), schiene, szene_links, szene_rechts, f);
        (void)fahrzeug(EB_AG_B_WAGEN + 2 * 2 + 1, rechts, schiene, f);
    } else if (motiv == EB_DRUCK_BAU) {
        (void)fahrzeug(EB_AG_B_WAGEN + 2 * 4, (int16_t)(x + 40), schiene, f);
        bild(EB_AG_B_TRUPP, (int16_t)(x + 46), schiene, szene_links, szene_rechts, f);
    } else {
        const uint8_t lok = (uint8_t)(motiv < EB_AG_LOKS ? motiv : 1);

        rechts = (int16_t)(rechts - fahrzeug((uint8_t)(EB_AG_B_LOK + lok), rechts, schiene, f));
        for (i = 0; i < 2 && rechts > szene_links; i++) { /* Post und Passagiere */
            rechts = (int16_t)(rechts
                               - fahrzeug((uint8_t)(EB_AG_B_WAGEN + 2 * i), rechts, schiene, f));
        }
    }
}

uint8_t eb_zeichne_schmuck(uint8_t art, int16_t x, int16_t y, int16_t breite, int16_t hoehe,
                           uint16_t wert)
{
    static uint8_t grau[2 * EB_AG_DRUCKFARBEN]; /* Werkzeug, das nicht geht */
    const uint8_t klein = (uint8_t)wert;

    switch (art) {
    case EB_SCHMUCK_LEISTE:
        holz(x, y, breite, hoehe);
        break;
    case EB_SCHMUCK_FENSTER:
        fenster(x, y, breite, hoehe);
        break;
    case EB_SCHMUCK_KNOPF:
        knopf(x, y, breite, hoehe, wert);
        break;
    case EB_SCHMUCK_REITER:
        flaeche(x, y, 1, hoehe, EB_AG_F_SCHWARZ);
        x++;
        breite--;
        if (wert) {
            flaeche(x, y, breite, (int16_t)(hoehe + 1), EB_FARBE_PAPIER);
            flaeche(x, y, breite, 1, EB_FARBE_WEISS);
        } else {
            holz(x, y, breite, hoehe);
        }
        break;
    case EB_SCHMUCK_SCHILD:
        flaeche(x, y, breite, hoehe, klein);
        papier((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(breite - 2), (int16_t)(hoehe - 2));
        break;
    case EB_SCHMUCK_WERKZEUG:
        if (klein >= EB_AG_B_BETRIEB - EB_AG_B_WERKZEUG) {
            return 0;
        }
        memset(grau, EB_AG_F_PUTZ2, sizeof(grau));
        bild((uint8_t)(EB_AG_B_WERKZEUG + klein), x, y, 0, EB_BILD_BREITE,
             (wert & 256) != 0 ? grau : 0);
        break;
    case EB_SCHMUCK_BETRIEB:
        if (wert >= EB_AG_BETRIEBE) {
            return 0;
        }
        bild((uint8_t)(EB_AG_B_BETRIEB + klein), x, y, 0, EB_BILD_BREITE, 0);
        break;
    case EB_SCHMUCK_ZEITUNG:
        flaeche(x, y, breite, hoehe, F_ZEITUNG);
        papier((int16_t)(x + 1), (int16_t)(y + 1), (int16_t)(breite - 2), (int16_t)(hoehe - 2));
        break;
    case EB_SCHMUCK_DRUCK:
        druck(x, y, breite, hoehe, wert);
        break;
    case EB_SCHMUCK_SZENE:
        szene(x, y, breite, hoehe);
        break;
    case EB_SCHMUCK_LOK:
        return fahrzeug((uint8_t)(EB_AG_B_LOK + (klein < EB_AG_LOKS ? klein : EB_AG_LOKS - 1)), x,
                        y, 0);
    case EB_SCHMUCK_WAGEN:
        return fahrzeug((uint8_t)(EB_AG_B_WAGEN + 2 * (klein < 10 ? klein : 9)
                                  + ((wert & 256) != 0)), x, y, 0);
    default:
        return 0;
    }
    return 1;
}
