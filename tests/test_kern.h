/* Gemeinsame Teile der Kerntests */
#ifndef TEST_KERN_H
#define TEST_KERN_H

#include "eb_welt.h"

extern eb_welt speicher_a;
extern eb_welt speicher_b;

void pruefe(int bedingung, const char *beschreibung);

/* Passen Karte, Bahnhofsliste und Firmen zusammen? */
int widerspruchsfrei(const eb_welt *w);

/* Kein Zusammenstoß: Jedes belegte Feld gehört zu genau einem fahrenden Zug */
int belegung_stimmt(const eb_welt *w);

void test_zug(void);
void test_stadt(void);
void test_bank(void);
void test_boerse(void);
void test_rang(void);
void test_szenario(void);
void test_gegner(void);
void test_geld(void);
void test_kreuzung(void);
void test_nachricht(void);
void test_stand(void);
void test_telegraf(void);
void test_wegsuche(void);

#endif
