#include "ablauf.h"

#include "ablage.h"

#include "eb_menue.h"
#include "eb_spielstand.h"
#include "eb_standarddaten.h"
#include "geraet.h"
#include "klang.h"

#define GEGNER 3
#define LAUTSTAERKE 3      /* wie am Desktop */
#define PFEIL_TEMPO 320     /* Punkte je Sekunde */
#define PFEIL_HOECHSTENS 32 /* Punkte je Bild */

eb_spiel eb_ablauf_spiel;
#define s (&eb_ablauf_spiel)

static eb_welt welt;
#if EB_EBENEN == 8 /* für 1 MB zu groß */
static eb_auslastung auslastung;
#endif
static uint32_t zuletzt;
static uint8_t lief;

/* Die Karte steht waagerecht immer auf einem Vielfachen von eb_geraet_raster, sonst läge
   unter der Maus ein anderes Feld als im Bild. Die genaue Stelle merkt sich
   genau_x, damit langsames Ziehen nicht stehen bleibt. */
static int16_t genau_x, gezeigt_x;
static uint8_t gezeigte_stufe;

static void einrasten(void)
{
    eb_ansicht *a = &s->ansicht;
    int16_t hoechstens;

    if (a->karte_x == gezeigt_x && a->stufe == gezeigte_stufe) {
        return;
    }
    hoechstens = (int16_t)((EB_KARTE_BREITE << a->stufe) - a->breite);
    genau_x = a->stufe == gezeigte_stufe ? (int16_t)(genau_x + a->karte_x - gezeigt_x) : a->karte_x;
    genau_x = genau_x < 0 ? 0 : genau_x > hoechstens ? hoechstens : genau_x;
    a->karte_x = (int16_t)((genau_x + eb_geraet_raster / 2) & ~(eb_geraet_raster - 1));
    a->karte_x = a->karte_x > hoechstens ? hoechstens : a->karte_x;
    gezeigt_x = a->karte_x;
    gezeigte_stufe = a->stufe;
    eb_spiel_maus(s, a->maus_x, a->maus_y); /* jetzt liegt ein anderes Feld darunter */
}

uint8_t eb_ablauf_start(uint8_t englisch)
{
    gezeigte_stufe = 0;
    if (!eb_spielstand_neue_welt(&welt, &eb_standarddaten, 0, 0, EB_STUFE_SCHWER)) {
        return 0;
    }
    s->gegner = GEGNER;
    s->stufe = EB_STUFE_LEICHT;
    s->tempo_grenze = eb_geraet_tempo;
    s->englisch = englisch;
    s->ablage = eb_ablage_alt();
    s->mit_ton = eb_geraet_mit_ton();
    s->lautstaerke = LAUTSTAERKE;
#if EB_EBENEN == 8
    s->auslastung = &auslastung;
#endif
    if (!eb_spiel_start(s, &welt, 0, 320, eb_geraet_hoehe)) {
        (void)eb_geraet_dateien(0);
        return 0;
    }
    eb_menue_start(s); /* liest die Übersicht der Spielstände */
    (void)eb_geraet_dateien(0);
    einrasten();
    lief = 0;
    zuletzt = eb_geraet_ms();
    return 1;
}

static uint8_t eingaben(void)
{
    eb_handgriff e;
    uint8_t neu = 0;

    while (!s->beenden && eb_geraet_ereignis(&e)) {
        switch (e.art) {
        case EB_EREIGNIS_MAUS:
            eb_spiel_maus(s, (int16_t)(s->ansicht.maus_x + e.dx), (int16_t)(s->ansicht.maus_y + e.dy));
            neu |= EB_NEU_MAUS;
            break;
        case EB_EREIGNIS_LINKS:
            eb_spiel_klick(s, e.wert);
            neu |= e.wert ? EB_NEU_DRUCK : EB_NEU_LOS;
            break;
        case EB_EREIGNIS_RECHTS:
            eb_spiel_rechtsklick(s, e.wert);
            neu |= e.wert ? EB_NEU_DRUCK : EB_NEU_LOS;
            break;
        default:
            eb_spiel_taste(s, e.wert);
            neu |= EB_NEU_DRUCK;
            break;
        }
        einrasten();
    }
    return neu;
}

static uint8_t pfeiltasten(uint32_t ms)
{
    const uint8_t p = eb_geraet_pfeile();
    const int16_t dx = (int16_t)(((p & EB_PFEIL_RECHTS) != 0) - ((p & EB_PFEIL_LINKS) != 0));
    const int16_t dy = (int16_t)(((p & EB_PFEIL_RUNTER) != 0) - ((p & EB_PFEIL_HOCH) != 0));
    int16_t weite;

    if ((dx == 0 && dy == 0) || s->fenster >= EB_FENSTER_MENUE) {
        return 0;
    }
    weite = (int16_t)(ms < 250 ? (uint16_t)ms * (uint16_t)(PFEIL_TEMPO / 10) / 100 : 1000);
    weite = weite > PFEIL_HOECHSTENS ? PFEIL_HOECHSTENS : weite < 1 ? 1 : weite;
    if (dx != 0 && dy != 0) { /* schräg nicht schneller als geradeaus */
        weite = (int16_t)(weite - (weite >> 2));
    }
    eb_ansicht_schieben(&s->ansicht, (int16_t)(dx * weite), (int16_t)(dy * weite));
    eb_spiel_maus(s, s->ansicht.maus_x, s->ansicht.maus_y);
    einrasten();
    return EB_NEU_MAUS;
}

uint8_t eb_ablauf_schritt(void)
{
    const uint32_t jetzt = eb_geraet_ms();
    const uint32_t vergangen = jetzt - zuletzt;
    uint8_t neu;

    zuletzt = jetzt;
    if (lief) {
        (void)eb_spiel_zeit(s, vergangen < 1000 ? vergangen : 1000);
    }
    neu = eingaben();
    neu |= pfeiltasten(vergangen);
    einrasten(); /* auch ein Hinweis oder ein Fenster kann die Karte verschieben */
    if (eb_geraet_dateien(0)) {
        zuletzt = eb_geraet_ms(); /* die Zeit für die Diskette zählt nicht */
    }
    if (s->mit_ton) {
        eb_klangwerk_weiter(s, zuletzt);
    }
    lief = eb_spiel_laeuft(s); /* die Zeit zählt erst ab dem Ende der Pause */
    eb_geraet_spielbild(s, neu);
    return (uint8_t)!s->beenden;
}
