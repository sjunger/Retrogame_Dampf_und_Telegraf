#include "eb_bild.h"

#include <string.h>

#include "eb_bauten.h"
#include "eb_blatt.h"
#include "eb_daten_texte.h"
#include "eb_fenster.h"
#include "eb_hinweis.h"
#include "eb_kreuzung.h"
#include "eb_kacheln.h"
#include "eb_landschaft.h"
#include "eb_overlay.h"
#include "eb_zugfenster.h"
#include "eb_schmuck.h"
#include "eb_schrift.h"
#include "eb_symbole.h"
#include "eb_szene.h"
#include "eb_zeichnen.h"
#include "eb_zeiger.h"

static uint8_t bildspeicher[EB_BILD_HOEHE][EB_BILD_BREITE];
uint8_t (*const eb_bild)[EB_BILD_BREITE] = bildspeicher;

/* Das Gelände ist je Zoomstufe (16, 8, 4 Punkte) einmal gezeichnet, jedes Feld
   erst dann, wenn es ins Bild kommt. Zusammen rund 16 MB */
static uint8_t gross[EB_KARTE_FELDER][16 * 16];
static uint8_t mittel[EB_KARTE_FELDER][8 * 8];
static uint8_t klein[EB_KARTE_FELDER][4 * 4];
static uint8_t fertig[3][EB_KARTE_FELDER];
static uint8_t gelaende_davor[EB_KARTE_FELDER]; /* dafür gelten die Bilder */

static void punkt(int x, int y, uint8_t farbe)
{
    if (x >= 0 && x < EB_BILD_BREITE && y >= 0 && y < EB_BILD_HOEHE) {
        eb_bild[y][x] = farbe;
    }
}

void eb_zeichne_flaeche(int16_t x, int16_t y, int16_t breite, int16_t hoehe, uint8_t farbe)
{
    int px, py;

    for (py = y; py < y + hoehe; py++) {
        for (px = x; px < x + breite; px++) {
            punkt(px, py, farbe);
        }
    }
}

uint8_t eb_zeichne_schmuck(uint8_t art, int16_t x, int16_t y, int16_t breite, int16_t hoehe,
                           uint16_t wert)
{
    const eb_flaeche f = {&bildspeicher[0][0], EB_BILD_BREITE, 0, EB_BILD_HOEHE};

    return eb_schmuck(&f, art, x, y, breite, hoehe, wert);
}

void eb_zeichne_text(int16_t x, int16_t y, const uint8_t *text, uint8_t farbe)
{
    int links = x;

    for (; *text != 0; text++) {
        const int nr = *text - EB_SCHRIFT_ERSTES;
        int zx, zy;

        if (nr < 0 || nr >= EB_SCHRIFT_ANZAHL) {
            continue;
        }
        for (zy = 0; zy < EB_SCHRIFT_HOEHE; zy++) {
            for (zx = 0; zx < 8; zx++) {
                if ((eb_schrift_muster[nr][zy] & (0x80 >> zx)) != 0) {
                    punkt(links + zx, y + zy, farbe);
                }
            }
        }
        links += eb_schrift_breite[nr];
    }
}

/* Nach einem neuen Spiel oder dem Laden passen die Bilder nicht mehr */
static void gelaende_pruefen(const eb_karte *karte)
{
    uint32_t i;
    uint8_t anders = 0;

    for (i = 0; i < EB_KARTE_FELDER; i++) {
        /* Ausweichstellen und Höhe sieht man am Gelände nicht */
        anders = (uint8_t)(anders | ((gelaende_davor[i] ^ karte->gelaende[i]) & 7));
    }
    if (anders) {
        memcpy(gelaende_davor, karte->gelaende, sizeof(gelaende_davor));
        memset(fertig, 0, sizeof(fertig));
    }
}

static const uint8_t *feldbild(const eb_karte *karte, int stufe, int x, int y)
{
    const uint16_t feld = eb_karte_feld((uint8_t)x, (uint8_t)y);
    uint8_t *bild = stufe == EB_STUFE_NAH ? gross[feld] : stufe == EB_STUFE_WEIT ? klein[feld] : mittel[feld];

    if (!fertig[EB_STUFE_NAH - stufe][feld]) {
        eb_landschaft_feld(karte, (uint8_t)x, (uint8_t)y, 1 << stufe, bild);
        fertig[EB_STUFE_NAH - stufe][feld] = 1;
    }
    return bild;
}

static void gelaende_zeichnen(const eb_ansicht *a, const eb_karte *karte)
{
    const int unten = a->hoehe - EB_LEISTE_HOEHE;
    const int seite = 1 << a->stufe;
    int x, y;

    gelaende_pruefen(karte);
    for (y = EB_LEISTE_HOEHE; y < unten; y++) {
        const int karte_y = a->karte_y + y - EB_LEISTE_HOEHE;
        const int zeile = karte_y % seite * seite;

        for (x = 0; x < a->breite;) {
            const int karte_x = a->karte_x + x;
            const int spalte = karte_x % seite;
            int anzahl = seite - spalte;

            if (anzahl > a->breite - x) {
                anzahl = a->breite - x;
            }
            memcpy(&eb_bild[y][x],
                   &feldbild(karte, a->stufe, karte_x / seite, karte_y / seite)[zeile + spalte],
                   (size_t)anzahl);
            x += anzahl;
        }
    }
}

/* Dieselbe Ansicht für die Zeichner in grafik/ */
static eb_blick blick(const eb_ansicht *a)
{
    eb_blick b;

    b.flaeche.punkte = &bildspeicher[0][0];
    b.flaeche.breite = EB_BILD_BREITE;
    b.flaeche.oben = EB_LEISTE_HOEHE;
    b.flaeche.unten = a->hoehe - EB_LEISTE_HOEHE;
    b.links = a->karte_x;
    b.oben = a->karte_y - EB_LEISTE_HOEHE;
    b.stufe = a->stufe;
    return b;
}

/* --- Gleise, Bahnhöfe, Züge und Städte über dem Gelände --- */

static const uint8_t firmenfarben[EB_MAX_FIRMEN] = {EB_FARBE_FIRMA(0), EB_FARBE_FIRMA(1),
                                                    EB_FARBE_FIRMA(2), EB_FARBE_FIRMA(3)};

const uint8_t *eb_bild_farbe(uint8_t farbe)
{
    return eb_grafik_farbe(farbe);
}

typedef struct {
    int x;
    int y;
} bildort;

/* Punkt der Karte (1/256 Feld) auf dem Bildschirm */
static bildort umrechnen(const eb_ansicht *a, int x, int y)
{
    bildort o;

    o.x = (x * (1 << a->stufe) / 256) - a->karte_x;
    o.y = (y * (1 << a->stufe) / 256) - a->karte_y + EB_LEISTE_HOEHE;
    return o;
}

static void kasten(int x, int y, int breite, int hoehe, uint8_t farbe)
{
    eb_zeichne_flaeche((int16_t)x, (int16_t)y, (int16_t)breite, (int16_t)hoehe, farbe);
}

/* Linie aus kleinen Quadraten mit dieser Seitenlänge */
static void dicke_linie(bildort von, bildort bis, int dicke, uint8_t farbe)
{
    const int dx = bis.x - von.x;
    const int dy = bis.y - von.y;
    const int breite = dx < 0 ? -dx : dx;
    const int hoehe = dy < 0 ? -dy : dy;
    const int schritte = breite > hoehe ? breite : hoehe;
    int i;

    for (i = 0; i <= schritte; i++) {
        kasten(von.x + (schritte > 0 ? dx * i / schritte : 0) - dicke / 2,
               von.y + (schritte > 0 ? dy * i / schritte : 0) - dicke / 2, dicke, dicke, farbe);
    }
}

/* Alle Felder im Bild und eines ringsum, damit am Rand nichts fehlt */
typedef struct {
    int links, oben, rechts, unten;
} ausschnitt;

static ausschnitt sichtbar(const eb_ansicht *a)
{
    ausschnitt f;

    f.links = (a->karte_x >> a->stufe) - 1;
    f.oben = (a->karte_y >> a->stufe) - 1;
    f.rechts = ((a->karte_x + a->breite) >> a->stufe) + 1;
    f.unten = ((a->karte_y + a->hoehe) >> a->stufe) + 1;
    f.links = f.links < 0 ? 0 : f.links;
    f.oben = f.oben < 0 ? 0 : f.oben;
    f.rechts = f.rechts >= EB_KARTE_BREITE ? EB_KARTE_BREITE - 1 : f.rechts;
    f.unten = f.unten >= EB_KARTE_HOEHE ? EB_KARTE_HOEHE - 1 : f.unten;
    return f;
}

/* Gleise der Firma ich in dieser Farbe, andere in ihrer Firmenfarbe. Mit ALLE
   bekommen alle Gleise dieselbe. */
#define ALLE 255
static void gleise_malen(const eb_ansicht *a, const eb_welt *welt, uint8_t ich, int dicke,
                         uint8_t farbe)
{
    const ausschnitt f = sichtbar(a);
    int x, y;
    uint8_t r;

    for (y = f.oben; y <= f.unten; y++) {
        for (x = f.links; x <= f.rechts; x++) {
            const uint16_t feld = eb_karte_feld((uint8_t)x, (uint8_t)y);

            /* Jedes Stück nur einmal, vom Feld in die Richtungen 0 bis 3 */
            for (r = 0; r < 4; r++) {
                if (((welt->karte.gleise[feld] >> r) & 1) != 0) {
                    const uint16_t n = eb_karte_nachbar(feld, r);
                    const uint8_t firma = eb_kreuzung_besitzer(welt, feld, r);

                    dicke_linie(umrechnen(a, x * 256 + 128, y * 256 + 128),
                                umrechnen(a, (n & 255) * 256 + 128, (n >> 8) * 256 + 128), dicke,
                                ich == ALLE || firma == ich + 1 ? farbe : firmenfarben[firma - 1]);
                }
            }
        }
    }
}

static void gleise_zeichnen(const eb_ansicht *a, const eb_welt *welt, uint8_t ich)
{
    if (a->stufe == EB_STUFE_WEIT) {
        gleise_malen(a, welt, ich, 2, EB_FARBE_SCHWARZ);
    } else {
        const eb_blick b = blick(a);

        eb_bauten_gleise(&b, welt, ich);
    }
}

/* Leitungen einer Firma von Mast zu Mast. dicke 0 = nur ein feiner Draht mit
   Masten */
static void leitungen_malen(const eb_ansicht *a, const eb_welt *welt, uint8_t firma, int dicke,
                            uint8_t farbe)
{
    static const int dx[4] = {0, 1, 1, 1};
    static const int dy[4] = {-1, -1, 0, 1};
    const ausschnitt f = sichtbar(a);
    /* Neben dem Gleis, sonst wäre sie darauf nicht zu sehen */
    const int neben = dicke == 0 ? 128 : 0;
    int x, y, r;

    for (y = f.oben; y <= f.unten; y++) {
        for (x = f.links; x <= f.rechts; x++) {
            const uint16_t feld = eb_karte_feld((uint8_t)x, (uint8_t)y);
            const bildort hier = umrechnen(a, x * 256 + 128 + neben / 2, y * 256 + 128 - neben);

            if (!eb_kreuzung_leitung(welt, feld, firma)) {
                continue;
            }
            for (r = 0; r < 4; r++) {
                const uint16_t n = eb_karte_nachbar(feld, (uint8_t)r);

                /* Schräg nur, wo es nicht auch gerade um die Ecke geht */
                if (n == EB_KEIN_FELD || !eb_kreuzung_leitung(welt, n, firma)
                    || (dx[r] != 0 && dy[r] != 0
                        && (eb_kreuzung_leitung(welt, eb_karte_feld((uint8_t)(x + dx[r]), (uint8_t)y),
                                                firma)
                            || eb_kreuzung_leitung(
                                welt, eb_karte_feld((uint8_t)x, (uint8_t)(y + dy[r])), firma)))) {
                    continue;
                }
                dicke_linie(hier,
                            umrechnen(a, (x + dx[r]) * 256 + 128 + neben / 2,
                                      (y + dy[r]) * 256 + 128 - neben),
                            dicke == 0 ? 1 : dicke, farbe);
            }
            if (dicke == 0 && a->stufe == EB_STUFE_NAH) {
                kasten(hier.x, hier.y - 1, 1, 8, G_HOLZ2);
                kasten(hier.x - 2, hier.y, 5, 1, G_HOLZ);
                kasten(hier.x + 1, hier.y + 6, 2, 1, G_SCHATTEN);
            } else if (dicke != 0) {
                kasten(hier.x - dicke / 2, hier.y - dicke / 2, dicke, dicke, farbe);
            }
        }
    }
}

/* Unter einem Overlay treten Wald und Berge zurück */
static void ausbleichen(const eb_ansicht *a)
{
    int x, y;

    for (y = EB_LEISTE_HOEHE; y < a->hoehe - EB_LEISTE_HOEHE; y++) {
        for (x = 0; x < a->breite; x++) {
            eb_bild[y][x] = eb_grafik_blass(eb_bild[y][x]);
        }
    }
}

/* Gleise in der Farbe ihrer Auslastung, mit dunklem Rand. Erst alle Ränder,
   sonst schneiden sie an Weichen in die Farbe. */
static void auslastung_zeichnen(const eb_spiel *s)
{
    const eb_ansicht *a = &s->ansicht;
    const eb_karte *karte = &s->welt->karte;
    const ausschnitt f = sichtbar(a);
    const int dicke = a->stufe == EB_STUFE_NAH ? 6 : a->stufe == EB_STUFE_WEIT ? 2 : 4;
    int x, y;
    uint8_t r;

    gleise_malen(a, s->welt, ALLE, dicke + 2, EB_FARBE_SCHWARZ);
    for (y = f.oben; y <= f.unten; y++) {
        for (x = f.links; x <= f.rechts; x++) {
            const uint16_t feld = eb_karte_feld((uint8_t)x, (uint8_t)y);

            for (r = 0; r < 4; r++) {
                if (((karte->gleise[feld] >> r) & 1) != 0) {
                    const uint16_t n = eb_karte_nachbar(feld, r);

                    dicke_linie(umrechnen(a, x * 256 + 128, y * 256 + 128),
                                umrechnen(a, (n & 255) * 256 + 128, (n >> 8) * 256 + 128), dicke,
                                eb_overlay_gleisfarbe(
                                    eb_auslastung_stueck(s->auslastung, feld, r)));
                }
            }
        }
    }
}

static int mit_kreisen(const eb_spiel *s)
{
    return s->overlay != EB_OVERLAY_KEINES && s->overlay != EB_OVERLAY_AUSLASTUNG;
}

static void scheibe(int x, int y, int radius, uint8_t farbe)
{
    int dx, dy;

    for (dy = -radius; dy <= radius; dy++) {
        for (dx = -radius; dx <= radius; dx++) {
            if (dx * dx + dy * dy <= radius * radius + radius) {
                punkt(x + dx, y + dy, farbe);
            }
        }
    }
}

static void kreise_zeichnen(const eb_spiel *s)
{
    uint8_t i;

    for (i = 0; i < s->welt->anzahl_staedte; i++) {
        const eb_ort ort = s->welt->staedte[i].ort;
        const bildort o = umrechnen(&s->ansicht, ort.x * 256 + 128, ort.y * 256 + 128);
        eb_kreis k;

        eb_overlay_stadt(s, i, &k);
        if (k.radius > 0) {
            scheibe(o.x, o.y, k.radius + 1, EB_FARBE_SCHWARZ);
            scheibe(o.x, o.y, k.radius, k.farbe);
        }
    }
}

/* Weite Stufe: Bahnhöfe als kleine Kästen */
static void halteplaetze_zeichnen(const eb_ansicht *a, const eb_karte *karte)
{
    const ausschnitt f = sichtbar(a);
    int x, y;

    for (y = f.oben; y <= f.unten; y++) {
        for (x = f.links; x <= f.rechts; x++) {
            const uint16_t feld = eb_karte_feld((uint8_t)x, (uint8_t)y);
            const bildort o = umrechnen(a, x * 256 + 128, y * 256 + 128);

            if (eb_karte_bahnhof(karte, feld)) {
                const uint8_t firma = eb_karte_besitzer(karte, feld);
                const int b = 4;

                kasten(o.x - b / 2 - 1, o.y - b / 2 - 1, b + 2, b + 2, EB_FARBE_SCHWARZ);
                kasten(o.x - b / 2, o.y - b / 2, b, b, EB_FARBE_WEISS);
                kasten(o.x - b / 2, o.y - b / 2, b, b / 2,
                       firma > 0 ? firmenfarben[firma - 1] : EB_FARBE_TEXT);
            }
        }
    }
}

/* Ein Fahrzeug liegt auf dem gefahrenen Weg zwischen zwei Abständen von der Spitze */
static void fahrzeug_zeichnen(const eb_spiel *s, uint8_t zug, int von, int bis, int dicke,
                              uint8_t farbe)
{
    eb_punkt vorn, hinten;

    if (eb_spiel_zugort(s, zug, (uint16_t)von, &vorn)
        && eb_spiel_zugort(s, zug, (uint16_t)bis, &hinten)) {
        dicke_linie(umrechnen(&s->ansicht, vorn.x, vorn.y),
                    umrechnen(&s->ansicht, hinten.x, hinten.y), dicke, farbe);
    }
}

/* Weite Stufe: jeder Zug ein heller Strich, vorn die Farbe der Firma */
static void zug_weit(const eb_spiel *s, uint8_t i, const eb_zug *zug)
{
    uint8_t w;

    for (w = zug->anzahl_wagen; w > 0; w--) {
        fahrzeug_zeichnen(s, i, 40 + 144 * w, 112 + 144 * w, 4, EB_FARBE_SCHWARZ);
        fahrzeug_zeichnen(s, i, 40 + 144 * w, 112 + 144 * w, 2, EB_FARBE_PAPIER);
    }
    fahrzeug_zeichnen(s, i, 0, 112, 4, EB_FARBE_SCHWARZ);
    fahrzeug_zeichnen(s, i, 0, 112, 2, firmenfarben[zug->besitzer - 1]);
}

/* Fahrzeug mit der Mitte so weit hinter der Spitze. Aus zwei Punkten des Wegs
   ergibt sich die Richtung, ihre Mitte folgt dem Bogen des Gleises. */
static void fahrzeug_nah(const eb_spiel *s, const eb_blick *b, uint8_t zug, uint16_t mitte,
                         uint8_t ware, uint8_t farbe)
{
    eb_punkt vorn, hinten;

    if (eb_spiel_zugort(s, zug, (uint16_t)(mitte - 64), &vorn)
        && eb_spiel_zugort(s, zug, (uint16_t)(mitte + 64), &hinten)) {
        int dx = (int)vorn.x - (int)hinten.x;
        const int dy = (int)vorn.y - (int)hinten.y;

        if (dx == 0 && dy == 0) {
            if (ware != EB_LOK) {
                return; /* gerade gekauft: Die Wagen stehen noch im Schuppen */
            }
            dx = 1;
        }
        eb_bauten_fahrzeug(b, (vorn.x + hinten.x) / 2, (vorn.y + hinten.y) / 2, dx, dy, ware, farbe);
    }
}

static void zuege_zeichnen(const eb_spiel *s)
{
    const eb_blick b = blick(&s->ansicht);
    uint8_t i, w;

    for (i = 0; i < EB_MAX_ZUEGE; i++) {
        const eb_zug *zug = &s->welt->zuege[i];

        if (zug->besitzer == 0) {
            continue;
        }
        if (s->ansicht.stufe == EB_STUFE_WEIT) {
            zug_weit(s, i, zug);
            continue;
        }
        for (w = zug->anzahl_wagen; w > 0; w--) {
            fahrzeug_nah(s, &b, i, (uint16_t)(88 + 144 * w), zug->ladung[w - 1] > 0 ? zug->wagen[w - 1] : EB_LEER, 0);
        }
        fahrzeug_nah(s, &b, i, 72, EB_LOK, firmenfarben[zug->besitzer - 1]);
    }
    /* Dampf über allen Zügen. Drei Wolken entstehen am Schornstein und bleiben
       zurück, während der Zug weiterfährt */
    for (i = 0; i < EB_MAX_ZUEGE && s->ansicht.stufe != EB_STUFE_WEIT; i++) {
        const eb_zug *zug = &s->welt->zuege[i];

        if (zug->besitzer == 0 || zug->zustand != EB_ZUG_FAEHRT) {
            continue;
        }
        for (w = 0; w < 3; w++) {
            const uint16_t alter = (uint16_t)((s->welt->tick * 12 + (uint32_t)i * 37 + (uint32_t)w * 85) % 256);
            eb_punkt ort;

            if (eb_spiel_zugort(s, i, (uint16_t)(24 + alter), &ort)) {
                eb_bauten_rauch(&b, ort.x, ort.y, alter);
            }
        }
    }
}

static void rahmen(int x, int y, int breite, int hoehe, uint8_t farbe)
{
    kasten(x, y, breite, 1, farbe);
    kasten(x, y + hoehe - 1, breite, 1, farbe);
    kasten(x, y, 1, hoehe, farbe);
    kasten(x + breite - 1, y, 1, hoehe, farbe);
}

/* Rahmen um alle Felder, die höchstens weite Felder entfernt sind */
static void feldrahmen(const eb_ansicht *a, eb_ort ort, int weite, uint8_t farbe)
{
    const bildort o = umrechnen(a, (ort.x - weite) * 256, (ort.y - weite) * 256);
    const int seite = (2 * weite + 1) << a->stufe;

    rahmen(o.x, o.y, seite, seite, farbe);
}

/* Was ein Klick jetzt täte: weiß, wenn es geht, sonst rot */
static void plan_zeichnen(const eb_spiel *s)
{
    const uint8_t farbe = s->plan.ergebnis == EB_OK ? EB_FARBE_WEISS : EB_FARBE_DACH;
    const int dicke = s->ansicht.stufe;
    uint8_t i;

    if (s->werkzeug == EB_WERKZEUG_HAND || !s->ziel_gueltig || s->ansicht.zieht) {
        return;
    }
    for (i = 0; i < s->plan.anzahl; i++) {
        const eb_befehl *b = &s->plan.befehle[i];

        if (b->art == EB_BEFEHL_GLEIS || b->art == EB_BEFEHL_GLEIS_ABRISS
            || b->art == EB_BEFEHL_LEITUNG || b->art == EB_BEFEHL_LEITUNG_ABRISS) {
            static const int dx[8] = {0, 1, 1, 1, 0, -1, -1, -1};
            static const int dy[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
            const int x = b->x * 256 + 128;
            const int y = b->y * 256 + 128;
            const bildort von = umrechnen(&s->ansicht, x, y);
            const bildort bis = umrechnen(&s->ansicht, x + dx[b->richtung] * b->laenge * 256,
                                          y + dy[b->richtung] * b->laenge * 256);

            dicke_linie(von, bis, dicke + 2, EB_FARBE_SCHWARZ);
            dicke_linie(von, bis, dicke, farbe);
        }
    }
    if (s->werkzeug == EB_WERKZEUG_BAHNHOF) {
        feldrahmen(&s->ansicht, s->ziel, s->welt->daten->einzugsgebiet, EB_FARBE_PAPIER);
    }
    feldrahmen(&s->ansicht, s->ziel, 0, farbe);
}

/* Zum offenen Zugfenster: Nummern an den Halten und ein Rahmen um den Zug */
static void fahrplan_zeichnen(const eb_spiel *s)
{
    const uint8_t *halte = NULL;
    const uint8_t anzahl = eb_zugfenster_halte(s, &halte);
    uint8_t i, k;
    eb_punkt ort;

    for (i = 0; s->fenster == EB_FENSTER_FAHRPLAN && i < EB_MAX_BAHNHOEFE; i++) {
        const eb_bahnhof *b = &s->welt->bahnhoefe[i];
        const eb_ort feld = {(uint8_t)(b->feld & 255), (uint8_t)(b->feld >> 8)};

        if (b->besitzer == s->firma + 1) {
            const bildort o = umrechnen(&s->ansicht, feld.x * 256, feld.y * 256);
            const int seite = 1 << s->ansicht.stufe;

            rahmen(o.x - 2, o.y - 2, seite + 4, seite + 4, EB_FARBE_WEISS);
            rahmen(o.x - 3, o.y - 3, seite + 6, seite + 6, EB_FARBE_SCHWARZ);
        }
    }
    for (i = 0; i < anzahl; i++) {
        const uint16_t feld = s->welt->bahnhoefe[halte[i]].feld;
        const bildort o =
            umrechnen(&s->ansicht, ((feld & 255) + 1) * 256, (feld >> 8) * 256);
        uint8_t zahl[4];
        int x = o.x + 2;

        for (k = 0; k < i; k++) {
            x += halte[k] == halte[i] ? 10 : 0; /* mehrmals im Fahrplan */
        }
        kasten(x, o.y - 6, 11, 11, EB_FARBE_TEXT);
        kasten(x + 1, o.y - 5, 9, 9, EB_FARBE_WEISS);
        eb_text_nummer((uint16_t)(i + 1), zahl, sizeof(zahl));
        eb_zeichne_text((int16_t)(x + 3), (int16_t)(o.y - 5), zahl, EB_FARBE_TEXT);
    }
    if ((s->fenster == EB_FENSTER_ZUG || s->fenster == EB_FENSTER_FAHRPLAN)
        && eb_spiel_zugort(s, s->fenster_zug, 60, &ort)) {
        const bildort o = umrechnen(&s->ansicht, ort.x, ort.y);

        rahmen(o.x - 8, o.y - 8, 17, 17, EB_FARBE_DACH);
    }
}

static void umrandeter_text(int x, int y, const uint8_t *text, uint8_t farbe)
{
    int dx, dy;

    for (dy = -1; dy <= 1; dy++) {
        for (dx = -1; dx <= 1; dx++) {
            eb_zeichne_text((int16_t)(x + dx), (int16_t)(y + dy), text, EB_FARBE_WEISS);
        }
    }
    eb_zeichne_text((int16_t)x, (int16_t)y, text, farbe);
}

static void betriebe_zeichnen(uint16_t betriebe, int mitte, int y)
{
    int anzahl = 0;
    int x, zx, zy;
    uint8_t i;

    for (i = 0; i < EB_MAX_BETRIEBSARTEN; i++) {
        anzahl += (betriebe >> i) & 1;
    }
    x = mitte - anzahl * 11 / 2;
    for (i = 0; i < EB_MAX_BETRIEBSARTEN; i++) {
        if (((betriebe >> i) & 1) != 0) {
            kasten(x, y, 11, 11, G_DUNKEL);
            kasten(x + 1, y + 1, 9, 9, EB_FARBE_PAPIER);
            if (!eb_zeichne_schmuck(EB_SCHMUCK_BETRIEB, (int16_t)(x + 1), (int16_t)(y + 1), 9, 9, i)) {
                const uint8_t *symbol = eb_symbol_betrieb(i);

                for (zy = 0; zy < EB_SYMBOL_SEITE; zy++) {
                    for (zx = 0; zx < EB_SYMBOL_SEITE; zx++) {
                        if ((symbol[zy] & (0x40 >> zx)) != 0) {
                            punkt(x + 2 + zx, y + 2 + zy, EB_FARBE_TEXT);
                        }
                    }
                }
            }
            x += 10; /* Rahmen gemeinsam */
        }
    }
}

static void staedte_zeichnen(const eb_spiel *s)
{
    const eb_ansicht *a = &s->ansicht;
    uint8_t i;

    for (i = 0; i < s->welt->anzahl_staedte; i++) {
        const eb_stadt *stadt = &s->welt->staedte[i];
        const uint8_t *name = eb_spiel_stadtname(s, i);
        int16_t x, name_y;

        /* Weit außerhalb: gar nicht erst anfangen */
        eb_spiel_stadt_im_bild(s, i, &x, &name_y);
        if (x < -100 || x > a->breite + 100 || name_y < -40 || name_y > a->hoehe + 10) {
            continue;
        }
        umrandeter_text(x - eb_text_breite(name) / 2, name_y, name, EB_FARBE_SCHWARZ);
        if (mit_kreisen(s)) {
            eb_kreis k;

            eb_overlay_stadt(s, i, &k);
            umrandeter_text(x - eb_text_breite(k.zahl) / 2, name_y + 10, k.zahl, k.zahlfarbe);
        } else if (a->stufe != EB_STUFE_WEIT) {
            betriebe_zeichnen(stadt->betriebe, x, name_y + 11);
        }
    }
}

static void zeiger_zeichnen(const eb_ansicht *a)
{
    const eb_zeiger *zeiger = a->zieht ? &eb_zeiger_ziehen : &eb_zeiger_pfeil;
    int x, y;

    for (y = 0; y < EB_ZEIGER_SEITE; y++) {
        for (x = 0; x < EB_ZEIGER_SEITE; x++) {
            const int bit = 0x8000 >> x;
            const int px = a->maus_x - zeiger->punkt_x + x;
            const int py = a->maus_y - zeiger->punkt_y + y;

            if ((zeiger->rand[y] & bit) != 0) {
                punkt(px, py, EB_FARBE_SCHWARZ);
            } else if ((zeiger->innen[y] & bit) != 0) {
                punkt(px, py, EB_FARBE_WEISS);
            }
        }
    }
}

void eb_bild_start(void)
{
    eb_grafik_start();
}

/* Startmenü: Titelbild statt Karte, der Name des Spiels in großer Schrift */
static void titel_zeichnen(const eb_spiel *s)
{
    static uint8_t titelbild[EB_TITELBILD_HOEHE * EB_TITELBILD_BREITE];
    static uint8_t gemalt;
    static uint8_t schrift[2 * EB_SCHRIFT_HOEHE][EB_BILD_BREITE / 2];
    static uint8_t bei[2 * EB_SCHRIFT_HOEHE][EB_BILD_BREITE];
    const int unten = 40 + 4 * EB_SCHRIFT_HOEHE + 2; /* hier beginnt der Beiname */
    eb_blatt b = {0, 0, 0};
    int x, y;

    if (!gemalt) {
        eb_szene_titelbild(titelbild);
        gemalt = 1;
    }
    /* Erst doppelt so groß in eine Ecke schreiben, dann noch einmal verdoppeln */
    memset(bildspeicher, EB_FARBE_SCHWARZ, sizeof(bildspeicher));
    b.s = s;
    eb_blatt_text_gross(&b, EB_BILD_BREITE / 4, 0, eb_text(&s->texte, TXT_TITEL), EB_FARBE_WEISS);
    eb_blatt_text_gross(&b, EB_BILD_BREITE / 2, unten, eb_text(&s->texte, TXT_BEINAME),
                        EB_FARBE_WEISS);
    for (y = 0; y < 2 * EB_SCHRIFT_HOEHE; y++) {
        memcpy(schrift[y], bildspeicher[y], sizeof(schrift[y]));
        memcpy(bei[y], bildspeicher[unten + y], sizeof(bei[y]));
    }
    memcpy(bildspeicher, titelbild, sizeof(bildspeicher));
    for (y = 0; y < 4 * EB_SCHRIFT_HOEHE; y++) {
        for (x = 0; x < EB_BILD_BREITE; x++) {
            if (schrift[y / 2][x / 2] == EB_FARBE_WEISS) {
                kasten(x + 1, y + 41, 2, 2, G_DUNKEL);
            }
        }
    }
    for (y = 0; y < 4 * EB_SCHRIFT_HOEHE; y++) {
        for (x = 0; x < EB_BILD_BREITE; x++) {
            if (schrift[y / 2][x / 2] == EB_FARBE_WEISS) {
                punkt(x, y + 40, y < 2 * EB_SCHRIFT_HOEHE ? G_WEISS : G_SEPIA5);
            }
        }
    }
    /* Der Beiname darunter, halb so groß: erst sein Schatten, dann die Schrift */
    for (y = 0; y < 2 * EB_SCHRIFT_HOEHE; y++) {
        for (x = 0; x < EB_BILD_BREITE - 1; x++) {
            if (bei[y][x] == EB_FARBE_WEISS) {
                punkt(x + 1, unten + y + 1, G_DUNKEL);
            }
        }
    }
    for (y = 0; y < 2 * EB_SCHRIFT_HOEHE; y++) {
        for (x = 0; x < EB_BILD_BREITE; x++) {
            if (bei[y][x] == EB_FARBE_WEISS) {
                punkt(x, unten + y, G_WEISS);
            }
        }
    }
    eb_fenster_zeichnen(s);
    eb_spiel_leiste_oben(s);
    eb_spiel_leiste_unten(s);
    /* Datum und Kasse gibt es noch nicht */
    (void)eb_zeichne_schmuck(EB_SCHMUCK_LEISTE, 0, 0, eb_spiel_knopf_x(s, EB_KNOPF_PAUSE),
                             EB_LEISTE_HOEHE, 0);
}

void eb_bild_zeichnen(const eb_spiel *s, uint8_t mit_zeiger)
{
    const eb_blick b = blick(&s->ansicht);

    if (s->kein_spiel && s->fenster >= EB_FENSTER_MENUE) {
        titel_zeichnen(s);
        if (mit_zeiger) {
            zeiger_zeichnen(&s->ansicht);
        }
        return;
    }
    gelaende_zeichnen(&s->ansicht, &s->welt->karte);
    eb_bauten_staedte(&b, s->welt);
    if (s->overlay != EB_OVERLAY_KEINES) {
        ausbleichen(&s->ansicht);
    }
    if (s->overlay == EB_OVERLAY_AUSLASTUNG) {
        auslastung_zeichnen(s);
    } else {
        gleise_zeichnen(&s->ansicht, s->welt, s->firma);
    }
    if (s->overlay == EB_OVERLAY_TELEGRAF) {
        const int dicke = s->ansicht.stufe == EB_STUFE_WEIT ? 2 : 4;

        leitungen_malen(&s->ansicht, s->welt, s->firma, dicke + 2, EB_FARBE_SCHWARZ);
        leitungen_malen(&s->ansicht, s->welt, s->firma, dicke, 12);
    } else if (s->ansicht.stufe != EB_STUFE_WEIT) {
        uint8_t i;

        for (i = 0; i < EB_MAX_FIRMEN; i++) {
            leitungen_malen(&s->ansicht, s->welt, i, 0, EB_FARBE_TEXT);
        }
    }
    if (mit_kreisen(s)) {
        kreise_zeichnen(s);
    }
    if (s->ansicht.stufe == EB_STUFE_WEIT) {
        halteplaetze_zeichnen(&s->ansicht, &s->welt->karte);
    } else {
        eb_bauten_bahnhoefe(&b, s->welt);
    }
    zuege_zeichnen(s);
    staedte_zeichnen(s);
    fahrplan_zeichnen(s);
    plan_zeichnen(s);
    eb_spiel_bauleiste(s);
    eb_overlay_zeichnen(s);
    eb_hinweis_zeichnen(s);
    eb_fenster_zeichnen(s);
    /* Zuletzt, sie verdecken, was über die Karte hinausragt */
    eb_spiel_leiste_oben(s);
    eb_spiel_leiste_unten(s);
    if (mit_zeiger) {
        eb_spiel_preisschild(s);
        zeiger_zeichnen(&s->ansicht);
    }
}
