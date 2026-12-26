/* Beide Sprachen sind Teil des Programms. Amiga und Atari ST laden stattdessen
   nur die gewählte von der Diskette, siehe plattform/alt/texte.c. */
#include "eb_text.h"

const uint8_t *eb_texte_quelle(uint8_t englisch, uint32_t *groesse)
{
    *groesse = englisch ? EB_TEXTE_EN_GROESSE : EB_TEXTE_DE_GROESSE;
    return englisch ? eb_texte_en : eb_texte_de;
}
