#include "eb_spielstand.h"

#include "eb_crc32.h"
#include "eb_kern.h"
#include "eb_zeitung.h"

#define STARTWERT 1838 /* Nummer der Karte */
#define FASSUNG 1
#define VORSPANN 672
#define AUFTRAEGE_AB 28
#define AUFTRAG_LAENGE (2 + EB_MAX_WAGEN)

static void u16_setzen(uint8_t *p, uint16_t wert)
{
    p[0] = (uint8_t)(wert >> 8);
    p[1] = (uint8_t)(wert & 255);
}

static void u32_setzen(uint8_t *p, uint32_t wert)
{
    u16_setzen(p, (uint16_t)(wert >> 16));
    u16_setzen(p + 2, (uint16_t)(wert & 0xFFFF));
}

static uint16_t u16_holen(const uint8_t *p)
{
    return (uint16_t)((uint16_t)(p[0] << 8) | p[1]);
}

static uint32_t u32_holen(const uint8_t *p)
{
    return ((uint32_t)u16_holen(p) << 16) | u16_holen(p + 2);
}

/* Ohne Umwandlung, deren Ergebnis vom Compiler abhängt */
static int32_t i32_holen(const uint8_t *p)
{
    const uint32_t wert = u32_holen(p);

    return wert <= 0x7FFFFFFF ? (int32_t)wert : -(int32_t)(0xFFFFFFFF - wert) - 1;
}

static uint32_t summe(const uint8_t *p)
{
    return eb_crc32_ende(eb_crc32_bytes(EB_CRC32_START, p, VORSPANN - 4));
}

static uint8_t zuege_zaehlen(const eb_spiel *s)
{
    uint8_t anzahl = 0;
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        anzahl = (uint8_t)(anzahl + (s->welt->zuege[i].besitzer == s->firma + 1));
    }
    return anzahl;
}

static void auftraege_packen(const eb_spiel *s, uint8_t *p)
{
    uint8_t i, k;

    for (i = 0; i < EB_MAX_ZUEGE; i++, p += AUFTRAG_LAENGE) {
        const eb_auftrag *a = &s->auftraege[i];
        const uint8_t anzahl = a->art == 0 ? 0 : a->anzahl;

        p[0] = a->art;
        p[1] = anzahl;
        for (k = 0; k < EB_MAX_WAGEN; k++) {
            p[2 + k] = k < anzahl ? a->liste[k] : 0;
        }
    }
}

static void vorspann_bauen(const eb_spiel *s, uint32_t folge, uint8_t *p)
{
    const eb_welt *w = s->welt;
    const eb_ansicht *a = &s->ansicht;

    p[0] = 0x45; /* EBVS */
    p[1] = 0x42;
    p[2] = 0x56;
    p[3] = 0x53;
    u16_setzen(p + 4, FASSUNG);
    u16_setzen(p + 6, eb_kern_regelstand());
    u32_setzen(p + 8, w->daten_kennung);
    u32_setzen(p + 12, folge);
    u16_setzen(p + 16, w->datum.jahr);
    p[18] = w->datum.monat;
    p[19] = w->datum.tag;
    u32_setzen(p + 20, (uint32_t)w->firmen[s->firma].kasse);
    p[24] = zuege_zaehlen(s);
    p[25] = (uint8_t)((a->karte_x + a->breite / 2) / (1 << a->stufe));
    p[26] = (uint8_t)((a->karte_y + (a->hoehe - 2 * EB_LEISTE_HOEHE) / 2) / (1 << a->stufe));
    p[27] = a->stufe;
    auftraege_packen(s, p + AUFTRAEGE_AB);
    u32_setzen(p + VORSPANN - 4, summe(p));
}

/* Die Ablage darf auch weniger auf einmal liefern */
static uint8_t voll_lesen(const eb_ablage *ab, uint8_t *p, uint16_t laenge)
{
    while (laenge > 0) {
        const uint16_t n = ab->lesen(ab->wo, p, laenge);

        if (n == 0) {
            return 0;
        }
        p += n;
        laenge = (uint16_t)(laenge - n);
    }
    return 1;
}

/* Ergebnis EB_STAND_... */
static uint8_t vorspann_lesen(const eb_ablage *ab, const eb_spieldaten *daten, uint32_t kennung,
                              uint8_t *p)
{
    if (!voll_lesen(ab, p, 8)) {
        return EB_STAND_BESCHAEDIGT;
    }
    if (p[0] != 0x45 || p[1] != 0x42 || p[2] != 0x56 || p[3] != 0x53) {
        return EB_STAND_FREMD;
    }
    if (u16_holen(p + 4) != FASSUNG || u16_holen(p + 6) < EB_REGELSTAND_LADBAR
        || u16_holen(p + 6) > eb_kern_regelstand()) {
        return EB_STAND_FASSUNG;
    }
    if (!voll_lesen(ab, p + 8, VORSPANN - 8) || u32_holen(p + VORSPANN - 4) != summe(p)
        || p[18] < 1 || p[18] > EB_MONATE_PRO_JAHR) {
        return EB_STAND_BESCHAEDIGT;
    }
    return eb_spieldaten_passen(daten, kennung, u16_holen(p + 6), u32_holen(p + 8))
               ? EB_STAND_OK
               : EB_STAND_ANDERE_DATEN;
}

uint8_t eb_spielstand_plaetze(const eb_spiel *s)
{
    return s->ablage != 0 && s->ablage->ohne_auto ? EB_PLAETZE_HAND : EB_PLAETZE;
}

static uint8_t traege(const eb_spiel *s)
{
    return (uint8_t)(s->ablage != 0 && s->ablage->traege);
}

static void platz_lesen(eb_platz *platz, const uint8_t *p)
{
    platz->folge = u32_holen(p + 12);
    platz->jahr = u16_holen(p + 16);
    platz->monat = p[18];
    platz->tag = p[19];
    platz->kasse = i32_holen(p + 20);
    platz->zuege = p[24];
}

void eb_spielstand_liste(eb_spiel *s)
{
    const uint32_t kennung = eb_spieldaten_kennung(s->welt->daten);
    uint8_t p[VORSPANN];
    uint8_t i;

    for (i = 0; i < EB_PLAETZE; i++) {
        eb_platz *platz = &s->plaetze[i];

        platz->zustand = EB_PLATZ_LEER;
        platz->folge = 0;
        if (s->ablage == 0 || i >= eb_spielstand_plaetze(s) || !s->ablage->oeffnen(s->ablage->wo, i, 0)) {
            continue;
        }
        platz->zustand = vorspann_lesen(s->ablage, s->welt->daten, kennung, p);
        if (platz->zustand == EB_STAND_OK || platz->zustand == EB_STAND_ANDERE_DATEN) {
            platz_lesen(platz, p);
        }
        (void)s->ablage->schliessen(s->ablage->wo, 1);
    }
    s->plaetze_bekannt = 1;
}

void eb_spielstand_liste_kennen(eb_spiel *s)
{
    if (!traege(s) || !s->plaetze_bekannt) {
        eb_spielstand_liste(s);
    }
}

uint8_t eb_spielstand_neuester(const eb_spiel *s)
{
    uint8_t bester = EB_KEIN_PLATZ;
    uint8_t i;

    for (i = 0; i < EB_PLAETZE; i++) {
        if (s->plaetze[i].zustand == EB_PLATZ_GUT
            && (bester == EB_KEIN_PLATZ || s->plaetze[i].folge > s->plaetze[bester].folge)) {
            bester = i;
        }
    }
    return bester;
}

/* Eine Zahl für alles, was gesichert wird, einschließlich der wartenden Aufträge.
   Auf einem Atari ST dauert das drei Sekunden */
static uint32_t stand_summe(const eb_spiel *s)
{
    uint8_t p[EB_MAX_ZUEGE * AUFTRAG_LAENGE];

    auftraege_packen(s, p);
    return eb_welt_pruefsumme(s->welt)
           ^ eb_crc32_ende(eb_crc32_bytes(EB_CRC32_START, p, sizeof(p)));
}

void eb_spielstand_merken(eb_spiel *s)
{
    s->geaendert = 0;
    if (s->ablage != 0 && !traege(s)) { /* sonst fragt niemand danach */
        s->gesichert = stand_summe(s);
    }
}

uint8_t eb_spielstand_speichern(eb_spiel *s, uint8_t platz)
{
    const eb_ablage *ab = s->ablage;
    uint8_t p[VORSPANN];
    uint32_t folge = 0;
    uint8_t gut, i;

    if (ab == 0 || platz >= EB_PLAETZE) {
        return EB_STAND_SCHREIBFEHLER;
    }
    eb_spielstand_liste_kennen(s);
    for (i = 0; i < EB_PLAETZE; i++) {
        folge = s->plaetze[i].folge > folge ? s->plaetze[i].folge : folge;
    }
    if (!ab->oeffnen(ab->wo, platz, 1)) {
        return EB_STAND_SCHREIBFEHLER;
    }
    vorspann_bauen(s, folge + 1, p);
    gut = (uint8_t)(ab->schreiben(ab->wo, p, VORSPANN)
                    && eb_stand_speichern(s->welt, ab->schreiben, ab->wo) == EB_STAND_OK);
    gut = (uint8_t)(ab->schliessen(ab->wo, gut) && gut);
    eb_spielstand_liste_kennen(s);
    if (!gut) {
        return EB_STAND_SCHREIBFEHLER;
    }
    s->plaetze[platz].zustand = EB_PLATZ_GUT;
    platz_lesen(&s->plaetze[platz], p);
    eb_spielstand_merken(s);
    return EB_STAND_OK;
}

/* Setzt alles zurück, was nicht zur Welt gehört. Sprache, Maus und Ablage bleiben. */
static void neu_beginnen(eb_spiel *s)
{
    const uint8_t englisch = s->englisch;
    const int16_t x = s->ansicht.maus_x;
    const int16_t y = s->ansicht.maus_y;

    (void)eb_spiel_start(s, s->welt, s->firma, s->ansicht.breite, s->ansicht.hoehe);
    (void)eb_spiel_sprache(s, englisch);
    s->kein_spiel = 0;
    s->auto_fehler = 0;
    eb_spielstand_merken(s);
    eb_spiel_maus(s, x, y);
}

static void vorspann_anwenden(eb_spiel *s, const uint8_t *p)
{
    uint8_t i, k;

    /* Von der nahen Stufe aus, in der jedes Spiel beginnt */
    for (i = EB_STUFE_NAH; i > EB_STUFE_WEIT && i > p[27]; i--) {
        eb_ansicht_zoom(&s->ansicht, 0);
    }
    eb_ansicht_zentrieren(&s->ansicht, p[25], p[26]);
    p += AUFTRAEGE_AB;
    for (i = 0; i < EB_MAX_ZUEGE; i++, p += AUFTRAG_LAENGE) {
        eb_auftrag *a = &s->auftraege[i];
        uint8_t gut = (uint8_t)(p[1] <= EB_MAX_WAGEN
                                && (p[0] == EB_BEFEHL_ZUG_WAGEN || p[0] == EB_BEFEHL_ZUG_VERKAUFEN));

        a->anzahl = gut ? p[1] : 0;
        for (k = 0; k < a->anzahl; k++) {
            a->liste[k] = p[2 + k];
            gut = (uint8_t)(gut && p[2 + k] < s->welt->daten->anzahl_waren);
        }
        a->art = gut ? p[0] : 0;
    }
}

uint8_t eb_spielstand_laden(eb_spiel *s, uint8_t platz, uint8_t *welt_weg)
{
    const eb_ablage *ab = s->ablage;
    const eb_spieldaten *daten = s->welt->daten;
    const uint32_t kennung = eb_spieldaten_kennung(daten);
    uint8_t p[VORSPANN];
    uint8_t runde, ergebnis;

    *welt_weg = 0;
    if (ab == 0 || platz >= EB_PLAETZE) {
        return EB_STAND_BESCHAEDIGT;
    }
    /* Erst ganz prüfen, dann von vorn lesen und übernehmen */
    for (runde = 0; runde < 2; runde++) {
        if (!ab->oeffnen(ab->wo, platz, 0)) {
            return EB_STAND_BESCHAEDIGT;
        }
        ergebnis = vorspann_lesen(ab, daten, kennung, p);
        if (ergebnis == EB_STAND_OK) {
            if (runde == 0) {
                ergebnis = eb_stand_pruefen(daten, ab->lesen, ab->wo);
            } else {
                *welt_weg = 1;
                ergebnis = eb_stand_laden(s->welt, daten, ab->lesen, ab->wo);
            }
        }
        (void)ab->schliessen(ab->wo, 1);
        if (ergebnis != EB_STAND_OK) {
            return ergebnis;
        }
    }
    *welt_weg = 0;
    neu_beginnen(s);
    vorspann_anwenden(s, p);
    eb_spielstand_merken(s);
    /* Ein automatischer Stand wird auf seinem Platz fortgeführt */
    if (platz >= EB_PLAETZE_HAND) {
        s->auto_platz = platz;
    } else {
        eb_spielstand_auto_waehlen(s);
    }
    return EB_STAND_OK;
}

uint8_t eb_spielstand_szenario(eb_welt *welt, uint8_t firma)
{
    eb_befehl b = {0};

    b.tick = welt->tick;
    b.art = EB_BEFEHL_SZENARIO;
    b.firma = firma;
    return (uint8_t)(eb_welt_befehl(welt, &b) == EB_OK);
}

uint8_t eb_spielstand_neue_welt(eb_welt *welt, const eb_spieldaten *daten, uint8_t firma,
                                uint8_t gegner, uint8_t stufe)
{
    eb_befehl b = {0};
    uint8_t gut = (uint8_t)(eb_welt_anlegen(welt, (uint32_t)sizeof(*welt), STARTWERT, daten) != 0);

    b.art = EB_BEFEHL_GRUENDEN;
    b.firma = firma;
    gut = (uint8_t)(gut && eb_welt_befehl(welt, &b) == EB_OK);
    /* Die übrigen lenkt der Computer, jeder hat einen anderen Charakter */
    b.nummer = stufe;
    for (b.firma = 0; b.firma < EB_MAX_FIRMEN && gegner > 0; b.firma++) {
        if (b.firma != firma) {
            b.wert++;
            gut = (uint8_t)(gut && eb_welt_befehl(welt, &b) == EB_OK);
            gegner--;
        }
    }
    return gut;
}

void eb_spielstand_auto_waehlen(eb_spiel *s)
{
    uint8_t i;

    eb_spielstand_liste_kennen(s);
    s->auto_platz = EB_PLAETZE_HAND;
    for (i = EB_PLAETZE_HAND; i < EB_PLAETZE; i++) {
        /* Leere und unlesbare haben die Nummer 0 und kommen zuerst dran */
        if (s->plaetze[i].folge < s->plaetze[s->auto_platz].folge) {
            s->auto_platz = i;
        }
    }
}

uint8_t eb_spielstand_auto(eb_spiel *s)
{
    /* Eine Pleite darf den letzten brauchbaren Stand nicht ersetzen */
    if (s->kein_spiel || eb_zeitung_pleite(s) || s->ablage == 0 || s->ablage->ohne_auto || s->auto_aus
        || !(traege(s) ? s->geaendert : stand_summe(s) != s->gesichert)) {
        return 1;
    }
    s->auto_fehler = (uint8_t)(eb_spielstand_speichern(s, s->auto_platz) != EB_STAND_OK);
    return (uint8_t)!s->auto_fehler;
}

uint8_t eb_spielstand_sicher(eb_spiel *s)
{
    if (s->kein_spiel) {
        return 1;
    }
    if (s->ablage == 0) {
        return 0;
    }
    return s->ablage->ohne_auto ? (uint8_t)!s->geaendert : eb_spielstand_auto(s);
}
