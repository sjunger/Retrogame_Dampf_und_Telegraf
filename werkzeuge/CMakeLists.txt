add_executable(textwandler textwandler.c lesen.c)
add_executable(datenwandler datenwandler.c spieldaten_lesen.c lesen.c)
add_executable(pruefsumme pruefsumme.c pruefnetz.c)
add_executable(spielstand spielstand.c pruefnetz.c)
add_executable(kartenbild kartenbild.c karte_bmp.c bmp.c)
add_executable(textbild textbild.c bmp.c)
add_executable(stdiskette stdiskette.c)
add_executable(amigasymbol amigasymbol.c)
add_executable(altgrafik altgrafik.c ../grafik/eb_grafik.c ../grafik/eb_landschaft.c ../grafik/eb_bauten.c
  ../grafik/eb_lokbild.c ../grafik/eb_schmuck.c ../grafik/eb_szene.c)
target_include_directories(altgrafik PRIVATE "${CMAKE_SOURCE_DIR}/grafik")
target_link_libraries(altgrafik PRIVATE eb_oberflaeche)
# Symbol der Pakete, auch für den Bau ohne Desktop
add_executable(programmsymbol programmsymbol.c png.c ../grafik/eb_symbol.c ../grafik/eb_grafik.c
  ../grafik/eb_landschaft.c ../grafik/eb_bauten.c ../grafik/eb_lokbild.c ../grafik/eb_schmuck.c
  ../grafik/eb_szene.c)
target_include_directories(programmsymbol PRIVATE "${CMAKE_SOURCE_DIR}/grafik")
target_link_libraries(programmsymbol PRIVATE eb_oberflaeche)
# Bausteine der Geräusche für den Amiga. Bindet ton/eb_toene.c ein
add_executable(alttoene alttoene.c)
target_include_directories(alttoene PRIVATE "${CMAKE_SOURCE_DIR}/ton")
target_link_libraries(alttoene PRIVATE eb_oberflaeche)
if(UNIX)
  target_link_libraries(alttoene PRIVATE m)
endif()
add_executable(standpruefer standpruefer.c)
# rechner.c steckt schon in mitschnitt.c
add_executable(mitschnitt mitschnitt.c strecke.c)
add_executable(beispielspiel beispielspiel.c strecke.c spieldaten_lesen.c lesen.c
  karte_bmp.c bmp.c)
add_executable(probespiel probespiel.c rechner.c strecke.c spieldaten_lesen.c lesen.c)
add_executable(gegnerspiel gegnerspiel.c spieldaten_lesen.c lesen.c)
target_link_libraries(textbild PRIVATE eb_oberflaeche)
target_link_libraries(standpruefer PRIVATE eb_oberflaeche)
target_link_libraries(mitschnitt PRIVATE eb_oberflaeche)
if(EB_DESKTOP)
  add_executable(blogbild blogbild.c png.c)
  target_link_libraries(blogbild PRIVATE eb_optionen eb_grafik)
  # Entwürfe für Amiga und Atari ST. Bindet eb_bild.c mit eigenem Gelände ein.
  add_executable(stilprobe_alt stilprobe/stilprobe_alt.c png.c vorfuehrung.c strecke.c)
  target_include_directories(stilprobe_alt PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/plattform/sdl")
  target_link_libraries(stilprobe_alt PRIVATE eb_optionen eb_grafik eb_oberflaeche)
  if(MSVC)
    target_compile_definitions(blogbild PRIVATE _CRT_SECURE_NO_WARNINGS)
    target_compile_definitions(stilprobe_alt PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()
endif()

# Fertig umgewandelte Spieldaten: eb_standarddaten für das Spiel (daten/spiel),
# eb_pruefdaten als fester Datensatz für Tests und Prüfsummen (tests/daten).
foreach(datensatz eb_standarddaten eb_pruefdaten)
  add_library(${datensatz} STATIC "${EB_ERZEUGT}/${datensatz}.c")
  add_dependencies(${datensatz} eb_daten)
  target_include_directories(${datensatz} PUBLIC "${EB_ERZEUGT}")
  target_link_libraries(${datensatz} PUBLIC eb_kern PRIVATE eb_optionen)
endforeach()
target_link_libraries(pruefsumme PRIVATE eb_pruefdaten)
target_link_libraries(spielstand PRIVATE eb_pruefdaten)
target_link_libraries(kartenbild PRIVATE eb_standarddaten)

foreach(werkzeug textwandler datenwandler pruefsumme spielstand kartenbild textbild stdiskette standpruefer mitschnitt amigasymbol programmsymbol altgrafik alttoene beispielspiel
    probespiel gegnerspiel)
  target_link_libraries(${werkzeug} PRIVATE eb_optionen eb_kern)
  if(MSVC)
    target_compile_definitions(${werkzeug} PRIVATE _CRT_SECURE_NO_WARNINGS)
  endif()
endforeach()

# Schrift und Texte umwandeln. Bei einem Fehler in den Texten bricht der Build ab.
set(eb_quellen
  "${CMAKE_SOURCE_DIR}/daten/schrift/schrift.txt"
  "${CMAKE_SOURCE_DIR}/daten/texte/felder.txt"
  "${CMAKE_SOURCE_DIR}/daten/projekt.txt"
  "${CMAKE_SOURCE_DIR}/daten/texte/de.txt"
  "${CMAKE_SOURCE_DIR}/daten/texte/en.txt")
if(EB_WANDLER)
  set(eb_textwandler "${EB_WANDLER}/textwandler")
  set(eb_datenwandler "${EB_WANDLER}/datenwandler")
else()
  set(eb_textwandler textwandler)
  set(eb_datenwandler datenwandler)
endif()
add_custom_command(
  OUTPUT "${EB_ERZEUGT}/eb_texte.h" "${EB_ERZEUGT}/eb_texte_daten.c"
    "${EB_ERZEUGT}/eb_schrift.h" "${EB_ERZEUGT}/eb_schrift.c" "${EB_ERZEUGT}/eb_starthinweis.h"
    "${EB_ERZEUGT}/texte_de.dat" "${EB_ERZEUGT}/texte_en.dat"
  COMMAND ${eb_textwandler} ${eb_quellen} "${EB_ERZEUGT}"
  DEPENDS ${eb_textwandler} ${eb_quellen}
  VERBATIM)

# Spieldaten umwandeln
set(eb_felder "${CMAKE_SOURCE_DIR}/daten/texte/felder.txt")
foreach(datei waren betriebe loks werte gegner)
  list(APPEND eb_spielquellen "${CMAKE_SOURCE_DIR}/daten/spiel/${datei}.txt")
  list(APPEND eb_pruefquellen "${CMAKE_SOURCE_DIR}/tests/daten/${datei}.txt")
endforeach()
foreach(datei staedte gelaende hoehen szenario)
  list(APPEND eb_spielquellen "${CMAKE_SOURCE_DIR}/daten/karte/${datei}.txt")
endforeach()
add_custom_command(
  OUTPUT "${EB_ERZEUGT}/eb_standarddaten.h" "${EB_ERZEUGT}/eb_standarddaten.c"
    "${EB_ERZEUGT}/eb_daten_texte.h" "${EB_ERZEUGT}/eb_daten_texte.c"
  COMMAND ${eb_datenwandler} "${CMAKE_SOURCE_DIR}/daten/spiel" eb_standarddaten "${EB_ERZEUGT}"
    "${eb_felder}" "${CMAKE_SOURCE_DIR}/daten/karte"
  DEPENDS ${eb_datenwandler} ${eb_spielquellen} "${eb_felder}"
  VERBATIM)
add_custom_command(
  OUTPUT "${EB_ERZEUGT}/eb_pruefdaten.h" "${EB_ERZEUGT}/eb_pruefdaten.c"
  COMMAND ${eb_datenwandler} "${CMAKE_SOURCE_DIR}/tests/daten" eb_pruefdaten "${EB_ERZEUGT}"
  DEPENDS ${eb_datenwandler} ${eb_pruefquellen}
  VERBATIM)

# Kartengrafik für Amiga OCS und Atari ST
if(NOT EB_WANDLER)
  add_custom_command(
    OUTPUT "${EB_ERZEUGT}/eb_altgrafik.h" "${EB_ERZEUGT}/eb_altgrafik.c"
      "${EB_ERZEUGT}/titel_amiga.bld" "${EB_ERZEUGT}/titel_aga.bld" "${EB_ERZEUGT}/titel_st.bld" "${EB_ERZEUGT}/titel_sw.bld"
    COMMAND altgrafik "${EB_ERZEUGT}"
    DEPENDS altgrafik
    VERBATIM)
  add_custom_command(
    OUTPUT "${EB_ERZEUGT}/eb_alttoene.h" "${EB_ERZEUGT}/eb_alttoene.c"
    COMMAND alttoene "${EB_ERZEUGT}"
    DEPENDS alttoene
    VERBATIM)
  add_custom_target(eb_altgrafik_daten DEPENDS "${EB_ERZEUGT}/eb_altgrafik.h" "${EB_ERZEUGT}/eb_altgrafik.c"
    "${EB_ERZEUGT}/eb_alttoene.h" "${EB_ERZEUGT}/eb_alttoene.c")
endif()
# Dieselbe Karte wie auf Amiga OCS und Atari ST, am Rechner gezeichnet
if(EB_DESKTOP AND NOT EB_WANDLER AND NOT MSVC)
  foreach(geraet amiga aga atari)
    set(EB_GERAET ${geraet})
    set(EB_GELAENDE gelaende)
    if(geraet STREQUAL "aga") # Amiga 1200 mit 256 Farben
      set(EB_GERAET amiga)
      set(EB_GELAENDE gelaende_256)
    endif()
    add_executable(altkarte_${geraet} altkarte.c png.c vorfuehrung.c strecke.c "${EB_ERZEUGT}/eb_altgrafik.c"
      ../plattform/alt/${EB_GELAENDE}.c ../plattform/alt/zelle.c ../plattform/alt/kartenbild.c
      ../plattform/alt/schmuck.c)
    add_dependencies(altkarte_${geraet} eb_altgrafik_daten)
    target_include_directories(altkarte_${geraet} PRIVATE "${CMAKE_SOURCE_DIR}/plattform/alt"
      "${CMAKE_SOURCE_DIR}/plattform/${EB_GERAET}" "${EB_ERZEUGT}")
    target_link_libraries(altkarte_${geraet} PRIVATE eb_optionen eb_oberflaeche eb_kern eb_standarddaten)
    # Die Quellen sind für GCC auf dem 68000 geschrieben
    target_compile_options(altkarte_${geraet} PRIVATE -Wno-unknown-pragmas)
  endforeach()
  # Und derselbe Ton
  add_executable(altklang_amiga altklang.c ../plattform/alt/klang.c ../plattform/amiga/ton_amiga.c
    "${EB_ERZEUGT}/eb_alttoene.c")
  add_executable(altklang_atari altklang.c ../plattform/alt/klang.c ../plattform/atari/ton_st.c)
  foreach(geraet amiga atari)
    add_dependencies(altklang_${geraet} eb_altgrafik_daten)
    target_include_directories(altklang_${geraet} PRIVATE "${CMAKE_SOURCE_DIR}/plattform/alt"
      "${CMAKE_SOURCE_DIR}/plattform/${geraet}" "${EB_ERZEUGT}")
    target_link_libraries(altklang_${geraet} PRIVATE eb_optionen eb_oberflaeche eb_kern m)
  endforeach()
  foreach(programm altkarte altklang)
    target_compile_definitions(${programm}_amiga PRIVATE EB_EBENEN=5)
    target_compile_definitions(${programm}_atari PRIVATE EB_EBENEN=4)
  endforeach()
  target_compile_definitions(altkarte_aga PRIVATE EB_EBENEN=8)
endif()

add_custom_target(eb_daten DEPENDS "${EB_ERZEUGT}/eb_texte.h" "${EB_ERZEUGT}/eb_texte_daten.c"
  "${EB_ERZEUGT}/eb_schrift.h" "${EB_ERZEUGT}/eb_schrift.c"
  "${EB_ERZEUGT}/eb_standarddaten.c" "${EB_ERZEUGT}/eb_daten_texte.c"
  "${EB_ERZEUGT}/eb_pruefdaten.c")
