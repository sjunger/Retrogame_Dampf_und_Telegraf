#include "eb_bauplan.h"

#include "eb_kreuzung.h"

static void leeren(eb_bauplan *plan)
{
    plan->kosten = 0;
    plan->anzahl = 0;
    plan->ergebnis = EB_OK;
}

/* Hängt einen Befehl an und prüft ihn. Teile, die schon erledigt sind, fallen weg. */
static void anhaengen(eb_bauplan *plan, const eb_welt *welt, eb_befehl b)
{
    int32_t kosten;
    uint8_t ergebnis;

    if (plan->ergebnis != EB_OK && plan->ergebnis != EB_ZU_WENIG_GELD) {
        return;
    }
    b.nummer = (uint8_t)(plan->anzahl > 0); /* gehört zum selben Auftrag */
    ergebnis = eb_welt_vorschau(welt, &b, &kosten);
    if (ergebnis == EB_NICHTS_ZU_TUN || plan->anzahl >= EB_PLAN_BEFEHLE) {
        return;
    }
    plan->befehle[plan->anzahl++] = b;
    plan->kosten += kosten;
    if (ergebnis != EB_OK) {
        plan->ergebnis = ergebnis;
    }
    if (ergebnis != EB_OK && ergebnis != EB_ZU_WENIG_GELD) {
        plan->kosten = 0;
    }
}

static eb_befehl befehl(const eb_welt *welt, uint8_t firma, uint8_t art, eb_ort ort)
{
    eb_befehl b = {0};

    b.tick = welt->tick;
    b.firma = firma;
    b.art = art;
    b.x = ort.x;
    b.y = ort.y;
    return b;
}

static uint8_t betrag(uint8_t a, uint8_t b)
{
    return (uint8_t)(a > b ? a - b : b - a);
}

/* Weg von a nach b in zwei Stücken, eines schräg und eines gerade */
static void weg_planen(eb_bauplan *plan, const eb_welt *welt, uint8_t firma, uint8_t art,
                       eb_ort a, eb_ort b, uint8_t schraeg_zuerst)
{
    const uint8_t dx = betrag(a.x, b.x);
    const uint8_t dy = betrag(a.y, b.y);
    const uint8_t schraeg = dx < dy ? dx : dy;
    const uint8_t gerade = (uint8_t)(dx < dy ? dy - dx : dx - dy);
    const uint8_t nach_osten = (uint8_t)(b.x > a.x);
    const uint8_t nach_sueden = (uint8_t)(b.y > a.y);
    /* 0 = Norden, im Uhrzeigersinn */
    const uint8_t richtung_schraeg =
        (uint8_t)(nach_osten ? (nach_sueden ? 3 : 1) : (nach_sueden ? 5 : 7));
    const uint8_t richtung_gerade =
        (uint8_t)(dx > dy ? (nach_osten ? 2 : 6) : (nach_sueden ? 4 : 0));
    eb_ort ort = a;
    uint8_t i;

    leeren(plan);
    for (i = 0; i < 2; i++) {
        const uint8_t ist_schraeg = (uint8_t)(schraeg_zuerst ? i == 0 : i == 1);
        eb_befehl stueck = befehl(welt, firma, art, ort);

        stueck.laenge = ist_schraeg ? schraeg : gerade;
        stueck.richtung = ist_schraeg ? richtung_schraeg : richtung_gerade;
        if (stueck.laenge == 0) {
            continue;
        }
        anhaengen(plan, welt, stueck);
        if (ist_schraeg || dx > dy) {
            ort.x = (uint8_t)(nach_osten ? ort.x + stueck.laenge : ort.x - stueck.laenge);
        }
        if (ist_schraeg || dx <= dy) {
            ort.y = (uint8_t)(nach_sueden ? ort.y + stueck.laenge : ort.y - stueck.laenge);
        }
    }
    if (plan->anzahl == 0) {
        plan->ergebnis = EB_NICHTS_ZU_TUN;
    } else if (plan->ergebnis == EB_OK && plan->kosten > 0
               && plan->kosten > welt->firmen[firma].kasse) {
        plan->ergebnis = EB_ZU_WENIG_GELD;
    }
}

/* Möglich, zu teuer, nicht möglich, nichts zu tun: der höhere Rang gilt */
static uint8_t rang(const eb_bauplan *plan)
{
    switch (plan->ergebnis) {
    case EB_OK:
        return 3;
    case EB_ZU_WENIG_GELD:
        return 2;
    case EB_NICHTS_ZU_TUN:
        return 0;
    default:
        return 1;
    }
}

/* Wie viel Leitung nähme der Plan weg? */
static uint16_t leitungen(const eb_bauplan *plan, const eb_welt *welt)
{
    uint16_t summe = 0;
    uint8_t i, k;

    for (i = 0; i < plan->anzahl; i++) {
        uint16_t feld = eb_karte_feld(plan->befehle[i].x, plan->befehle[i].y);

        for (k = 0; k < plan->befehle[i].laenge; k++) {
            feld = eb_karte_nachbar(feld, plan->befehle[i].richtung);
            summe = (uint16_t)(summe + eb_kreuzung_leitung(welt, feld, plan->befehle[i].firma));
        }
    }
    return summe;
}

static uint8_t besser(const eb_bauplan *neu, const eb_bauplan *alt, const eb_welt *welt,
                      uint8_t art)
{
    if (rang(neu) != rang(alt)) {
        return (uint8_t)(rang(neu) > rang(alt));
    }
    if (art == EB_BEFEHL_LEITUNG_ABRISS) {
        return (uint8_t)(rang(neu) == 3 && leitungen(neu, welt) > leitungen(alt, welt));
    }
    /* Beim Abriss ist der teurere Weg der, auf dem mehr Gleis liegt */
    return (uint8_t)(art == EB_BEFEHL_GLEIS_ABRISS ? neu->kosten > alt->kosten
                                                   : neu->kosten < alt->kosten);
}

static void strecke_planen(eb_bauplan *plan, const eb_welt *welt, uint8_t firma, uint8_t art,
                           eb_ort a, eb_ort b)
{
    eb_bauplan zweiter;

    weg_planen(plan, welt, firma, art, a, b, 1);
    weg_planen(&zweiter, welt, firma, art, a, b, 0);
    if (besser(&zweiter, plan, welt, art)) {
        *plan = zweiter;
    }
}

static void feld_raeumen(eb_bauplan *plan, const eb_welt *welt, uint8_t firma, eb_ort ort)
{
    const uint16_t feld = eb_karte_feld(ort.x, ort.y);
    uint8_t weg = welt->karte.gleise[feld];
    uint8_t r;

    if (eb_karte_bahnhof(&welt->karte, feld)) {
        anhaengen(plan, welt, befehl(welt, firma, EB_BEFEHL_BAHNHOF_ABRISS, ort));
        return;
    }
    if (eb_karte_ausweichstelle(&welt->karte, feld)) {
        anhaengen(plan, welt, befehl(welt, firma, EB_BEFEHL_AUSWEICHE_ABRISS, ort));
        return;
    }
    if (eb_karte_besitzer(&welt->karte, feld) == EB_KREUZUNG) {
        const uint8_t eigene = eb_kreuzung_gleise(welt, feld, firma);

        /* Der Abriss nimmt hier von selbst beide Seiten, eine Richtung genügt */
        if (eigene != 0 || eb_kreuzung_leitung(welt, feld, firma)) {
            weg = (uint8_t)(eigene & 15);
        }
    }
    for (r = 0; r < 8; r++) {
        if (((weg >> r) & 1) != 0) {
            eb_befehl b = befehl(welt, firma, EB_BEFEHL_GLEIS_ABRISS, ort);

            b.richtung = r;
            b.laenge = 1;
            anhaengen(plan, welt, b);
        }
    }
    if (weg == 0) {
        anhaengen(plan, welt, befehl(welt, firma, EB_BEFEHL_LEITUNG_ABRISS, ort));
    }
    if (plan->ergebnis == EB_OK && plan->kosten > 0 && plan->kosten > welt->firmen[firma].kasse) {
        plan->ergebnis = EB_ZU_WENIG_GELD;
    }
}

void eb_bauplan_rechnen(eb_bauplan *plan, const eb_welt *welt, uint8_t firma, uint8_t werkzeug,
                        eb_ort a, eb_ort b)
{
    const uint8_t strecke = (uint8_t)(a.x != b.x || a.y != b.y);

    leeren(plan);
    switch (werkzeug) {
    case EB_WERKZEUG_GLEIS:
        if (strecke) {
            strecke_planen(plan, welt, firma, EB_BEFEHL_GLEIS, a, b);
        }
        break;
    case EB_WERKZEUG_BAHNHOF:
        anhaengen(plan, welt, befehl(welt, firma, EB_BEFEHL_BAHNHOF, b));
        break;
    case EB_WERKZEUG_AUSWEICHE:
        anhaengen(plan, welt, befehl(welt, firma, EB_BEFEHL_AUSWEICHE, b));
        break;
    case EB_WERKZEUG_ABRISS:
        if (strecke) {
            strecke_planen(plan, welt, firma, EB_BEFEHL_GLEIS_ABRISS, a, b);
            if (plan->ergebnis == EB_NICHTS_ZU_TUN) {
                strecke_planen(plan, welt, firma, EB_BEFEHL_LEITUNG_ABRISS, a, b);
            }
        } else {
            feld_raeumen(plan, welt, firma, b);
        }
        break;
    case EB_WERKZEUG_TELEGRAF:
        if (strecke) {
            strecke_planen(plan, welt, firma, EB_BEFEHL_LEITUNG, a, b);
        } else {
            anhaengen(plan, welt, befehl(welt, firma, EB_BEFEHL_LEITUNG, b));
        }
        break;
    default:
        break;
    }
}

uint8_t eb_bauplan_ausfuehren(const eb_bauplan *plan, eb_welt *welt)
{
    uint8_t i;

    if (plan->ergebnis != EB_OK) {
        return plan->ergebnis;
    }
    if (plan->anzahl == 0) {
        return EB_NICHTS_ZU_TUN;
    }
    for (i = 0; i < plan->anzahl; i++) {
        eb_befehl b = plan->befehle[i];
        uint8_t ergebnis;

        b.tick = welt->tick;
        ergebnis = eb_welt_befehl(welt, &b);
        if (ergebnis != EB_OK) {
            /* Erst zusammen zeigte sich ein Hindernis: alles zurück */
            if (i > 0) {
                b.art = EB_BEFEHL_RUECKGAENGIG;
                (void)eb_welt_befehl(welt, &b);
            }
            return ergebnis;
        }
    }
    return EB_OK;
}
