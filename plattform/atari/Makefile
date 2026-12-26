# Wird von bauen.sh im Container aufgerufen, aus dem Projektordner heraus.
CC = m68k-atari-mintelf-gcc
CMINI = /opt/libcmini
ZIEL = bau/atari
KERN = $(wildcard kern/*.c)
KOPF = $(wildcard kern/*.h) $(wildcard plattform/atari/include/*.h)
# Texte und Schrift, erzeugt von "cmake --workflow --preset daten"
ERZEUGT = bau/daten/erzeugt
TEXTE = oberflaeche/eb_text.c $(ERZEUGT)/eb_texte_daten.c $(ERZEUGT)/eb_schrift.c
DATENKOPF = $(ERZEUGT)/eb_daten_texte.h $(ERZEUGT)/eb_standarddaten.h $(ERZEUGT)/eb_pruefdaten.h $(ERZEUGT)/eb_altgrafik.h
TEXTKOPF = oberflaeche/eb_text.h $(ERZEUGT)/eb_texte.h $(ERZEUGT)/eb_schrift.h \
	$(wildcard plattform/atari/include/*.h)
FLAGS = -std=c99 -pedantic-errors -O2 -Wall -Wextra -Werror -m68000 -Ikern \
	-Ioberflaeche -I$(ERZEUGT) \
	-nostdinc -isystem plattform/atari/include -isystem $(CMINI)/include \
	-isystem $(shell $(CC) -print-file-name=include)
BIBLIOTHEKEN = -L$(CMINI)/lib -lcmini -lgcc

# Eigener Code ist strenges C99, nur die Atari-Kopfdateien brauchen Erweiterungen
ATARIFLAGS = $(subst -std=c99 -pedantic-errors,-std=gnu99,$(FLAGS)) -Iplattform/atari -Iplattform/alt -DEB_EBENEN=4
GRAFIK = plattform/atari/bild.c plattform/atari/system.c plattform/atari/geraet_st.c plattform/atari/leinwand_st.c plattform/atari/leinwand_sw.c \
	plattform/atari/datei_st.c plattform/alt/datei.c \
	plattform/alt/gelaende.c plattform/alt/zelle.c plattform/alt/kartenbild.c plattform/alt/spielbild.c plattform/alt/schmuck.c plattform/alt/eingaben.c \
	plattform/alt/klang.c plattform/atari/ton_st.c
GEMEINSAM = $(KERN) $(filter-out oberflaeche/eb_texte_fest.c,$(wildcard oberflaeche/*.c)) $(ERZEUGT)/eb_schrift.c \
	$(ERZEUGT)/eb_daten_texte.c $(ERZEUGT)/eb_standarddaten.c
OBJEKTE = $(addprefix $(ZIEL)/,$(notdir $(GEMEINSAM:.c=.o) $(GRAFIK:.c=.o))) $(ZIEL)/eb_altgrafik.o
# Das Spiel lädt nur die Texte einer Sprache, Messung und Probe enthalten beide
SPIEL = $(addprefix $(ZIEL)/,ablauf.o ablage.o sprachwahl.o)
FESTE_TEXTE = $(addprefix $(ZIEL)/,eb_texte_fest.o eb_texte_daten.o)
ALLE_KOPF = $(KOPF) $(TEXTKOPF) $(DATENKOPF) $(wildcard oberflaeche/*.h plattform/atari/*.h plattform/alt/*.h) werkzeuge/pruefnetz.h plattform/atari/Makefile
vpath %.c kern oberflaeche $(ERZEUGT)
vpath pruefnetz.c werkzeuge

alle: $(ZIEL)/PRUEF.TOS $(ZIEL)/ABNAHME.TOS $(ZIEL)/TEXTTEST.TOS $(ZIEL)/SPIEL.PRG $(ZIEL)/MESSUNG.TOS $(ZIEL)/PROBE.PRG $(ZIEL)/TEST.PRG $(ZIEL)/LAUF.PRG

$(ZIEL)/%.o: plattform/atari/%.c $(ALLE_KOPF)
	mkdir -p $(ZIEL)
	$(CC) $(ATARIFLAGS) -c $< -o $@

$(ZIEL)/%.o: %.c $(ALLE_KOPF)
	mkdir -p $(ZIEL)
	$(CC) $(FLAGS) -c $< -o $@

$(ZIEL)/eb_altgrafik.o: $(ERZEUGT)/eb_altgrafik.c $(ALLE_KOPF)
	mkdir -p $(ZIEL)
	$(CC) $(ATARIFLAGS) -c $< -o $@

$(ZIEL)/SPIEL.PRG: $(ZIEL)/main.o $(SPIEL) $(OBJEKTE)
	$(CC) -m68000 -s -nostdlib $(CMINI)/lib/crt0.o $^ $(BIBLIOTHEKEN) -o $@

# Hier zählt jede Mikrosekunde. Überall wäre das Programm 40 KB größer.
$(ZIEL)/eb_zug.o $(ZIEL)/eb_zugfolge.o $(ZIEL)/eb_wegsuche.o: FLAGS += -O3
$(ZIEL)/messung.o $(ZIEL)/probe.o: ATARIFLAGS += -Iwerkzeuge
$(ZIEL)/pruefnetz.o: FLAGS += -Iwerkzeuge
$(ZIEL)/MESSUNG.TOS: $(ZIEL)/messung.o $(ZIEL)/pruefnetz.o $(ZIEL)/eb_pruefdaten.o $(FESTE_TEXTE) $(OBJEKTE)
	$(CC) -m68000 -s -nostdlib $(CMINI)/lib/crt0.o $^ $(BIBLIOTHEKEN) -o $@

# Bildaufbau: hier zählt jede Mikrosekunde
$(ZIEL)/gelaende.o $(ZIEL)/zelle.o $(ZIEL)/kartenbild.o $(ZIEL)/spielbild.o $(ZIEL)/leinwand_st.o $(ZIEL)/leinwand_sw.o: ATARIFLAGS += -O3
$(ZIEL)/%.o: plattform/alt/%.c $(ALLE_KOPF)
	mkdir -p $(ZIEL)
	$(CC) $(ATARIFLAGS) -c $< -o $@

# Machbarkeitsprobe, Bedienungstest und Dauerlauf für Phase 5a
$(ZIEL)/PROBE.PRG: $(addprefix $(ZIEL)/,probe.o probe_st.o pruefnetz.o eb_pruefdaten.o) $(FESTE_TEXTE) $(OBJEKTE)
	$(CC) -m68000 -s -nostdlib $(CMINI)/lib/crt0.o $^ $(BIBLIOTHEKEN) -o $@
$(ZIEL)/TEST.PRG: $(addprefix $(ZIEL)/,spieltest.o pruefhilfe.o probe_st.o) $(SPIEL) $(OBJEKTE)
	$(CC) -m68000 -s -nostdlib $(CMINI)/lib/crt0.o $^ $(BIBLIOTHEKEN) -o $@
$(ZIEL)/LAUF.PRG: $(addprefix $(ZIEL)/,dauerlauf.o pruefhilfe.o probe_st.o) $(SPIEL) $(OBJEKTE)
	$(CC) -m68000 -s -nostdlib $(CMINI)/lib/crt0.o $^ $(BIBLIOTHEKEN) -o $@

# Dasselbe Programm mit 10 und, für die Abnahme, mit 50 Jahren
$(ZIEL)/ABNAHME.TOS: FLAGS += -DEB_PRUEF_TICKS=72000
$(ZIEL)/PRUEF.TOS $(ZIEL)/ABNAHME.TOS: werkzeuge/pruefsumme.c werkzeuge/pruefnetz.c werkzeuge/pruefnetz.h $(KERN) $(ERZEUGT)/eb_pruefdaten.c $(KOPF) $(DATENKOPF) plattform/atari/Makefile
	mkdir -p $(ZIEL)
	$(CC) $(FLAGS) -s -nostdlib $(CMINI)/lib/crt0.o werkzeuge/pruefsumme.c \
		werkzeuge/pruefnetz.c $(KERN) \
		$(ERZEUGT)/eb_pruefdaten.c $(BIBLIOTHEKEN) -o $@

$(ZIEL)/TEXTTEST.TOS: tests/test_text.c $(TEXTE) $(TEXTKOPF) plattform/atari/Makefile
	mkdir -p $(ZIEL)
	$(CC) $(FLAGS) -s -nostdlib $(CMINI)/lib/crt0.o tests/test_text.c $(TEXTE) $(BIBLIOTHEKEN) -o $@

.PHONY: alle
