add_executable(test_kern test_kern.c test_bank.c test_boerse.c test_gegner.c test_geld.c test_kreuzung.c test_nachricht.c test_rang.c test_stadt.c test_stand.c test_szenario.c test_telegraf.c test_wegsuche.c test_zug.c
  "${CMAKE_SOURCE_DIR}/werkzeuge/pruefnetz.c" "${CMAKE_SOURCE_DIR}/werkzeuge/strecke.c")
target_include_directories(test_kern PRIVATE "${CMAKE_SOURCE_DIR}/werkzeuge")
target_link_libraries(test_kern PRIVATE eb_optionen eb_kern eb_pruefdaten eb_standarddaten)
foreach(gruppe 1 2 3 4 5)
  add_test(NAME kern-${gruppe} COMMAND test_kern ${gruppe})
endforeach()

# Startet das Desktop-Programm ohne sichtbares Fenster, spielt Eingaben ein und beendet es.
add_test(NAME desktop_start COMMAND eb_spiel --selbsttest)
set_tests_properties(desktop_start PROPERTIES
  ENVIRONMENT "SDL_VIDEO_DRIVER=dummy;SDL_RENDER_DRIVER=software"
  TIMEOUT 30)

add_test(NAME pruefsumme COMMAND "${CMAKE_COMMAND}"
  "-DPROGRAMM=$<TARGET_FILE:pruefsumme>"
  "-DREFERENZ=${CMAKE_CURRENT_SOURCE_DIR}/referenz/pruefsumme.txt"
  "-DAUSGABE=${CMAKE_CURRENT_BINARY_DIR}/pruefsumme_ist.txt"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/vergleiche.cmake")

add_executable(test_text test_text.c)
target_link_libraries(test_text PRIVATE eb_optionen eb_oberflaeche)
add_test(NAME text COMMAND test_text)

add_executable(test_ansicht test_ansicht.c test_spiel.c "${CMAKE_SOURCE_DIR}/plattform/sdl/eb_bild.c"
  "${CMAKE_SOURCE_DIR}/werkzeuge/vorfuehrung.c" "${CMAKE_SOURCE_DIR}/werkzeuge/strecke.c")
target_include_directories(test_ansicht PRIVATE "${CMAKE_SOURCE_DIR}/plattform/sdl"
  "${CMAKE_SOURCE_DIR}/werkzeuge")
target_link_libraries(test_ansicht PRIVATE eb_optionen eb_grafik eb_oberflaeche)
add_test(NAME ansicht COMMAND test_ansicht)

# Das Szenario bis zum Ende, einmal je Stufe der Gegner, dabei beide Sprachen
add_executable(test_durchspielen test_durchspielen.c "${CMAKE_SOURCE_DIR}/plattform/sdl/eb_bild.c"
  "${CMAKE_SOURCE_DIR}/werkzeuge/rechner.c" "${CMAKE_SOURCE_DIR}/werkzeuge/strecke.c")
target_include_directories(test_durchspielen PRIVATE "${CMAKE_SOURCE_DIR}/plattform/sdl"
  "${CMAKE_SOURCE_DIR}/werkzeuge")
target_link_libraries(test_durchspielen PRIVATE eb_optionen eb_grafik eb_oberflaeche)
add_test(NAME szenario-schwer COMMAND test_durchspielen 0 0)
add_test(NAME szenario-mittel COMMAND test_durchspielen 1 1)
add_test(NAME szenario-leicht COMMAND test_durchspielen 2 0)

add_executable(test_ton test_ton.c)
target_link_libraries(test_ton PRIVATE eb_optionen eb_ton)
add_test(NAME ton COMMAND test_ton)

add_test(NAME textwandler COMMAND "${CMAKE_COMMAND}"
  "-DWANDLER=$<TARGET_FILE:textwandler>"
  "-DDATEN=${CMAKE_SOURCE_DIR}/daten"
  "-DORDNER=${CMAKE_CURRENT_BINARY_DIR}/textwandler"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/textwandler.cmake")

add_test(NAME datenwandler COMMAND "${CMAKE_COMMAND}"
  "-DWANDLER=$<TARGET_FILE:datenwandler>"
  "-DDATEN=${CMAKE_SOURCE_DIR}/tests/daten"
  "-DFELDER=${CMAKE_SOURCE_DIR}/daten/texte/felder.txt"
  "-DKARTE=${CMAKE_SOURCE_DIR}/daten/karte"
  "-DORDNER=${CMAKE_CURRENT_BINARY_DIR}/datenwandler"
  -P "${CMAKE_CURRENT_SOURCE_DIR}/datenwandler.cmake")

add_test(NAME beispielspiel COMMAND beispielspiel "${CMAKE_SOURCE_DIR}/daten/spiel")
add_test(NAME probespiel COMMAND probespiel "${CMAKE_SOURCE_DIR}/daten/spiel" 1838 5)
# Nur, ob das Programm durchläuft. Ob die Strategien gewinnen, hängt an den
# Werten in daten/spiel und steht in seiner Ausgabe.
add_test(NAME strategien COMMAND probespiel "${CMAKE_SOURCE_DIR}/daten/spiel" strategien 1)
add_test(NAME rheinruhr COMMAND probespiel "${CMAKE_SOURCE_DIR}/daten/spiel" rheinruhr 1)

# Icon für den Amiga, Bild für den Blog und Symbol für den Desktop
add_test(NAME amigasymbol COMMAND amigasymbol "${CMAKE_SOURCE_DIR}/daten/symbole/diskette.txt"
  diskette "${CMAKE_CURRENT_BINARY_DIR}/Disk.info")
add_test(NAME blogbild COMMAND blogbild "${CMAKE_CURRENT_BINARY_DIR}/blog.png")
add_test(NAME programmsymbol COMMAND programmsymbol mac "${CMAKE_CURRENT_BINARY_DIR}/symbol.png")
add_test(NAME programmsymbol_ico COMMAND programmsymbol windows "${CMAKE_CURRENT_BINARY_DIR}/symbol.ico")

# Karte von Amiga OCS und Atari ST, gezeichnet am Rechner
foreach(geraet amiga aga atari)
  if(TARGET altkarte_${geraet})
    add_test(NAME altkarte_${geraet} COMMAND altkarte_${geraet} pruefen)
    file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/altfenster_${geraet}")
    add_test(NAME altfenster_${geraet} COMMAND altkarte_${geraet} fenster
      "${CMAKE_CURRENT_BINARY_DIR}/altfenster_${geraet}")
    if(TARGET altklang_${geraet})
      add_test(NAME altklang_${geraet} COMMAND altklang_${geraet} pruefen)
    endif()
  endif()
endforeach()
