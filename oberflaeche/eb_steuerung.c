#include "eb_steuerung.h"

#define TASTEN_WEITE 6 /* Punkte je Monitorbild */
#define BILDER_HOECHSTENS 8

uint8_t eb_steuerung_start(eb_steuerung *s, int16_t breite, int16_t hoehe)
{
    const uint8_t *daten;
    uint32_t groesse;

    s->englisch = 0;
    s->taste_vorher = 0;
    s->laeuft = 1;
    eb_ansicht_start(&s->ansicht, breite, hoehe);
    daten = eb_texte_quelle(0, &groesse);
    return (uint8_t)(eb_texte_oeffnen(&s->texte, daten, groesse) != 0);
}

uint8_t eb_steuerung_schritt(eb_steuerung *s, const eb_eingabe *e, uint8_t bilder)
{
    eb_ansicht *a = &s->ansicht;
    uint8_t aktion = EB_AKTION_KEINE;
    const uint8_t *daten;
    uint32_t groesse;
    int16_t weite;

    if (bilder > BILDER_HOECHSTENS) {
        bilder = BILDER_HOECHSTENS;
    }
    weite = (int16_t)(bilder * TASTEN_WEITE);

    eb_ansicht_maus(a, (int16_t)(a->maus_x + e->maus_dx), (int16_t)(a->maus_y + e->maus_dy));
    if (e->maustaste != s->taste_vorher) {
        aktion = eb_ansicht_taste(a, &s->texte, e->maustaste);
        s->taste_vorher = e->maustaste;
    }
    eb_ansicht_schieben(a, (int16_t)((e->rechts - e->links) * weite),
                        (int16_t)((e->runter - e->hoch) * weite));
    if (e->ende) {
        s->laeuft = 0;
    }
    if (!e->sprache && aktion != EB_AKTION_SPRACHE) {
        return 0;
    }
    s->englisch ^= 1;
    daten = eb_texte_quelle(s->englisch, &groesse);
    (void)eb_texte_oeffnen(&s->texte, daten, groesse);
    return 1;
}
