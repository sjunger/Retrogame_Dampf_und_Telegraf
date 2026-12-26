/* Baut das ganze Bild des Spiels auf, auf dem Amiga und dem Atari ST.

   Drei Teile liegen übereinander:
   - Die Karte mit allem, was fest auf ihr steht, liegt fertig gezeichnet in
     einem eigenen Speicher (Ring), Zelle für Zelle, siehe kartenbild.c.
   - Leisten, Fenster und Hinweise liegen fertig gezeichnet im Deckbild.
   - Züge, Preisschild und Mauszeiger kommen in jedem Bild neu dazu.
   Jedes Bild wird daraus zusammenkopiert, und nur dort, wo sich etwas geändert
   hat. Das Kopieren selbst macht jedes Gerät auf seine Art, siehe leinwand.h. */
#include <string.h>

#include "eb_fenster.h"
#include "eb_hinweis.h"
#include "eb_overlay.h"
#include "eb_zugfenster.h"
#include "geraet.h"
#include "kartenbild.h"
#include "leinwand.h"
#include "zelle.h"

#define SICHTBAR_X EB_AUSSCHNITT_X
#define SICHTBAR_Y EB_AUSSCHNITT_Y
#define SPALTEN (EB_BILD_BREITE / EB_ZELLE)
#define KARTE_UNTEN (EB_BILD_HOEHE - EB_LEISTE_HOEHE)

const int16_t eb_geraet_hoehe = EB_BILD_HOEHE;
const int16_t eb_geraet_raster = EB_BILD_RASTER;
const uint8_t eb_geraet_tempo = EB_EBENEN == 8 ? 3 : 2; /* 8 Bitplanes hat nur der Amiga 1200 */

static int16_t ring_x, ring_y; /* erste gezeichnete Zelle */
static uint8_t ring_gueltig;

/* Was in jeder Zelle des Rings gezeichnet ist. Zelle x, y der Karte steht bei
   x % SICHTBAR_X, y % SICHTBAR_Y */
typedef struct {
    uint16_t kennung;
    uint16_t felder;
} zellenstand;
static zellenstand gezeichnet[SICHTBAR_Y][SICHTBAR_X];

/* Das Deckbild: Teile, die über der Karte liegen. Sie überschneiden sich nie. */
#define D_BAULEISTE 0
#define D_OVERLAY 1
#define D_HINWEIS 2
#define D_FENSTER 3
#define KARTENDECKEN 4 /* bis hier liegen sie auf der Karte */
#define D_OBEN 4
#define D_UNTEN 5
#define DECKEN 6
typedef struct {
    eb_rechteck ort;
    uint8_t da;
    uint8_t fassung; /* zählt mit jeder Änderung weiter */
} decke;
static decke decken[DECKEN];

/* Was in jedem der beiden Bildspeicher steht */
#define EINZELNE 2 /* Mauszeiger und Preisschild */
typedef struct {
    int16_t x, y; /* So weit ist die Karte verschoben */
    uint8_t gueltig;
    uint8_t anzahl;
    uint8_t fassung[DECKEN];
    eb_rechteck einzeln[EINZELNE];
    uint8_t offen[SICHTBAR_Y][SICHTBAR_X]; /* 1 = diese Zelle ist hier veraltet */
    uint8_t mit_offenen;
    eb_fahrzeug fahrzeuge[EB_FAHRZEUGE_HOECHSTENS + 1];
} schirmstand;
static schirmstand staende[2];
static uint8_t nr;
static uint8_t mit_zeiger; /* 0 in der Probe */


/* --- Karte --- */

static void zelle_setzen(const eb_spiel *s, int16_t x, int16_t y)
{
    if (x < EB_ZELLEN_X(s->ansicht.stufe) && y < EB_ZELLEN_Y(s->ansicht.stufe)) {
        const uint8_t boden = eb_kartenbild_boden(s, x, y);

        if (boden != EB_KEINE_KACHEL) {
            eb_leinwand_kachel_setzen(x, y, boden);
            return;
        }
        eb_kartenbild_zelle(s, x, y, eb_leinwand_zelle());
        eb_leinwand_zelle_setzen(x, y);
    }
}

/* So viele Zellen je Bild auf Umbauten prüfen, reihum. Bauen auch Gegner, ist
   es nach spätestens zehn Bildern zu sehen. */
#define PRUEFEN_JE_BILD 24

static void zelle_erneuern(const eb_spiel *s, int16_t x, int16_t y, uint8_t mx, uint8_t my)
{
    zelle_setzen(s, x, y);
    staende[0].offen[my][mx] = 1;
    staende[1].offen[my][mx] = 1;
    staende[0].mit_offenen = 1;
    staende[1].mit_offenen = 1;
}

/* Prüft einige Zellen auf Umbauten, gezählt ab links oben */
static void umbauten_suchen(const eb_spiel *s, uint16_t von, uint16_t anzahl)
{
    uint8_t zeile = (uint8_t)(von / SICHTBAR_X);
    uint8_t spalte = (uint8_t)(von % SICHTBAR_X);

    for (; anzahl > 0 && ring_y + zeile < EB_ZELLEN_Y(s->ansicht.stufe); zeile++, spalte = 0) {
        const int16_t y = (int16_t)(ring_y + zeile);
        const uint8_t my = (uint8_t)((uint16_t)y % SICHTBAR_Y);
        uint8_t mx = (uint8_t)((uint16_t)(ring_x + spalte) % SICHTBAR_X);

        for (; spalte < SICHTBAR_X && anzahl > 0; spalte++, anzahl--) {
            const int16_t x = (int16_t)(ring_x + spalte);
            const uint16_t felder = eb_kartenbild_felder(s, x, y);
            zellenstand *g = &gezeichnet[my][mx];

            if (felder != g->felder) {
                g->felder = felder;
                zelle_erneuern(s, x, y, mx, my);
            }
            mx = (uint8_t)(mx + 1 < SICHTBAR_X ? mx + 1 : 0);
        }
    }
}

/* Zeichnet alle Zellen neu, die neu im Bild sind oder über denen etwas anderes
   steht, mit rand nur die neuen. Danach gilt der Ring für den Ausschnitt ab zx, zy */
static void ring_verschieben(const eb_spiel *s, int16_t zx, int16_t zy, uint8_t rand)
{
    /* Von diesen Spalten steht in den alten Zeilen schon alles da */
    const int16_t da_von = ring_x > zx ? ring_x : zx;
    const int16_t da_bis = (int16_t)((ring_x < zx ? ring_x : zx) + SICHTBAR_X);
    const uint8_t mx_anfang = (uint8_t)((uint16_t)zx % SICHTBAR_X);
    uint8_t my = (uint8_t)((uint16_t)zy % SICHTBAR_Y);
    int16_t x, y;

    for (y = zy; y < zy + SICHTBAR_Y && y < EB_ZELLEN_Y(s->ansicht.stufe); y++) {
        const uint16_t *kennung = eb_kartenbild_kennung[y - zy];
        const uint8_t zeile_da = (uint8_t)(ring_gueltig && y >= ring_y && y < ring_y + SICHTBAR_Y);
        zellenstand *g = &gezeichnet[my][mx_anfang];
        uint8_t mx = mx_anfang;

        for (x = zx; x < zx + SICHTBAR_X; x++, kennung++) {
            const uint8_t da = (uint8_t)(zeile_da && x >= da_von && x < da_bis);

            if (da && rand) { /* gleich zur nächsten neuen Spalte */
                const uint8_t weiter = (uint8_t)(da_bis - x);

                kennung += weiter - 1;
                x = (int16_t)(da_bis - 1);
                g += weiter;
                mx = (uint8_t)(mx + weiter);
                if (mx >= SICHTBAR_X) {
                    mx = (uint8_t)(mx - SICHTBAR_X);
                    g -= SICHTBAR_X;
                }
                continue;
            }
            if (!da || g->kennung != *kennung) {
                g->kennung = *kennung;
                g->felder = eb_kartenbild_felder(s, x, y);
                zelle_erneuern(s, x, y, mx, my);
            }
            mx++;
            g++;
            if (mx == SICHTBAR_X) {
                mx = 0;
                g -= SICHTBAR_X;
            }
        }
        my = (uint8_t)(my + 1 < SICHTBAR_Y ? my + 1 : 0);
    }
    ring_x = zx;
    ring_y = zy;
    ring_gueltig = 1;
}

/* --- Deckbild --- */

/* Alle Teile des Deckbilds, die in dieses Rechteck ragen */
static void decken_nachziehen(uint8_t *schirm, eb_rechteck r)
{
    uint8_t i;

    for (i = 0; i < DECKEN; i++) {
        const eb_rechteck *d = &decken[i].ort;

        if (decken[i].da && d->links < r.rechts && d->rechts > r.links && d->oben < r.unten
            && d->unten > r.oben) {
            eb_rechteck teil;

            teil.links = d->links > r.links ? d->links : r.links;
            teil.oben = d->oben > r.oben ? d->oben : r.oben;
            teil.rechts = d->rechts < r.rechts ? d->rechts : r.rechts;
            teil.unten = d->unten < r.unten ? d->unten : r.unten;
            eb_leinwand_decke(schirm, teil);
        }
    }
}

/* Karte und Deckbild ohne alles, was sich bewegt */
static void wiederherstellen(uint8_t *schirm, const schirmstand *stand, eb_rechteck r)
{
    int16_t oben, unten;

    r.links = (int16_t)(r.links < 0 ? 0 : r.links & ~15);
    r.rechts = (int16_t)(r.rechts > EB_BILD_BREITE ? EB_BILD_BREITE : (r.rechts + 15) & ~15);
    r.oben = r.oben < 0 ? 0 : r.oben;
    r.unten = r.unten > EB_BILD_HOEHE ? EB_BILD_HOEHE : r.unten;
    if (r.links >= r.rechts || r.oben >= r.unten) {
        return;
    }
    oben = r.oben < EB_LEISTE_HOEHE ? EB_LEISTE_HOEHE : r.oben;
    unten = r.unten > KARTE_UNTEN ? KARTE_UNTEN : r.unten;
    if (oben < unten) {
        eb_leinwand_karte(schirm, stand->x, stand->y, (int16_t)(r.links >> 4),
                          (int16_t)(r.rechts >> 4), oben, unten);
    }
    decken_nachziehen(schirm, r);
}

/* Was die Teile des Deckbilds zeigen. Ändert sich davon etwas, werden sie neu
   gezeichnet. */
typedef struct {
    int32_t kasse;
    uint16_t jahr, meldung;
    uint8_t tag, monat, tempo, englisch, werkzeug, rueck, overlay, ware;
    uint8_t fenster, stadt, bahnhof, zug, seite, firma, hinweise, hinweis_art, hinweis_nummer;
    uint8_t kein_spiel, lok;
} anzeigestand;
static anzeigestand stand_alt;
static uint8_t alles_neu = 1;
static uint32_t fenster_ms, unten_ms, oben_ms;
static int16_t unten_x, unten_y; /* Stelle der Karte, für die die untere Leiste gilt */
static uint8_t unten_alt, oben_alt; /* 1 = zeigt noch etwas Altes */

/* Fenster zeigen Werte, die sich mit jedem Tag ändern. Sie zu zeichnen dauert
   bis zu 0,2 Sekunden, deshalb bei laufendem Spiel nur so oft */
#define FENSTER_ALLE_MS 2000
#define UNTEN_ALLE_MS 300 /* während die Maus sich bewegt */
#define SCHIEBEN_MS 1000 /* beide Leisten, während die Karte sich bewegt */

static void anzeige_lesen(const eb_spiel *s, anzeigestand *a, uint8_t gebaut)
{
    memset(a, 0, sizeof(*a));
    a->kasse = s->welt->firmen[s->firma].kasse;
    a->jahr = s->welt->datum.jahr;
    a->monat = s->welt->datum.monat;
    a->tag = s->welt->datum.tag;
    a->meldung = s->meldung;
    a->tempo = s->tempo;
    a->englisch = s->englisch;
    a->werkzeug = s->werkzeug;
    a->rueck = gebaut ? eb_spiel_rueck_moeglich(s) : stand_alt.rueck;
    a->overlay = s->overlay;
    a->ware = s->overlay_ware;
    a->fenster = s->fenster;
    a->stadt = s->fenster_stadt;
    a->bahnhof = s->fenster_bahnhof;
    a->zug = s->fenster_zug;
    a->seite = s->fenster_seite;
    a->firma = s->fenster_firma;
    a->hinweise = s->anzahl_hinweise;
    a->hinweis_art = s->hinweise[0].art;
    a->hinweis_nummer = s->hinweise[0].nummer;
    a->kein_spiel = s->kein_spiel;
    a->lok = s->fenster == EB_FENSTER_KAUF ? eb_zugfenster_lokwahl(s) : 0;
}

static void decke_zeichnen(const eb_spiel *s, uint8_t welche, void (*zeichnen)(const eb_spiel *s))
{
    decke *d = &decken[welche];
    const decke vorher = *d;
    uint8_t da;

    eb_leinwand_ziel(eb_leinwand_deckbild());
    zeichnen(s);
    d->ort = eb_leinwand_umriss();
    da = (uint8_t)(d->ort.links < d->ort.rechts);
    d->da = da;
    d->fassung++;
    if (vorher.da != da
        || (da && (d->ort.links != vorher.ort.links || d->ort.oben != vorher.ort.oben
                   || d->ort.rechts != vorher.ort.rechts || d->ort.unten != vorher.ort.unten))) {
        /* Darunter kommt wieder Karte zum Vorschein */
        staende[0].gueltig = 0;
        staende[1].gueltig = 0;
    }
}

static void decken_abgleichen(const eb_spiel *s, uint8_t neu)
{
    const uint32_t jetzt = eb_geraet_ms();
    const uint8_t druck = (uint8_t)((neu & EB_NEU_DRUCK) != 0);
    const uint8_t los = (uint8_t)((neu & EB_NEU_LOS) != 0);
    const anzeigestand *v = &stand_alt;
    anzeigestand a;
    const int16_t hier_x = (int16_t)(s->ansicht.maus_x + s->ansicht.karte_x);
    const int16_t hier_y = (int16_t)(s->ansicht.maus_y + s->ansicht.karte_y);
    static int16_t karte_x_alt, karte_y_alt;
    const uint8_t schiebt = (uint8_t)(s->ansicht.karte_x != karte_x_alt
                                      || s->ansicht.karte_y != karte_y_alt);
    const uint16_t pause_ms = schiebt ? SCHIEBEN_MS : UNTEN_ALLE_MS;
    uint8_t anderer_tag, anderes_fenster, sprache;

    karte_x_alt = s->ansicht.karte_x;
    karte_y_alt = s->ansicht.karte_y;
    anzeige_lesen(s, &a, (uint8_t)(alles_neu || druck || los || s->welt->datum.tag != v->tag));
    anderer_tag = (uint8_t)(a.tag != v->tag || a.monat != v->monat || a.jahr != v->jahr);
    sprache = (uint8_t)(alles_neu || a.englisch != v->englisch);
    anderes_fenster = (uint8_t)(a.fenster != v->fenster || a.stadt != v->stadt
                                || a.bahnhof != v->bahnhof || a.zug != v->zug || a.seite != v->seite
                                || a.firma != v->firma || a.meldung != v->meldung
                                || a.lok != v->lok);
    if (sprache || a.tempo != v->tempo || a.kein_spiel != v->kein_spiel) {
        decke_zeichnen(s, D_OBEN, eb_spiel_leiste_oben);
        oben_alt = 0;
    } else if (anderer_tag || a.kasse != v->kasse) {
        oben_alt = 1;
    }
    if (oben_alt && (!schiebt || druck || jetzt - oben_ms >= SCHIEBEN_MS)) {
        const eb_rechteck ganz = decken[D_OBEN].ort;

        eb_leinwand_ziel(eb_leinwand_deckbild());
        eb_spiel_leiste_werte(s);
        decken[D_OBEN].ort = ganz;
        decken[D_OBEN].fassung++;
        oben_ms = jetzt;
        oben_alt = 0;
    }
    if (alles_neu || a.werkzeug != v->werkzeug || a.rueck != v->rueck) {
        decke_zeichnen(s, D_BAULEISTE, eb_spiel_bauleiste);
    }
    if (sprache || a.overlay != v->overlay || a.ware != v->ware || a.fenster != v->fenster) {
        decke_zeichnen(s, D_OVERLAY, eb_overlay_zeichnen);
    }
    if (sprache || a.hinweise != v->hinweise || a.hinweis_art != v->hinweis_art
        || a.hinweis_nummer != v->hinweis_nummer || a.fenster != v->fenster) {
        decke_zeichnen(s, D_HINWEIS, eb_hinweis_zeichnen);
    }
    if (sprache || anderes_fenster
        || (a.fenster != EB_FENSTER_KEINES
            && (druck || (anderer_tag && jetzt - fenster_ms >= FENSTER_ALLE_MS)))) {
        decke_zeichnen(s, D_FENSTER, eb_fenster_zeichnen);
        fenster_ms = jetzt;
        unten_alt = 1; /* zeigt auch, was ein Zug im Fenster gerade tut */
    }
    /* Text messen und schreiben dauert: erst, wenn die Maus steht */
    if (hier_x != unten_x || hier_y != unten_y || druck || los || sprache) {
        unten_alt = 1;
    }
    if (unten_alt
        && (sprache || (neu & EB_NEU_MAUS) == 0 || jetzt - unten_ms >= pause_ms)) {
        decke_zeichnen(s, D_UNTEN, eb_spiel_leiste_unten);
        unten_x = hier_x;
        unten_y = hier_y;
        unten_ms = jetzt;
        unten_alt = 0;
    }
    stand_alt = a;
    alles_neu = 0;
}

/* --- Züge --- */

/* Bilder gibt es immer nur für eine Zoomstufe, für alle drei fehlt der Speicher */
typedef struct {
    uint8_t von, zeilen;
} zeilenbereich;
static zeilenbereich bildzeilen[EB_FAHRZEUGBILDER + 1];
static uint8_t bilder_stufe;

static void bilder_bereitstellen(uint8_t stufe)
{
    eb_fahrzeugbild b;
    uint8_t i;

    if (stufe == bilder_stufe) {
        return;
    }
    bilder_stufe = stufe;
    for (i = 0; i <= EB_FAHRZEUGBILDER; i++) {
        eb_zelle_fahrzeugbild(stufe, i, &b);
        bildzeilen[i].von = b.von;
        bildzeilen[i].zeilen = b.zeilen;
        eb_leinwand_fahrzeugbild(i, &b);
    }
}

/* Sichtbare Zeilen eines Fahrzeugs. Ergebnis 0 = keine */
static uint8_t zeilen_im_bild(const eb_fahrzeug *f, int16_t *oben, uint8_t *erste)
{
    const zeilenbereich *b = &bildzeilen[f->bild];
    int16_t von = (int16_t)(f->y + b->von);
    int16_t bis = (int16_t)(von + b->zeilen);

    *erste = b->von;
    if (von < EB_LEISTE_HOEHE) {
        *erste = (uint8_t)(*erste + EB_LEISTE_HOEHE - von);
        von = EB_LEISTE_HOEHE;
    }
    if (bis > EB_BILD_HOEHE - EB_LEISTE_HOEHE) {
        bis = EB_BILD_HOEHE - EB_LEISTE_HOEHE;
    }
    *oben = von;
    return (uint8_t)(bis > von ? bis - von : 0);
}

/* Liegt das Fahrzeug nur auf freier Karte? Dann ist unter ihm kein Deckbild */
static uint8_t frei(const eb_fahrzeug *f)
{
    uint8_t i;

    for (i = 0; i < KARTENDECKEN; i++) {
        const eb_rechteck *d = &decken[i].ort;

        /* Gelöscht werden ganze Gruppen von 16 Punkten */
        if (decken[i].da && d->links < f->x + 32 && d->rechts > (f->x & ~15) && d->oben < f->y + 16
            && d->unten > f->y) {
            return 0;
        }
    }
    return 1;
}

static uint8_t ganz_verdeckt(const eb_fahrzeug *f)
{
    uint8_t i;

    for (i = 0; i < KARTENDECKEN; i++) {
        const eb_rechteck *d = &decken[i].ort;

        if (decken[i].da && d->links <= f->x && d->rechts >= f->x + 16 && d->oben <= f->y
            && d->unten >= f->y + 16) {
            return 1;
        }
    }
    return 0;
}

static eb_rechteck umriss_von(const eb_fahrzeug *f)
{
    eb_rechteck r;

    r.links = f->x;
    r.oben = f->y;
    r.rechts = (int16_t)(f->x + 16);
    r.unten = (int16_t)(f->y + 16);
    return r;
}

static void fahrzeug_loeschen(uint8_t *schirm, const schirmstand *stand, const eb_fahrzeug *f)
{
    int16_t von = (int16_t)(f->x >> 4);
    int16_t bis = (int16_t)(von + 2);
    int16_t oben;
    uint8_t erste, zeilen;

    if (!frei(f)) {
        wiederherstellen(schirm, stand, umriss_von(f));
        return;
    }
    zeilen = zeilen_im_bild(f, &oben, &erste);
    von = von < 0 ? 0 : von;
    bis = bis > SPALTEN ? SPALTEN : bis;
    if (zeilen > 0 && von < bis) {
        eb_leinwand_karte(schirm, stand->x, stand->y, von, bis, oben, (int16_t)(oben + zeilen));
    }
}

static void zuege_zeichnen(const eb_spiel *s, uint8_t *schirm, schirmstand *stand)
{
    uint8_t anzahl = eb_fahrzeuge(s, stand->x, stand->fahrzeuge);
    uint8_t i;
    eb_punkt ort;

    if (s->fenster == EB_FENSTER_FAHRPLAN && eb_spiel_zugort(s, s->fenster_zug, 60, &ort)) {
        const uint8_t klein = (uint8_t)(8 - s->ansicht.stufe);
        eb_fahrzeug *f = &stand->fahrzeuge[anzahl];

        f->x = (int16_t)((ort.x >> klein) - s->ansicht.karte_x - 8);
        f->y = (int16_t)((ort.y >> klein) - s->ansicht.karte_y + EB_LEISTE_HOEHE - 8);
        f->bild = EB_BILD_AUSWAHL;
        if (f->x > -EB_ZELLE && f->x < EB_BILD_BREITE && f->y > EB_LEISTE_HOEHE - EB_ZELLE
            && f->y < KARTE_UNTEN) {
            anzahl++;
        }
    }
    stand->anzahl = 0;
    for (i = 0; i < anzahl; i++) {
        const eb_fahrzeug f = stand->fahrzeuge[i];

        if (!ganz_verdeckt(&f)) {
            int16_t oben;
            uint8_t erste;
            const uint8_t zeilen = zeilen_im_bild(&f, &oben, &erste);

            if (zeilen > 0) {
                eb_leinwand_fahrzeug(schirm, &f, oben, erste, zeilen);
            }
            stand->fahrzeuge[stand->anzahl++] = f;
        }
    }
    for (i = 0; i < stand->anzahl; i++) {
        if (!frei(&stand->fahrzeuge[i])) {
            decken_nachziehen(schirm, umriss_von(&stand->fahrzeuge[i]));
        }
    }
}

/* --- Ganzes Bild --- */

static void offene_zellen(uint8_t *schirm, schirmstand *stand, uint8_t nur_vergessen)
{
    uint8_t my = (uint8_t)((uint16_t)ring_y % SICHTBAR_Y);
    int16_t zx, zy;

    if (!stand->mit_offenen) {
        return;
    }
    stand->mit_offenen = 0;
    if (nur_vergessen) {
        memset(stand->offen, 0, sizeof(stand->offen));
        return;
    }
    for (zy = 0; zy < SICHTBAR_Y; zy++) {
        uint8_t mx = (uint8_t)((uint16_t)ring_x % SICHTBAR_X);

        for (zx = 0; zx < SICHTBAR_X; zx++) {
            if (stand->offen[my][mx]) {
                eb_rechteck r;

                stand->offen[my][mx] = 0;
                r.links = (int16_t)((ring_x + zx) * EB_ZELLE - stand->x);
                r.rechts = (int16_t)(r.links + EB_ZELLE);
                r.oben = (int16_t)((ring_y + zy) * EB_ZELLE - stand->y + EB_LEISTE_HOEHE);
                r.unten = (int16_t)(r.oben + EB_ZELLE);
                /* Die Leisten gehören nicht dazu */
                r.oben = r.oben < EB_LEISTE_HOEHE ? EB_LEISTE_HOEHE : r.oben;
                r.unten = r.unten > KARTE_UNTEN ? KARTE_UNTEN : r.unten;
                if (r.oben < r.unten) {
                    wiederherstellen(schirm, stand, r);
                }
            }
            mx = (uint8_t)(mx + 1 < SICHTBAR_X ? mx + 1 : 0);
        }
        my = (uint8_t)(my + 1 < SICHTBAR_Y ? my + 1 : 0);
    }
}

/* Ändert sich davon etwas, muss die ganze Karte neu gezeichnet werden */
static uint32_t kartenart(const eb_spiel *s)
{
    uint32_t art = s->ansicht.stufe | ((uint32_t)s->overlay << 4) | ((uint32_t)s->kein_spiel << 8);
    uint8_t i;

    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        art |= (uint32_t)s->welt->firmen[i].uebernommen << (12 + 4 * i);
    }
    if (s->overlay == EB_OVERLAY_TELEGRAF) {
        /* Leitungen auf Kreuzungen: Der Karte sieht man nicht an, wem sie gehören */
        const eb_kreuzung *k = s->welt->kreuzungen;

        for (i = s->welt->anzahl_kreuzungen; i > 0; i--, k++) {
            art += (uint32_t)(((k->firma[0] == s->firma + 1 && k->leitung[0])
                               || (k->firma[1] == s->firma + 1 && k->leitung[1])) ? 1 : 0) << 24;
        }
    }
    return art;
}

void eb_geraet_spielbild(const eb_spiel *s, uint8_t neu)
{
    static uint32_t art_alt, tick_alt;
    static uint8_t tag_alt;
    static uint16_t reihum;
    static uint8_t unvollstaendig; /* zuletzt wurde nur der Rand gesammelt */
    const int16_t zx = (int16_t)(s->ansicht.karte_x >> 4);
    const int16_t zy = (int16_t)(s->ansicht.karte_y >> 4);
    /* Auf dem Atari ST steht die Karte nur auf Vielfachen von 16 */
    const int16_t karte_x = (int16_t)(s->ansicht.karte_x & ~(EB_BILD_RASTER - 1));
    uint8_t *schirm = eb_leinwand_schirm(nr);
    schirmstand *stand = &staende[nr];
    const uint32_t art = kartenart(s);
    const uint8_t gehandelt = (uint8_t)((neu & (EB_NEU_DRUCK | EB_NEU_LOS)) != 0);
    uint8_t verschoben;
    uint8_t i;

    if (art != art_alt || s->welt->tick < tick_alt) {
        eb_geraet_karte_neu();
    }
    /* Danach steht alles neu im Bild, es wird kein altes Fahrzeug mehr gelöscht */
    bilder_bereitstellen(s->ansicht.stufe);
    art_alt = art;
    tick_alt = s->welt->tick;
    verschoben = (uint8_t)(!ring_gueltig || zx != ring_x || zy != ring_y);
    if (verschoben || unvollstaendig || gehandelt || tag_alt != s->welt->datum.tag
        || (s->werkzeug != EB_WERKZEUG_HAND && neu != 0)) {
        /* Beim Verschieben ist nur Zeit für den neuen Rand, der Rest kommt nach dem
           Anhalten oder am nächsten Tag dran */
        const uint8_t rand = (uint8_t)(verschoben && ring_gueltig && !gehandelt
                                       && tag_alt == s->welt->datum.tag
                                       && s->werkzeug == EB_WERKZEUG_HAND);

        eb_kartenbild_sammeln(s, zx, zy, rand);
        ring_verschieben(s, zx, zy, rand);
        unvollstaendig = rand;
        tag_alt = s->welt->datum.tag;
    }
    if (gehandelt) {
        umbauten_suchen(s, 0, SICHTBAR_X * SICHTBAR_Y);
    } else if (!verschoben) { /* beim Verschieben ist genug zu tun */
        umbauten_suchen(s, reihum, PRUEFEN_JE_BILD);
        reihum = (uint16_t)(reihum + PRUEFEN_JE_BILD < SICHTBAR_X * SICHTBAR_Y
                               ? reihum + PRUEFEN_JE_BILD : 0);
    }
    decken_abgleichen(s, neu);

    /* Alles bis hier ging nur in Ring und Deckbild. Erst jetzt muss das vorige Bild
       zu sehen sein, denn ab hier entsteht das nächste an der Stelle des vorletzten */
    eb_leinwand_bereit();
    if (!stand->gueltig || stand->x != karte_x || stand->y != s->ansicht.karte_y) {
        eb_rechteck ganz = {0, 0, EB_BILD_BREITE, EB_BILD_HOEHE};

        stand->x = karte_x;
        stand->y = s->ansicht.karte_y;
        eb_leinwand_karte(schirm, stand->x, stand->y, 0, SPALTEN, EB_LEISTE_HOEHE, KARTE_UNTEN);
        offene_zellen(schirm, stand, 1);
        if (stand->gueltig) {
            /* Die Leisten stehen noch da, nur nicht unter Zeiger und Schild */
            for (i = 0; i < EINZELNE; i++) {
                decken_nachziehen(schirm, stand->einzeln[i]);
            }
            ganz.oben = EB_LEISTE_HOEHE;
            ganz.unten = KARTE_UNTEN;
        }
        decken_nachziehen(schirm, ganz);
        for (i = 0; i < (stand->gueltig ? KARTENDECKEN : DECKEN); i++) {
            stand->fassung[i] = decken[i].fassung;
        }
        stand->gueltig = 1;
    } else {
        for (i = 0; i < stand->anzahl; i++) {
            fahrzeug_loeschen(schirm, stand, &stand->fahrzeuge[i]);
        }
        for (i = 0; i < EINZELNE; i++) {
            wiederherstellen(schirm, stand, stand->einzeln[i]);
        }
        offene_zellen(schirm, stand, 0);
    }
    for (i = 0; i < DECKEN; i++) {
        if (stand->fassung[i] != decken[i].fassung) {
            stand->fassung[i] = decken[i].fassung;
            if (decken[i].da) {
                eb_leinwand_decke(schirm, decken[i].ort);
            }
        }
    }
    zuege_zeichnen(s, schirm, stand);
    if (mit_zeiger) {
        eb_leinwand_ziel(schirm);
        eb_spiel_preisschild(s);
        stand->einzeln[0] = eb_leinwand_umriss();
        stand->einzeln[1] = eb_leinwand_zeiger(schirm, &s->ansicht);
    }
    eb_leinwand_zeigen(nr);
    nr ^= 1;
}

void eb_geraet_karte_neu(void)
{
    eb_kartenbild_vergessen();
    ring_gueltig = 0;
    staende[0].gueltig = 0;
    staende[1].gueltig = 0;
}

void eb_spielbild_alles_neu(void)
{
    eb_geraet_karte_neu();
    alles_neu = 1;
}

uint8_t eb_geraet_start(void)
{
    eb_zelle_start();
    eb_kartenbild_start();
    mit_zeiger = 1;
    return eb_leinwand_start();
}

const uint8_t *eb_spielbild_sichtbar(void)
{
    return eb_leinwand_schirm((uint8_t)(nr ^ 1));
}

uint8_t eb_geraet_punkt(int16_t x, int16_t y)
{
    return eb_leinwand_punkt(eb_spielbild_sichtbar(), x, y);
}

/* --- Für die Probe --- */

void eb_geraet_ganzes_bild(uint8_t an)
{
    (void)an;
    eb_leinwand_ziel(eb_leinwand_schirm(nr));
    eb_spielbild_alles_neu();
}

uint8_t eb_geraet_bild(const eb_spiel *s, uint8_t leiste_neu)
{
    const schirmstand *stand = &staende[nr];

    (void)leiste_neu;
    mit_zeiger = 0;
    eb_geraet_spielbild(s, 0);
    return stand->anzahl;
}

uint32_t eb_geraet_bildspeicher(void)
{
    return eb_leinwand_speicher() + (uint32_t)sizeof(staende);
}
