/* Karte, Leisten und Fenster von Amiga (32 und 256 Farben) oder Atari ST, am Rechner gezeichnet: mit
   denselben Quellen wie auf dem Gerät (plattform/alt/).

     altkarte_amiga bild Datei.png Feldx Feldy Stufe Tage [Jahr] [Overlay]
     altkarte_amiga fenster Ordner
     altkarte_amiga handbuch Ordner
     altkarte_amiga pruefen

   Stufe: 4 nah, 3 mittel, 2 weit. Mit Jahr haben die Städte so viele Einwohner
   wie dann ungefähr. "fenster" schreibt Bilder der wichtigsten Fenster, "handbuch"
   die für das Handbuch in beiden Sprachen. "pruefen" sucht Fehler, die man auf
   Bildern leicht übersieht: Zellen, die sich ändern, ohne dass das Spiel sie neu zeichnet. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if EB_EBENEN == 4
#include "muster_sw.h"
#endif
#include "eb_fenster.h"
#include "eb_hinweis.h"
#include "eb_kacheln.h"
#include "eb_menue.h"
#include "eb_overlay.h"
#include "eb_schrift.h"
#include "eb_zeichnen.h"
#include "kartenbild.h"
#include "leinwand.h"
#include "png.h"
#include "vorfuehrung.h"

static eb_welt w;
static eb_spiel s;
#if EB_EBENEN == 8
static eb_auslastung auslastung;
#endif
static uint16_t zelle[EB_ZELLE][EB_EBENEN] __attribute__((aligned(4)));

/* Der Bildschirm, ein Byte je Punkt */
static uint8_t punkte[EB_BILD_HOEHE][EB_BILD_BREITE];

static void setzen(int x, int y, uint8_t farbe)
{
    if (x >= 0 && x < EB_BILD_BREITE && y >= 0 && y < EB_BILD_HOEHE) {
        punkte[y][x] = farbe;
    }
}

void eb_zeichne_flaeche(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint8_t farbe)
{
    int i, k;

    for (k = 0; k < hoehe; k++) {
        for (i = 0; i < breite; i++) {
            setzen(x + i, y + k, EB_EBENEN == 4 ? eb_farbe_16(farbe) : farbe);
        }
    }
}

static uint8_t schriftfarbe(uint8_t farbe)
{
#if EB_EBENEN == 4
    return eb_einfarbig ? eb_textfarbe_sw(eb_farbe_16(farbe)) : eb_farbe_16(farbe);
#else
    return farbe;
#endif
}

void eb_zeichne_text(int16_t x, int16_t y, const uint8_t *text, uint8_t farbe)
{
    int i, k;

    for (; *text != 0; text++) {
        const int nr = *text - EB_SCHRIFT_ERSTES;

        if (nr < 0 || nr >= EB_SCHRIFT_ANZAHL) {
            continue;
        }
        if (x + eb_schrift_breite[nr] > EB_BILD_BREITE) {
            break;
        }
        for (k = 0; k < EB_SCHRIFT_HOEHE; k++) {
            for (i = 0; i < 8; i++) {
                if ((eb_schrift_muster[nr][k] & (0x80 >> i)) != 0) {
                    setzen(x + i, y + k, schriftfarbe(farbe));
                }
            }
        }
        x = (int16_t)(x + eb_schrift_breite[nr]);
    }
}

void eb_leinwand_worte(int16_t y, int16_t von, int16_t bis, uint16_t (*worte)[1 + EB_EBENEN])
{
    int x, e;

    for (x = 16 * von; x < 16 * (bis + 1); x++) {
        const uint16_t *w = worte[x / 16 - von];
        const int bit = 15 - x % 16;
        uint8_t farbe = 0;

        for (e = 0; e < EB_EBENEN; e++) {
            farbe |= (uint8_t)(((w[1 + e] >> bit) & 1) << e);
        }
        if (((w[0] >> bit) & 1) != 0) {
            setzen(x, y, farbe);
        }
    }
}

#if EB_EBENEN == 8
void eb_leinwand_muster(int16_t x, int16_t y, int16_t breite, int16_t zeilen,
                        const uint32_t (*muster)[EB_BILD_BREITE / 32][EB_EBENEN])
{
    int i, j, e;

    for (j = 0; j < zeilen; j++) {
        for (i = x; i < x + breite; i++) {
            uint8_t farbe = 0;

            for (e = 0; e < EB_EBENEN; e++) {
                farbe |= (uint8_t)((muster[j][i / 32][e] >> (31 - i % 32) & 1) << e);
            }
            setzen(i, y + j, farbe);
        }
    }
}
#endif

static uint8_t punkt(const uint16_t *worte, int x)
{
    int e, farbe = 0;

    for (e = 0; e < EB_EBENEN; e++) {
        farbe |= ((worte[e] >> (15 - x)) & 1) << e;
    }
    return (uint8_t)farbe;
}

static void spielen(uint32_t tage)
{
    while (w.tick < tage * EB_TICKS_PRO_TAG) {
        eb_spiel_zeit(&s, 100);
        while (s.fenster != EB_FENSTER_KEINES) {
            eb_spiel_taste(&s, EB_TASTE_ABBRECHEN);
        }
    }
}

/* Zeichnet die Karte zwischen den Leisten */
static void karte_zeichnen(void)
{
    static eb_fahrzeug liste[EB_FAHRZEUGE_HOECHSTENS];
    const int hoehe = EB_BILD_HOEHE - 2 * EB_LEISTE_HOEHE, stufe = s.ansicht.stufe;
    int x, y, i, k, anzahl, zx, zy;

    s.ansicht.karte_x = (int16_t)(s.ansicht.karte_x & ~15);
    s.ansicht.karte_y = (int16_t)(s.ansicht.karte_y & ~15);
    zx = s.ansicht.karte_x >> 4;
    zy = s.ansicht.karte_y >> 4;
    eb_kartenbild_sammeln(&s, (int16_t)zx, (int16_t)zy, 0);
    for (y = 0; y < hoehe; y += 16) {
        for (x = 0; x < EB_BILD_BREITE; x += 16) {
            if (zx + x / 16 >= EB_ZELLEN_X(stufe) || zy + y / 16 >= EB_ZELLEN_Y(stufe)) {
                continue;
            }
            eb_kartenbild_zelle(&s, (int16_t)(zx + x / 16), (int16_t)(zy + y / 16), zelle);
            for (i = 0; i < 16 && y + i < hoehe; i++) {
                for (k = 0; k < 16; k++) {
                    setzen(x + k, EB_LEISTE_HOEHE + y + i, punkt(zelle[i], k));
                }
            }
        }
    }
    anzahl = eb_fahrzeuge(&s, s.ansicht.karte_x, liste);
    for (i = 0; i < anzahl; i++) {
        eb_fahrzeugbild b;

        eb_zelle_fahrzeugbild((uint8_t)stufe, liste[i].bild, &b);
        for (y = 0; y < 16; y++) {
            for (x = 0; x < 16; x++) {
                const int py = liste[i].y + y;

                if (((b.maske[y] >> (15 - x)) & 1) != 0 && py >= EB_LEISTE_HOEHE
                    && py < EB_LEISTE_HOEHE + hoehe) {
                    setzen(liste[i].x + x, py, punkt(b.punkte[y], x));
                }
            }
        }
    }
}

/* Alles, was auf dem Gerät zu sehen ist, außer Mauszeiger und Preisschild */
static void alles_zeichnen(void)
{
    karte_zeichnen();
    eb_spiel_leiste_oben(&s);
    eb_spiel_bauleiste(&s);
    eb_overlay_zeichnen(&s);
    eb_hinweis_zeichnen(&s);
    eb_fenster_zeichnen(&s);
    eb_spiel_leiste_unten(&s);
}

static int sichern(const char *datei)
{
    static uint8_t gross[2 * EB_BILD_HOEHE][2 * EB_BILD_BREITE];
    uint8_t farben[1 << EB_EBENEN][3];
    int x, y, i, k;

    for (i = 0; i < 1 << EB_EBENEN; i++) {
        for (k = 0; k < 3; k++) {
#if EB_EBENEN == 8
            farben[i][k] = i < EB_AG_FARBEN ? eb_ag_palette[i][k] : 0;
#else
            const int wert = (eb_ag_palette[i] >> (8 - 4 * k)) & 15;

            farben[i][k] = (uint8_t)(EB_EBENEN == 4 ? wert * 255 / 7 : wert * 17);
#endif
        }
    }
    for (y = 0; y < 2 * EB_BILD_HOEHE; y++) {
        for (x = 0; x < 2 * EB_BILD_BREITE; x++) {
#if EB_EBENEN == 4
            if (eb_einfarbig) { /* Farbe 15 ist Weiß, 0 Schwarz */
                static const uint8_t muster[16] = EB_MUSTER_SW;

                gross[y][x] = (muster[punkte[y / 2][x / 2]] >> (2 * (y & 1) + (x & 1)) & 1) ? 0 : 15;
                continue;
            }
#endif
            gross[y][x] = punkte[y / 2][x / 2];
        }
    }
    return png_schreiben(datei, &gross[0][0], 2 * EB_BILD_BREITE, 2 * EB_BILD_BREITE,
                         2 * EB_BILD_HOEHE, (const unsigned char (*)[3])farben, 1 << EB_EBENEN, NULL);
}

static int bild(const char *datei, int fx, int fy, int stufe)
{
    while (s.ansicht.stufe != stufe) {
        eb_spiel_zoom(&s, s.ansicht.stufe < stufe);
    }
    eb_ansicht_zentrieren(&s.ansicht, (uint8_t)fx, (uint8_t)fy);
    alles_zeichnen();
    return sichern(datei);
}

/* --- Fenster --- */

static int fensterbild(const char *ordner, const char *name)
{
    char pfad[1024];

    if (snprintf(pfad, sizeof(pfad), "%s/%s.png", ordner, name) >= (int)sizeof(pfad)) {
        return 1;
    }
    alles_zeichnen();
    return sichern(pfad);
}

/* Dieselbe Karte, auf dem Amiga mit einem Zug, auf dem Atari ST mit einer Stadt.
   Mit 256 Farben dazu die Karte Auslastung */
static int handbuch(const char *ordner)
{
    int fehler = 0, i;

    spielen(500);
    for (i = 0; i < EB_MAX_ZUEGE && w.zuege[i].besitzer != 1; i++) {
    }
    if (i == EB_MAX_ZUEGE) {
        return 1;
    }
    for (s.englisch = 0; fehler == 0;) {
        if (EB_EBENEN != 4) {
            s.fenster_zug = (uint8_t)i;
            s.fenster = EB_FENSTER_ZUG;
            if (EB_EBENEN == 8) {
                const eb_ansicht vorher = s.ansicht;

                fehler += fensterbild(ordner, s.englisch ? "aga-en" : "aga-de");
                eb_fenster_schliessen(&s);
                s.overlay = EB_OVERLAY_AUSLASTUNG;
                eb_spiel_zoom(&s, 0);
                eb_ansicht_zentrieren(&s.ansicht, 100, 74); /* das ganze Netz */
                fehler += fensterbild(ordner, s.englisch ? "aga-karte-en" : "aga-karte-de");
                s.overlay = EB_OVERLAY_KEINES;
                s.ansicht = vorher;
            } else {
                fehler += fensterbild(ordner, s.englisch ? "amiga-en" : "amiga-de");
            }
        } else {
            eb_fenster_oeffnen(&s, EB_FENSTER_STADT, 0, EB_MAX_BAHNHOEFE);
            fehler += fensterbild(ordner, s.englisch ? "atari-en" : "atari-de");
#if EB_EBENEN == 4
            eb_einfarbig = 1;
            fehler += fensterbild(ordner, s.englisch ? "atari-sw-en" : "atari-sw-de");
            eb_fenster_schliessen(&s);
            fehler += fensterbild(ordner, s.englisch ? "atari-swkarte-en" : "atari-swkarte-de");
            eb_einfarbig = 0;
#endif
        }
        if (s.englisch) {
            break;
        }
        fehler += !eb_spiel_sprache(&s, 1);
    }
    return fehler;
}

static int fenster_zeigen(const char *ordner)
{
    int fehler = 0, i, k;

    spielen(500);
    w.datum.jahr = 1912; /* dann gibt es alle Loks */
    fehler += fensterbild(ordner, "karte");
    eb_fenster_oeffnen(&s, EB_FENSTER_STADT, 0, EB_MAX_BAHNHOEFE);
    fehler += fensterbild(ordner, "stadt");
    eb_fenster_oeffnen(&s, EB_FENSTER_BAHNHOF, w.bahnhoefe[0].stadt, 0);
    fehler += fensterbild(ordner, "bahnhof");
    eb_fenster_oeffnen(&s, EB_FENSTER_KAUF, EB_KEINE_STADT, 0);
    fehler += fensterbild(ordner, "kauf");
    eb_fenster_schliessen(&s);
    for (i = 0; i < EB_MAX_ZUEGE && w.zuege[i].besitzer != 1; i++) {
    }
    s.fenster_zug = (uint8_t)i;
    s.fenster = EB_FENSTER_ZUG;
    fehler += fensterbild(ordner, "zug");
    if (i < EB_MAX_ZUEGE) { /* länger als das Bild */
        const eb_zug vorher = w.zuege[i];

        w.zuege[i].lokart = 7;
        w.zuege[i].anzahl_wagen = EB_MAX_WAGEN;
        for (k = 0; k < EB_MAX_WAGEN; k++) {
            w.zuege[i].wagen[k] = (uint8_t)(k + 2);
            w.zuege[i].ladung[k] = (uint8_t)(k & 1);
        }
        fehler += fensterbild(ordner, "zug-lang");
        w.zuege[i] = vorher;
    }
    s.fenster = EB_FENSTER_ZUEGE;
    fehler += fensterbild(ordner, "zuege");
    s.fenster = EB_FENSTER_BANK;
    fehler += fensterbild(ordner, "bank");
    s.fenster = EB_FENSTER_ZEITUNG;
    fehler += fensterbild(ordner, "zeitung");
    w.datum.jahr = 1906; /* mit neuer Lok */
    fehler += fensterbild(ordner, "zeitung-lok");
    w.datum.jahr = 1912;
    w.konjunktur = 0;
    fehler += fensterbild(ordner, "zeitung-krise");
    w.konjunktur = EB_KONJUNKTUR_NORMAL;
    s.fenster = EB_FENSTER_KEINES;
    eb_menue_start(&s);
    fehler += fensterbild(ordner, "menue");
    return fehler;
}

/* --- Prüfen --- */

#define ZX EB_AUSSCHNITT_X
#define ZY EB_AUSSCHNITT_Y
static struct {
    uint16_t kennung, felder;
    uint16_t inhalt[EB_ZELLE][EB_EBENEN];
} vorher[3][2][ZY][ZX];

static int zellen_vergleichen(int ort, int erste)
{
    static const uint8_t orte[2][2] = {{111, 63}, {60, 60}};
    const int stufe = s.ansicht.stufe;
    int x, y, zx, zy, fehler = 0;

    eb_ansicht_zentrieren(&s.ansicht, orte[ort][0], orte[ort][1]);
    zx = s.ansicht.karte_x >> 4;
    zy = s.ansicht.karte_y >> 4;
    eb_kartenbild_sammeln(&s, (int16_t)zx, (int16_t)zy, 0);
    for (y = 0; y < ZY && zy + y < EB_ZELLEN_Y(stufe); y++) {
        for (x = 0; x < ZX && zx + x < EB_ZELLEN_X(stufe); x++) {
            const uint16_t kennung = eb_kartenbild_kennung[y][x];
            const uint16_t felder = eb_kartenbild_felder(&s, (int16_t)(zx + x), (int16_t)(zy + y));
            const uint8_t kachel = eb_kartenbild_boden(&s, (int16_t)(zx + x), (int16_t)(zy + y));
            uint16_t (*alt)[EB_EBENEN] = vorher[stufe - 2][ort][y][x].inhalt;

            eb_kartenbild_zelle(&s, (int16_t)(zx + x), (int16_t)(zy + y), zelle);
            if (kachel != EB_KEINE_KACHEL
                && memcmp(zelle, eb_gelaende_fertig(kachel), sizeof(zelle)) != 0) {
                printf("Tag %u, Stufe %d: Kachel an %d, %d stimmt nicht\n",
                       (unsigned)(w.tick / EB_TICKS_PRO_TAG), stufe, zx + x, zy + y);
                fehler++;
            }
            if (!erste && vorher[stufe - 2][ort][y][x].kennung == kennung
                && vorher[stufe - 2][ort][y][x].felder == felder
                && memcmp(zelle, alt, sizeof(zelle)) != 0) {
                printf("Tag %u, Stufe %d: Zelle %d, %d hat sich unbemerkt geändert\n",
                       (unsigned)(w.tick / EB_TICKS_PRO_TAG), stufe, zx + x, zy + y);
                fehler++;
            }
            vorher[stufe - 2][ort][y][x].kennung = kennung;
            vorher[stufe - 2][ort][y][x].felder = felder;
            memcpy(alt, zelle, sizeof(zelle));
        }
    }
    return fehler;
}

/* Beim Verschieben wird nur der neue Rand gesammelt. Dort muss dasselbe stehen
   wie beim vollständigen Sammeln */
static int rand_vergleichen(int dx, int dy)
{
    static uint16_t kennungen[ZY][ZX];
    static uint16_t bilder[ZY][ZX][EB_ZELLE][EB_EBENEN];
    const int stufe = s.ansicht.stufe;
    const int zx = (s.ansicht.karte_x >> 4) + dx;
    const int zy = (s.ansicht.karte_y >> 4) + dy;
    int runde, x, y, fehler = 0;

    eb_kartenbild_sammeln(&s, (int16_t)(zx - dx), (int16_t)(zy - dy), 0);
    for (runde = 0; runde < 2; runde++) {
        eb_kartenbild_sammeln(&s, (int16_t)zx, (int16_t)zy, (uint8_t)(runde == 0));
        for (y = 0; y < ZY && zy + y < EB_ZELLEN_Y(stufe); y++) {
            for (x = 0; x < ZX && zx + x < EB_ZELLEN_X(stufe); x++) {
                if (x + dx >= 0 && x + dx < ZX && y + dy >= 0 && y + dy < ZY) {
                    continue; /* stand vorher schon da */
                }
                eb_kartenbild_zelle(&s, (int16_t)(zx + x), (int16_t)(zy + y), zelle);
                if (runde == 0) {
                    kennungen[y][x] = eb_kartenbild_kennung[y][x];
                    memcpy(bilder[y][x], zelle, sizeof(zelle));
                } else if (kennungen[y][x] != eb_kartenbild_kennung[y][x]
                           || memcmp(bilder[y][x], zelle, sizeof(zelle)) != 0) {
                    printf("Tag %u, Stufe %d: Neue Zelle %d, %d stimmt nach dem Verschieben nicht\n",
                           (unsigned)(w.tick / EB_TICKS_PRO_TAG), stufe, zx + x, zy + y);
                    fehler++;
                }
            }
        }
    }
    return fehler;
}

/* Firma 1 und 2 tauschen die Bahnhöfe */
static void bahnhoefe_tauschen(void)
{
    int i;

    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        eb_bahnhof *b = &w.bahnhoefe[i];

        b->besitzer = (uint8_t)(b->besitzer == 1 ? 2 : b->besitzer == 2 ? 1 : b->besitzer);
    }
}

static int pruefen(void)
{
    static const int8_t weg[4][2] = {{1, 1}, {-2, -1}, {2, 0}, {0, -2}};
    static uint8_t gesehen[EB_KACHELN_FERTIG];
    int fehler = 0, runde, stufe, ort, x, y, fertige = 0;

    for (runde = 0; runde < (EB_EBENEN == 8 ? 400 : 300) && fehler < 20; runde++) {
        if (runde == 200) {
            s.overlay = EB_OVERLAY_TELEGRAF;
        } else if (runde == 300) {
            s.overlay = EB_OVERLAY_AUSLASTUNG; /* die Farben der Gleise ändern sich */
        }
        spielen(w.tick / EB_TICKS_PRO_TAG + 5);
        if ((runde & 1) != 0) {
            bahnhoefe_tauschen(); /* andere Farben, das muss an der Kennung zu sehen sein */
        }
        for (stufe = 4; stufe >= 2; stufe--) {
            while (s.ansicht.stufe != stufe) {
                eb_spiel_zoom(&s, s.ansicht.stufe < stufe);
            }
            for (ort = 0; ort < 2; ort++) {
                fehler += zellen_vergleichen(ort, runde % 100 == 0);
                fehler += rand_vergleichen(weg[runde & 3][0], weg[runde & 3][1]);
            }
        }
        if ((runde & 1) != 0) {
            bahnhoefe_tauschen();
        }
    }
    s.overlay = EB_OVERLAY_KEINES;
    /* Jede fertige Kachel gegen das zusammengesetzte Feld */
    for (y = 0; y < EB_KARTE_HOEHE; y++) {
        for (x = 0; x < EB_KARTE_BREITE; x++) {
            const uint8_t k = eb_gelaende_kachel(&w.karte, (uint8_t)x, (uint8_t)y);
            const uint8_t b = eb_gelaende_kachel_blass(&w.karte, (uint8_t)x, (uint8_t)y);

            if (b != EB_KEINE_KACHEL) {
                eb_gelaende_einzeln(&w.karte, (uint8_t)x, (uint8_t)y, 1, zelle);
                if (memcmp(zelle, eb_gelaende_fertig(b), sizeof(zelle)) != 0 && fehler++ < 20) {
                    printf("Feld %d, %d: Die blasse Kachel stimmt nicht\n", x, y);
                }
            }
            if (k != EB_KEINE_KACHEL) {
                eb_gelaende_einzeln(&w.karte, (uint8_t)x, (uint8_t)y, 0, zelle);
                if (memcmp(zelle, eb_gelaende_fertig(k), sizeof(zelle)) != 0 && fehler++ < 20) {
                    printf("Feld %d, %d: Die fertige Kachel stimmt nicht\n", x, y);
                }
                gesehen[k] = 1;
                fertige++;
            }
        }
    }
    for (x = 0, y = 0; x < EB_KACHELN_FERTIG; x++) {
        y += gesehen[x];
    }
#if EB_EBENEN == 4
    for (x = 0; x < 16; x++) { /* Muster für Schwarzweiß: Rechnung gegen Tabelle */
        static const uint8_t muster[16] = EB_MUSTER_SW;
        const uint16_t p[4] = {x & 1, x >> 1 & 1, x >> 2 & 1, x >> 3};
        uint16_t m[4];

        eb_muster_sw_worte(p, m);
        if (((m[0] & 1) | (m[1] & 1) << 1 | (m[2] & 1) << 2 | (m[3] & 1) << 3) != muster[x]) {
            printf("Farbe %d: Das Muster fuer Schwarzweiss stimmt nicht\n", x);
            fehler++;
        }
    }
#endif
    printf("%d Fehler. %d von 100 Feldern mit fertiger Kachel, %d verschiedene\n", fehler,
           fertige * 100 / EB_KARTE_FELDER, y);
    return fehler != 0;
}

int main(int argc, char *argv[])
{
    int i;

    const int ordner = argc > 1 && (strcmp(argv[1], "fenster") == 0 || strcmp(argv[1], "handbuch") == 0);

    if (argc < 2 || (strcmp(argv[1], "pruefen") != 0 && !ordner && argc < 7) || (ordner && argc != 3)) {
        fprintf(stderr, "Aufruf: altkarte bild Datei.png Feldx Feldy Stufe Tage [Jahr] [Overlay]\n"
                        "        altkarte fenster Ordner\n        altkarte handbuch Ordner\n"
                        "        altkarte pruefen\n");
        return 1;
    }
#if EB_EBENEN == 8
    s.auslastung = &auslastung;
#endif
    if (eb_vorfuehrung(&w, (uint32_t)sizeof(w), 1838) == NULL || !eb_vorfuehrung_konkurrenz(&w)
        || !eb_spiel_start(&s, &w, 0, EB_BILD_BREITE, EB_BILD_HOEHE)) {
        return 1;
    }
#if EB_EBENEN == 4
    eb_einfarbig = getenv("EB_SW") != NULL; /* wie am Schwarzweiß-Monitor */
#endif
    s.tempo_grenze = EB_EBENEN == 8 ? 3 : 2; /* wie auf den Geräten */
    eb_zelle_start();
    eb_kartenbild_start();
    eb_spiel_tempo(&s, 1);
    if (argc == 3) {
        return (strcmp(argv[1], "handbuch") == 0 ? handbuch(argv[2]) : fenster_zeigen(argv[2])) != 0;
    }
    if (argc < 7) {
        return pruefen();
    }
    spielen((uint32_t)atoi(argv[6]));
    for (i = 0; argc > 7 && i < w.anzahl_staedte; i++) {
        /* Von 1838 bis 1914 wuchsen die Städte hier grob auf das Zwanzigfache */
        w.staedte[i].einwohner += w.staedte[i].einwohner * (atoi(argv[7]) - 1838) / 4;
    }
    if (argc > 8) {
        s.overlay = (uint8_t)atoi(argv[8]);
    }
    return bild(argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
}
