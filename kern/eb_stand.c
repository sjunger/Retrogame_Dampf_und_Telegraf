#include "eb_stand.h"

#include "eb_bank.h"
#include "eb_crc32.h"
#include "eb_gegner.h"
#include "eb_kern.h"
#include "eb_kreuzung.h"
#include "eb_nachricht.h"
#include "eb_szenario.h"
#include "eb_telegraf.h"
#include "eb_wegsuche.h"
#include "eb_zug.h"

#define FASSUNG ((uint16_t)1)
#define PUFFER 256
#define SCHWANZ_MAX 15 /* mehr Felder braucht kein Zug, siehe eb_zug.c */

/* Was mit den Feldern geschieht, die welt_felder der Reihe nach meldet */
#define RECHNEN 0 /* nur Prüfsumme */
#define SCHREIBEN 1
#define LESEN 2
#define PRUEFEN 3 /* lesen, die Prüfsumme rechnet der Aufrufer */

typedef struct {
    uint8_t art;
    uint8_t fehler;
    uint32_t crc;
    eb_stand_schreiber schreiben;
    eb_stand_leser lesen;
    void *wo;
    uint16_t stelle;
    uint16_t voll;
    uint16_t gezaehlt; /* bis hier ist der Puffer in der Prüfsumme */
    uint16_t regelstand; /* mit dem die Datei geschrieben ist */
    uint8_t puffer[PUFFER];
} strom;

static void strom_start(strom *s, uint8_t art, void *wo)
{
    uint16_t i;

    for (i = 0; i < PUFFER; i++) {
        s->puffer[i] = 0;
    }
    s->art = art;
    s->fehler = 0;
    s->crc = EB_CRC32_START;
    s->schreiben = 0;
    s->lesen = 0;
    s->wo = wo;
    s->stelle = 0;
    s->voll = 0;
    s->gezaehlt = 0;
    s->regelstand = EB_REGELSTAND;
}

/* Die Prüfsumme entsteht stückweise aus dem Puffer, Byte für Byte dauert es
   auf dem 68000 viel länger. Vor jedem Zugriff auf crc aufrufen. */
static void crc_nachholen(strom *s)
{
    if (s->art != PRUEFEN) {
        s->crc = eb_crc32_bytes(s->crc, s->puffer + s->gezaehlt, (uint32_t)(s->stelle - s->gezaehlt));
    }
    s->gezaehlt = s->stelle;
}

static void leeren(strom *s)
{
    crc_nachholen(s);
    if (s->art == SCHREIBEN && s->stelle > 0 && !s->fehler
        && !s->schreiben(s->wo, s->puffer, s->stelle)) {
        s->fehler = 1;
    }
    s->stelle = 0;
    s->gezaehlt = 0;
}

static void byte_schreiben(strom *s, uint8_t wert)
{
    s->puffer[s->stelle++] = wert;
    if (s->stelle == PUFFER) {
        leeren(s);
    }
}

/* Am Ende der Datei: fehler = 1 und immer 0 */
static uint8_t byte_lesen(strom *s)
{
    if (s->stelle == s->voll) {
        crc_nachholen(s);
        s->stelle = 0;
        s->gezaehlt = 0;
        s->voll = s->fehler ? 0 : s->lesen(s->wo, s->puffer, PUFFER);
        if (s->voll == 0 || s->voll > PUFFER) {
            s->voll = 0;
            s->fehler = 1;
            return 0;
        }
    }
    return s->puffer[s->stelle++];
}

/* --- Felder: je nach Art rechnen, schreiben oder lesen --- */

static void f8(strom *s, uint8_t *wert)
{
    if (s->art == LESEN) {
        *wert = byte_lesen(s);
    } else {
        byte_schreiben(s, *wert);
    }
}

static void f16(strom *s, uint16_t *wert)
{
    uint8_t b[2];

    b[0] = (uint8_t)(*wert >> 8);
    b[1] = (uint8_t)(*wert & 255);
    f8(s, &b[0]);
    f8(s, &b[1]);
    if (s->art == LESEN) {
        *wert = (uint16_t)(((uint16_t)b[0] << 8) | b[1]);
    }
}

static void f32(strom *s, uint32_t *wert)
{
    uint16_t oben = (uint16_t)(*wert >> 16);
    uint16_t unten = (uint16_t)(*wert & 0xFFFF);

    f16(s, &oben);
    f16(s, &unten);
    if (s->art == LESEN) {
        *wert = ((uint32_t)oben << 16) | unten;
    }
}

static void f16i(strom *s, int16_t *wert)
{
    uint16_t bits = (uint16_t)*wert;

    f16(s, &bits);
    if (s->art == LESEN) {
        *wert = (int16_t)(bits < 0x8000U ? (int32_t)bits : (int32_t)bits - (int32_t)0x10000);
    }
}

static void f32i(strom *s, int32_t *wert)
{
    uint32_t bits = (uint32_t)*wert;

    f32(s, &bits);
    if (s->art == LESEN) {
        /* Umwandlung ohne Annahme über das Verhalten des Compilers */
        *wert = bits <= (uint32_t)0x7FFFFFFF ? (int32_t)bits
                                             : (int32_t)(-(int32_t)(~bits) - 1);
    }
}

/* Gepackt: 0 bis 127 = so viele + 1 einzelne Bytes folgen,
   128 bis 255 = das nächste Byte 125 weniger mal wiederholen (3 bis 130) */
static void ebene_schreiben(strom *s, const uint8_t *e, uint16_t groesse)
{
    const uint8_t *ende = e + groesse;

    while (e < ende) {
        const uint8_t wert = *e;
        const uint8_t *grenze = ende - e > 130 ? e + 130 : ende;
        const uint8_t *q = e + 1;

        while (q < grenze && *q == wert) {
            q++;
        }
        if (q - e >= 3) {
            byte_schreiben(s, (uint8_t)(q - e + 125));
            byte_schreiben(s, wert);
            e = q;
            continue;
        }
        /* Einzelne sammeln, bis drei gleiche kommen */
        grenze = ende - e > 128 ? e + 128 : ende;
        q = e;
        while (q < grenze && (ende - q <= 2 || q[0] != q[1] || q[0] != q[2])) {
            q++;
        }
        byte_schreiben(s, (uint8_t)(q - e - 1));
        while (e < q) {
            byte_schreiben(s, *e++);
        }
    }
}

static void ebene_lesen(strom *s, uint8_t *e, uint16_t groesse)
{
    uint32_t i = 0;

    while (i < groesse && !s->fehler) {
        const uint8_t kopf = byte_lesen(s);
        uint16_t anzahl = (uint16_t)(kopf < 128 ? kopf + 1 : kopf - 125);
        uint8_t wert = 0;

        if (i + anzahl > groesse) {
            s->fehler = 1;
            return;
        }
        if (kopf >= 128) {
            wert = byte_lesen(s);
        }
        for (; anzahl > 0; anzahl--) {
            e[i++] = kopf < 128 ? byte_lesen(s) : wert;
        }
    }
}

static void ebene(strom *s, uint8_t *e, uint16_t groesse)
{
    if (s->art == RECHNEN) {
        leeren(s);
        s->crc = eb_crc32_bytes(s->crc, e, groesse);
    } else if (s->art == SCHREIBEN) {
        ebene_schreiben(s, e, groesse);
    } else {
        ebene_lesen(s, e, groesse);
    }
}

static void stadt_felder(strom *s, eb_stadt *stadt)
{
    uint8_t i;

    f8(s, &stadt->ort.x);
    f8(s, &stadt->ort.y);
    f32i(s, &stadt->einwohner);
    f32i(s, &stadt->wachstum_rest);
    f16(s, &stadt->betriebe);
    f8(s, &stadt->versorgung);
    f8(s, &stadt->ohne_zug);
    for (i = 0; i < EB_MAX_WAREN; i++) {
        f16(s, &stadt->angebot[i]);
        f16(s, &stadt->vorrat[i]);
        f16(s, &stadt->bedarf[i]);
        f16(s, &stadt->preis[i]);
    }
}

static void nachricht_felder(strom *s, eb_nachricht *n)
{
    uint8_t i;

    f16(s, &n->tag);
    for (i = 0; i < EB_MAX_WAREN; i++) {
        f16(s, &n->preis[i]);
    }
}

static void zug_felder(strom *s, eb_zug *zug)
{
    uint8_t i;

    f32i(s, &zug->einnahmen);
    f32i(s, &zug->kosten);
    f32i(s, &zug->gewinn_vorjahr);
    f16(s, &zug->feld);
    f16(s, &zug->naechstes);
    f16(s, &zug->bis);
    f16(s, &zug->weg);
    f16(s, &zug->laenge);
    f16(s, &zug->schritt);
    f16(s, &zug->schritt_eben);
    f16(s, &zug->schritt_stufe);
    f16(s, &zug->last);
    f16(s, &zug->warten);
    f16(s, &zug->kaufjahr);
    f8(s, &zug->besitzer);
    f8(s, &zug->lokart);
    f8(s, &zug->zustand);
    f8(s, &zug->richtung);
    f8(s, &zug->belegt);
    f8(s, &zug->halt);
    f8(s, &zug->anzahl_halte);
    f8(s, &zug->anzahl_wagen);
    for (i = 0; i < EB_MAX_HALTE; i++) {
        f8(s, &zug->halte[i]);
    }
    for (i = 0; i < EB_MAX_WAGEN; i++) {
        f8(s, &zug->wagen[i]);
        f8(s, &zug->ladung[i]);
        f8(s, &zug->herkunft[i]);
        f16(s, &zug->ladetag[i]);
    }
    f8(s, &zug->vorn);
    f8(s, &zug->hinten);
    f16(s, &zug->abstand);
    f8(s, &zug->nachricht_stadt);
    nachricht_felder(s, &zug->nachricht);
}

static void planung_felder(strom *s, eb_planung *p)
{
    uint8_t i, k;

    f8(s, &p->firma);
    f8(s, &p->schritt);
    f8(s, &p->urteil);
    f8(s, &p->kaufen);
    f8(s, &p->neues_netz);
    f8(s, &p->zug);
    f8(s, &p->zuege);
    f8(s, &p->lok);
    f8(s, &p->a);
    f8(s, &p->b);
    f8(s, &p->von);
    f8(s, &p->nach);
    f8(s, &p->anzahl_wagen);
    for (i = 0; i < EB_MAX_WAGEN; i++) {
        f8(s, &p->wagen[i]);
    }
    f32i(s, &p->verfuegbar);
    f32i(s, &p->bester);
    f16(s, &p->seit);
    f16(s, &p->warten);
    f16(s, &p->tage);
    f16(s, &p->start);
    f16(s, &p->ziel);
    for (i = 0; i < EB_MAX_WAREN; i++) {
        for (k = 0; k < 2; k++) {
            f16(s, &p->wert[k][i]);
            f16(s, &p->menge[k][i]);
        }
    }
    for (i = 0; i < EB_MAX_STAEDTE; i++) {
        f8(s, &p->bahnhof[i]);
        for (k = 0; k < EB_MAX_FIRMEN; k++) {
            f16(s, &p->meiden[k][i]);
        }
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        f8(s, &p->sackgasse[i]);
    }
}

/* Ohne die Tabellen, die aus den Spieldaten entstehen */
static void suche_felder(strom *s, eb_wegsuche *w)
{
    uint16_t i;

    f16(s, &w->ecke);
    f16(s, &w->start);
    f16(s, &w->ziel);
    f16(s, &w->start_x);
    f16(s, &w->start_y);
    f16(s, &w->anzahl);
    f8(s, &w->firma);
    f8(s, &w->zustand);
    for (i = 0; i < w->anzahl && i < EB_SUCHE_OFFEN; i++) {
        f32(s, &w->offen[i]);
    }
    ebene(s, w->feld, EB_SUCHFENSTER * EB_SUCHFENSTER);
}

/* Alle Felder der Welt. Neue Felder nur hier eintragen: Dann stehen sie in
   der Prüfsumme und im Spielstand. Bei einer Änderung EB_REGELSTAND erhöhen. */
static void welt_felder(strom *s, eb_welt *welt)
{
    uint8_t i, k;

    f32(s, &welt->daten_kennung);
    f32(s, &welt->tick);
    f16(s, &welt->datum.jahr);
    f8(s, &welt->datum.monat);
    f8(s, &welt->datum.tag);
    f8(s, &welt->datum.viertel);
    f32(s, &welt->zufall.zustand);
    f8(s, &welt->konjunktur);
    f8(s, &welt->aufwaerts);
    f16(s, &welt->anzahl_staedte);
    for (i = 0; i < EB_MAX_STAEDTE; i++) {
        stadt_felder(s, &welt->staedte[i]);
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        eb_firma *firma = &welt->firmen[i];

        f32i(s, &firma->kasse);
        for (k = 0; k < EB_POSTEN; k++) {
            f32i(s, &firma->dieses_jahr[k]);
            f32i(s, &firma->letztes_jahr[k]);
        }
        f32(s, &firma->gleise);
        f8(s, &firma->aktiv);
        f8(s, &firma->computer);
        f8(s, &welt->stufe[i]);
        f8(s, &firma->minusjahre);
        f32i(s, &firma->wert_neujahr);
        f32i(s, &firma->kurs);
        f8(s, &firma->uebernommen);
        f8(s, &firma->platz);
        for (k = 0; k < EB_MAX_VERLAUF; k++) {
            f16i(s, &welt->verlauf[i][k]);
        }
        for (k = 0; k < EB_MAX_FIRMEN; k++) {
            f8(s, &firma->aktien[k]);
            f8(s, &firma->gekauft[k]);
        }
        f8(s, &firma->anzahl_anleihen);
        for (k = 0; k < EB_MAX_ANLEIHEN; k++) {
            f8(s, &firma->anleihen[k]);
        }
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        f16(s, &welt->bahnhoefe[i].feld);
        f8(s, &welt->bahnhoefe[i].besitzer);
        f8(s, &welt->bahnhoefe[i].stadt);
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        zug_felder(s, &welt->zuege[i]);
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        for (k = 0; k < EB_MAX_STAEDTE; k++) {
            eb_kutsche *kutsche = &welt->kutsche[i][k];

            nachricht_felder(s, &welt->bekannt[i][k]);
            f8(s, &kutsche->unterwegs);
            f16(s, &welt->ankunft[i][k]);
            nachricht_felder(s, &kutsche->nachricht);
            f8(s, &welt->am_draht[i][k]);
        }
    }
    ebene(s, welt->karte.gelaende, EB_KARTE_FELDER);
    ebene(s, welt->karte.gleise, EB_KARTE_FELDER);
    ebene(s, welt->karte.besitz, EB_KARTE_FELDER);
    ebene(s, welt->karte.leitung, EB_LEITUNG_BYTES);
    f8(s, &welt->anzahl_kreuzungen);
    for (i = 0; i < welt->anzahl_kreuzungen && i < EB_MAX_KREUZUNGEN; i++) {
        eb_kreuzung *kreuzung = &welt->kreuzungen[i];

        f16(s, &kreuzung->feld);
        for (k = 0; k < 2; k++) {
            f8(s, &kreuzung->firma[k]);
            f8(s, &kreuzung->gleise[k]);
            f8(s, &kreuzung->leitung[k]);
        }
    }
    planung_felder(s, &welt->planung);
    if (eb_gegner_sucht(welt)) {
        suche_felder(s, &welt->suche);
    }
    f8(s, &welt->szenario);
    for (i = 0; i < EB_MAX_AUFGABEN; i++) {
        f8(s, &welt->aufgaben[i]);
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        eb_zug *zug = &welt->zuege[i];

        if (s->regelstand < 20) { /* gab es noch nicht */
            zug->schwanz = 0;
            zug->weiche_her = 0;
            zug->weiche = 0;
            continue;
        }
        f8(s, &zug->schwanz);
        f8(s, &zug->weiche_her);
        f16(s, &zug->weiche);
    }
}

/* Rechnen und Schreiben ändern die Welt nicht, nur Lesen tut das */
uint32_t eb_welt_pruefsumme(const eb_welt *welt)
{
    strom s;

    strom_start(&s, RECHNEN, 0);
    welt_felder(&s, (eb_welt *)welt);
    crc_nachholen(&s);
    return eb_crc32_ende(s.crc);
}

/* --- Datei --- */

static void kopf(strom *s, uint8_t kennung[4], uint16_t *fassung, uint16_t *regelstand)
{
    uint8_t i;

    for (i = 0; i < 4; i++) {
        f8(s, &kennung[i]);
    }
    f16(s, fassung);
    f16(s, regelstand);
}

static uint8_t kopf_lesen(strom *s, uint16_t *stand)
{
    uint8_t kennung[4] = {0, 0, 0, 0};
    uint16_t fassung = 0;
    uint16_t regelstand = 0;

    kopf(s, kennung, &fassung, &regelstand);
    if (s->fehler || kennung[0] != 'E' || kennung[1] != 'B' || kennung[2] != 'S'
        || kennung[3] != 'P') {
        return EB_STAND_FREMD;
    }
    *stand = regelstand;
    return fassung == FASSUNG && regelstand >= EB_REGELSTAND_LADBAR && regelstand <= EB_REGELSTAND
               ? EB_STAND_OK
               : EB_STAND_FASSUNG;
}

uint8_t eb_stand_speichern(const eb_welt *welt, eb_stand_schreiber schreiben, void *wo)
{
    uint8_t kennung[4] = {'E', 'B', 'S', 'P'};
    uint16_t fassung = FASSUNG;
    uint16_t regelstand = EB_REGELSTAND;
    uint32_t crc;
    strom s;

    strom_start(&s, SCHREIBEN, wo);
    s.schreiben = schreiben;
    kopf(&s, kennung, &fassung, &regelstand);
    welt_felder(&s, (eb_welt *)welt);
    crc_nachholen(&s);
    crc = eb_crc32_ende(s.crc);
    f32(&s, &crc);
    leeren(&s);
    return s.fehler ? EB_STAND_SCHREIBFEHLER : EB_STAND_OK;
}

uint8_t eb_stand_pruefen(const eb_spieldaten *daten, eb_stand_leser lesen, void *wo)
{
    uint32_t kennung = 0;
    uint32_t soll;
    uint8_t letzte[4];
    uint16_t regelstand;
    uint8_t ergebnis;
    uint8_t i;
    strom s;

    strom_start(&s, LESEN, wo);
    s.lesen = lesen;
    ergebnis = kopf_lesen(&s, &regelstand);
    if (ergebnis != EB_STAND_OK) {
        return ergebnis;
    }
    f32(&s, &kennung);
    crc_nachholen(&s);
    s.art = PRUEFEN;
    for (i = 0; i < 4; i++) {
        letzte[i] = byte_lesen(&s);
    }
    if (s.fehler) {
        return EB_STAND_BESCHAEDIGT;
    }
    /* Die letzten vier Bytes sind die Prüfsumme, alles davor zählt hinein */
    for (;;) {
        const uint16_t da = (uint16_t)(s.voll - s.stelle);
        uint8_t wert;

        if (da >= 4) { /* den Rest des Puffers auf einmal */
            s.crc = eb_crc32_bytes(s.crc, letzte, 4);
            s.crc = eb_crc32_bytes(s.crc, s.puffer + s.stelle, (uint32_t)(da - 4));
            for (i = 0; i < 4; i++) {
                letzte[i] = s.puffer[s.voll - 4 + i];
            }
            s.stelle = s.voll;
        }
        wert = byte_lesen(&s);
        if (s.fehler) {
            break;
        }
        s.crc = eb_crc32_u8(s.crc, letzte[0]);
        letzte[0] = letzte[1];
        letzte[1] = letzte[2];
        letzte[2] = letzte[3];
        letzte[3] = wert;
    }
    soll = ((uint32_t)letzte[0] << 24) | ((uint32_t)letzte[1] << 16) | ((uint32_t)letzte[2] << 8)
           | letzte[3];
    if (eb_crc32_ende(s.crc) != soll) {
        return EB_STAND_BESCHAEDIGT;
    }
    return eb_spieldaten_passen(daten, eb_spieldaten_kennung(daten), regelstand, kennung)
               ? EB_STAND_OK
               : EB_STAND_ANDERE_DATEN;
}

/* --- Sind die gelesenen Werte erlaubt? Sonst könnte das Spiel abstürzen. --- */

static uint8_t karte_gueltig(const eb_welt *welt)
{
    const eb_karte *karte = &welt->karte;
    uint16_t feld;
    uint8_t r;

    for (feld = 0; feld < EB_KARTE_FELDER; feld++) {
        const uint8_t gleise = karte->gleise[feld];

        /* Fast alle Felder sind leer, auf dem 68000 zählt hier jeder Befehl */
        if (gleise == 0 && karte->besitz[feld] == 0 && karte->leitung[feld >> 3] == 0
            && (karte->gelaende[feld] & (7 | EB_BIT_AUSWEICHSTELLE)) < EB_GELAENDE_ARTEN) {
            continue;
        }
        if ((karte->gelaende[feld] & 7) >= EB_GELAENDE_ARTEN
            || (karte->besitz[feld] & EB_BIT_BESITZER) > EB_KREUZUNG
            || (gleise == 0
                && ((karte->besitz[feld] != 0 && !eb_karte_leitung(karte, feld))
                    || (karte->besitz[feld] & ~EB_BIT_BESITZER) != 0
                    || eb_karte_halteplatz(karte, feld)))
            || (eb_karte_leitung(karte, feld) && eb_karte_besitzer(karte, feld) == 0)) {
            return 0;
        }
        for (r = 0; gleise != 0 && r < 8; r++) {
            if (((gleise >> r) & 1) != 0) {
                const uint16_t n = eb_karte_nachbar(feld, r);

                if (n == EB_KEIN_FELD || ((karte->gleise[n] >> ((r + 4) & 7)) & 1) == 0) {
                    return 0;
                }
            }
        }
        /* Belegt heißt: Es geht auf vorhandenem Gleis weiter */
        if (eb_karte_belegt(karte, feld)
            && ((gleise >> eb_karte_wegrichtung(karte, feld)) & 1) == 0) {
            return 0;
        }
        if (eb_karte_bahnhof(karte, feld) && eb_welt_bahnhof(welt, feld) == EB_MAX_BAHNHOEFE) {
            return 0;
        }
    }
    return 1;
}

/* Ist der Weg bis zum Ende belegt, und fährt der Zug davor im angegebenen
   Abstand? Sonst liefe er irgendwann von den Gleisen. */
static uint8_t weg_gueltig(const eb_welt *welt, const eb_zug *zug)
{
    const uint8_t nummer = (uint8_t)(zug - welt->zuege + 1);
    const eb_zug *vorn = 0;
    uint16_t feld = zug->naechstes;
    uint16_t n = 1;

    if (zug->vorn > EB_MAX_ZUEGE || zug->hinten > EB_MAX_ZUEGE) {
        return 0;
    }
    if (zug->zustand != EB_ZUG_FAEHRT) {
        return (uint8_t)(zug->vorn == 0 && zug->hinten == 0);
    }
    if (zug->hinten != 0 && welt->zuege[zug->hinten - 1].vorn != nummer) {
        return 0;
    }
    if (zug->vorn != 0) {
        vorn = &welt->zuege[zug->vorn - 1];
        if (vorn->hinten != nummer || vorn->besitzer != zug->besitzer
            || vorn->zustand != EB_ZUG_FAEHRT || vorn->bis != zug->bis || !vorn->belegt
            || zug->abstand == 0) {
            return 0;
        }
    }
    for (; feld != zug->bis; n++) {
        if (feld >= EB_KARTE_FELDER || !eb_karte_belegt(&welt->karte, feld)
            || n >= EB_KARTE_FELDER || (vorn != 0 && n == zug->abstand && feld != vorn->feld)) {
            return 0;
        }
        feld = eb_netz_schritt(feld, eb_karte_wegrichtung(&welt->karte, feld));
    }
    return (uint8_t)(vorn == 0 || zug->abstand < n);
}

static uint8_t zug_gueltig(const eb_welt *welt, const eb_zug *zug)
{
    const eb_spieldaten *d = welt->daten;
    uint8_t i;

    if (zug->besitzer == 0) {
        return 1;
    }
    if (zug->besitzer > EB_MAX_FIRMEN || zug->feld >= EB_KARTE_FELDER
        || zug->bis >= EB_KARTE_FELDER || zug->lokart >= d->anzahl_lokarten
        || zug->zustand > EB_ZUG_OHNE_WEG || zug->richtung > 7
        || zug->anzahl_wagen > EB_MAX_WAGEN || zug->anzahl_halte > EB_MAX_HALTE
        || zug->kaufjahr > welt->datum.jahr
        || (zug->nachricht_stadt != EB_KEINE_STADT
            && zug->nachricht_stadt >= welt->anzahl_staedte)
        || welt->karte.gleise[zug->feld] == 0 || zug->schwanz > SCHWANZ_MAX
        || zug->weiche_her > 7 || zug->weiche >= EB_KARTE_FELDER) {
        return 0;
    }
    /* Ohne Fahrplan steht er oder fährt noch zu Ende */
    if (zug->anzahl_halte == 0 ? zug->zustand != EB_ZUG_STEHT && zug->zustand != EB_ZUG_FAEHRT
                                     && zug->zustand != EB_ZUG_WARTET
                               : zug->halt >= zug->anzahl_halte) {
        return 0;
    }
    if (zug->zustand == EB_ZUG_FAEHRT) {
        if (((welt->karte.gleise[zug->feld] >> zug->richtung) & 1) == 0
            || zug->naechstes != eb_netz_schritt(zug->feld, zug->richtung) || zug->laenge < 256
            || zug->weg >= zug->laenge || (uint32_t)zug->weg + zug->schritt > 65535
            || !eb_karte_halteplatz(&welt->karte, zug->bis)) {
            return 0;
        }
    } else if (!eb_karte_halteplatz(&welt->karte, zug->feld)) {
        return 0;
    }
    for (i = 0; i < zug->anzahl_halte; i++) {
        if (zug->halte[i] >= EB_MAX_BAHNHOEFE
            || welt->bahnhoefe[zug->halte[i]].besitzer != zug->besitzer) {
            return 0;
        }
    }
    for (i = 0; i < zug->anzahl_wagen; i++) {
        if (zug->wagen[i] >= d->anzahl_waren || zug->ladung[i] > 100
            || (zug->ladung[i] > 0 && zug->herkunft[i] >= welt->anzahl_staedte)) {
            return 0;
        }
    }
    return weg_gueltig(welt, zug);
}

static uint8_t welt_gueltig(const eb_welt *welt)
{
    uint8_t i, k;

    if (welt->anzahl_staedte > EB_MAX_STAEDTE || welt->zufall.zustand == 0
        || welt->datum.monat < 1 || welt->datum.monat > EB_MONATE_PRO_JAHR || welt->datum.tag < 1
        || welt->datum.tag > EB_TAGE_PRO_MONAT || welt->datum.viertel >= EB_TICKS_PRO_TAG
        || welt->konjunktur >= EB_KONJUNKTUR_STUFEN || welt->aufwaerts > 1
        /* An den Enden dreht der Trend, sonst ginge es darüber hinaus */
        || (welt->konjunktur == 0 && !welt->aufwaerts)
        || (welt->konjunktur == EB_KONJUNKTUR_STUFEN - 1 && welt->aufwaerts)) {
        return 0;
    }
    for (i = 0; i < welt->anzahl_staedte; i++) {
        const eb_stadt *stadt = &welt->staedte[i];

        if (stadt->ort.y >= EB_KARTE_HOEHE || stadt->einwohner < 0 || stadt->einwohner > 500000
            || stadt->wachstum_rest <= -10000 || stadt->wachstum_rest >= 10000
            || stadt->versorgung > 100) {
            return 0;
        }
        for (k = 0; k < EB_MAX_WAREN; k++) {
            if (stadt->angebot[k] > 60000 || stadt->vorrat[k] > 60000
                || stadt->bedarf[k] > 60000) {
                return 0;
            }
        }
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        const eb_firma *firma = &welt->firmen[i];
        uint16_t aktien = 0;

        for (k = 0; k < EB_MAX_FIRMEN; k++) {
            aktien = (uint16_t)(aktien + firma->aktien[k]);
            if (firma->gekauft[k] > EB_AKTIEN
                || (firma->aktien[k] > 0 && (!firma->aktiv || !welt->firmen[k].aktiv))) {
                return 0;
            }
        }
        if (aktien > EB_AKTIEN || firma->aktien[i] > EB_AKTIEN / 2 || firma->kurs < 0
            || firma->kurs > 2000000000 / (EB_AKTIEN / 2) || firma->uebernommen > EB_MAX_FIRMEN
            || firma->platz > EB_MAX_FIRMEN
            || (firma->uebernommen && firma->aktiv)) {
            return 0;
        }
        if (firma->aktiv > 1 || firma->computer > EB_CHARAKTERE || welt->stufe[i] >= EB_STUFEN
            || firma->minusjahre > EB_PLEITE_JAHRE
            || firma->anzahl_anleihen > EB_MAX_ANLEIHEN
            || firma->gleise > (uint32_t)4 * EB_KARTE_FELDER
            || firma->kasse > 2000000000 || firma->kasse < -2000000000) {
            return 0;
        }
        for (k = 0; k < EB_POSTEN; k++) {
            if (firma->dieses_jahr[k] > 2000000000 || firma->dieses_jahr[k] < -2000000000) {
                return 0;
            }
        }
    }
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        for (k = 0; k < EB_MAX_STAEDTE; k++) {
            if (welt->am_draht[i][k] > 1) {
                return 0;
            }
        }
    }
    for (i = 0; i < EB_MAX_BAHNHOEFE; i++) {
        const eb_bahnhof *b = &welt->bahnhoefe[i];

        if (b->besitzer > EB_MAX_FIRMEN || b->feld >= EB_KARTE_FELDER
            || (b->stadt != EB_KEINE_STADT && b->stadt >= welt->anzahl_staedte)
            || (b->besitzer != 0 && !eb_karte_bahnhof(&welt->karte, b->feld))) {
            return 0;
        }
    }
    if (!karte_gueltig(welt) || !eb_kreuzung_gueltig(welt) || !eb_gegner_gueltig(welt)) {
        return 0;
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        if (!zug_gueltig(welt, &welt->zuege[i])) {
            return 0;
        }
    }
    return 1;
}

uint8_t eb_stand_laden(eb_welt *welt, const eb_spieldaten *daten, eb_stand_leser lesen, void *wo)
{
    const uint32_t kennung = eb_spieldaten_kennung(daten);
    uint32_t soll = 0;
    uint32_t ist;
    uint16_t regelstand;
    uint8_t ergebnis;
    uint8_t i;
    strom s;

    strom_start(&s, LESEN, wo);
    s.lesen = lesen;
    ergebnis = kopf_lesen(&s, &regelstand);
    if (ergebnis != EB_STAND_OK) {
        return ergebnis;
    }
    s.regelstand = regelstand;
    welt_felder(&s, welt);
    crc_nachholen(&s);
    ist = eb_crc32_ende(s.crc);
    f32(&s, &soll);
    if (s.fehler || ist != soll) {
        return EB_STAND_BESCHAEDIGT;
    }
    if (!eb_spieldaten_passen(daten, kennung, regelstand, welt->daten_kennung)) {
        return EB_STAND_ANDERE_DATEN;
    }
    welt->daten_kennung = kennung; /* Ab jetzt gelten die Regeln von heute */
    welt->daten = daten;
    welt->rueck.firma = 0;
    if (!welt_gueltig(welt) || !eb_szenario_gueltig(welt) || !eb_netz_aufbauen(&welt->netz, &welt->karte)) {
        return EB_STAND_BESCHAEDIGT;
    }
    eb_bank_grundpreise(welt);
    eb_wegsuche_tabellen(&welt->suche, daten);
    for (i = 0; i < EB_MAX_FIRMEN; i++) {
        eb_nachricht_wege(welt, i);
    }
    eb_telegraf_verbinden(welt);
    for (i = 0; i < EB_WAGEN_LISTEN; i++) {
        welt->wagen_liste[i] = 0;
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        if (welt->zuege[i].besitzer == 0) {
            welt->zuege[i].schwanz = 0;
        } else if (welt->zuege[i].schwanz != 0) {
            eb_zug_anhaengen(welt, i);
        }
    }
    return EB_STAND_OK;
}
