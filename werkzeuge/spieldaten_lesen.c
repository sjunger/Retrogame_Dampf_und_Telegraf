#include "spieldaten_lesen.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#include "eb_welt.h"
#include "lesen.h"

#define TEILE_MAX 12
#define PFAD_MAX 1024

/* Zerlegt eine Zeile an Leerzeichen und Tabulatoren. Leere Zeilen und
   Kommentare ergeben 0. */
static int zerlegen(char *zeile, char *teile[TEILE_MAX])
{
    int anzahl = 0;
    char *teil;

    if (zeile[0] == '#') {
        return 0;
    }
    for (teil = strtok(zeile, " \t"); teil != NULL && anzahl < TEILE_MAX;
         teil = strtok(NULL, " \t")) {
        teile[anzahl++] = teil;
    }
    return anzahl;
}

/* Liest eine ganze Zahl und prüft den erlaubten Bereich */
static long zahl_lesen(const char *datei, int zeile, const char *was, const char *text, long von,
                       long bis)
{
    long wert = 0;
    const char *t;

    for (t = text; *t >= '0' && *t <= '9' && wert <= 100000000L; t++) {
        wert = wert * 10 + (*t - '0');
    }
    if (*text == 0 || (*t != 0 && !(*t >= '0' && *t <= '9'))) {
        fehler(datei, zeile, "%s: \"%s\" ist keine ganze Zahl (nur Ziffern, ohne Punkt)", was,
               text);
        return von;
    }
    if (wert < von || wert > bis) {
        fehler(datei, zeile, "%s: %s ist nicht erlaubt, möglich sind %ld bis %ld", was, text, von,
               bis);
        return von;
    }
    return wert;
}

static int name_finden(char (*namen)[DATENNAME_MAX], int anzahl, const char *name)
{
    int i;

    for (i = 0; i < anzahl; i++) {
        if (strcmp(namen[i], name) == 0) {
            return i;
        }
    }
    return -1;
}

/* Prüft und übernimmt einen neuen Namen. Ergebnis 0 = nicht brauchbar. */
static int name_eintragen(const char *datei, int zeile, char (*namen)[DATENNAME_MAX], int anzahl,
                          int hoechstens, const char *name)
{
    if (anzahl >= hoechstens) {
        fehler(datei, zeile, "zu viele Einträge, höchstens %d", hoechstens);
        return 0;
    }
    if (strspn(name, "abcdefghijklmnopqrstuvwxyz0123456789_") != strlen(name)
        || strlen(name) >= DATENNAME_MAX) {
        fehler(datei, zeile,
               "Name \"%s\": erlaubt sind kleine Buchstaben ohne Umlaute, Ziffern und _, "
               "höchstens %d Zeichen",
               name, DATENNAME_MAX - 1);
        return 0;
    }
    if (name_finden(namen, anzahl, name) >= 0) {
        fehler(datei, zeile, "\"%s\" ist doppelt", name);
        return 0;
    }
    strcpy(namen[anzahl], name);
    return 1;
}

static int spalten_pruefen(const char *datei, int zeile, int anzahl, int soll)
{
    if (anzahl != soll) {
        fehler(datei, zeile, "%d Angaben erwartet, %d gefunden", soll, anzahl);
        return 0;
    }
    return 1;
}

static void waren_lesen(const char *name, spieldaten_t *z)
{
    FILE *datei = oeffnen(name, "r");
    char zeile[ZEILE_MAX];
    char *t[TEILE_MAX];
    int nr = 0;

    while (zeile_lesen(datei, name, &nr, zeile)) {
        const int anzahl = zerlegen(zeile, t);
        const int i = z->daten.anzahl_waren;

        if (anzahl == 0 || !spalten_pruefen(name, nr, anzahl, 7)
            || !name_eintragen(name, nr, z->waren, i, EB_MAX_WAREN, t[0])) {
            continue;
        }
        z->daten.waren[i].preis = (uint16_t)zahl_lesen(name, nr, "Preis", t[1], 1, 10000);
        z->daten.waren[i].verlust = (uint8_t)zahl_lesen(name, nr, "Verlust", t[2], 0, 100);
        z->daten.waren[i].wagenpreis =
            (uint16_t)zahl_lesen(name, nr, "Wagenpreis", t[3], 1, 60000);
        z->daten.waren[i].gewicht = (uint8_t)zahl_lesen(name, nr, "Gewicht", t[4], 1, 100);
        z->daten.waren[i].erzeugt = (uint8_t)zahl_lesen(name, nr, "Erzeugt", t[5], 0, 100);
        z->daten.waren[i].verbraucht = (uint8_t)zahl_lesen(name, nr, "Verbraucht", t[6], 0, 100);
        z->daten.anzahl_waren++;
    }
    fclose(datei);
    if (z->daten.anzahl_waren == 0) {
        fehler(name, 0, "keine Waren gefunden");
    }
}

/* Liest zum Beispiel "kohle*4" */
static eb_posten posten_lesen(const char *name, int nr, const spieldaten_t *z, char *text)
{
    eb_posten p = {0, 0};
    char *stern = strchr(text, '*');
    int i;

    if (stern == NULL) {
        fehler(name, nr, "\"%s\": erwartet wird Ware*Menge, zum Beispiel kohle*4", text);
        return p;
    }
    *stern = 0;
    i = name_finden((char (*)[DATENNAME_MAX])z->waren, z->daten.anzahl_waren, text);
    if (i < 0) {
        fehler(name, nr, "Ware \"%s\" steht nicht in waren.txt", text);
        return p;
    }
    p.ware = (uint8_t)i;
    p.menge = (uint8_t)zahl_lesen(name, nr, "Menge", stern + 1, 1, 100);
    return p;
}

static void betriebe_lesen(const char *name, spieldaten_t *z)
{
    FILE *datei = oeffnen(name, "r");
    char zeile[ZEILE_MAX];
    char *t[TEILE_MAX];
    int zeilennummer[EB_MAX_BETRIEBSARTEN] = {0};
    int nr = 0;
    int i, k, m;

    while (zeile_lesen(datei, name, &nr, zeile)) {
        const int anzahl = zerlegen(zeile, t);
        eb_betriebsart *b;

        if (anzahl == 0) {
            continue;
        }
        /* Name, ein bis zwei Eingänge oder Strich, Pfeil, Ausgang */
        if (anzahl < 4 || anzahl > 3 + EB_MAX_EINGAENGE || strcmp(t[anzahl - 2], ">") != 0) {
            fehler(name, nr, "erwartet wird: Name, höchstens %d Waren oder Strich, >, Ware",
                   EB_MAX_EINGAENGE);
            continue;
        }
        i = z->daten.anzahl_betriebsarten;
        if (!name_eintragen(name, nr, z->betriebe, i, EB_MAX_BETRIEBSARTEN, t[0])) {
            continue;
        }
        b = &z->daten.betriebsarten[i];
        if (anzahl != 4 || strcmp(t[1], "-") != 0) {
            for (k = 0; k < anzahl - 3; k++) {
                b->eingang[k] = posten_lesen(name, nr, z, t[1 + k]);
            }
        }
        b->ausgang = posten_lesen(name, nr, z, t[anzahl - 1]);
        zeilennummer[i] = nr;
        z->daten.anzahl_betriebsarten++;
    }
    fclose(datei);
    if (fehler_anzahl > 0) {
        return;
    }

    /* Was verbraucht wird, muss jemand herstellen */
    for (i = 0; i < z->daten.anzahl_betriebsarten; i++) {
        for (k = 0; k < EB_MAX_EINGAENGE; k++) {
            const eb_posten *p = &z->daten.betriebsarten[i].eingang[k];
            int gefunden = p->menge == 0;

            for (m = 0; m < z->daten.anzahl_betriebsarten; m++) {
                gefunden = gefunden || (m != i && z->daten.betriebsarten[m].ausgang.ware == p->ware);
            }
            if (!gefunden) {
                fehler(name, zeilennummer[i], "kein anderer Betrieb stellt \"%s\" her",
                       z->waren[p->ware]);
            }
        }
    }
}

int stufe_lesen(int *argc, char *argv[])
{
    static const char *const namen[EB_STUFEN] = {"schwer", "mittel", "leicht"};
    int i;

    for (i = 0; i < EB_STUFEN && *argc > 1; i++) {
        if (strcmp(argv[*argc - 1], namen[i]) == 0) {
            (*argc)--;
            return i;
        }
    }
    return EB_STUFE_SCHWER;
}

static void werte_lesen(const char *name, spieldaten_t *z)
{
    static const struct {
        const char *name;
        size_t ort;
        long von;
        long bis;
    } werte[] = {
        {"startjahr", offsetof(eb_spieldaten, startjahr), 1800, 2000},
        {"endjahr", offsetof(eb_spieldaten, endjahr), 1800, 2100},
        {"zieljahr", offsetof(eb_spieldaten, zieljahr), 1800, 2100},
        {"gleis_ebene", offsetof(eb_spieldaten, gleis[EB_EBENE]), 1, 60000},
        {"gleis_wald", offsetof(eb_spieldaten, gleis[EB_WALD]), 1, 60000},
        {"gleis_huegel", offsetof(eb_spieldaten, gleis[EB_HUEGEL]), 1, 60000},
        {"gleis_berg", offsetof(eb_spieldaten, gleis[EB_BERG]), 1, 60000},
        {"gleis_fluss", offsetof(eb_spieldaten, gleis[EB_FLUSS]), 1, 60000},
        {"gleis_stadt", offsetof(eb_spieldaten, gleis[EB_STADT]), 1, 60000},
        {"gleis_abriss", offsetof(eb_spieldaten, gleis_abriss), 0, 60000},
        {"gleis_unterhalt", offsetof(eb_spieldaten, gleis_unterhalt), 0, 10000},
        {"bahnhof", offsetof(eb_spieldaten, bahnhof), 1, 60000},
        {"bahnhof_unterhalt", offsetof(eb_spieldaten, bahnhof_unterhalt), 0, 60000},
        {"bahnhof_abriss", offsetof(eb_spieldaten, bahnhof_abriss), 0, 60000},
        {"ausweichstelle", offsetof(eb_spieldaten, ausweichstelle), 1, 60000},
        {"ausweichstelle_abriss", offsetof(eb_spieldaten, ausweichstelle_abriss), 0, 60000},
        {"tempo_massstab", offsetof(eb_spieldaten, tempo_massstab), 1, 16},
        {"steigung", offsetof(eb_spieldaten, steigung), 0, 500},
        {"aufenthalt", offsetof(eb_spieldaten, aufenthalt), 1, 30},
        {"zug_verkauf", offsetof(eb_spieldaten, zug_verkauf), 0, 100},
        {"leergewicht", offsetof(eb_spieldaten, leergewicht), 0, 100},
        {"einzugsgebiet", offsetof(eb_spieldaten, einzugsgebiet), 0, 5},
        {"lager_monate", offsetof(eb_spieldaten, lager_monate), 1, 24},
        {"fuhrwerke", offsetof(eb_spieldaten, fuhrwerke), 0, 100},
        {"wachstum_ab", offsetof(eb_spieldaten, wachstum_ab), 0, 99},
        {"wachstum", offsetof(eb_spieldaten, wachstum), 0, 200},
        {"schrumpfen", offsetof(eb_spieldaten, schrumpfen), 0, 200},
        {"entfernung", offsetof(eb_spieldaten, entfernung), 1, 200},
        {"entfernung_max", offsetof(eb_spieldaten, entfernung_max), 100, 500},
        {"alterung", offsetof(eb_spieldaten, alterung), 0, 500},
        {"alterung_danach", offsetof(eb_spieldaten, alterung_danach), 0, 500},
        {"wagen_unterhalt", offsetof(eb_spieldaten, wagen_unterhalt), 0, 1000},
        {"schuldzins", offsetof(eb_spieldaten, schuldzins), 0, 100},
        {"anleihe", offsetof(eb_spieldaten, anleihe), 1000, 60000},
        {"anleihe_rahmen", offsetof(eb_spieldaten, anleihe_rahmen), 0, 100},
        {"anleihe_zins", offsetof(eb_spieldaten, anleihe_zins), 1, 50},
        {"anleihe_zinsstufe", offsetof(eb_spieldaten, anleihe_zinsstufe), 0, 10},
        {"konjunktur_stufe", offsetof(eb_spieldaten, konjunktur_stufe), 0, 40},
        {"konjunktur_wechsel", offsetof(eb_spieldaten, konjunktur_wechsel), 0, 100},
        {"konjunktur_umkehr", offsetof(eb_spieldaten, konjunktur_umkehr), 0, 100},
        {"wert_strecke", offsetof(eb_spieldaten, wert_strecke), 0, 100},
        {"wert_ertrag", offsetof(eb_spieldaten, wert_ertrag), 0, 20},
        {"postkutsche", offsetof(eb_spieldaten, postkutsche), 1, 10},
        {"telegraf_ab", offsetof(eb_spieldaten, telegraf_ab), 1800, 2100},
        {"leitung_gleis", offsetof(eb_spieldaten, leitung_gleis), 0, 10000},
        {"leitung_feld", offsetof(eb_spieldaten, leitung_feld), 0, 10000},
        {"telegraf_abstand", offsetof(eb_spieldaten, telegraf_abstand), 5, 100},
        {"uebernahme", offsetof(eb_spieldaten, uebernahme), 1, 100},
        {"beginn_leicht", offsetof(eb_spieldaten, stufen[EB_STUFE_LEICHT].beginn), 0, 3600},
        {"pause_leicht", offsetof(eb_spieldaten, stufen[EB_STUFE_LEICHT].pause), 1, 3600},
        {"zuege_leicht", offsetof(eb_spieldaten, stufen[EB_STUFE_LEICHT].zuege), 1, 16},
        {"aktien_leicht", offsetof(eb_spieldaten, stufen[EB_STUFE_LEICHT].aktien), 0, 2},
        {"beginn_mittel", offsetof(eb_spieldaten, stufen[EB_STUFE_MITTEL].beginn), 0, 3600},
        {"pause_mittel", offsetof(eb_spieldaten, stufen[EB_STUFE_MITTEL].pause), 1, 3600},
        {"zuege_mittel", offsetof(eb_spieldaten, stufen[EB_STUFE_MITTEL].zuege), 1, 16},
        {"aktien_mittel", offsetof(eb_spieldaten, stufen[EB_STUFE_MITTEL].aktien), 0, 2},
        {"beginn_schwer", offsetof(eb_spieldaten, stufen[EB_STUFE_SCHWER].beginn), 0, 3600},
        {"pause_schwer", offsetof(eb_spieldaten, stufen[EB_STUFE_SCHWER].pause), 1, 3600},
        {"zuege_schwer", offsetof(eb_spieldaten, stufen[EB_STUFE_SCHWER].zuege), 1, 16},
        {"aktien_schwer", offsetof(eb_spieldaten, stufen[EB_STUFE_SCHWER].aktien), 0, 2},
        {"aktien_jahr", offsetof(eb_spieldaten, aktien_jahr), 1, 100},
        {"spesen", offsetof(eb_spieldaten, spesen), 0, 50},
        {"dividende", offsetof(eb_spieldaten, dividende), 0, 100},
    };
    enum { ANZAHL = sizeof(werte) / sizeof(werte[0]) };
    int vorhanden[ANZAHL + 1] = {0}; /* zuletzt das Startkapital, es hat 32 Bit */
    FILE *datei = oeffnen(name, "r");
    char zeile[ZEILE_MAX];
    char *t[TEILE_MAX];
    int nr = 0;
    int i;

    while (zeile_lesen(datei, name, &nr, zeile)) {
        const int anzahl = zerlegen(zeile, t);

        if (anzahl == 0) {
            continue;
        }
        if (anzahl != 3 || strcmp(t[1], "=") != 0) {
            fehler(name, nr, "erwartet wird: Name = Zahl");
            continue;
        }
        for (i = 0; i < ANZAHL && strcmp(werte[i].name, t[0]) != 0; i++) {
        }
        if (i == ANZAHL && strcmp(t[0], "startkapital") != 0) {
            fehler(name, nr, "unbekannter Wert \"%s\"", t[0]);
            continue;
        }
        if (vorhanden[i]) {
            fehler(name, nr, "\"%s\" ist doppelt", t[0]);
        }
        vorhanden[i] = 1;
        if (i == ANZAHL) {
            z->daten.startkapital = (int32_t)zahl_lesen(name, nr, t[0], t[2], 0, 100000000L);
        } else {
            const uint16_t wert =
                (uint16_t)zahl_lesen(name, nr, t[0], t[2], werte[i].von, werte[i].bis);

            memcpy((char *)&z->daten + werte[i].ort, &wert, sizeof(wert));
        }
    }
    fclose(datei);
    for (i = 0; i <= ANZAHL; i++) {
        if (!vorhanden[i]) {
            fehler(name, 0, "\"%s\" fehlt", i == ANZAHL ? "startkapital" : werte[i].name);
        }
    }
    if (fehler_anzahl == 0 && z->daten.endjahr < z->daten.startjahr) {
        fehler(name, 0, "endjahr liegt vor startjahr");
    } else if (fehler_anzahl == 0
               && (z->daten.zieljahr <= z->daten.startjahr
                   || z->daten.zieljahr > z->daten.endjahr)) {
        fehler(name, 0, "zieljahr muss nach startjahr und nicht nach endjahr liegen");
    }
    if (fehler_anzahl == 0
        && (z->daten.stufen[EB_STUFE_LEICHT].pause < z->daten.stufen[EB_STUFE_SCHWER].pause
            || z->daten.stufen[EB_STUFE_MITTEL].pause < z->daten.stufen[EB_STUFE_SCHWER].pause)) {
        fehler(name, 0, "pause_schwer muss die kürzeste Pause sein");
    }
}

static void loks_lesen(const char *name, spieldaten_t *z)
{
    FILE *datei = oeffnen(name, "r");
    char zeile[ZEILE_MAX];
    char *t[TEILE_MAX];
    int nr = 0;
    int i, jahr;

    while (zeile_lesen(datei, name, &nr, zeile)) {
        const int anzahl = zerlegen(zeile, t);
        eb_lokart *l;

        i = z->daten.anzahl_lokarten;
        if (anzahl == 0 || !spalten_pruefen(name, nr, anzahl, 8)
            || !name_eintragen(name, nr, z->loks, i, EB_MAX_LOKARTEN, t[0])) {
            continue;
        }
        l = &z->daten.lokarten[i];
        l->ab_jahr = (uint16_t)zahl_lesen(name, nr, "Ab", t[1], 1800, 2100);
        l->bis_jahr = strcmp(t[2], "-") == 0
                          ? EB_KEIN_ENDE
                          : (uint16_t)zahl_lesen(name, nr, "Bis", t[2], 1800, 2100);
        l->tempo = (uint8_t)zahl_lesen(name, nr, "Tempo", t[3], 5, 250);
        l->zugkraft = (uint16_t)zahl_lesen(name, nr, "Zugkraft", t[4], 10, 5000);
        l->preis = (uint16_t)zahl_lesen(name, nr, "Preis", t[5], 1, 60000);
        l->unterhalt = (uint16_t)zahl_lesen(name, nr, "Unterhalt", t[6], 0, 60000);
        l->lebensdauer = (uint8_t)zahl_lesen(name, nr, "Lebensdauer", t[7], 1, 100);
        if (l->bis_jahr < l->ab_jahr) {
            fehler(name, nr, "Bis liegt vor Ab");
        }
        z->daten.anzahl_lokarten++;
    }
    fclose(datei);

    /* In jedem Spieljahr muss es etwas zu kaufen geben */
    for (jahr = z->daten.startjahr; fehler_anzahl == 0 && jahr <= z->daten.endjahr; jahr++) {
        int gefunden = 0;

        for (i = 0; i < z->daten.anzahl_lokarten; i++) {
            gefunden = gefunden
                       || (z->daten.lokarten[i].ab_jahr <= jahr
                           && jahr <= z->daten.lokarten[i].bis_jahr);
        }
        if (!gefunden) {
            fehler(name, 0, "im Jahr %d kann man keine Lok kaufen", jahr);
        }
    }
}

static void gegner_lesen(const char *name, spieldaten_t *z)
{
    FILE *datei = oeffnen(name, "r");
    char zeile[ZEILE_MAX];
    char *t[TEILE_MAX];
    int nr = 0;
    int i = 0;

    while (zeile_lesen(datei, name, &nr, zeile)) {
        const int anzahl = zerlegen(zeile, t);
        eb_charakter *g;

        if (anzahl == 0 || !spalten_pruefen(name, nr, anzahl, 11)
            || !name_eintragen(name, nr, z->gegner, i, EB_CHARAKTERE, t[0])) {
            continue;
        }
        g = &z->daten.gegner[i++];
        g->reserve = (int32_t)zahl_lesen(name, nr, "Reserve", t[1], 0, 1000000L);
        g->tilgen_ab = (int32_t)zahl_lesen(name, nr, "Tilgen", t[2], 0, 100000000L);
        g->jahre = (uint8_t)zahl_lesen(name, nr, "Jahre", t[3], 1, 50);
        g->zins_bis = (uint8_t)zahl_lesen(name, nr, "Zins", t[4], 0, 100);
        g->modern_ab = (uint8_t)zahl_lesen(name, nr, "Modern", t[5], 1, 100);
        g->einwohner = (uint8_t)zahl_lesen(name, nr, "Einwohner", t[6], 0, 200);
        g->fracht = (uint8_t)zahl_lesen(name, nr, "Fracht", t[7], 0, 200);
        g->boerse_ab = (int32_t)zahl_lesen(name, nr, "Börse", t[8], 0, 100000000L);
        g->eigene = (uint8_t)zahl_lesen(name, nr, "Eigene", t[9], 0, EB_AKTIEN / 2);
        g->anteil = (uint8_t)zahl_lesen(name, nr, "Anteil", t[10], 0, EB_AKTIEN);
    }
    fclose(datei);
    if (i < EB_CHARAKTERE) {
        fehler(name, 0, "es müssen %d Gegner sein", EB_CHARAKTERE);
    }
}

int spieldaten_lesen(const char *ordner, spieldaten_t *ziel)
{
    static const struct {
        const char *name;
        void (*lesen)(const char *name, spieldaten_t *z);
    } dateien[] = {
        {"waren.txt", waren_lesen},
        {"betriebe.txt", betriebe_lesen},
        {"werte.txt", werte_lesen},
        {"loks.txt", loks_lesen}, /* nach werte.txt, braucht die Jahre */
        {"gegner.txt", gegner_lesen},
    };
    size_t i;

    memset(ziel, 0, sizeof(*ziel));
    for (i = 0; i < sizeof(dateien) / sizeof(dateien[0]); i++) {
        char pfad[PFAD_MAX];
        const int laenge = snprintf(pfad, sizeof(pfad), "%s/%s", ordner, dateien[i].name);

        if (laenge < 0 || (size_t)laenge >= sizeof(pfad)) {
            fehler(ordner, 0, "Pfad ist zu lang");
            return 0;
        }
        dateien[i].lesen(pfad, ziel);
    }
    return fehler_anzahl == 0;
}

/* --- Die feste Karte --- */

static const char *pfad_bilden(char *pfad, const char *ordner, const char *name)
{
    const int laenge = snprintf(pfad, PFAD_MAX, "%s/%s", ordner, name);

    if (laenge < 0 || laenge >= PFAD_MAX) {
        fehler(ordner, 0, "Pfad ist zu lang");
        return NULL;
    }
    return pfad;
}

/* Eine Zeile je Reihe, ein Zeichen je Feld. Die Stelle in zeichen ist der Wert. */
static void ebene_lesen(const char *name, const char *zeichen, uint8_t *felder)
{
    FILE *datei = oeffnen(name, "r");
    char zeile[ZEILE_MAX];
    int nummer = 0, reihe = 0, x;

    while (zeile_lesen(datei, name, &nummer, zeile)) {
        if (zeile[0] == '#' || zeile[0] == 0) {
            continue;
        }
        if (strlen(zeile) != EB_KARTE_BREITE) {
            fehler(name, nummer, "%d Zeichen statt %d", (int)strlen(zeile), EB_KARTE_BREITE);
        } else if (reihe < EB_KARTE_HOEHE) {
            for (x = 0; x < EB_KARTE_BREITE; x++) {
                const char *z = strchr(zeichen, zeile[x]);

                if (z == NULL) {
                    fehler(name, nummer, "Spalte %d: \"%c\" ist nicht erlaubt, möglich sind %s", x + 1,
                           zeile[x], zeichen);
                    break;
                }
                felder[reihe * EB_KARTE_BREITE + x] = (uint8_t)(z - zeichen);
            }
        }
        reihe++;
    }
    fclose(datei);
    if (reihe != EB_KARTE_HOEHE) {
        fehler(name, 0, "%d Reihen statt %d", reihe, EB_KARTE_HOEHE);
    }
}

static void staedte_lesen(const char *name, spieldaten_t *z, const uint8_t *arten)
{
    FILE *datei = oeffnen(name, "r");
    const int abstand = 2 * z->daten.einzugsgebiet + 1;
    char zeile[ZEILE_MAX];
    int nummer = 0, anzahl = 0, felder = 0, i;

    while (zeile_lesen(datei, name, &nummer, zeile)) {
        char *teile[TEILE_MAX];
        const int n = zerlegen(zeile, teile);
        eb_startstadt *s;
        char *betrieb;

        if (n == 0) {
            continue;
        }
        if (n != 7) {
            fehler(name, nummer, "%d Spalten statt 7", n);
            continue;
        }
        if (!name_eintragen(name, nummer, z->staedte, anzahl, EB_MAX_STAEDTE, teile[0])) {
            continue;
        }
        s = &z->startstaedte[anzahl];
        s->ort.x = (uint8_t)zahl_lesen(name, nummer, "x", teile[3], 0, EB_KARTE_BREITE - 1);
        s->ort.y = (uint8_t)zahl_lesen(name, nummer, "y", teile[4], 0, EB_KARTE_HOEHE - 1);
        s->einwohner = (int32_t)zahl_lesen(name, nummer, "Einwohner", teile[5], 500, 500000);
        for (betrieb = strtok(teile[6], ","); betrieb != NULL && strcmp(betrieb, "-") != 0;
             betrieb = strtok(NULL, ",")) {
            const int art = name_finden(z->betriebe, z->daten.anzahl_betriebsarten, betrieb);

            if (art < 0) {
                fehler(name, nummer, "Betrieb \"%s\" steht nicht in betriebe.txt", betrieb);
            } else {
                s->betriebe = (uint16_t)(s->betriebe | (1U << art));
            }
        }
        if (arten[s->ort.y * EB_KARTE_BREITE + s->ort.x] != EB_STADT) {
            fehler(name, nummer, "%s: In gelaende.txt steht bei x = %d, y = %d kein S", teile[0],
                   s->ort.x, s->ort.y);
        }
        for (i = 0; i < anzahl; i++) {
            const int dx = abs(z->startstaedte[i].ort.x - s->ort.x);
            const int dy = abs(z->startstaedte[i].ort.y - s->ort.y);

            if (dx < abstand && dy < abstand) {
                fehler(name, nummer, "%s liegt zu nah an %s, nötig sind %d Felder", teile[0],
                       z->staedte[i], abstand);
            }
        }
        anzahl++;
    }
    fclose(datei);
    for (i = 0; i < (int)EB_KARTE_FELDER; i++) {
        felder += arten[i] == EB_STADT;
    }
    if (felder != anzahl || anzahl < 2) {
        fehler(name, 0, "%d Städte, aber %d Felder mit S in gelaende.txt", anzahl, felder);
    }
    z->karte.anzahl_staedte = (uint16_t)anzahl;
}

static int stadt_finden(const char *name, int nr, const spieldaten_t *z, const char *stadt)
{
    int i;

    for (i = 0; i < z->karte.anzahl_staedte; i++) {
        if (strcmp(z->staedte[i], stadt) == 0) {
            return i;
        }
    }
    fehler(name, nr, "Stadt \"%s\" steht nicht in staedte.txt", stadt);
    return 0;
}

static void aufgabe_lesen(const char *name, int nr, spieldaten_t *z, int anzahl, char **t)
{
    static const struct {
        const char *name;
        int spalten;
        long bis;
    } arten[EB_AUFGABENARTEN] = {
        {"verbinden", 5, 0},
        {"staedte", 4, EB_MAX_STAEDTE},
        {"telegraf", 4, EB_MAX_STAEDTE},
        {"wert", 4, 100000000L},
        {"erster", 3, 0},
    };
    eb_aufgabe *a = &z->aufgaben[z->szenario.anzahl_aufgaben];
    int art, etappe = 0;

    for (art = 0; art < EB_AUFGABENARTEN && (anzahl < 2 || strcmp(arten[art].name, t[1]) != 0);
         art++) {
    }
    if (art == EB_AUFGABENARTEN) {
        fehler(name, nr, "diese Art von Aufgabe gibt es nicht");
        return;
    }
    if (!spalten_pruefen(name, nr, anzahl, arten[art].spalten)) {
        return;
    }
    if (z->szenario.anzahl_aufgaben == EB_MAX_AUFGABEN) {
        fehler(name, nr, "mehr als %d Aufgaben", EB_MAX_AUFGABEN);
        return;
    }
    while (etappe < EB_ETAPPEN && z->szenario.ende[etappe] != 0) {
        etappe++;
    }
    if (etappe == 0) {
        fehler(name, nr, "vor der ersten Aufgabe fehlt eine Etappe");
        return;
    }
    a->art = (uint8_t)art;
    a->etappe = (uint8_t)(etappe - 1);
    a->ziel = 1;
    if (art == EB_AUFGABE_VERBINDEN) {
        a->von = (uint8_t)stadt_finden(name, nr, z, t[2]);
        a->nach = (uint8_t)stadt_finden(name, nr, z, t[3]);
        if (a->von == a->nach) {
            fehler(name, nr, "nötig sind zwei verschiedene Städte");
        }
    } else if (art != EB_AUFGABE_ERSTER) {
        a->ziel = (int32_t)zahl_lesen(name, nr, "Ziel", t[2], 1, arten[art].bis);
    }
    a->punkte = (uint8_t)zahl_lesen(name, nr, "Punkte", t[anzahl - 1], 1, 100);
    z->szenario.anzahl_aufgaben++;
}

static void ereignis_lesen(const char *name, int nr, spieldaten_t *z, int anzahl, char **t)
{
    const int i = z->szenario.anzahl_ereignisse;
    eb_ereignis *e = &z->ereignisse[i];
    const char *art = anzahl > 3 ? t[3] : "";

    if (anzahl != 3 && anzahl != 6) {
        fehler(name, nr, "erwartet wird: ereignis Jahr Name [konjunktur Stufe Bis | betrieb Stadt Betrieb]");
        return;
    }
    if (!name_eintragen(name, nr, z->ereignisnamen, i, EB_MAX_EREIGNISSE, t[2])) {
        return;
    }
    e->jahr = (uint16_t)zahl_lesen(name, nr, "Jahr", t[1], z->daten.startjahr + 1, z->daten.endjahr);
    e->bis = e->jahr;
    e->konjunktur = EB_KEINE_VORGABE;
    e->stadt = 255;
    if (i > 0 && e->jahr <= z->ereignisse[i - 1].jahr) {
        fehler(name, nr, "Ereignisse müssen nach Jahren geordnet sein, höchstens eines je Jahr");
    }
    if (strcmp(art, "konjunktur") == 0) {
        int k;

        e->konjunktur =
            (uint8_t)zahl_lesen(name, nr, "Stufe", t[4], 0, EB_KONJUNKTUR_STUFEN - 1);
        e->bis = (uint16_t)zahl_lesen(name, nr, "Bis", t[5], e->jahr, z->daten.endjahr);
        for (k = 0; k < i; k++) {
            if (z->ereignisse[k].konjunktur != EB_KEINE_VORGABE && z->ereignisse[k].bis >= e->jahr) {
                fehler(name, nr, "die Vorgabe von \"%s\" gilt noch", z->ereignisnamen[k]);
            }
        }
    } else if (strcmp(art, "betrieb") == 0) {
        const int betrieb = name_finden(z->betriebe, z->daten.anzahl_betriebsarten, t[5]);

        e->stadt = (uint8_t)stadt_finden(name, nr, z, t[4]);
        if (betrieb < 0) {
            fehler(name, nr, "Betrieb \"%s\" steht nicht in betriebe.txt", t[5]);
        } else if ((z->startstaedte[e->stadt].betriebe >> betrieb) & 1) {
            fehler(name, nr, "%s hat diesen Betrieb schon", t[4]);
        } else {
            e->betrieb = (uint8_t)betrieb;
        }
    } else if (anzahl == 6) {
        fehler(name, nr, "\"%s\" ist unbekannt, möglich sind konjunktur und betrieb", art);
    }
    z->szenario.anzahl_ereignisse++;
}

static void szenario_lesen(const char *name, spieldaten_t *z)
{
    FILE *datei = oeffnen(name, "r");
    char zeile[ZEILE_MAX];
    char *t[TEILE_MAX];
    int nr = 0, etappen = 0;

    memset(&z->szenario, 0, sizeof(z->szenario));
    while (zeile_lesen(datei, name, &nr, zeile)) {
        const int anzahl = zerlegen(zeile, t);

        if (anzahl == 0) {
            continue;
        }
        if (strcmp(t[0], "etappe") == 0) {
            if (anzahl != 2 || etappen == EB_ETAPPEN) {
                fehler(name, nr, "erwartet werden %d Etappen: etappe Jahr", EB_ETAPPEN);
                continue;
            }
            z->szenario.ende[etappen] = (uint16_t)zahl_lesen(
                name, nr, "Jahr", t[1],
                (etappen > 0 ? z->szenario.ende[etappen - 1] : z->daten.startjahr) + 1,
                z->daten.endjahr);
            etappen++;
        } else if (strcmp(t[0], "aufgabe") == 0) {
            aufgabe_lesen(name, nr, z, anzahl, t);
        } else if (strcmp(t[0], "ereignis") == 0) {
            ereignis_lesen(name, nr, z, anzahl, t);
        } else {
            fehler(name, nr, "\"%s\" ist unbekannt", t[0]);
        }
    }
    fclose(datei);
    if (etappen != EB_ETAPPEN) {
        fehler(name, 0, "es müssen %d Etappen sein", EB_ETAPPEN);
    }
    z->szenario.aufgaben = z->aufgaben;
    z->szenario.ereignisse = z->ereignisse;
    z->daten.szenario = &z->szenario;
}

int startkarte_lesen(const char *ordner, spieldaten_t *ziel)
{
    static uint8_t arten[EB_KARTE_FELDER], hoehen[EB_KARTE_FELDER];
    char pfad[PFAD_MAX];
    uint32_t i, groesse = 0;

    if (pfad_bilden(pfad, ordner, "gelaende.txt") == NULL) {
        return 0;
    }
    ebene_lesen(pfad, ".whB~S", arten); /* Reihenfolge wie EB_EBENE bis EB_STADT */
    (void)pfad_bilden(pfad, ordner, "hoehen.txt");
    ebene_lesen(pfad, "0123456789abcdef", hoehen);
    (void)pfad_bilden(pfad, ordner, "staedte.txt");
    staedte_lesen(pfad, ziel, arten);

    for (i = 0; i < EB_KARTE_FELDER;) {
        const uint8_t wert = (uint8_t)(hoehen[i] << 4 | arten[i]);
        uint32_t anzahl = 1;

        while (anzahl < 256 && i + anzahl < EB_KARTE_FELDER && arten[i + anzahl] == arten[i]
               && hoehen[i + anzahl] == hoehen[i]) {
            anzahl++;
        }
        if (anzahl == 1) {
            ziel->gelaende[groesse++] = wert;
        } else {
            ziel->gelaende[groesse++] = (uint8_t)(wert | EB_BIT_WIEDERHOLUNG);
            ziel->gelaende[groesse++] = (uint8_t)(anzahl - 1);
        }
        i += anzahl;
    }
    ziel->karte.gelaende = ziel->gelaende;
    ziel->karte.staedte = ziel->startstaedte;
    ziel->karte.groesse = (uint16_t)groesse;
    ziel->karte.kennung = eb_startkarte_kennung(&ziel->karte);
    ziel->daten.karte = &ziel->karte;
    (void)pfad_bilden(pfad, ordner, "szenario.txt");
    szenario_lesen(pfad, ziel);
    return fehler_anzahl == 0;
}

int startkarte_daneben_lesen(const char *spielordner, spieldaten_t *ziel)
{
    char pfad[PFAD_MAX];

    return pfad_bilden(pfad, spielordner, "../karte") != NULL && startkarte_lesen(pfad, ziel);
}
