/* Tests für Kartenausschnitt, Maus und Leisten, ohne Fenster. */
#include <stdio.h>
#include <string.h>

#include "eb_bauten.h"
#include "eb_bild.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_lokbild.h"
#include "eb_standarddaten.h"
#include "eb_steuerung.h"
#include "eb_welt.h"
#include "eb_zeichnen.h"
#include "eb_zeiger.h"
#include "test_spiel.h"

static int fehler = 0;
static eb_welt speicher;
static uint8_t vorher[EB_BILD_HOEHE][EB_BILD_BREITE];

static void pruefe(int bedingung, const char *beschreibung)
{
    if (!bedingung) {
        fehler++;
    }
    printf("%s: %s\n", bedingung ? "ok" : "FEHLER", beschreibung);
}

static void test_ansicht(int16_t breite, int16_t hoehe, const eb_texte *texte)
{
    const int16_t rechts = (int16_t)(256 * 16 - breite);
    const int16_t unten = (int16_t)(192 * 16 - (hoehe - 2 * EB_LEISTE_HOEHE));
    eb_ansicht a;
    uint8_t x = 0;
    uint8_t y = 0;
    int16_t alt;

    printf("Bildschirm %d x %d\n", breite, hoehe);
    eb_ansicht_start(&a, breite, hoehe);
    eb_ansicht_schieben(&a, -5000, -5000);
    pruefe(a.karte_x == 0 && a.karte_y == 0, "Anschlag links oben");
    eb_ansicht_maus(&a, 0, EB_LEISTE_HOEHE);
    pruefe(eb_ansicht_feld(&a, &x, &y) && x == 0 && y == 0, "erstes Feld");
    eb_ansicht_schieben(&a, 9000, 9000);
    pruefe(a.karte_x == rechts && a.karte_y == unten, "Anschlag rechts unten");
    eb_ansicht_maus(&a, 9999, (int16_t)(hoehe - EB_LEISTE_HOEHE - 1));
    pruefe(eb_ansicht_feld(&a, &x, &y) && x == 255 && y == 191, "letztes Feld");

    /* Am Anschlag weiterziehen, dann zurück: Karte folgt sofort */
    eb_ansicht_maus(&a, 100, 100);
    pruefe(eb_ansicht_taste(&a, texte, 1) == EB_AKTION_KEINE && a.zieht, "Ziehen beginnt");
    eb_ansicht_maus(&a, 60, 100);
    pruefe(a.karte_x == rechts, "Ziehen endet am Kartenrand");
    eb_ansicht_maus(&a, 70, 100);
    pruefe(a.karte_x == rechts - 10, "Umkehren wirkt sofort");
    eb_ansicht_taste(&a, texte, 0);
    alt = a.karte_x;
    eb_ansicht_maus(&a, 120, 90);
    pruefe(a.karte_x == alt, "ohne Taste bewegt sich die Karte nicht");

    eb_ansicht_maus(&a, 50, 2);
    pruefe(!eb_ansicht_feld(&a, &x, &y), "obere Leiste ist kein Feld");
    pruefe(eb_ansicht_taste(&a, texte, 1) == EB_AKTION_KEINE && !a.zieht,
           "Klick auf den Titel macht nichts");
    eb_ansicht_maus(&a, eb_ansicht_sprachknopf(&a, texte), 2);
    pruefe(eb_ansicht_taste(&a, texte, 1) == EB_AKTION_SPRACHE, "Klick auf den Sprachknopf");
}

static void test_bild(void)
{
    static eb_spiel s; /* alles auf 0, wie es eb_spiel_start verlangt */
    eb_ansicht *a = &s.ansicht;
    int x, y;
    int gleich = 1;
    int farben_gueltig = 1;

    eb_bild_start();
    pruefe(eb_spiel_start(&s, &speicher, 0, EB_BILD_BREITE, EB_BILD_HOEHE), "Spielansicht beginnt");
    eb_bild_zeichnen(&s, 0);
    memcpy(vorher, eb_bild, sizeof(vorher));
    for (y = 0; y < EB_BILD_HOEHE; y++) {
        for (x = 0; x < EB_BILD_BREITE; x++) {
            farben_gueltig = farben_gueltig && eb_bild[y][x] < EB_BILD_FARBEN;
        }
    }
    pruefe(farben_gueltig, "Bild benutzt nur gültige Farben");

    /* Rechts neben der festen Bauleiste: Um 5 und 3 Punkte verschoben muss das Bild genau versetzt sein */
    eb_ansicht_schieben(a, 5, 3);
    eb_bild_zeichnen(&s, 0);
    for (y = EB_LEISTE_HOEHE; y < EB_BILD_HOEHE - EB_LEISTE_HOEHE - 3; y++) {
        gleich = gleich && memcmp(&eb_bild[y][EB_BAUKNOPF_BREITE], &vorher[y + 3][EB_BAUKNOPF_BREITE + 5],
                                  EB_BILD_BREITE - EB_BAUKNOPF_BREITE - 5) == 0;
    }
    pruefe(gleich, "Karte verschiebt sich punktgenau");

    memcpy(vorher, eb_bild, sizeof(vorher));
    eb_spiel_sprache(&s, 1);
    eb_bild_zeichnen(&s, 0);
    pruefe(memcmp(vorher, eb_bild, EB_BILD_BREITE * EB_LEISTE_HOEHE) != 0,
           "Sprachwechsel ändert die obere Leiste");
    pruefe(memcmp(vorher[EB_LEISTE_HOEHE], eb_bild[EB_LEISTE_HOEHE],
                  EB_BILD_BREITE * (EB_BILD_HOEHE - 2 * EB_LEISTE_HOEHE)) == 0,
           "Sprachwechsel lässt die Karte unverändert");

    /* Zeiger in jeder Ecke: darf nicht außerhalb des Bildes schreiben */
    eb_ansicht_maus(a, 0, 0);
    eb_bild_zeichnen(&s, 1);
    pruefe(eb_bild[0][0] == EB_FARBE_SCHWARZ, "Zeigerspitze sitzt an der Mausposition");
    eb_ansicht_maus(a, EB_BILD_BREITE - 1, EB_BILD_HOEHE - 1);
    a->zieht = 1;
    eb_bild_zeichnen(&s, 1);
}

/* Bild als Kopie nach vorher, Ergebnis: Unterscheidet es sich vom letzten? */
static int bild_anders(const eb_spiel *s)
{
    int anders;

    eb_bild_zeichnen(s, 0);
    anders = memcmp(vorher, eb_bild, sizeof(vorher)) != 0;
    memcpy(vorher, eb_bild, sizeof(vorher));
    return anders;
}

static void test_grafik(void)
{
    static const uint8_t bogen = 1 << 0 | 1 << 2; /* von Norden nach Osten */
    static eb_spiel s;
    const eb_linie *linien[EB_MAX_GLEISLINIEN];
    eb_stadt *stadt = &speicher.staedte[0];
    uint8_t *feld;
    int32_t e;
    int x, y, gueltig = 1, waechst = 1;
    uint8_t stufe;

    printf("Kartengrafik\n");
    for (e = 0; e < 3000000; e += 5000) {
        waechst = waechst && eb_bauten_haeuser(e + 5000) >= eb_bauten_haeuser(e);
    }
    pruefe(waechst && eb_bauten_haeuser(-1) > 0, "mehr Einwohner, nie weniger Häuser");
    pruefe(eb_bauten_haeuser(2000) < 10 && eb_bauten_haeuser(50000) > 20,
           "Dorf und Großstadt sind zu unterscheiden");

    pruefe(eb_grafik_gleise(0, linien) == 0 && eb_grafik_gleise(1, linien) == 1
               && eb_grafik_gleise(bogen, linien) == 2 && eb_grafik_gleise(1 | 1 << 4, linien) == 1,
           "Gleisende, scharfe Ecke und Gerade");
    pruefe(eb_grafik_gleise(255, linien) <= EB_MAX_GLEISLINIEN, "alle Richtungen passen in die Liste");
    pruefe(eb_grafik_blass(EB_FARBE_DACH) == EB_FARBE_DACH && eb_grafik_blass(G_WIESE) != G_WIESE
               && eb_grafik_blass(eb_grafik_blass(G_WIESE)) == eb_grafik_blass(G_WIESE),
           "nur die Landschaft verblasst");

    pruefe(eb_spiel_start(&s, &speicher, 0, EB_BILD_BREITE, EB_BILD_HOEHE), "Spielansicht beginnt");
    s.anzahl_hinweise = 0;
    for (stufe = EB_STUFE_WEIT; stufe <= EB_STUFE_NAH; stufe++) {
        s.ansicht.stufe = stufe;
        eb_ansicht_zentrieren(&s.ansicht, stadt->ort.x, stadt->ort.y);
        bild_anders(&s);
        for (y = 0; y < EB_BILD_HOEHE; y++) {
            for (x = 0; x < EB_BILD_BREITE; x++) {
                gueltig = gueltig && eb_bild[y][x] < EB_BILD_FARBEN;
            }
        }
        pruefe(!bild_anders(&s), "dieselbe Karte ergibt dasselbe Bild");
        stadt->einwohner += 300000;
        pruefe(bild_anders(&s), "eine gewachsene Stadt ist zu sehen");
        stadt->einwohner -= 300000;
        bild_anders(&s);
        /* Neues Spiel oder geladener Stand: Das Gelände ist ein anderes */
        feld = &speicher.karte.gelaende[eb_karte_feld((uint8_t)(stadt->ort.x + 5), stadt->ort.y)];
        *feld ^= 1;
        pruefe(bild_anders(&s), "geändertes Gelände wird neu gezeichnet");
        *feld ^= 1;
        bild_anders(&s);
    }
    pruefe(gueltig, "alle Zoomstufen benutzen nur gültige Farben");
}

static int farben_gueltig(void)
{
    int x, y;

    for (y = 0; y < EB_BILD_HOEHE; y++) {
        for (x = 0; x < EB_BILD_BREITE; x++) {
            if (eb_bild[y][x] >= EB_BILD_FARBEN) {
                return 0;
            }
        }
    }
    return 1;
}

static void test_fensterbilder(void)
{
    static eb_spiel s;
    static uint8_t loks[EB_LOKBILDER][40 * 130];
    int i, k, verschieden = 1, passt = 1, gueltig = 1;

    printf("Bilder in Fenstern\n");
    pruefe(speicher.daten->anzahl_lokarten == EB_LOKBILDER, "für jede Lokart gibt es ein Bild");
    for (i = 0; i < EB_LOKBILDER; i++) {
        const eb_flaeche f = {loks[i], 130, 0, 40};
        const int breite = eb_lokbild_lok(&f, 125, 38, (uint8_t)i);

        passt = passt && breite <= 125 && eb_lokbild_schornstein((uint8_t)i) < breite;
        for (k = 0; k < i; k++) {
            verschieden = verschieden && memcmp(loks[i], loks[k], sizeof(loks[i])) != 0;
        }
    }
    pruefe(passt && verschieden, "alle Lokbilder sind verschieden und passen ins Fenster");

    pruefe(eb_spiel_start(&s, &speicher, 0, EB_BILD_BREITE, EB_BILD_HOEHE), "Spielansicht beginnt");
    s.kein_spiel = 0;
    for (i = EB_FENSTER_BANK; i <= EB_FENSTER_ZIEL; i++) {
        if (i == EB_FENSTER_AUFGABEN || i == EB_FENSTER_ETAPPE) {
            continue; /* nur im Szenario, siehe test_spiel.c */
        }
        s.fenster = (uint8_t)i;
        s.fenster_bahnhof = 0; /* Das Kauffenster gibt es nur mit Bahnhof */
        eb_bild_zeichnen(&s, 1);
        gueltig = gueltig && farben_gueltig();
    }
    pruefe(gueltig, "alle Fenster benutzen nur gültige Farben");

    s.fenster = EB_FENSTER_KAUF;
    eb_ansicht_maus(&s.ansicht, (int16_t)(eb_fenster_x(&s) + 20),
                    (int16_t)(eb_fenster_y(&s) + EB_FENSTER_HOEHE + EB_BILD_ABSTAND + 20));
    pruefe(eb_fenster_getroffen(&s), "ein Klick auf das Lokbild trifft nicht die Karte");
    s.fenster = EB_FENSTER_BANK;
    pruefe(!eb_fenster_getroffen(&s), "ohne Lokbild ist dort die Karte");
    s.ansicht.hoehe = 200;
    s.fenster = EB_FENSTER_KAUF;
    pruefe(!eb_fenster_mit_bild(&s) && !eb_fenster_getroffen(&s), "bei 320 x 200 fehlen die Bilder");
    s.ansicht.hoehe = EB_BILD_HOEHE;

    s.fenster = EB_FENSTER_MENUE;
    (void)bild_anders(&s);
    s.kein_spiel = 1;
    pruefe(bild_anders(&s) && farben_gueltig(), "das Startmenü hat ein Titelbild");
}

static void test_steuerung(void)
{
    eb_eingabe e = {0, 0, 0, 0, 0, 0, 0, 0, 0};
    eb_steuerung s;
    int16_t x;

    pruefe(eb_steuerung_start(&s, 320, 200) && s.laeuft && !s.englisch, "Steuerung beginnt");
    x = s.ansicht.karte_x;
    e.rechts = 1;
    eb_steuerung_schritt(&s, &e, 1);
    pruefe(s.ansicht.karte_x == x + 6, "Pfeiltaste verschiebt je Monitorbild");
    eb_steuerung_schritt(&s, &e, 3);
    pruefe(s.ansicht.karte_x == x + 24, "langsames Gerät verschiebt gleich schnell");
    eb_steuerung_schritt(&s, &e, 200);
    pruefe(s.ansicht.karte_x == x + 72, "nach einer langen Pause kein großer Sprung");
    e.rechts = 0;
    e.sprache = 1;
    pruefe(eb_steuerung_schritt(&s, &e, 1) && s.englisch, "Taste L wechselt die Sprache");
    pruefe(eb_steuerung_schritt(&s, &e, 1) && !s.englisch, "und wieder zurück");
    e.sprache = 0;
    e.ende = 1;
    eb_steuerung_schritt(&s, &e, 1);
    pruefe(!s.laeuft, "Esc beendet");
}

int main(void)
{
    eb_texte de, en;

    if (eb_welt_anlegen(&speicher, (uint32_t)sizeof(speicher), 1838, &eb_standarddaten) == NULL
        || !eb_texte_oeffnen(&de, eb_texte_de, EB_TEXTE_DE_GROESSE)
        || !eb_texte_oeffnen(&en, eb_texte_en, EB_TEXTE_EN_GROESSE)) {
        return 1;
    }
    test_ansicht(EB_BILD_BREITE, EB_BILD_HOEHE, &de);
    test_ansicht(320, 256, &en); /* Amiga */
    test_ansicht(320, 200, &de); /* Atari ST */
    test_bild();
    test_grafik();
    test_fensterbilder();
    test_steuerung();
    fehler += test_spiel();
    pruefe(eb_texte_waren[eb_standarddaten.anzahl_waren - 1] == TXT_WARE_MASCHINEN
               && eb_texte_loks[0] == TXT_LOK_WUPPER,
           "Spieldaten und Namen haben dieselbe Reihenfolge");
    return fehler == 0 ? 0 : 1;
}
