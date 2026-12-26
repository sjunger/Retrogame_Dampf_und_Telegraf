/* Wandelt die Spieldaten in C-Daten um und prüft sie dabei. Läuft beim Build.

   Aufruf: datenwandler Datenordner Name Zielordner [felder.txt [Kartenordner]]

   Ergebnis im Zielordner:
     Name.h, Name.c                    die Daten als eb_spieldaten
     eb_daten_texte.h, eb_daten_texte.c  Textnummern der Namen, nur mit
                                       felder.txt: Zur Ware kohle muss dort
                                       TXT_WARE_KOHLE stehen
   Mit Kartenordner enthalten die Daten auch die feste Karte. */
#include <ctype.h>
#include <string.h>

#include "lesen.h"
#include "spieldaten_lesen.h"

static const char *const hinweis =
    "/* Automatisch erzeugt von datenwandler. Nicht von Hand ändern. */\n";

static spieldaten_t s;

static void karte_schreiben(FILE *f, const eb_startkarte *k)
{
    int i;

    fprintf(f, "static const uint8_t gelaende[%u] = {", (unsigned)k->groesse);
    for (i = 0; i < k->groesse; i++) {
        fprintf(f, "%s%u,", i % 24 == 0 ? "\n    " : "", (unsigned)k->gelaende[i]);
    }
    fprintf(f, "\n};\n\nstatic const eb_startstadt staedte[%u] = {\n", (unsigned)k->anzahl_staedte);
    for (i = 0; i < k->anzahl_staedte; i++) {
        const eb_startstadt *o = &k->staedte[i];

        fprintf(f, "    {{%u, %u}, %u, %ld}, /* %s */\n", (unsigned)o->ort.x, (unsigned)o->ort.y,
                (unsigned)o->betriebe, (long)o->einwohner, s.staedte[i]);
    }
    fprintf(f, "};\n\nstatic const eb_startkarte karte = {\n    gelaende, staedte, %luU, %u, %u,\n};\n\n",
            (unsigned long)k->kennung, (unsigned)k->groesse, (unsigned)k->anzahl_staedte);
}

static void szenario_schreiben(FILE *f, const eb_szenario *z)
{
    int i;

    fprintf(f, "static const eb_aufgabe aufgaben[%u] = {\n", (unsigned)z->anzahl_aufgaben);
    for (i = 0; i < z->anzahl_aufgaben; i++) {
        const eb_aufgabe *a = &z->aufgaben[i];

        fprintf(f, "    {%ld, %u, %u, %u, %u, %u},\n", (long)a->ziel, (unsigned)a->art,
                (unsigned)a->etappe, (unsigned)a->punkte, (unsigned)a->von, (unsigned)a->nach);
    }
    fprintf(f, "};\n\nstatic const eb_ereignis ereignisse[%u] = {\n",
            (unsigned)z->anzahl_ereignisse);
    for (i = 0; i < z->anzahl_ereignisse; i++) {
        const eb_ereignis *e = &z->ereignisse[i];

        fprintf(f, "    {%u, %u, %u, %u, %u}, /* %s */\n", (unsigned)e->jahr, (unsigned)e->bis,
                (unsigned)e->konjunktur, (unsigned)e->stadt, (unsigned)e->betrieb,
                s.ereignisnamen[i]);
    }
    fprintf(f, "};\n\nstatic const eb_szenario szenario = {\n    aufgaben, ereignisse, {%u, %u, %u}, %u, %u,\n};\n\n",
            (unsigned)z->ende[0], (unsigned)z->ende[1], (unsigned)z->ende[2],
            (unsigned)z->anzahl_aufgaben, (unsigned)z->anzahl_ereignisse);
}

static void daten_schreiben(const char *ordner, const char *name)
{
    const eb_spieldaten *d = &s.daten;
    char datei[ZEILE_MAX];
    FILE *f;
    int i;

    snprintf(datei, sizeof(datei), "%s.h", name);
    f = ziel_oeffnen(ordner, datei, "wb");
    fprintf(f, "%s#ifndef %s_H\n#define %s_H\n\n#include \"eb_spieldaten.h\"\n\n", hinweis, name,
            name);
    fprintf(f, "extern const eb_spieldaten %s;\n\n#endif\n", name);
    ziel_schliessen(f);

    snprintf(datei, sizeof(datei), "%s.c", name);
    f = ziel_oeffnen(ordner, datei, "wb");
    fprintf(f, "%s#include \"%s.h\"\n\n#include <stddef.h>\n\n", hinweis, name);
    if (d->karte != NULL) {
        karte_schreiben(f, d->karte);
        szenario_schreiben(f, d->szenario);
    }
    fprintf(f, "const eb_spieldaten %s = {\n", name);
    fprintf(f, "    %ld, %u, %u, %u,\n    {", (long)d->startkapital, (unsigned)d->startjahr,
            (unsigned)d->endjahr, (unsigned)d->zieljahr);
    for (i = 0; i < EB_GELAENDE_ARTEN; i++) {
        fprintf(f, "%s%u", i == 0 ? "" : ", ", (unsigned)d->gleis[i]);
    }
    fprintf(f, "},\n    %u, %u, %u, %u, %u,\n    %u, %u, %u, %u, %u, %u,\n    %u, %u, %u, %u, %u, %u, %u,\n"
               "    %u, %u, %u, %u, %u, %u,\n    %u, %u, %u, %u, %u, %u, %u, %u, %u, %u,\n"
               "    %u, %u, %u, %u, %u,\n    %u, %u, %u,\n    %u, %u, %u,\n    {\n", (unsigned)d->gleis_abriss,
            (unsigned)d->gleis_unterhalt, (unsigned)d->bahnhof, (unsigned)d->bahnhof_unterhalt,
            (unsigned)d->bahnhof_abriss,
            (unsigned)d->ausweichstelle, (unsigned)d->ausweichstelle_abriss,
            (unsigned)d->tempo_massstab, (unsigned)d->steigung, (unsigned)d->aufenthalt,
            (unsigned)d->zug_verkauf,
            (unsigned)d->leergewicht,
            (unsigned)d->einzugsgebiet,
            (unsigned)d->lager_monate,
            (unsigned)d->fuhrwerke,
            (unsigned)d->wachstum_ab,
            (unsigned)d->wachstum,
            (unsigned)d->schrumpfen,
            (unsigned)d->entfernung,
            (unsigned)d->entfernung_max,
            (unsigned)d->alterung,
            (unsigned)d->alterung_danach,
            (unsigned)d->wagen_unterhalt,
            (unsigned)d->schuldzins,
            (unsigned)d->anleihe,
            (unsigned)d->anleihe_rahmen,
            (unsigned)d->anleihe_zins,
            (unsigned)d->anleihe_zinsstufe,
            (unsigned)d->konjunktur_stufe,
            (unsigned)d->konjunktur_wechsel,
            (unsigned)d->konjunktur_umkehr,
            (unsigned)d->wert_strecke,
            (unsigned)d->wert_ertrag, (unsigned)d->postkutsche,
            (unsigned)d->telegraf_ab, (unsigned)d->leitung_gleis, (unsigned)d->leitung_feld,
            (unsigned)d->telegraf_abstand, (unsigned)d->uebernahme,
            (unsigned)d->aktien_jahr, (unsigned)d->spesen, (unsigned)d->dividende,
            (unsigned)d->anzahl_waren,
            (unsigned)d->anzahl_betriebsarten, (unsigned)d->anzahl_lokarten);
    for (i = 0; i < EB_MAX_WAREN; i++) {
        const eb_ware *w = &d->waren[i];

        fprintf(f, "        {%u, %u, %u, %u, %u, %u}, /* %s */\n", (unsigned)w->preis,
                (unsigned)w->wagenpreis, (unsigned)w->verlust, (unsigned)w->gewicht,
                (unsigned)w->erzeugt, (unsigned)w->verbraucht,
                i < d->anzahl_waren ? s.waren[i] : "frei");
    }
    fprintf(f, "    },\n    {\n");
    for (i = 0; i < EB_MAX_BETRIEBSARTEN; i++) {
        const eb_betriebsart *b = &d->betriebsarten[i];

        fprintf(f, "        {{{%u, %u}, {%u, %u}}, {%u, %u}}, /* %s */\n",
                (unsigned)b->eingang[0].ware, (unsigned)b->eingang[0].menge,
                (unsigned)b->eingang[1].ware, (unsigned)b->eingang[1].menge,
                (unsigned)b->ausgang.ware, (unsigned)b->ausgang.menge,
                i < d->anzahl_betriebsarten ? s.betriebe[i] : "frei");
    }
    fprintf(f, "    },\n    {\n");
    for (i = 0; i < EB_MAX_LOKARTEN; i++) {
        const eb_lokart *l = &d->lokarten[i];

        fprintf(f, "        {%uU, %uU, %u, %uU, %uU, %u, %u}, /* %s */\n", (unsigned)l->ab_jahr,
                (unsigned)l->bis_jahr, (unsigned)l->zugkraft, (unsigned)l->preis,
                (unsigned)l->unterhalt, (unsigned)l->tempo, (unsigned)l->lebensdauer,
                i < d->anzahl_lokarten ? s.loks[i] : "frei");
    }
    fprintf(f, "    },\n    {\n");
    for (i = 0; i < EB_CHARAKTERE; i++) {
        const eb_charakter *g = &d->gegner[i];

        fprintf(f, "        {%ld, %ld, %ld, %u, %u, %u, %u, %u, %u, %u}, /* %s */\n", (long)g->reserve,
                (long)g->tilgen_ab, (long)g->boerse_ab, (unsigned)g->jahre, (unsigned)g->zins_bis,
                (unsigned)g->modern_ab, (unsigned)g->einwohner, (unsigned)g->fracht,
                (unsigned)g->eigene, (unsigned)g->anteil, s.gegner[i]);
    }
    fprintf(f, "    },\n    {\n");
    for (i = 0; i < EB_STUFEN; i++) {
        const eb_stufe *g = &d->stufen[i];

        fprintf(f, "        {%u, %u, %u, %u},\n", (unsigned)g->beginn, (unsigned)g->pause,
                (unsigned)g->zuege, (unsigned)g->aktien);
    }
    fprintf(f, "    },\n    %s,\n};\n", d->karte != NULL ? "&karte, &szenario" : "NULL, NULL");
    ziel_schliessen(f);
}

/* Steht der Textname als erstes Wort einer Zeile in felder.txt? */
static int text_vorhanden(const char *felder, const char *text)
{
    FILE *datei = oeffnen(felder, "r");
    char zeile[ZEILE_MAX];
    int nummer = 0;
    int gefunden = 0;

    while (zeile_lesen(datei, felder, &nummer, zeile)) {
        zeile[strcspn(zeile, " \t")] = 0;
        gefunden = gefunden || strcmp(zeile, text) == 0;
    }
    fclose(datei);
    return gefunden;
}

static void texte_schreiben(FILE *f, const char *felder, const char *feldname, const char *art,
                            char (*namen)[DATENNAME_MAX], int anzahl)
{
    int i;

    if (f != NULL) {
        fprintf(f, "\nconst uint16_t %s[] = {\n", feldname);
    }
    for (i = 0; i < anzahl; i++) {
        char text[DATENNAME_MAX + 16];
        char *t;

        snprintf(text, sizeof(text), "TXT_%s_%s", art, namen[i]);
        for (t = text; *t != 0; t++) {
            *t = (char)toupper((unsigned char)*t);
        }
        if (f != NULL) {
            fprintf(f, "    %s,\n", text);
        } else if (!text_vorhanden(felder, text)) {
            fehler(felder, 0, "Für \"%s\" fehlt der Text %s", namen[i], text);
        }
    }
    if (f != NULL) {
        fprintf(f, "};\n");
    }
}

/* Ohne Datei wird nur geprüft, ob alle Texte da sind */
static void alle_texte(FILE *f, const char *felder)
{
    texte_schreiben(f, felder, "eb_texte_waren", "WARE", s.waren, s.daten.anzahl_waren);
    texte_schreiben(f, felder, "eb_texte_betriebe", "BETRIEB", s.betriebe,
                    s.daten.anzahl_betriebsarten);
    texte_schreiben(f, felder, "eb_texte_loks", "LOK", s.loks, s.daten.anzahl_lokarten);
    texte_schreiben(f, felder, "eb_texte_gegner", "FIRMA", s.gegner, EB_CHARAKTERE);
    if (s.daten.karte != NULL) {
        texte_schreiben(f, felder, "eb_texte_staedte", "STADTNAME", s.staedte,
                        s.karte.anzahl_staedte);
        texte_schreiben(f, felder, "eb_texte_ereignisse", "EREIGNIS", s.ereignisnamen,
                        s.szenario.anzahl_ereignisse);
    }
}

int main(int argc, char *argv[])
{
    FILE *f;

    if (argc < 4 || argc > 6) {
        fprintf(stderr, "Aufruf: datenwandler Datenordner Name Zielordner [felder.txt [Kartenordner]]\n");
        return 1;
    }
    if (spieldaten_lesen(argv[1], &s) && (argc < 6 || startkarte_lesen(argv[5], &s))
        && argc >= 5) {
        alle_texte(NULL, argv[4]);
    }
    if (fehler_anzahl > 0) {
        fprintf(stderr, "%d Fehler in den Spieldaten, nichts erzeugt.\n", fehler_anzahl);
        return 1;
    }

    daten_schreiben(argv[3], argv[2]);
    if (argc >= 5) {
        f = ziel_oeffnen(argv[3], "eb_daten_texte.h", "wb");
        fprintf(f, "%s#ifndef EB_DATEN_TEXTE_H\n#define EB_DATEN_TEXTE_H\n\n", hinweis);
        fprintf(f, "#include <stdint.h>\n\n/* Textnummern der Namen, in der Reihenfolge der "
                   "Spieldaten */\n");
        fprintf(f, "extern const uint16_t eb_texte_waren[];\n"
                   "extern const uint16_t eb_texte_betriebe[];\n"
                   "extern const uint16_t eb_texte_gegner[];\n"
                   "extern const uint16_t eb_texte_loks[];\n"
                   "extern const uint16_t eb_texte_staedte[];\n"
                   "extern const uint16_t eb_texte_ereignisse[];\n\n#endif\n");
        ziel_schliessen(f);
        f = ziel_oeffnen(argv[3], "eb_daten_texte.c", "wb");
        fprintf(f, "%s#include \"eb_daten_texte.h\"\n\n#include \"eb_texte.h\"\n", hinweis);
        alle_texte(f, argv[4]);
        ziel_schliessen(f);
    }
    printf("%d Waren, %d Betriebe, %d Loks aus %s\n", s.daten.anzahl_waren,
           s.daten.anzahl_betriebsarten, s.daten.anzahl_lokarten, argv[1]);
    return 0;
}
