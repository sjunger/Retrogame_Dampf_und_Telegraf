/* Tests für Texte und Schrift. Läuft auf allen Plattformen, die Ausgabe
   kommt deshalb ohne Umlaute aus. Letzte Zeile: "texttest ok". */
#include <stdio.h>
#include <string.h>

#include "eb_schrift.h"
#include "eb_text.h"

static int fehler = 0;
static uint8_t kopie[16384];

static void pruefe(int bedingung, const char *beschreibung)
{
    if (!bedingung) {
        fehler++;
        printf("FEHLER: %s\n", beschreibung);
    }
}

static int gleich(const uint8_t *a, const char *b)
{
    return strcmp((const char *)a, b) == 0;
}

static void pruefe_zahl(const eb_texte *t, int32_t wert, const char *soll)
{
    uint8_t puffer[15];
    const uint16_t laenge = eb_text_zahl(t, wert, puffer, sizeof(puffer));

    pruefe(gleich(puffer, soll) && laenge == strlen(soll), soll);
}

int main(void)
{
    eb_texte de, en, kaputt;
    uint8_t ziel[64];
    uint8_t zahl[15];
    const uint8_t *werte[2];
    uint16_t i;

    pruefe(eb_texte_oeffnen(&de, eb_texte_de, EB_TEXTE_DE_GROESSE), "Deutsch oeffnen");
    pruefe(eb_texte_oeffnen(&en, eb_texte_en, EB_TEXTE_EN_GROESSE), "Englisch oeffnen");
    pruefe(gleich(eb_text(&de, TXT_BAHNHOF_BAUEN), "Bahnhof bauen"), "Text Deutsch");
    pruefe(gleich(eb_text(&en, TXT_BAHNHOF_BAUEN), "Build station"), "Text Englisch");
    pruefe(eb_text(&de, EB_TEXT_ANZAHL)[0] == 0, "unbekannte Nummer ergibt leeren Text");
    for (i = 0; i < EB_TEXT_ANZAHL; i++) {
        pruefe(eb_text(&de, i)[0] != 0 && eb_text(&en, i)[0] != 0, "kein Text ist leer");
    }

    /* Umlaut: "Huegel" mit ue als einem Zeichen, 6 Buchstaben, ein Zeichen ab 127 */
    pruefe(strlen((const char *)eb_text(&de, TXT_HUEGEL)) == 5
               && eb_text(&de, TXT_HUEGEL)[1] >= 127
               && eb_text(&de, TXT_HUEGEL)[1] < EB_SCHRIFT_ERSTES + EB_SCHRIFT_ANZAHL,
           "Umlaut ist ein Zeichen der eigenen Schrift");

    pruefe_zahl(&de, 0, "0");
    pruefe_zahl(&de, 999, "999");
    pruefe_zahl(&de, 1000, "1.000");
    pruefe_zahl(&en, 1000, "1,000");
    pruefe_zahl(&de, -12, "-12");
    pruefe_zahl(&de, 1002003, "1.002.003");
    pruefe_zahl(&de, 2147483647, "2.147.483.647");
    pruefe_zahl(&en, -2147483647 - 1, "-2,147,483,648");
    pruefe(eb_text_zahl(&de, 1000, zahl, 5) == 0 && zahl[0] == 0, "Zahl passt nicht ins Ziel");

    werte[0] = zahl;
    werte[1] = zahl;
    eb_text_zahl(&de, 1, zahl, sizeof(zahl));
    eb_text_einsetzen(eb_text(&de, eb_text_mehrzahl(TXT_TAGE_EINS, 1)), werte, 1, ziel, 64);
    pruefe(gleich(ziel, "vor 1 Tag"), "Einzahl");
    eb_text_zahl(&de, 1200, zahl, sizeof(zahl));
    eb_text_einsetzen(eb_text(&de, eb_text_mehrzahl(TXT_TAGE_EINS, 1200)), werte, 1, ziel, 64);
    pruefe(gleich(ziel, "vor 1.200 Tagen"), "Mehrzahl Deutsch");
    eb_text_zahl(&en, 0, zahl, sizeof(zahl));
    eb_text_einsetzen(eb_text(&en, eb_text_mehrzahl(TXT_TAGE_EINS, 0)), werte, 1, ziel, 64);
    pruefe(gleich(ziel, "0 days ago"), "Mehrzahl Englisch");
    eb_text_menge(&de, 65535, ziel, sizeof(ziel));
    pruefe(gleich(ziel, "655,4"), "Menge mit Komma, gerundet");
    eb_text_menge(&en, 1, ziel, sizeof(ziel));
    pruefe(gleich(ziel, "0.1"), "Kleinste Menge wird nicht zu 0");
    pruefe(eb_text_einsetzen(eb_text(&de, TXT_BAHNHOF_BAUEN), werte, 0, ziel, 8) == 7
               && gleich(ziel, "Bahnhof"),
           "zu langer Text wird abgeschnitten");

    pruefe(eb_text_breite((const uint8_t *)"0123456789") == 60, "Ziffern sind gleich breit");
    pruefe(eb_text_breite((const uint8_t *)"0\n00\n0") == 12, "Breite der laengsten Zeile");

    /* Beschaedigte Daten muessen auffallen */
    pruefe(EB_TEXTE_DE_GROESSE <= sizeof(kopie), "Puffer fuer den Test ist gross genug");
    if (EB_TEXTE_DE_GROESSE <= sizeof(kopie)) {
        memcpy(kopie, eb_texte_de, EB_TEXTE_DE_GROESSE);
        pruefe(!eb_texte_oeffnen(&kaputt, kopie, EB_TEXTE_DE_GROESSE - 2), "Datei zu kurz");
        kopie[5] ^= 1;
        pruefe(!eb_texte_oeffnen(&kaputt, kopie, EB_TEXTE_DE_GROESSE), "falsche Kennung");
        pruefe(eb_text(&kaputt, 0)[0] == 0, "beschaedigte Daten ergeben leeren Text");
    }

    printf(fehler == 0 ? "texttest ok\n" : "texttest fehlgeschlagen\n");
    return fehler == 0 ? 0 : 1;
}
