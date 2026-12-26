#include "eb_overlay.h"

#include "eb_blatt.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_kacheln.h"
#include "eb_nachricht.h"

#define BREITE 267
#define HOEHE 45
#define REITER_BREITE 63
#define WARE_Y 16
#define LEGENDE_Y 33
#define PFEIL_BREITE 14
#define RAND_LINKS 5


/* Grün ist gut für den Spieler, Rot schlecht */
#define GUT 7 /* helles Grün, das dunkle geht neben Schwarz unter */
#define MITTEL 8 /* Ocker */
#define SCHLECHT EB_FARBE_DACH
#define BLAU 12

static uint8_t vorhanden(const eb_spiel *s, uint8_t overlay)
{
    return (uint8_t)(overlay != EB_OVERLAY_AUSLASTUNG || s->auslastung != 0);
}

void eb_overlay_waehlen(eb_spiel *s, uint8_t overlay)
{
    s->overlay = overlay < EB_OVERLAYS && vorhanden(s, overlay) ? overlay : EB_OVERLAY_KEINES;
}

void eb_overlay_weiter(eb_spiel *s)
{
    uint8_t naechster = (uint8_t)(s->overlay + 1);

    while (naechster < EB_OVERLAYS && !vorhanden(s, naechster)) {
        naechster++;
    }
    eb_overlay_waehlen(s, naechster);
}

void eb_overlay_ware(eb_spiel *s, uint8_t schritt)
{
    const uint8_t anzahl = (uint8_t)s->welt->daten->anzahl_waren;

    if (s->overlay != EB_OVERLAY_ANGEBOT && s->overlay != EB_OVERLAY_NACHFRAGE) {
        return;
    }
    if (schritt != 0) {
        s->overlay_ware = (uint8_t)(s->overlay_ware + 1 < anzahl ? s->overlay_ware + 1 : 0);
    } else {
        s->overlay_ware = (uint8_t)(s->overlay_ware > 0 ? s->overlay_ware - 1 : anzahl - 1);
    }
}

/* Die Fläche des Kreises wächst mit der Menge, deshalb die Wurzel */
static uint8_t radius(uint16_t menge)
{
    uint8_t r = 0;

    while (r < 20 && (uint16_t)((r + 1) * (r + 1)) <= menge) {
        r++;
    }
    return (uint8_t)(r + 3);
}

void eb_overlay_stadt(const eb_spiel *s, uint8_t stadt, eb_kreis *kreis)
{
    const eb_stadt *st = &s->welt->staedte[stadt];
    const uint8_t ware = s->overlay_ware;

    kreis->radius = 0;
    kreis->farbe = BLAU;
    kreis->zahl[0] = 0;
    kreis->zahlfarbe = EB_FARBE_SCHWARZ;
    if (s->overlay == EB_OVERLAY_ANGEBOT && st->angebot[ware] != 0) {
        kreis->radius = radius((uint16_t)(st->angebot[ware] / 12));
        eb_text_menge(&s->texte, st->angebot[ware], kreis->zahl, sizeof(kreis->zahl));
    } else if (s->overlay == EB_OVERLAY_NACHFRAGE && st->bedarf[ware] != 0) {
        const uint32_t grund = s->welt->daten->waren[ware].preis;
        const uint16_t bekannt = eb_nachricht_preis(s->welt, s->firma, stadt, ware);
        const uint32_t preis = (uint32_t)bekannt * 100;

        /* Der Preis geht vom Viertel bis zum Doppelten des Grundpreises */
        kreis->radius = radius((uint16_t)(st->bedarf[ware] / 4));
        kreis->farbe = preis >= grund * 130 ? GUT : preis >= grund * 70 ? MITTEL : SCHLECHT;
        eb_text_zahl(&s->texte, bekannt, kreis->zahl, sizeof(kreis->zahl));
        if (eb_fenster_preis_alt(s, stadt)) {
            kreis->zahlfarbe = EB_FARBE_GRAU;
        }
    } else if (s->overlay == EB_OVERLAY_TELEGRAF) {
        const uint8_t draht = s->welt->am_draht[s->firma][stadt];

        kreis->radius = 7;
        kreis->farbe = draht ? GUT : eb_fenster_preis_alt(s, stadt) ? SCHLECHT : MITTEL;
        if (!draht) {
            eb_text_nummer(eb_nachricht_alter(s->welt, s->firma, stadt), kreis->zahl,
                           sizeof(kreis->zahl));
        }
    }
}

/* Gemessen auf Testkarten: Bis 40 Prozent wartet kaum ein Zug, über 70 Prozent
   stehen die Züge dort ein Viertel bis die Hälfte der Zeit. */
uint8_t eb_overlay_gleisfarbe(uint8_t prozent)
{
    return prozent <= 40 ? GUT : prozent <= 70 ? MITTEL : SCHLECHT;
}

/* --- Auswahlfeld --- */

static eb_blatt blatt(const eb_spiel *s)
{
    eb_blatt b;

    b.s = s;
    b.x = EB_BAUKNOPF_BREITE + 4;
    b.y = (int16_t)(s->ansicht.hoehe - EB_LEISTE_HOEHE - HOEHE - 3);
    return b;
}

/* Ein Fenster darüber verdeckt es ganz, halb wäre es nur verwirrend */
static uint8_t zu_sehen(const eb_spiel *s)
{
    const eb_blatt b = blatt(s);

    return (uint8_t)(s->overlay != EB_OVERLAY_KEINES && s->fenster < EB_FENSTER_MENUE
                     && (s->fenster == EB_FENSTER_KEINES || eb_fenster_x(s) >= b.x + BREITE
                         || eb_fenster_y(s) + eb_fenster_hoehe(s) <= b.y));
}

uint8_t eb_overlay_getroffen(const eb_spiel *s)
{
    const eb_blatt b = blatt(s);
    const eb_ansicht *a = &s->ansicht;

    return (uint8_t)(zu_sehen(s) && a->maus_x >= b.x && a->maus_x < b.x + BREITE
                     && a->maus_y >= b.y && a->maus_y < b.y + HOEHE);
}

static void reiter_zeichnen(const eb_blatt *b)
{
    uint8_t i;

    for (i = 1; i < EB_OVERLAYS; i++) {
        if (vorhanden(b->s, i)) {
            eb_blatt_reiter(b, (int16_t)((i - 1) * REITER_BREITE), REITER_BREITE,
                            eb_blatt_txt(b, (uint16_t)(TXT_OVERLAY_1 + i - 1)),
                            (uint8_t)(i == b->s->overlay));
        }
    }
}

void eb_overlay_klick(eb_spiel *s)
{
    const eb_blatt b = blatt(s);
    const int16_t x = (int16_t)(s->ansicht.maus_x - b.x);
    const int16_t y = (int16_t)(s->ansicht.maus_y - b.y);

    if (y < EB_TITEL_HOEHE) {
        if (x >= BREITE - EB_SCHLUSS_BREITE) {
            s->overlay = EB_OVERLAY_KEINES;
        } else if (vorhanden(s, (uint8_t)(x / REITER_BREITE + 1))) {
            eb_overlay_waehlen(s, (uint8_t)(x / REITER_BREITE + 1));
        }
    } else if (y >= WARE_Y && y < WARE_Y + EB_KNOPFHOEHE) {
        if (x < RAND_LINKS + PFEIL_BREITE) {
            eb_overlay_ware(s, 0);
        } else if (x < RAND_LINKS + 2 * PFEIL_BREITE) {
            eb_overlay_ware(s, 1);
        }
    }
}

/* Drei Farben mit Text. */
static void legende(const eb_blatt *b, uint16_t erster_text)
{
    static const uint8_t farben[3] = {GUT, MITTEL, SCHLECHT};
    int16_t x = RAND_LINKS;
    uint8_t i;

    for (i = 0; i < 3; i++) {
        const uint8_t *werte[1];
        uint8_t tage[8];
        uint8_t t[24];

        eb_text_nummer(EB_ALTE_PREISE - 1, tage, sizeof(tage));
        werte[0] = tage;
        eb_text_einsetzen(eb_blatt_txt(b, (uint16_t)(erster_text + i)), werte, 1, t, sizeof(t));

        eb_blatt_flaeche(b, x, LEGENDE_Y, 8, 8, EB_FARBE_TEXT);
        eb_blatt_flaeche(b, (int16_t)(x + 1), (int16_t)(LEGENDE_Y + 1), 6, 6, farben[i]);
        eb_blatt_text(b, (int16_t)(x + 11), LEGENDE_Y, t, EB_FARBE_TEXT);
        x = (int16_t)(x + 66);
    }
}

void eb_overlay_zeichnen(const eb_spiel *s)
{
    static const uint8_t leer[1] = {0};
    const eb_blatt b = blatt(s);

    if (!zu_sehen(s)) {
        return;
    }
    eb_blatt_rahmen(&b, BREITE, HOEHE, leer);
    reiter_zeichnen(&b);
    if (s->overlay == EB_OVERLAY_AUSLASTUNG) {
        eb_blatt_text(&b, RAND_LINKS, WARE_Y + 2, eb_blatt_txt(&b, TXT_AUSLASTUNG_TEXT),
                      EB_FARBE_TEXT);
        legende(&b, TXT_BELEGT_1);
        return;
    }
    if (s->overlay == EB_OVERLAY_TELEGRAF) {
        eb_blatt_text(&b, RAND_LINKS, WARE_Y + 2, eb_blatt_txt(&b, TXT_TELEGRAF_TEXT),
                      EB_FARBE_TEXT);
        legende(&b, TXT_DRAHT_1);
        return;
    }
    eb_blatt_knopf(&b, RAND_LINKS, WARE_Y, PFEIL_BREITE, EB_KNOPFHOEHE,
                   eb_blatt_txt(&b, TXT_PFEIL_LINKS), 1);
    eb_blatt_knopf(&b, RAND_LINKS + PFEIL_BREITE, WARE_Y, PFEIL_BREITE, EB_KNOPFHOEHE,
                   eb_blatt_txt(&b, TXT_PFEIL_RECHTS), 1);
    eb_blatt_text(&b, RAND_LINKS + 2 * PFEIL_BREITE + 6, WARE_Y + 2,
                  eb_blatt_txt(&b, eb_texte_waren[s->overlay_ware]), EB_FARBE_TEXT);
    if (s->overlay == EB_OVERLAY_ANGEBOT) {
        eb_blatt_text(&b, RAND_LINKS, LEGENDE_Y, eb_blatt_txt(&b, TXT_ANGEBOT_TEXT),
                      EB_FARBE_TEXT);
    } else {
        eb_blatt_rechts(&b, BREITE - 5, WARE_Y + 2, eb_blatt_txt(&b, TXT_NACHFRAGE_TEXT),
                        EB_FARBE_TEXT);
        legende(&b, TXT_PREIS_1);
    }
}
