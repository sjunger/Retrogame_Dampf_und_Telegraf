#include "eb_text.h"

#include <stddef.h>

#include "eb_schrift.h"

#define KOPF 10
#define NEUE_ZEILE 10

/* Byteweise lesen: gleiche Reihenfolge überall, keine ungeraden Adressen */
static uint16_t lies_u16(const uint8_t *d)
{
    return (uint16_t)(((uint16_t)d[0] << 8) | d[1]);
}

static uint32_t lies_u32(const uint8_t *d)
{
    return ((uint32_t)lies_u16(d) << 16) | lies_u16(d + 2);
}

uint8_t eb_texte_oeffnen(eb_texte *texte, const uint8_t *daten, uint32_t groesse)
{
    uint16_t i;

    texte->daten = NULL;
    if (daten == NULL || groesse < (uint32_t)KOPF + 2 * (uint32_t)EB_TEXT_ANZAHL + 1
        || daten[0] != 0x45 || daten[1] != 0x42 || daten[2] != 0x54 || daten[3] != 0x58
        || lies_u32(daten + 4) != EB_TEXT_KENNUNG || lies_u16(daten + 8) != EB_TEXT_ANZAHL
        || daten[groesse - 1] != 0) {
        return 0;
    }
    for (i = 0; i < EB_TEXT_ANZAHL; i++) {
        if (lies_u16(daten + KOPF + 2 * i) >= groesse) {
            return 0;
        }
    }
    texte->daten = daten;
    return 1;
}

const uint8_t *eb_text(const eb_texte *texte, uint16_t nummer)
{
    static const uint8_t leer[1] = {0};

    if (texte->daten == NULL || nummer >= EB_TEXT_ANZAHL) {
        return leer;
    }
    return texte->daten + lies_u16(texte->daten + KOPF + 2 * nummer);
}

uint16_t eb_text_mehrzahl(uint16_t nummer_eins, int32_t anzahl)
{
    return (uint16_t)(anzahl == 1 ? nummer_eins : nummer_eins + 1);
}

uint16_t eb_text_zahl(const eb_texte *texte, int32_t wert, uint8_t *ziel, uint16_t groesse)
{
    /* Von hinten gefüllt: 10 Ziffern, 3 Tausenderzeichen, Vorzeichen */
    uint8_t puffer[14];
    uint32_t rest = wert < 0 ? (uint32_t)0 - (uint32_t)wert : (uint32_t)wert;
    uint16_t anfang = sizeof(puffer);
    uint16_t laenge, i;
    uint8_t ziffern = 0;

    if (groesse == 0) {
        return 0;
    }
    do {
        if (ziffern == 3) {
            puffer[--anfang] = eb_text(texte, TXT_TAUSENDERZEICHEN)[0];
            ziffern = 0;
        }
        puffer[--anfang] = (uint8_t)(48 + rest % 10);
        rest /= 10;
        ziffern++;
    } while (rest != 0);
    if (wert < 0) {
        puffer[--anfang] = 45;
    }
    laenge = (uint16_t)(sizeof(puffer) - anfang);
    if (laenge >= groesse) {
        laenge = 0;
    }
    for (i = 0; i < laenge; i++) {
        ziel[i] = puffer[anfang + i];
    }
    ziel[laenge] = 0;
    return laenge;
}

uint16_t eb_text_nummer(uint16_t wert, uint8_t *ziel, uint16_t groesse)
{
    uint16_t laenge = 1;
    uint16_t rest = wert;
    uint16_t i;

    for (; rest >= 10; rest /= 10) {
        laenge++;
    }
    if (groesse == 0) {
        return 0;
    }
    if (laenge >= groesse) {
        laenge = 0;
    }
    for (i = laenge; i > 0; i--) {
        ziel[i - 1] = (uint8_t)(48 + wert % 10);
        wert /= 10;
    }
    ziel[laenge] = 0;
    return laenge;
}

uint16_t eb_text_menge(const eb_texte *texte, uint16_t hundertstel, uint8_t *ziel,
                       uint16_t groesse)
{
    /* Erst teilen, dann runden: So passt alles in 16 Bit */
    uint16_t zehntel = (uint16_t)(hundertstel / 10 + (hundertstel % 10 >= 5));
    uint16_t laenge;

    if (zehntel == 0 && hundertstel > 0) {
        zehntel = 1;
    }
    laenge = eb_text_zahl(texte, zehntel / 10, ziel, groesse);
    if (laenge + 2 >= groesse) {
        if (groesse > 0) {
            ziel[0] = 0;
        }
        return 0;
    }
    ziel[laenge] = eb_text(texte, TXT_KOMMA)[0];
    ziel[laenge + 1] = (uint8_t)(48 + zehntel % 10);
    ziel[laenge + 2] = 0;
    return (uint16_t)(laenge + 2);
}

uint16_t eb_text_einsetzen(const uint8_t *vorlage, const uint8_t *const *werte, uint8_t anzahl,
                           uint8_t *ziel, uint16_t groesse)
{
    uint16_t laenge = 0;

    if (groesse == 0) {
        return 0;
    }
    for (; *vorlage != 0; vorlage++) {
        if (*vorlage < NEUE_ZEILE) {
            const uint8_t *wert;

            if (*vorlage > anzahl) {
                continue;
            }
            for (wert = werte[*vorlage - 1]; *wert != 0 && laenge + 1 < groesse; wert++) {
                ziel[laenge++] = *wert;
            }
        } else if (laenge + 1 < groesse) {
            ziel[laenge++] = *vorlage;
        }
    }
    ziel[laenge] = 0;
    return laenge;
}

uint16_t eb_text_breite(const uint8_t *text)
{
    uint16_t breiteste = 0;
    uint16_t breite = 0;

    for (; *text != 0; text++) {
        if (*text == NEUE_ZEILE) {
            breite = 0;
        } else if (*text >= EB_SCHRIFT_ERSTES
                   && *text - EB_SCHRIFT_ERSTES < EB_SCHRIFT_ANZAHL) {
            breite = (uint16_t)(breite + eb_schrift_breite[*text - EB_SCHRIFT_ERSTES]);
        }
        if (breite > breiteste) {
            breiteste = breite;
        }
    }
    return breiteste;
}
