#include "eb_ausweiche.h"

#include "eb_kreuzung.h"
#include "eb_netz.h"

/* Ein Gleis von einem Knoten zum nächsten */
typedef struct {
    uint16_t ende;
    uint16_t stuecke;
    uint16_t laenge;  /* gerade 5, schräg 7, wie im Netz */
    uint8_t richtung; /* in der man dort ankommt */
} gleis;

static gleis ablaufen(const eb_karte *karte, uint16_t feld, uint8_t richtung)
{
    const uint16_t anfang = feld;
    gleis g;

    g.stuecke = 0;
    g.laenge = 0;
    for (;;) {
        uint8_t weiter;

        feld = eb_netz_schritt(feld, richtung);
        g.stuecke++;
        if (g.laenge < 60000) {
            g.laenge = (uint16_t)(g.laenge + ((richtung & 1) != 0 ? 7 : 5));
        }
        /* Im Kreis herum: Dort liegt kein Knoten */
        if (feld == anfang || eb_netz_feld_ist_knoten(karte, feld)) {
            break;
        }
        weiter = eb_netz_weiter(karte->gleise[feld], richtung);
        if (weiter != 0) {
            richtung = (uint8_t)(weiter - 1);
        } /* sonst geradeaus über eine Kreuzung */
    }
    g.ende = feld;
    g.richtung = richtung;
    return g;
}

/* Kann eine Ausweichstelle hier enden? */
static uint8_t weiche(const eb_karte *karte, uint16_t feld)
{
    uint8_t rest = karte->gleise[feld];

    if (eb_karte_besitzer(karte, feld) == EB_KREUZUNG) {
        return 0;
    }
    rest = (uint8_t)(rest & (rest - 1));
    return (uint8_t)((rest & (rest - 1)) != 0 || eb_karte_bahnhof(karte, feld));
}

uint8_t eb_ausweiche_nebengleis(const eb_karte *karte, uint16_t feld, uint8_t richtung,
                                uint16_t *ende)
{
    gleis eines;
    uint8_t r;

    if (!weiche(karte, feld)) {
        return EB_KEINE_RICHTUNG;
    }
    eines = ablaufen(karte, feld, richtung);
    if (eines.ende == feld || eines.stuecke < EB_NEBENGLEIS_MIN || !weiche(karte, eines.ende)) {
        return EB_KEINE_RICHTUNG;
    }
    for (r = 0; r < 8; r++) {
        gleis anderes;

        if (r == richtung || ((karte->gleise[feld] >> r) & 1) == 0) {
            continue;
        }
        anderes = ablaufen(karte, feld, r);
        if (anderes.ende == eines.ende && anderes.stuecke >= EB_NEBENGLEIS_MIN
            && anderes.laenge / 2 <= eines.laenge && eines.laenge / 2 <= anderes.laenge) {
            *ende = eines.ende;
            return r;
        }
    }
    return EB_KEINE_RICHTUNG;
}

/* Zwei Halteplätze liegen nie direkt nebeneinander */
static uint8_t zu_dicht(const eb_karte *karte, uint16_t feld)
{
    uint8_t r;

    for (r = 0; r < 8; r++) {
        if (((karte->gleise[feld] >> r) & 1) != 0
            && eb_karte_halteplatz(karte, eb_netz_schritt(feld, r))) {
            return 1;
        }
    }
    return 0;
}

uint8_t eb_ausweiche_planen(const eb_welt *welt, uint16_t feld, uint8_t firma,
                            uint16_t felder[EB_MAX_SIGNALE], uint8_t *anzahl)
{
    const eb_karte *karte = &welt->karte;
    uint8_t gefunden = 0;
    uint8_t r, i;

    *anzahl = 0;
    if (eb_kreuzung_fremd(welt, feld, firma)) {
        return EB_FREMDER_BESITZ;
    }
    if (karte->gleise[feld] == 0) {
        return EB_KEIN_GLEIS;
    }
    if (!eb_karte_halteplatz(karte, feld)) {
        felder[(*anzahl)++] = feld;
    }
    for (r = 0; r < 8; r++) {
        uint16_t ende;

        if (((karte->gleise[feld] >> r) & 1) == 0
            || eb_ausweiche_nebengleis(karte, feld, r, &ende) == EB_KEINE_RICHTUNG) {
            continue;
        }
        gefunden = 1;
        /* Beide Gleise führen dorthin, das Signal zählt nur einmal */
        for (i = 0; i < *anzahl && felder[i] != ende; i++) {
        }
        if (i == *anzahl && *anzahl < EB_MAX_SIGNALE && !eb_karte_halteplatz(karte, ende)) {
            felder[(*anzahl)++] = ende;
        }
    }
    if (!gefunden) {
        return eb_karte_halteplatz(karte, feld) ? EB_NICHTS_ZU_TUN : EB_KEIN_NEBENGLEIS;
    }
    if (*anzahl == 0) {
        return EB_NICHTS_ZU_TUN;
    }
    for (i = 0; i < *anzahl; i++) {
        if (zu_dicht(karte, felder[i])) {
            return EB_ZU_DICHT;
        }
    }
    return EB_OK;
}

uint8_t eb_ausweiche_braucht(const eb_karte *karte, uint16_t feld, uint8_t richtung)
{
    gleis g = ablaufen(karte, feld, richtung);
    uint16_t ende;

    if (!eb_netz_feld_ist_knoten(karte, g.ende)) {
        return 0;
    }
    /* Vom einen Ende aus nachsehen, ob es ein Gleis daneben gibt */
    if (eb_ausweiche_nebengleis(karte, g.ende, (uint8_t)((g.richtung + 4) & 7), &ende)
        == EB_KEINE_RICHTUNG) {
        return 0;
    }
    return (uint8_t)(eb_karte_ausweichstelle(karte, g.ende)
                     || eb_karte_ausweichstelle(karte, ende));
}

/* --- Für Computergegner und Werkzeuge --- */

static uint8_t bauen(eb_welt *welt, uint8_t firma, uint8_t art, uint16_t feld, uint8_t richtung,
                     uint8_t laenge, uint8_t folgt)
{
    eb_befehl b = {0};

    b.tick = welt->tick;
    b.firma = firma;
    b.art = art;
    b.x = (uint8_t)(feld & 255);
    b.y = (uint8_t)(feld >> 8);
    b.richtung = richtung;
    b.laenge = laenge;
    b.nummer = folgt;
    return eb_welt_befehl(welt, &b);
}

/* Freies Land ohne teuren Untergrund? */
static uint8_t frei(const eb_karte *karte, uint16_t feld)
{
    const uint8_t art = eb_karte_art(karte, feld);

    return (uint8_t)(karte->besitz[feld] == 0 && karte->gleise[feld] == 0 && art != EB_STADT
                     && art != EB_FLUSS && art != EB_BERG);
}

/* Liegen die Felder des zweiten Gleises frei? Gleich weit weg vom Kartenrand
   wie die Strecke, deshalb reicht hier eb_karte_nachbar. */
static uint8_t platz_daneben(const eb_karte *karte, uint16_t feld, uint8_t hinaus,
                             uint8_t richtung, uint8_t laenge)
{
    uint8_t i;

    feld = eb_karte_nachbar(feld, hinaus);
    for (i = 0; i <= laenge; i++) {
        if (feld == EB_KEIN_FELD || !frei(karte, feld)) {
            return 0;
        }
        feld = eb_karte_nachbar(feld, richtung);
    }
    return 1;
}

uint8_t eb_ausweiche_bauen(eb_welt *welt, uint8_t firma, uint16_t feld, uint8_t richtung)
{
    const eb_karte *karte = &welt->karte;
    const uint8_t strecke =
        (uint8_t)((1U << richtung) | (1U << ((richtung + 4) & 7)));
    /* So viele Felder neben der Strecke. Schräge Stücke sind länger, da reicht
       eines weniger für denselben Zug. */
    const uint8_t stuecke =
        (uint8_t)((richtung & 1) != 0 ? EB_NEBENGLEIS_GEGNER - 1 : EB_NEBENGLEIS_GEGNER);
    /* Gerade geht es schräg hinaus und hinein, neben schrägem Gleis gerade */
    const uint8_t laenge = (uint8_t)((richtung & 1) != 0 ? stuecke - 1 : stuecke - 2);
    uint16_t f = feld;
    uint8_t i, seite;

    for (i = 0; i <= stuecke; i++) {
        const uint8_t gleise = karte->gleise[f];
        const uint8_t rest = (uint8_t)(gleise & (gleise - 1));
        const uint8_t noetig = i == 0 ? (uint8_t)(1U << richtung)
                               : i == stuecke ? (uint8_t)(1U << ((richtung + 4) & 7))
                                                        : strecke;

        if (eb_kreuzung_fremd(welt, f, firma) || eb_karte_halteplatz(karte, f)
            || (gleise & noetig) != noetig || rest == 0 || (rest & (rest - 1)) != 0) {
            return 0;
        }
        if ((i == 0 || i == stuecke) && zu_dicht(karte, f)) {
            return 0;
        }
        f = eb_netz_schritt(f, richtung);
    }
    if (welt->netz.anzahl + 2 > EB_MAX_KNOTEN
        || welt->firmen[firma].kasse < eb_ausweiche_kosten(welt->daten) * 2) {
        return 0;
    }
    for (seite = 1; seite < 8; seite = (uint8_t)(seite + 6)) {
        const uint8_t hinaus = (uint8_t)((richtung + seite) & 7);
        const uint8_t hinein = (uint8_t)((richtung + 8 - seite) & 7);
        uint16_t daneben;

        if (!platz_daneben(karte, feld, hinaus, richtung, laenge)) {
            continue;
        }
        daneben = eb_karte_nachbar(feld, hinaus);
        if (bauen(welt, firma, EB_BEFEHL_GLEIS, feld, hinaus, 1, 0) != EB_OK) {
            continue;
        }
        f = daneben;
        for (i = 0; i < laenge; i++) {
            f = eb_netz_schritt(f, richtung);
        }
        if (bauen(welt, firma, EB_BEFEHL_GLEIS, daneben, richtung, laenge, 1) == EB_OK
            && bauen(welt, firma, EB_BEFEHL_GLEIS, f, hinein, 1, 1) == EB_OK) {
            return (uint8_t)(bauen(welt, firma, EB_BEFEHL_AUSWEICHE, feld, 0, 0, 0) == EB_OK);
        }
        (void)bauen(welt, firma, EB_BEFEHL_RUECKGAENGIG, 0, 0, 0, 0);
    }
    return 0;
}

int32_t eb_ausweiche_kosten(const eb_spieldaten *daten)
{
    return (int32_t)(EB_NEBENGLEIS_GEGNER + 1) * (int32_t)daten->gleis[EB_EBENE]
           + (int32_t)2 * (int32_t)daten->ausweichstelle;
}
