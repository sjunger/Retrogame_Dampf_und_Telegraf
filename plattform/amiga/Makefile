# Wird von bauen.sh im Container aufgerufen, aus dem Projektordner heraus.
CC = m68k-amigaos-gcc
ZIEL = bau/amiga
# Texte und Schrift, erzeugt von "cmake --workflow --preset daten"
ERZEUGT = bau/daten/erzeugt
KOPF = $(wildcard kern/*.h oberflaeche/*.h plattform/amiga/*.h plattform/amiga/*/*.h) \
	$(ERZEUGT)/eb_texte.h $(ERZEUGT)/eb_schrift.h $(ERZEUGT)/eb_daten_texte.h \
	$(ERZEUGT)/eb_standarddaten.h $(ERZEUGT)/eb_pruefdaten.h plattform/amiga/Makefile

KERN = $(notdir $(wildcard kern/*.c))
OBERFLAECHE = $(notdir $(wildcard oberflaeche/*.c)) eb_texte_daten.c eb_schrift.c \
	eb_daten_texte.c eb_standarddaten.c
GRAFIK = system.c testbild.c anzeige.c
# Das Spiel. ablauf.o bringt eine ganze Spielwelt mit.
SPIELGRAFIK = geraet_amiga.o datei_amiga.o datei.o leinwand_amiga.o eingabe.o gelaende.o zelle.o kartenbild.o eb_altgrafik.o spielbild.o schmuck.o eingaben.o \
	klang.o ton_amiga.o eb_alttoene.o

# nix13: C-Laufzeit, die ab Kickstart 1.3 läuft
FLAGS = -O2 -Wall -Wextra -Werror -mcrt=nix13 -Ikern -Ioberflaeche -I$(ERZEUGT) -Iplattform/amiga -Iwerkzeuge
# Eigener Code ist strenges C99, nur die Amiga-Kopfdateien brauchen Erweiterungen
C99 = -std=c99 -pedantic-errors

PROGRAMME = messung pruefsumme texttest
alle: $(foreach v,ocs aga,$(addprefix $(ZIEL)/,$(addsuffix -$(v),$(PROGRAMME)))) $(addprefix $(ZIEL)/,spiel-ocs spiel-aga spiel256 startblock ramsperre wbstart probe probe-aga spieltest spieltest-aga dauerlauf dauerlauf-aga)

define version
$(ZIEL)/$(1)/%.o: kern/%.c $(KOPF)
	@mkdir -p $$(@D)
	$(CC) $(2) $(C99) $$(FLAGS) -c $$< -o $$@
$(ZIEL)/$(1)/%.o: oberflaeche/%.c $(KOPF)
	@mkdir -p $$(@D)
	$(CC) $(2) $(C99) $$(FLAGS) -c $$< -o $$@
$(ZIEL)/$(1)/%.o: $(ERZEUGT)/%.c $(KOPF)
	@mkdir -p $$(@D)
	$(CC) $(2) $(C99) $$(FLAGS) -c $$< -o $$@
$(ZIEL)/$(1)/pruefsumme.o $(ZIEL)/$(1)/pruefnetz.o: $(ZIEL)/$(1)/%.o: werkzeuge/%.c werkzeuge/pruefnetz.h $(KOPF)
	@mkdir -p $$(@D)
	$(CC) $(2) $(C99) $$(FLAGS) -c $$< -o $$@
$(ZIEL)/$(1)/test_text.o: tests/test_text.c $(KOPF)
	@mkdir -p $$(@D)
	$(CC) $(2) $(C99) $$(FLAGS) -c $$< -o $$@
$(ZIEL)/$(1)/%.o: plattform/amiga/%.c $(KOPF)
	@mkdir -p $$(@D)
	$(CC) $(2) -std=gnu99 $$(FLAGS) -Iplattform/amiga/$(1) -c $$< -o $$@
$(ZIEL)/$(1)/%.o: plattform/amiga/$(1)/%.c $(KOPF)
	@mkdir -p $$(@D)
	$(CC) $(2) -std=gnu99 $$(FLAGS) -Iplattform/amiga/$(1) -c $$< -o $$@

$(ZIEL)/$(1)/messung.o: werkzeuge/pruefnetz.h
$(ZIEL)/messung-$(1): $(addprefix $(ZIEL)/$(1)/,messung.o pruefnetz.o eb_pruefdaten.o $(GRAFIK:.c=.o) $(OBERFLAECHE:.c=.o) $(KERN:.c=.o))
$(ZIEL)/pruefsumme-$(1): $(addprefix $(ZIEL)/$(1)/,pruefsumme.o pruefnetz.o eb_pruefdaten.o $(KERN:.c=.o))
$(ZIEL)/texttest-$(1): $(addprefix $(ZIEL)/$(1)/,test_text.o eb_text.o eb_texte_daten.o eb_schrift.o)
$(addprefix $(ZIEL)/,$(addsuffix -$(1),$(PROGRAMME))):
	$(CC) $(2) -mcrt=nix13 -s $$^ -o $$@
endef

# Spiel, Bedienungstest und Machbarkeitsprobe, OCS
SPIELFLAGS = -m68000 -std=gnu99 $(FLAGS) -DEB_EBENEN=5 -Iplattform/amiga/ocs -Iplattform/alt
ALTKOPF = $(KOPF) $(ERZEUGT)/eb_altgrafik.h $(ERZEUGT)/eb_alttoene.h $(wildcard plattform/alt/*.h) werkzeuge/pruefnetz.h
# Was selten läuft, platzsparend: Mit 1 MB zählt jedes KB
KLEIN = eb_aufgabenfenster eb_bankfenster eb_boersenfenster eb_fenster eb_hinweis eb_menue eb_rangfenster \
	eb_spielstand eb_zeitung eb_zugfenster eb_spielleisten eb_blatt eb_stand eb_szenario
$(addprefix $(ZIEL)/ocs/,$(addsuffix .o,$(KLEIN))): FLAGS += -Os
$(addprefix $(ZIEL)/spiel/,sprachwahl.o ablage.o datei.o datei_amiga.o ablauf.o eingaben.o klang.o ton_amiga.o): SPIELFLAGS += -Os
# Bildaufbau: hier zählt jede Mikrosekunde
$(addprefix $(ZIEL)/spiel/,spielbild.o leinwand_amiga.o): SPIELFLAGS += -O3
$(ZIEL)/spiel/%.o: plattform/alt/%.c $(ALTKOPF)
	@mkdir -p $(@D)
	$(CC) $(SPIELFLAGS) -c $< -o $@
$(ZIEL)/spiel/%.o: plattform/amiga/%.c $(ALTKOPF)
	@mkdir -p $(@D)
	$(CC) $(SPIELFLAGS) -c $< -o $@
$(addprefix $(ZIEL)/spiel/,eb_altgrafik.o eb_alttoene.o): $(ZIEL)/spiel/%.o: $(ERZEUGT)/%.c $(ALTKOPF)
	@mkdir -p $(@D)
	$(CC) $(SPIELFLAGS) -c $< -o $@

# Mit 1 MB passt das Programm nur, wenn es sich auf beide Hälften des Speichers
# verteilt: Spielwelt und Programm in die eine, der Bildaufbau und alle festen
# Daten zum Bild ins Chip-RAM. Von selbst landet die Spielwelt dort und nimmt
# dem Bild den Platz weg.
OBJCOPY = m68k-amigaos-objcopy
$(addprefix $(ZIEL)/spiel/chip-,gelaende.o zelle.o kartenbild.o): $(ZIEL)/spiel/chip-%.o: $(ZIEL)/spiel/%.o
	$(OBJCOPY) --rename-section .bss=.bsschip $< $@
FESTE_DATEN = eb_standarddaten.o eb_daten_texte.o eb_schrift.o
$(addprefix $(ZIEL)/spiel/chip-,$(FESTE_DATEN) eb_texte_daten.o): $(ZIEL)/spiel/chip-%.o: $(ZIEL)/ocs/%.o
	@mkdir -p $(@D)
	$(OBJCOPY) --rename-section .text=.datachip,alloc,load,data,contents $< $@

$(addprefix $(ZIEL)/spiel/chip-,eb_altgrafik.o eb_alttoene.o): $(ZIEL)/spiel/chip-%.o: $(ZIEL)/spiel/%.o
	$(OBJCOPY) --rename-section .text=.datachip,alloc,load,data,contents $< $@

# Das Spiel lädt nur die Texte einer Sprache, die Probe enthält beide
SPIEL = $(addprefix $(ZIEL)/spiel/,ablauf.o ablage.o sprachwahl.o)
FESTE_TEXTE = $(ZIEL)/ocs/eb_texte_fest.o $(ZIEL)/spiel/chip-eb_texte_daten.o
IM_CHIP = gelaende.o zelle.o kartenbild.o eb_altgrafik.o eb_alttoene.o $(FESTE_DATEN)
# leinwand_amiga.o muss davor stehen, es kennzeichnet die beiden Abschnitte
GEMEINSAM = $(addprefix $(ZIEL)/spiel/,$(filter-out $(IM_CHIP),$(SPIELGRAFIK))) \
	$(addprefix $(ZIEL)/spiel/chip-,$(IM_CHIP)) \
	$(addprefix $(ZIEL)/ocs/,system.o anzeige.o $(filter-out $(IM_CHIP) eb_texte_fest.o eb_texte_daten.o,$(OBERFLAECHE:.c=.o)) $(KERN:.c=.o))
$(ZIEL)/spiel-ocs: $(ZIEL)/spiel/main.o $(SPIEL) $(GEMEINSAM)
	$(CC) -m68000 -mcrt=nix13 -s $^ -o $@
$(ZIEL)/spieltest: $(addprefix $(ZIEL)/spiel/,spieltest.o pruefhilfe.o probe_amiga.o) $(SPIEL) $(GEMEINSAM)
	$(CC) -m68000 -mcrt=nix13 -s $^ -o $@
$(ZIEL)/dauerlauf: $(addprefix $(ZIEL)/spiel/,dauerlauf.o pruefhilfe.o probe_amiga.o) $(SPIEL) $(GEMEINSAM)
	$(CC) -m68000 -mcrt=nix13 -s $^ -o $@
$(ZIEL)/probe: $(addprefix $(ZIEL)/spiel/,probe.o probe_amiga.o) $(addprefix $(ZIEL)/ocs/,pruefnetz.o eb_pruefdaten.o) $(FESTE_TEXTE) $(GEMEINSAM)
	$(CC) -m68000 -mcrt=nix13 -s $^ -o $@

# Dasselbe mit 256 Farben für den Amiga 1200. Ins Chip-RAM
# muss nur, was Blitter und Tonchip lesen: fertige Kacheln und Aufnahmen.
AGAFLAGS = -m68020 -std=gnu99 $(FLAGS) -O3 -DEB_EBENEN=8 -Iplattform/amiga/aga -Iplattform/alt
# Was die Karte zeichnet, passt mit -O2 besser in den kleinen Zwischenspeicher des
# 68020 und ist dadurch schneller
$(addprefix $(ZIEL)/spiel-256/,gelaende_256.o zelle.o): AGAFLAGS += -O2
$(ZIEL)/spiel-256/%.o: plattform/alt/%.c $(ALTKOPF)
	@mkdir -p $(@D)
	$(CC) $(AGAFLAGS) -c $< -o $@
$(ZIEL)/spiel-256/%.o: plattform/amiga/%.c $(ALTKOPF)
	@mkdir -p $(@D)
	$(CC) $(AGAFLAGS) -c $< -o $@
$(addprefix $(ZIEL)/spiel-256/,eb_altgrafik.o eb_alttoene.o): $(ZIEL)/spiel-256/%.o: $(ERZEUGT)/%.c $(ALTKOPF)
	@mkdir -p $(@D)
	$(CC) $(AGAFLAGS) -c $< -o $@
$(ZIEL)/spiel-256/chip-gelaende_256.o: $(ZIEL)/spiel-256/gelaende_256.o
	$(OBJCOPY) --rename-section .bss=.bsschip $< $@
$(ZIEL)/spiel-256/chip-eb_alttoene.o: $(ZIEL)/spiel-256/eb_alttoene.o
	$(OBJCOPY) --rename-section .text=.datachip,alloc,load,data,contents $< $@
IM_CHIP_AGA = gelaende_256.o eb_alttoene.o
GEMEINSAM_AGA = $(addprefix $(ZIEL)/spiel-256/,$(filter-out gelaende.o $(IM_CHIP_AGA),$(SPIELGRAFIK))) \
	$(addprefix $(ZIEL)/spiel-256/chip-,$(IM_CHIP_AGA)) \
	$(addprefix $(ZIEL)/aga/,system.o anzeige.o $(filter-out eb_texte_fest.o eb_texte_daten.o,$(OBERFLAECHE:.c=.o)) $(KERN:.c=.o))
FESTE_TEXTE_AGA = $(addprefix $(ZIEL)/aga/,eb_texte_fest.o eb_texte_daten.o)
SPIEL_AGA = $(addprefix $(ZIEL)/spiel-256/,ablauf.o ablage.o sprachwahl.o)
$(ZIEL)/spiel256: $(ZIEL)/spiel-256/main.o $(SPIEL_AGA) $(GEMEINSAM_AGA)
	$(CC) -m68020 -mcrt=nix13 -s $^ -o $@
$(ZIEL)/spieltest-aga: $(addprefix $(ZIEL)/spiel-256/,spieltest.o pruefhilfe.o probe_amiga.o) $(SPIEL_AGA) $(GEMEINSAM_AGA)
	$(CC) -m68020 -mcrt=nix13 -s $^ -o $@
$(ZIEL)/dauerlauf-aga: $(addprefix $(ZIEL)/spiel-256/,dauerlauf.o pruefhilfe.o probe_amiga.o) $(SPIEL_AGA) $(GEMEINSAM_AGA)
	$(CC) -m68020 -mcrt=nix13 -s $^ -o $@
$(ZIEL)/probe-aga: $(addprefix $(ZIEL)/spiel-256/,probe.o probe_amiga.o) $(addprefix $(ZIEL)/aga/,pruefnetz.o eb_pruefdaten.o) $(FESTE_TEXTE_AGA) $(GEMEINSAM_AGA)
	$(CC) -m68020 -mcrt=nix13 -s $^ -o $@

# Prüft das Gerät und lädt dann spiel256. Mit -m68000, damit der Hinweis auch auf
# einem Amiga 500 erscheint, und ohne C-Laufzeit, siehe starter.c
$(ZIEL)/ocs/starter.o: $(ERZEUGT)/eb_starthinweis.h
$(ZIEL)/ocs/starter.o: FLAGS += -Os -fno-toplevel-reorder
$(ZIEL)/spiel-aga: $(ZIEL)/ocs/starter.o
	$(CC) -m68000 -nostdlib -s $^ -o $@

# Startcode der Disketten, ohne Kopf: Er steht direkt in den ersten beiden Sektoren
$(ZIEL)/startblock: plattform/amiga/startblock.S plattform/amiga/Makefile
	@mkdir -p $(@D)
	$(CC) -m68000 -c $< -o $@.o
	$(OBJCOPY) -O binary -j .text $@.o $@

$(ZIEL)/ramsperre $(ZIEL)/wbstart: $(ZIEL)/%: $(ZIEL)/ocs/%.o
	$(CC) -m68000 -mcrt=nix13 -s $^ -o $@

$(eval $(call version,ocs,-m68000))
$(eval $(call version,aga,-m68020))
# Kern und Oberfläche sind mit -O2 kleiner und trotzdem schneller, siehe oben

.PHONY: alle
.SECONDARY:
