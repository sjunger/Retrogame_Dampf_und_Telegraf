#include "eb_schmuck.h"

#include "eb_lokbild.h"
#include "eb_szene.h"
#include "eb_zeichnen.h"

#define TITEL 13 /* wie EB_TITEL_HOEHE */
#define SCHLUSS 14

static void kasten(const eb_flaeche *f, int x, int y, int breite, int hoehe, uint8_t farbe)
{
    int i, j;

    for (j = y; j < y + hoehe; j++) {
        for (i = x; i < x + breite; i++) {
            eb_g_punkt(f, i, j, farbe);
        }
    }
}

/* Buchstabe -> Farbe */
static uint8_t farbe_von(char c)
{
    static const char zeichen[] = "kdrRowgsSmhHGLTbBpqzZeKnuW";
    static const uint8_t farben[] = {
        G_SCHWARZ, G_DUNKEL,   G_ROT,  G_ROT2, G_ROT3, G_WEISS,  G_STAHL,  G_SCHIEFER, G_SCHIEFER2,
        G_MESSING, G_HOLZ,     G_HOLZ2, G_LAUB2, G_LAUB3, G_TANNE1, G_WASSER2, G_TIEF, G_PUTZ,
        G_PUTZ2,   G_ZIEGEL,   G_ZIEGEL2, G_GLUT, G_KOHLE, G_KORN,  G_KORN2, G_WASSER};
    int i;

    for (i = 0; zeichen[i] != 0; i++) {
        if (zeichen[i] == c) {
            return farben[i];
        }
    }
    return 255;
}

static void malen(const eb_flaeche *f, int x, int y, const char *bild, int seite, int grau)
{
    int i;

    for (i = 0; bild[i] != 0; i++) {
        const uint8_t farbe = farbe_von(bild[i]);

        if (farbe != 255) {
            eb_g_punkt(f, x + i % seite, y + i / seite, grau ? G_PUTZ2 : farbe);
        }
    }
}

/* 13 x 11 Punkte passen in den Knopf, benutzt werden 11 x 11 */
static const char *const werkzeuge[11] = {
    /* Karte schieben: Kompass */
    ".....r....." "....rrR...." "....rrR...." "...srrRs..." ".ss.rrR.ss." "s...wwg...s"
    ".ss.wwg.ss." "...swwgs..." "....wwg...." "....wwg...." ".....g.....",
    /* Gleis */
    "..s.....s.." "HHHHHHHHHHH" "..s.....s.." "..s.....s.." "HHHHHHHHHHH" "..s.....s.."
    "..s.....s.." "HHHHHHHHHHH" "..s.....s.." "..s.....s.." "HHHHHHHHHHH",
    /* Bahnhof */
    ".....k....." "....kwk...." "..rrkkkrr.." ".rrrrrrrrr." "RRRRRRRRRRR" ".ppppppppq."
    ".pdpphhpdq." ".pdpphhpdq." ".ppphhhhpq." ".ppphhhhpq." "sssssssssss",
    /* Ausweichstelle: Signal */
    "..kkkkkk..." "..krrrwk..." "..kkkkkk..." "....s......" "....s......" "....s......"
    "..HHHHH...." "HH.....HH.." "HHHHHHHHHHH" "HH.....HH.." "..HHHHH....",
    /* Abriss: Spitzhacke */
    "...ssss...." ".sggggSSs.." "sg...hHSSs." "s....hH..Ss" "....hH....s" "....hH....."
    "...hH......" "...hH......" "..hH......." "..hH......." ".hH........",
    /* Telegraf */
    ".....h....." ".g.g.h.g.g." "HHHHHhHHHHH" ".....h....." "..g..h..g.." "..HHHhHHH.."
    ".....h....." ".....h....." ".....h....." "....hhh...." "..LLLGLLL..",
    /* Rückgängig */
    "...b......." "..bb......." ".bbbbbbb..." "bbbbbbbbb.." ".bbb...bbb." "..bb....bbW"
    "...b....bbW" "........bbW" ".......bbW." "...bbbbbW.." "...bbbbW...",
    /* Züge */
    "........kk." ".RRRR..mkkm" ".RbbR...kk." ".RbbRm..kk." ".RRRRTTTkkk" "rrrrrTGGGkk"
    "rRRRRTTTTkk" "kkkkkkkkkkk" ".kgk.kgk.rr" ".kkk.kkk.kk" "ggggggggggg",
    /* Bank: Taler */
    "...uuuuu..." "..unnnnnu.." ".unwnnnnmu." "unwnmmmnnmu" "unnnmunnnmu" "unnnmunnnmu"
    "unnnmunnnmu" "unnnmunnnmu" ".unmmmmmmu." "..ummmmmu.." "...uuuuu...",
    /* Overlays: Karte mit Kreisen */
    "ppppppppppq" "pLLLLpbbppq" "pLrrLLpbbpq" "prrrrLLpbpq" "prrrrLLpbbq" "pLrrLLLLpbq"
    "pLLLLLmmLpq" "pbbLLmmmmLq" "pbbbLmmmmLq" "ppbbbLmmLLq" "qqqqqqqqqqq",
    /* Menü */
    "..........." "HHHHHHHHHHH" "hhhhhhhhhhh" "..........." "..........." "HHHHHHHHHHH"
    "hhhhhhhhhhh" "..........." "..........." "HHHHHHHHHHH" "hhhhhhhhhhh"};

/* 9 x 9 Punkte */
static const char *const betriebe[8] = {
    /* Zeche */
    "..sss...." ".sgdgs..." "..sss...." "..HhH...." ".H.h.Hzzz" ".HhhhHzzz" ".H.h.HZZZ" "H..h..zdz" "H..h..zdz",
    /* Erzgrube: Spitzhacke auf Erz */
    ".gsssS..." "g..hH.S.." "...hH..S." "..hH....." "..hH....." ".hH..R..." ".hH.RrR.." "...RroRR." "..RrrRrRR",
    /* Schäferei */
    "........." "..wwwww.." ".wwwwwwdd" "wwwwwwddd" "wwwwwwwd." "gwwwwwg.." ".ggggg..." ".d...d..." ".d...d...",
    /* Bauernhof: Ähre */
    "....n...." "..n.n.n.." "..nunun.." "..n.n.n.." "..nunun.." "..n.n.n.." "...nun..." "....G...." "....G....",
    /* Hütte */
    "..g...g.." ".z..gz..." ".z...z..." ".z...z..." ".zz..zz.." "zzzzzzzzz" "zeezeezee" "ZeeZeeZee" "ZZZZZZZZZ",
    /* Weberei */
    "bwbwbwbwb" "wbwbwbwbw" "brbrbrbrb" "rbrbrbrbr" "bwbwbwbwb" "wbwbwbwbw" "brbrbrbrb" "rbrbrbrbr" "bwbwbwbwb",
    /* Mühle */
    "H.......H" ".Hw...wH." "..Hw.wH.." "...HsH..." "....H...." "..wHpHw.." ".wH.p.Hw." "wH.ppp.Hw" "...pdp...",
    /* Maschinenfabrik: Zahnrad */
    "...sss..." ".s.sgs.s." "..sgggs.." "ssgsssgSS" "sggs.sgSS" "ssgsssgSS" "..sggSS.." ".S.sSS.S." "...SSS..."};

/* Schatten aus jedem zweiten Punkt, darunter bleibt die Karte sichtbar */
static void schatten(const eb_flaeche *f, int x, int y, int breite, int hoehe)
{
    int i, j;

    for (j = 3; j < hoehe + 3; j++) {
        for (i = j < hoehe ? breite : 3; i < breite + 3; i++) {
            if ((x + i + y + j) % 2 != 0) {
                eb_g_punkt(f, x + i, y + j, G_SCHWARZ);
            }
        }
    }
}

static void holz(const eb_flaeche *f, int x, int y, int breite, int hoehe)
{
    int i, j;

    for (j = 0; j < hoehe; j++) {
        for (i = 0; i < breite; i++) {
            /* Maserung: lange, leicht versetzte Striche */
            const uint8_t w = eb_grafik_wurf((x + i) / 23, j, 51);

            eb_g_punkt(f, x + i, y + j,
                       j == 0 ? G_HOLZ : j == hoehe - 1 ? G_DUNKEL : w < 50 && (x + i) % 23 < 19 ? G_SCHWELLE : G_HOLZ2);
        }
    }
}

static void papier(const eb_flaeche *f, int x, int y, int breite, int hoehe)
{
    kasten(f, x, y, breite, hoehe, EB_FARBE_PAPIER);
    kasten(f, x, y, breite, 1, G_WEISS);
    kasten(f, x, y, 1, hoehe, G_WEISS);
    kasten(f, x, y + hoehe - 1, breite, 1, G_PUTZ2);
    kasten(f, x + breite - 1, y, 1, hoehe, G_PUTZ2);
}

static void kreuz(const eb_flaeche *f, int x, int y, uint8_t farbe)
{
    int i;

    for (i = 0; i < 7; i++) {
        kasten(f, x + i, y + i, 2, 1, farbe);
        kasten(f, x + 6 - i, y + i, 2, 1, farbe);
    }
}

static void knopf(const eb_flaeche *f, int x, int y, int breite, int hoehe, int wert)
{
    if (wert == 0) {
        kasten(f, x, y, breite, hoehe, G_PUTZ2);
        kasten(f, x + 1, y + 1, breite - 2, hoehe - 2, EB_FARBE_PAPIER);
        return;
    }
    kasten(f, x, y, breite, hoehe, G_DUNKEL);
    kasten(f, x + 1, y + 1, breite - 2, hoehe - 2, wert == 2 ? G_WEISS : G_PUTZ);
    /* Licht oben, Schatten unten. Eingeschaltet ist er gedrückt */
    kasten(f, x + 1, y + 1, breite - 2, 1, wert == 2 ? G_PUTZ2 : G_WEISS);
    kasten(f, x + 1, y + 1, 1, hoehe - 2, wert == 2 ? G_PUTZ2 : G_WEISS);
    if (wert != 2) {
        kasten(f, x + 1, y + hoehe - 2, breite - 2, 1, G_PUTZ2);
        kasten(f, x + breite - 2, y + 1, 1, hoehe - 2, G_PUTZ2);
    }
}

static void niete(const eb_flaeche *f, int x, int y)
{
    kasten(f, x, y, 2, 2, G_MESSING);
    eb_g_punkt(f, x, y, G_WEISS);
}

static void fenster(const eb_flaeche *f, int x, int y, int breite, int hoehe)
{
    schatten(f, x, y, breite, hoehe);
    kasten(f, x, y, breite, hoehe, G_SCHWARZ);
    holz(f, x + 1, y + 1, breite - 2, TITEL - 1);
    papier(f, x + 1, y + TITEL + 1, breite - 2, hoehe - TITEL - 2);
    kasten(f, x + breite - SCHLUSS, y + 1, 1, TITEL - 1, G_SCHWARZ);
    kreuz(f, x + breite - 11, y + 4, G_WEISS);
}

static void bilderrahmen(const eb_flaeche *f, int x, int y, int breite, int hoehe)
{
    schatten(f, x, y, breite, hoehe);
    kasten(f, x, y, breite, hoehe, G_SCHWARZ);
    holz(f, x + 1, y + 1, breite - 2, 3);
    holz(f, x + 1, y + hoehe - 4, breite - 2, 3);
    kasten(f, x + 1, y + 1, 3, hoehe - 2, G_HOLZ2);
    kasten(f, x + breite - 4, y + 1, 3, hoehe - 2, G_HOLZ2);
    niete(f, x + 1, y + 1);
    niete(f, x + breite - 3, y + 1);
    niete(f, x + 1, y + hoehe - 3);
    niete(f, x + breite - 3, y + hoehe - 3);
    eb_szene_landschaft(f, x + 4, y + 4, breite - 8, hoehe - 8);
}

uint8_t eb_schmuck(const eb_flaeche *f, uint8_t art, int x, int y, int breite, int hoehe, int wert)
{
    switch (art) {
    case EB_SCHMUCK_LEISTE:
        holz(f, x, y, breite, hoehe);
        break;
    case EB_SCHMUCK_FENSTER:
        fenster(f, x, y, breite, hoehe);
        break;
    case EB_SCHMUCK_KNOPF:
        knopf(f, x, y, breite, hoehe, wert);
        break;
    case EB_SCHMUCK_REITER:
        kasten(f, x, y, 1, hoehe, G_SCHWARZ);
        if (wert) {
            kasten(f, x + 1, y, breite - 1, hoehe + 1, EB_FARBE_PAPIER);
            kasten(f, x + 1, y, breite - 1, 1, G_WEISS);
        } else {
            holz(f, x + 1, y, breite - 1, hoehe);
        }
        break;
    case EB_SCHMUCK_SCHILD:
        schatten(f, x, y, breite, hoehe);
        kasten(f, x, y, breite, hoehe, (uint8_t)wert);
        papier(f, x + 1, y + 1, breite - 2, hoehe - 2);
        break;
    case EB_SCHMUCK_WERKZEUG:
        malen(f, x, y, werkzeuge[(wert & 255) % 11], 11, (wert & 256) != 0);
        break;
    case EB_SCHMUCK_BETRIEB:
        if (wert >= 8) {
            return 0;
        }
        malen(f, x, y, betriebe[wert], 9, 0);
        break;
    case EB_SCHMUCK_ZEITUNG:
        schatten(f, x, y, breite, hoehe);
        kasten(f, x, y, breite, hoehe, G_SEPIA2);
        papier(f, x + 1, y + 1, breite - 2, hoehe - 2);
        break;
    case EB_SCHMUCK_DRUCK:
        kasten(f, x, y, breite, hoehe, G_SEPIA);
        eb_szene_druck(f, x + 1, y + 1, breite - 2, hoehe - 2, wert);
        break;
    case EB_SCHMUCK_SZENE:
        bilderrahmen(f, x, y, breite, hoehe);
        break;
    case EB_SCHMUCK_LOK:
        return (uint8_t)eb_lokbild_lok(f, x, y, (uint8_t)wert);
    case EB_SCHMUCK_WAGEN:
        return (uint8_t)eb_lokbild_wagen(f, x, y, (uint8_t)(wert & 255), (wert & 256) != 0);
    default:
        return 0;
    }
    return 1;
}
