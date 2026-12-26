#include "eb_zug.h"

#include "eb_geld.h"
#include "eb_nachricht.h"
#include "eb_stadt.h"
#include "eb_zugfolge.h"

/* Länge eines Gleisstücks in 1/256 Feld */
#define LAENGE_GERADE 256
#define LAENGE_SCHRAEG 362

#define TEMPO_MINDESTENS 3 /* km/h, damit jeder Zug irgendwann ankommt */

uint8_t eb_zug_tempo(const eb_spieldaten *daten, const eb_lokart *lok, uint16_t last,
                     uint8_t stufen)
{
    /* Bergauf wirkt die Last schwerer. Höchstens 800 * (100 + 15 * 500). */
    const uint32_t schwer =
        (uint32_t)last * ((uint32_t)100 + (uint32_t)stufen * daten->steigung) / 100;
    uint32_t tempo;

    if (schwer <= lok->zugkraft) {
        return lok->tempo;
    }
    tempo = (uint32_t)lok->tempo * lok->zugkraft / schwer;
    return (uint8_t)(tempo < TEMPO_MINDESTENS ? TEMPO_MINDESTENS : tempo);
}

static uint16_t schritt_rechnen(const eb_welt *welt, const eb_zug *zug, uint8_t stufen)
{
    const eb_spieldaten *d = welt->daten;

    return (uint16_t)((uint16_t)eb_zug_tempo(d, &d->lokarten[zug->lokart], zug->last, stufen)
                      * d->tempo_massstab);
}

/* Nach jeder Änderung an Lok oder Last: häufige Fälle vorab ausrechnen */
static void last_geaendert(const eb_welt *welt, eb_zug *zug)
{
    const uint16_t leer = welt->daten->leergewicht;
    uint32_t summe = 0; /* Tonnen * 10000 */
    uint8_t i;

    for (i = 0; i < zug->anzahl_wagen; i++) {
        /* Leer wiegt er schon einen Teil, die Ladung macht den Rest aus */
        const uint16_t anteil =
            (uint16_t)(leer * EB_LADUNG + (uint16_t)(100 - leer) * zug->ladung[i]);

        summe += (uint32_t)anteil * welt->daten->waren[zug->wagen[i]].gewicht;
    }
    zug->last = (uint16_t)((summe + 5000) / 10000);
    zug->schritt_eben = schritt_rechnen(welt, zug, 0);
    zug->schritt_stufe = schritt_rechnen(welt, zug, 1);
}

/* --- Laden --- */

/* Liefert alles ab, was die Stadt braucht und was nicht von hier kommt */
static void entladen(eb_welt *welt, eb_zug *zug)
{
    const uint8_t stadt = welt->bahnhoefe[zug->halte[zug->halt]].stadt;
    int32_t erloes = 0;
    uint8_t i;

    if (stadt == EB_KEINE_STADT) {
        return;
    }
    for (i = 0; i < zug->anzahl_wagen; i++) {
        const uint8_t ware = zug->wagen[i];
        const uint8_t menge = zug->ladung[i];
        const uint16_t preis = welt->staedte[stadt].preis[ware]; /* vor der Lieferung */

        if (menge > 0 && zug->herkunft[i] != stadt && eb_stadt_liefern(welt, stadt, ware, menge)) {
            erloes += eb_geld_erloes(welt, ware, menge, zug->herkunft[i], stadt,
                                     (uint16_t)(eb_welt_heute(welt) - zug->ladetag[i]), preis);
            zug->ladung[i] = 0;
        }
    }
    zug->einnahmen += erloes;
    eb_geld_buchen(&welt->firmen[zug->besitzer - 1], EB_POSTEN_ERLOES, erloes);
}

/* Füllt leere Wagen aus dem Angebot der Stadt. Angebrochene Ladungen aus
   derselben Stadt werden aufgefüllt. */
static void beladen(eb_welt *welt, eb_zug *zug, uint8_t bahnhof)
{
    const uint8_t stadt = welt->bahnhoefe[bahnhof].stadt;
    uint8_t i;

    if (stadt != EB_KEINE_STADT) {
        for (i = 0; i < zug->anzahl_wagen; i++) {
            if (zug->ladung[i] == 0 || zug->herkunft[i] == stadt) {
                if (zug->ladung[i] == 0) {
                    zug->ladetag[i] = eb_welt_heute(welt);
                }
                zug->ladung[i] = (uint8_t)(zug->ladung[i]
                                           + eb_stadt_abholen(welt, stadt, zug->wagen[i],
                                                              (uint8_t)(EB_LADUNG - zug->ladung[i])));
                zug->herkunft[i] = stadt;
            }
        }
    }
    eb_nachricht_mitnehmen(welt, zug, stadt);
    last_geaendert(welt, zug);
}

/* --- Fahren --- */

/* Weg je Tick auf einem Gleisstück von hier nach dort. Höhe steht in den oberen
   vier Bits. Brücken sind eben. inline: Ohne das ruft GCC sie auf dem 68000 über
   einen Zeiger auf, das kostet 2 ms je Tick. */
static inline uint16_t schritt_auf(const eb_welt *welt, const eb_zug *zug, uint8_t hier,
                                   uint8_t dort)
{
    uint8_t stufen;

    if ((dort & 0xF0) <= (hier & 0xF0) || (hier & 7) == EB_FLUSS || (dort & 7) == EB_FLUSS) {
        return zug->schritt_eben;
    }
    stufen = (uint8_t)((dort >> 4) - (hier >> 4));
    return stufen == 1 ? zug->schritt_stufe : schritt_rechnen(welt, zug, stufen);
}

/* Bereitet das Gleisstück vom aktuellen Feld in die Richtung vor */
static inline void stueck_beginnen(const eb_welt *welt, eb_zug *zug, uint8_t richtung)
{
    const eb_karte *karte = &welt->karte;

    zug->richtung = richtung;
    zug->naechstes = eb_netz_schritt(zug->feld, richtung);
    zug->laenge = (richtung & 1) != 0 ? LAENGE_SCHRAEG : LAENGE_GERADE;
    zug->schritt =
        schritt_auf(welt, zug, karte->gelaende[zug->feld], karte->gelaende[zug->naechstes]);
}

/* Gibt die Felder des Weges wieder frei, der in Richtung ab beginnt */
static void weg_zuruecknehmen(eb_karte *karte, uint16_t feld, uint8_t ab, uint16_t bis)
{
    feld = eb_netz_schritt(feld, ab);
    while (feld != bis) {
        const uint8_t richtung = eb_karte_wegrichtung(karte, feld);

        eb_karte_freigeben(karte, feld);
        feld = eb_netz_schritt(feld, richtung);
    }
}

#define FOLGT 9

/* Belegt, dazu die Richtung, wie eb_karte_belegen */
static const uint8_t wegbits[8] = {0x08, 0x28, 0x48, 0x68, 0x88, 0xA8, 0xC8, 0xE8};

/* Belegt den Weg bis zum nächsten Halteplatz. Ergebnis 0: Ein Feld gehört
   schon einem anderen Zug, dann bleibt alles, wie es war. Sonst die Richtung + 1,
   in der er dort ankommt, oder FOLGT hinter einem anderen Zug. */
static uint8_t weg_belegen(eb_welt *welt, eb_zug *zug, uint8_t ab, uint8_t bahnhof, uint16_t ziel)
{
    eb_karte *karte = &welt->karte;
    const uint16_t anfang = eb_netz_schritt(zug->feld, ab);
    /* Zeiger statt Feldnummern: Der 68000 rechnet sonst je Feld viermal eine
       Adresse aus. Gleise führen nie aus der Karte. */
    uint8_t *besitz = &karte->besitz[anfang];
    const uint8_t *gelaende = &karte->gelaende[anfang];
    const uint8_t *gleise = &karte->gleise[anfang];
    uint16_t richtung = ab;
    int16_t versatz = eb_netz_sprung[ab];
    uint8_t hier = *besitz;

    for (;;) {
        const uint8_t gerade = eb_netz_gerade[richtung];
        const uint8_t bits = wegbits[richtung];
        uint16_t weiter;

        /* Auf gerader Strecke ändert sich von Feld zu Feld nichts */
        while (*gleise == gerade && (hier & (EB_BIT_BAHNHOF | EB_BIT_BELEGT)) == 0
               && (*gelaende & EB_BIT_AUSWEICHSTELLE) == 0) {
            *besitz = (uint8_t)((hier & EB_BIT_BESITZER) | bits);
            besitz += versatz;
            gelaende += versatz;
            gleise += versatz;
            hier = *besitz;
        }
        if ((hier & EB_BIT_BAHNHOF) != 0 || (*gelaende & EB_BIT_AUSWEICHSTELLE) != 0) {
            break;
        }
        weiter = eb_netz_bitrichtung[*gleise & eb_netz_ohne[richtung]];
        if ((hier & EB_BIT_BELEGT) != 0) {
            const uint16_t feld = (uint16_t)(besitz - karte->besitz);

            if (eb_karte_leitung(karte, zug->feld)
                && eb_zugfolge_beginnen(welt, zug, ab, feld, (uint8_t)richtung, bahnhof, ziel)) {
                return FOLGT;
            }
            weg_zuruecknehmen(karte, zug->feld, ab, feld);
            return 0;
        }
        richtung = weiter != 0 ? (uint16_t)(weiter - 1)
                               : eb_netz_abzweig(&welt->netz, karte,
                                                 (uint16_t)(besitz - karte->besitz),
                                                 (uint8_t)richtung, bahnhof, ziel);
        *besitz = (uint8_t)((hier & EB_BIT_BESITZER) | wegbits[richtung]);
        versatz = eb_netz_sprung[richtung];
        besitz += versatz;
        gelaende += versatz;
        gleise += versatz;
        hier = *besitz;
    }
    zug->bis = (uint16_t)(besitz - karte->besitz);
    return (uint8_t)(richtung + 1);
}

/* --- Ausweichstellen ---

   Belegt ist immer nur das Gleis vor der Lok. An der Weiche einer Ausweichstelle
   reicht das nicht: Ein Zug darf dort erst los, wenn auch der letzte Wagen des
   anderen vorbei ist. Und er fährt gar nicht erst los, wenn er unterwegs so stehen
   bliebe, dass seine Wagen die Strecke versperren.

   Beides sind Bitten, keine Verbote: Nach GEDULD Tagen fährt er trotzdem. Sonst
   könnten sich Züge im Kreis gegenseitig aussperren. */
#define GEDULD 5
#define VORAUS 6 /* so viele Abschnitte weit sieht er höchstens */

/* Platz, den ein Zug braucht, in 1/256 Feld. Gezeichnet ist jeder Wagen 144 lang,
   der Rest sind Lok und Abstand zu den Weichen (siehe ABZUG in eb_spiel.c). */
#define ZUGLAENGE(wagen) (144 * (wagen) + 370)

/* Beides je Anzahl der Wagen, damit der 68000 unterwegs nicht multipliziert */
#define JE_WAGEN(f) {f(0), f(1), f(2), f(3), f(4), f(5), f(6), f(7), f(8)}
#define ALS_KANTE(wagen) ((ZUGLAENGE(wagen) + 50) / 51) /* wie eb_kante.laenge, 256 / 5 = 51 */
#define ALS_FELDER(wagen) ((ZUGLAENGE(wagen) + 255) / 256)
static const uint8_t als_kante[EB_MAX_WAGEN + 1] = JE_WAGEN(ALS_KANTE);
static const uint8_t als_felder[EB_MAX_WAGEN + 1] = JE_WAGEN(ALS_FELDER);

/* Züge, deren Wagen noch an einer Weiche hängen, stehen in kurzen Listen, je
   Weiche und Richtung immer in derselben. So muss niemand alle Züge absuchen. */
static uint8_t liste_von(uint16_t weiche, uint8_t her)
{
    return (uint8_t)((weiche ^ (weiche >> 6) ^ (uint16_t)(her << 3)) & (EB_WAGEN_LISTEN - 1));
}

void eb_zug_anhaengen(eb_welt *welt, uint8_t nummer)
{
    const eb_zug *zug = &welt->zuege[nummer];
    uint8_t *anfang = &welt->wagen_liste[liste_von(zug->weiche, zug->weiche_her)];

    welt->wagen_weiter[nummer] = *anfang;
    *anfang = (uint8_t)(nummer + 1);
}

void eb_zug_abhaengen(eb_welt *welt, uint8_t nummer)
{
    eb_zug *zug = &welt->zuege[nummer];
    uint8_t *stelle = &welt->wagen_liste[liste_von(zug->weiche, zug->weiche_her)];

    while (*stelle != 0) {
        if (*stelle == nummer + 1) {
            *stelle = welt->wagen_weiter[nummer];
            break;
        }
        stelle = &welt->wagen_weiter[*stelle - 1];
    }
    zug->schwanz = 0;
}

/* Kommt der Zug an der Weiche einer Ausweichstelle an, hängen seine Wagen noch
   auf dem Gleis davor */
static void weiche_erreicht(eb_welt *welt, eb_zug *zug, uint8_t nummer)
{
    const uint16_t feld = zug->feld;
    uint8_t rest;

    if (zug->schwanz != 0) {
        eb_zug_abhaengen(welt, nummer);
    }
    if (!eb_karte_ausweichstelle(&welt->karte, feld)) {
        return;
    }
    rest = welt->karte.gleise[feld];
    rest = (uint8_t)(rest & (rest - 1));
    if ((rest & (rest - 1)) != 0) {
        const uint8_t her = (uint8_t)((zug->richtung + 4) & 7);
        uint8_t *anfang = &welt->wagen_liste[liste_von(feld, her)];

        zug->schwanz = als_felder[zug->anzahl_wagen];
        zug->weiche_her = her;
        zug->weiche = feld;
        welt->wagen_weiter[nummer] = *anfang; /* wie eb_zug_anhaengen */
        *anfang = (uint8_t)(nummer + 1);
    }
}

/* Steht an dieser Weiche ein Zug, dessen Wagen auf dem Gleis in dieser Richtung
   hängen? Mit faehrt zählt auch einer, der schon weiterfährt. */
static uint8_t wagen_im_weg(const eb_welt *welt, const eb_zug *zug, uint16_t weiche, uint8_t her,
                            uint8_t faehrt)
{
    uint8_t nummer = welt->wagen_liste[liste_von(weiche, her)];

    while (nummer != 0) {
        const eb_zug *z = &welt->zuege[nummer - 1];

        if (z->weiche == weiche && z->weiche_her == her && z != zug
            && (faehrt || z->zustand != EB_ZUG_FAEHRT)) {
            return 1;
        }
        nummer = welt->wagen_weiter[nummer - 1];
    }
    return 0;
}

/* Fährt auf dem Gleis vom Knoten in dieser Richtung ein Zug? Es führt ohne
   Weiche zu einem Halteplatz. */
static uint8_t gleis_belegt(eb_welt *welt, uint16_t knoten, uint8_t richtung)
{
    const eb_karte *karte = &welt->karte;
    eb_netz *netz = &welt->netz;
    const uint8_t bit = (uint8_t)(1U << richtung);
    const uint8_t *besitz, *gelaende, *gleise;
    uint16_t feld;

    if ((netz->belegt[knoten] & bit) == 0) {
        return 0;
    }
    feld = eb_netz_schritt(netz->feld[knoten], richtung);
    besitz = &karte->besitz[feld];
    gelaende = &karte->gelaende[feld];
    gleise = &karte->gleise[feld];
    for (;;) {
        const uint8_t gerade = eb_netz_gerade[richtung];
        int16_t versatz = eb_netz_sprung[richtung];
        uint8_t weiter;

        while (*gleise == gerade && (*besitz & (EB_BIT_BAHNHOF | EB_BIT_BELEGT)) == 0
               && (*gelaende & EB_BIT_AUSWEICHSTELLE) == 0) {
            besitz += versatz;
            gelaende += versatz;
            gleise += versatz;
        }
        if ((*besitz & EB_BIT_BAHNHOF) != 0 || (*gelaende & EB_BIT_AUSWEICHSTELLE) != 0) {
            break;
        }
        if ((*besitz & EB_BIT_BELEGT) != 0) {
            return 1;
        }
        weiter = eb_netz_weiter(*gleise, richtung);
        if (weiter != 0) { /* sonst geradeaus über eine Kreuzung */
            richtung = (uint8_t)(weiter - 1);
        }
        versatz = eb_netz_sprung[richtung];
        besitz += versatz;
        gelaende += versatz;
        gleise += versatz;
    }
    netz->belegt[knoten] = (uint8_t)(netz->belegt[knoten] & ~bit);
    return 0;
}

/* Hat der Zug zwischen den Weichen dieser Ausweichstelle ganz Platz? */
static inline uint8_t passt(const eb_zug *zug, const eb_kante *kante)
{
    return (uint8_t)(kante->laenge >= als_kante[zug->anzahl_wagen]);
}

/* Der Zug käme über einen Abschnitt an diesem Halteplatz an, die Weiche einer
   Ausweichstelle. Stünde er dort oder dahinter im Weg? einfach: Bis dorthin liegt
   nur ein Gleis. Sieht einen Abschnitt nach dem anderen an, bis zu einem, in dem er
   ganz Platz hat. */
static uint8_t weg_versperrt(eb_welt *welt, const eb_zug *zug, uint16_t knoten, uint8_t einfach,
                             uint8_t bahnhof, uint16_t ziel)
{
    const eb_karte *karte = &welt->karte;
    const eb_netz *netz = &welt->netz;
    uint8_t i;

    for (i = 0; i < VORAUS; i++) {
        const uint8_t weiter = eb_netz_weg(netz, knoten, bahnhof);
        const eb_kante *kante;
        uint16_t dort, feld;

        if (weiter == EB_KEINE_RICHTUNG) {
            return 0;
        }
        kante = eb_netz_kante(netz, knoten, weiter);
        dort = eb_kante_knoten(kante);
        feld = netz->feld[dort];
        if ((einfach && !eb_kante_zweigleisig(kante)) || !eb_karte_halteplatz(karte, feld)) {
            return 0; /* Dort ist keine Ausweichstelle */
        }
        if (wagen_im_weg(welt, zug, feld, eb_kante_zurueck(kante), 0)
            || gleis_belegt(welt, knoten, weiter)) {
            return 1;
        }
        einfach = (uint8_t)!eb_kante_zweigleisig(kante);
        if (feld == ziel || eb_karte_bahnhof(karte, feld) || (!einfach && passt(zug, kante))) {
            return 0;
        }
        knoten = dort;
    }
    return 0;
}

/* Entscheidet auf einem Halteplatz, wie es weitergeht */
static void weiterfahren(eb_welt *welt, eb_zug *zug)
{
    eb_netz *netz = &welt->netz;
    const uint16_t hier = zug->feld;
    uint16_t ziel;
    uint16_t knoten, dort, dort_feld;
    const eb_kante *kante;
    uint8_t bahnhof, richtung, an, direkt, frei;

    zug->bis = hier;
    if (zug->anzahl_halte == 0) {
        zug->zustand = EB_ZUG_STEHT;
        return;
    }
    bahnhof = zug->halte[zug->halt];
    ziel = welt->bahnhoefe[bahnhof].feld;
    if (hier == ziel) {
        zug->zustand = EB_ZUG_HAELT;
        zug->warten = (uint16_t)(welt->daten->aufenthalt * EB_TICKS_PRO_TAG);
        entladen(welt, zug);
        eb_nachricht_abliefern(welt, zug, welt->bahnhoefe[bahnhof].stadt);
        return;
    }
    eb_netz_vorbereiten(netz, &welt->karte, bahnhof, ziel);
    knoten = zug->knoten;
    if (knoten >= netz->anzahl || netz->feld[knoten] != hier) {
        knoten = eb_netz_knoten(netz, hier);
        zug->knoten = knoten;
    }
    richtung = eb_netz_weg(netz, knoten, bahnhof);
    if (richtung == EB_KEINE_RICHTUNG) {
        zug->zustand = EB_ZUG_OHNE_WEG;
        return;
    }
    kante = eb_netz_kante(netz, knoten, richtung);
    dort = eb_kante_knoten(kante);
    dort_feld = netz->feld[dort];
    direkt = (uint8_t)(eb_karte_halteplatz(&welt->karte, dort_feld) != 0);
    frei = (uint8_t)(zug->warten >= GEDULD);
    /* Erst alles andere, auf der Karte belegen dauert länger. Hat er auf dem rechten
       Gleis Platz, muss dort nur niemand stehen. */
    if (!frei
        && (eb_kante_zweigleisig(kante) && passt(zug, kante)
                ? wagen_im_weg(welt, zug, dort_feld, eb_kante_zurueck(kante), 0)
                : (wagen_im_weg(welt, zug, hier, richtung, 1)
                   || (direkt && dort_feld != ziel
                       && eb_karte_ausweichstelle(&welt->karte, dort_feld)
                       && weg_versperrt(welt, zug, dort, (uint8_t)!eb_kante_zweigleisig(kante),
                                        bahnhof, ziel))))) {
        zug->warten++;
        zug->zustand = EB_ZUG_WARTET;
        return;
    }
    an = weg_belegen(welt, zug, richtung, bahnhof, ziel);
    if (an == 0) {
        zug->zustand = EB_ZUG_WARTET;
        return;
    }
    if (an != FOLGT) {
        if (!direkt) {
            /* Über eine Weiche ohne Signal: Erst jetzt steht fest, wohin */
            dort = eb_netz_knoten(netz, zug->bis);
            if (!frei && zug->bis != ziel && eb_karte_ausweichstelle(&welt->karte, zug->bis)
                && weg_versperrt(welt, zug, dort, 1, bahnhof, ziel)) {
                weg_zuruecknehmen(&welt->karte, hier, richtung, zug->bis);
                zug->bis = hier;
                zug->warten++;
                zug->zustand = EB_ZUG_WARTET;
                return;
            }
        }
        zug->knoten = dort;
        netz->belegt[knoten] |= (uint8_t)(1U << richtung);
        netz->belegt[dort] |= (uint8_t)(1U << ((an + 3) & 7));
    }
    zug->warten = 0;
    zug->zustand = EB_ZUG_FAEHRT;
    zug->weg = 0;
    zug->belegt = 0;
    stueck_beginnen(welt, zug, richtung);
}

/* Mit einem anderen Zug im selben Abschnitt, siehe eb_zugfolge.h */
static void fahren_folge(eb_welt *welt, eb_zug *zug, uint8_t nummer)
{
    if (zug->weg == 0 && eb_zugfolge_zu_dicht(welt, zug)) {
        return; /* zu dicht, er wartet auf der Strecke */
    }
    zug->weg = (uint16_t)(zug->weg + zug->schritt);
    while (zug->weg >= zug->laenge) {
        zug->weg = (uint16_t)(zug->weg - zug->laenge);
        eb_zugfolge_weiter(welt, zug);
        zug->feld = zug->naechstes;
        if (zug->schwanz != 0) {
            zug->schwanz--;
            if (zug->schwanz == 0) {
                eb_zug_abhaengen(welt, nummer);
            }
        }
        if (zug->feld == zug->bis) {
            zug->weg = 0;
            weiche_erreicht(welt, zug, nummer);
            eb_zugfolge_beenden(welt, zug);
            weiterfahren(welt, zug);
            return;
        }
        zug->belegt = 1;
        stueck_beginnen(welt, zug, eb_karte_wegrichtung(&welt->karte, zug->feld));
        if (eb_zugfolge_zu_dicht(welt, zug)) {
            zug->weg = 0;
            return;
        }
    }
}

/* Der häufige Fall, allein im Abschnitt. Rechnet dasselbe, aber merkt sich
   unterwegs alles in eigenen Variablen: Das spart auf dem 68000 viel Zeit. */
static void fahren(eb_welt *welt, eb_zug *zug, uint8_t nummer)
{
    eb_karte *karte = &welt->karte;
    uint16_t weg = (uint16_t)(zug->weg + zug->schritt);
    uint16_t laenge = zug->laenge;
    uint16_t feld, naechstes;
    uint8_t *besitz;
    const uint8_t *gelaende;
    int16_t versatz;
    uint8_t richtung = zug->richtung;

    if (weg < laenge) {
        zug->weg = weg;
        return;
    }
    feld = zug->feld;
    if (zug->belegt) {
        eb_karte_freigeben(karte, feld);
    }
    naechstes = zug->naechstes;
    besitz = &karte->besitz[naechstes];
    for (;;) {
        weg = (uint16_t)(weg - laenge);
        feld = naechstes;
        if (zug->schwanz != 0) {
            zug->schwanz--;
            if (zug->schwanz == 0) {
                eb_zug_abhaengen(welt, nummer);
            }
        }
        if (feld == zug->bis) {
            zug->feld = feld;
            zug->weg = 0;
            zug->richtung = richtung;
            weiche_erreicht(welt, zug, nummer);
            weiterfahren(welt, zug);
            return;
        }
        richtung = (uint8_t)(*besitz >> 5);
        laenge = (richtung & 1) != 0 ? LAENGE_SCHRAEG : LAENGE_GERADE;
        versatz = eb_netz_sprung[richtung];
        naechstes = (uint16_t)(feld + (uint16_t)versatz);
        if (weg < laenge) {
            break;
        }
        *besitz = (uint8_t)(*besitz & (EB_BIT_BESITZER | EB_BIT_BAHNHOF)); /* freigeben */
        besitz += versatz;
    }
    gelaende = &karte->gelaende[feld];
    zug->belegt = 1;
    zug->feld = feld;
    zug->naechstes = naechstes;
    zug->laenge = laenge;
    zug->weg = weg;
    zug->richtung = richtung;
    zug->schritt = schritt_auf(welt, zug, *gelaende, gelaende[versatz]);
}

void eb_zug_tick(eb_welt *welt)
{
    eb_zug *zug = welt->zuege;
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++, zug++) {
        if (zug->besitzer == 0) {
            continue;
        }
        switch (zug->zustand) {
        case EB_ZUG_FAEHRT:
            if ((uint8_t)(zug->vorn | zug->hinten) != 0) {
                fahren_folge(welt, zug, i);
            } else {
                fahren(welt, zug, i);
            }
            break;
        case EB_ZUG_HAELT:
            zug->warten--;
            if (zug->warten == 0) {
                beladen(welt, zug, zug->halte[zug->halt]);
                zug->halt++;
                if (zug->halt >= zug->anzahl_halte) {
                    zug->halt = 0;
                }
                weiterfahren(welt, zug);
            }
            break;
        case EB_ZUG_WARTET:
        case EB_ZUG_OHNE_WEG:
            /* Einmal am Tag nachsehen, je Zug zu einer anderen Tageszeit. Wer an
               einer Ausweichstelle wartet, jeden zweiten Tag: Das ist mehr Arbeit. */
            if ((((uint8_t)welt->tick + i) & (zug->warten != 0 ? 7 : 3)) == 0) {
                weiterfahren(welt, zug);
            }
            break;
        default:
            break;
        }
    }
}

/* --- Befehle --- */

uint8_t eb_zug_am_halteplatz(const eb_welt *welt, uint16_t feld)
{
    uint8_t i;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *zug = &welt->zuege[i];

        if (zug->besitzer != 0 && (zug->feld == feld || zug->bis == feld)) {
            return 1;
        }
    }
    return 0;
}

uint8_t eb_zug_faehrt_an(const eb_welt *welt, uint8_t bahnhof)
{
    uint8_t i, k;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *zug = &welt->zuege[i];

        for (k = 0; zug->besitzer != 0 && k < zug->anzahl_halte; k++) {
            if (zug->halte[k] == bahnhof) {
                return 1;
            }
        }
    }
    return 0;
}

uint8_t eb_zug_hoechstens(const eb_welt *welt, uint8_t firma)
{
    uint8_t rest = EB_MAX_ZUEGE;
    uint8_t i;

    if (firma != 0) {
        return (uint8_t)welt->daten->stufen[welt->stufe[firma]].zuege;
    }
    for (i = 1; i < EB_MAX_FIRMEN; i++) {
        rest = (uint8_t)(rest - (welt->firmen[i].aktiv ? eb_zug_hoechstens(welt, i) : 0));
    }
    return rest;
}

static uint8_t kaufen_planen(const eb_welt *welt, const eb_befehl *b, int32_t *kosten)
{
    const eb_lokart *lok;
    uint16_t feld;
    uint8_t frei = 0;
    uint8_t eigene = 0;
    uint8_t i;

    if (b->wert >= welt->daten->anzahl_lokarten) {
        return EB_FALSCHER_WERT;
    }
    lok = &welt->daten->lokarten[b->wert];
    if (welt->datum.jahr < lok->ab_jahr || welt->datum.jahr > lok->bis_jahr) {
        return EB_NICHT_IM_ANGEBOT;
    }
    if (b->y >= EB_KARTE_HOEHE) {
        return EB_AUSSERHALB;
    }
    feld = eb_karte_feld(b->x, b->y);
    if (!eb_karte_bahnhof(&welt->karte, feld)) {
        return EB_KEIN_BAHNHOF;
    }
    if (eb_karte_besitzer(&welt->karte, feld) != b->firma + 1) {
        return EB_FREMDER_BESITZ;
    }
    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        frei = (uint8_t)(frei + (welt->zuege[i].besitzer == 0));
        eigene = (uint8_t)(eigene + (welt->zuege[i].besitzer == b->firma + 1));
    }
    if (frei == 0 || eigene >= eb_zug_hoechstens(welt, b->firma)) {
        return EB_ZU_VIELE_ZUEGE;
    }
    *kosten = lok->preis;
    return EB_OK;
}

/* Steht der Zug in einem Bahnhof? */
static uint8_t im_bahnhof(const eb_welt *welt, const eb_zug *zug)
{
    return (uint8_t)(zug->zustand != EB_ZUG_FAEHRT && eb_karte_bahnhof(&welt->karte, zug->feld));
}

/* Neue Wagen kosten Geld. Vorhandene Wagen derselben Ware bleiben am Zug. */
static uint8_t wagen_planen(const eb_welt *welt, const eb_zug *zug, const eb_befehl *b,
                            int32_t *kosten)
{
    uint8_t vorhanden[EB_MAX_WAREN];
    uint8_t i;

    if (b->anzahl > EB_MAX_WAGEN) {
        return EB_FALSCHER_WERT;
    }
    if (!im_bahnhof(welt, zug)) {
        return EB_ZUG_UNTERWEGS;
    }
    for (i = 0; i < EB_MAX_WAREN; i++) {
        vorhanden[i] = 0;
    }
    for (i = 0; i < zug->anzahl_wagen; i++) {
        vorhanden[zug->wagen[i]]++;
    }
    for (i = 0; i < b->anzahl; i++) {
        const uint8_t ware = b->liste[i];

        if (ware >= welt->daten->anzahl_waren) {
            return EB_FALSCHER_WERT;
        }
        if (vorhanden[ware] > 0) {
            vorhanden[ware]--;
        } else {
            *kosten += welt->daten->waren[ware].wagenpreis;
        }
    }
    return EB_OK;
}

/* Leer (Zug bleibt stehen) oder mindestens zwei Halte, nie zweimal
   hintereinander derselbe, auch nicht vom letzten zum ersten */
static uint8_t fahrplan_planen(const eb_welt *welt, const eb_befehl *b)
{
    uint8_t i;

    if (b->anzahl == 1 || b->anzahl > EB_MAX_HALTE) {
        return EB_FALSCHER_FAHRPLAN;
    }
    for (i = 0; i < b->anzahl; i++) {
        const uint8_t bahnhof = b->liste[i];
        const uint8_t davor = b->liste[i == 0 ? b->anzahl - 1 : i - 1];

        if (bahnhof >= EB_MAX_BAHNHOEFE || bahnhof == davor
            || welt->bahnhoefe[bahnhof].besitzer != b->firma + 1) {
            return EB_FALSCHER_FAHRPLAN;
        }
    }
    return EB_OK;
}

static uint8_t verkaufen_planen(const eb_welt *welt, const eb_zug *zug, int32_t *kosten)
{
    if (!im_bahnhof(welt, zug)) {
        return EB_ZUG_UNTERWEGS;
    }
    *kosten = -eb_geld_zugwert(welt, zug);
    return EB_OK;
}

uint8_t eb_zug_planen(const eb_welt *welt, const eb_befehl *befehl, int32_t *kosten)
{
    const eb_zug *zug;

    *kosten = 0;
    if (befehl->art == EB_BEFEHL_ZUG_KAUFEN) {
        return kaufen_planen(welt, befehl, kosten);
    }
    if (befehl->art > EB_BEFEHL_ZUG_VERKAUFEN) {
        return EB_UNBEKANNTER_BEFEHL;
    }
    if (befehl->nummer >= EB_MAX_ZUEGE
        || welt->zuege[befehl->nummer].besitzer != befehl->firma + 1) {
        return EB_KEIN_ZUG;
    }
    zug = &welt->zuege[befehl->nummer];
    switch (befehl->art) {
    case EB_BEFEHL_ZUG_WAGEN:
        return wagen_planen(welt, zug, befehl, kosten);
    case EB_BEFEHL_ZUG_FAHRPLAN:
        return fahrplan_planen(welt, befehl);
    case EB_BEFEHL_ZUG_VERKAUFEN:
        return verkaufen_planen(welt, zug, kosten);
    default:
        return EB_UNBEKANNTER_BEFEHL;
    }
}

void eb_zug_leeren(eb_zug *zug)
{
    uint8_t i;

    zug->einnahmen = 0;
    zug->kosten = 0;
    zug->gewinn_vorjahr = 0;
    zug->feld = 0;
    zug->naechstes = 0;
    zug->bis = 0;
    zug->weg = 0;
    zug->laenge = 0;
    zug->schritt = 0;
    zug->schritt_eben = 0;
    zug->schritt_stufe = 0;
    zug->last = 0;
    zug->warten = 0;
    zug->kaufjahr = 0;
    zug->besitzer = 0;
    zug->lokart = 0;
    zug->zustand = EB_ZUG_STEHT;
    zug->richtung = 0;
    zug->belegt = 0;
    zug->vorn = 0;
    zug->hinten = 0;
    zug->abstand = 0;
    zug->halt = 0;
    zug->anzahl_halte = 0;
    zug->anzahl_wagen = 0;
    for (i = 0; i < EB_MAX_HALTE; i++) {
        zug->halte[i] = 0;
    }
    for (i = 0; i < EB_MAX_WAGEN; i++) {
        zug->wagen[i] = 0;
        zug->ladung[i] = 0;
        zug->herkunft[i] = 0;
        zug->ladetag[i] = 0;
    }
    zug->schwanz = 0;
    zug->weiche_her = 0;
    zug->weiche = 0;
    zug->nachricht_stadt = EB_KEINE_STADT;
    zug->nachricht.tag = 0;
    for (i = 0; i < EB_MAX_WAREN; i++) {
        zug->nachricht.preis[i] = 0;
    }
}

static void kaufen(eb_welt *welt, const eb_befehl *b)
{
    eb_zug *zug = welt->zuege;

    while (zug->besitzer != 0) {
        zug++;
    }
    zug->besitzer = (uint8_t)(b->firma + 1);
    zug->lokart = b->wert;
    zug->kaufjahr = welt->datum.jahr;
    zug->feld = eb_karte_feld(b->x, b->y);
    zug->bis = zug->feld;
    last_geaendert(welt, zug);
}

void eb_zug_ausfuehren(eb_welt *welt, const eb_befehl *befehl)
{
    eb_zug *zug;
    uint8_t i;

    if (befehl->art == EB_BEFEHL_ZUG_KAUFEN) {
        kaufen(welt, befehl);
        return;
    }
    zug = &welt->zuege[befehl->nummer];
    switch (befehl->art) {
    case EB_BEFEHL_ZUG_WAGEN:
        for (i = 0; i < EB_MAX_WAGEN; i++) {
            zug->wagen[i] = i < befehl->anzahl ? befehl->liste[i] : 0;
            zug->ladung[i] = 0; /* Ladung geht beim Umstellen verloren */
            zug->herkunft[i] = 0;
            zug->ladetag[i] = 0;
        }
        zug->anzahl_wagen = befehl->anzahl;
        last_geaendert(welt, zug);
        break;
    case EB_BEFEHL_ZUG_FAHRPLAN:
        for (i = 0; i < EB_MAX_HALTE; i++) {
            zug->halte[i] = i < befehl->anzahl ? befehl->liste[i] : 0;
        }
        zug->anzahl_halte = befehl->anzahl;
        zug->halt = 0;
        /* Ein fahrender Zug fährt noch bis zum nächsten Halteplatz */
        if (zug->zustand != EB_ZUG_FAEHRT) {
            if (befehl->anzahl > 0 && im_bahnhof(welt, zug)) {
                beladen(welt, zug, eb_welt_bahnhof(welt, zug->feld));
            }
            weiterfahren(welt, zug);
        }
        break;
    case EB_BEFEHL_ZUG_VERKAUFEN:
        if (zug->schwanz != 0) {
            eb_zug_abhaengen(welt, befehl->nummer);
        }
        eb_zug_leeren(zug);
        break;
    default:
        break;
    }
}
