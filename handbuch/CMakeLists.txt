# Spielt Kapitel 3 durch und erzeugt dabei Bilder und Zahlen für das Handbuch
add_executable(handbuchbilder "${CMAKE_SOURCE_DIR}/werkzeuge/handbuchbilder.c"
  "${CMAKE_SOURCE_DIR}/werkzeuge/png.c" "${CMAKE_SOURCE_DIR}/plattform/sdl/eb_bild.c")
target_include_directories(handbuchbilder PRIVATE "${CMAKE_SOURCE_DIR}/plattform/sdl"
  "${CMAKE_SOURCE_DIR}/werkzeuge")
target_link_libraries(handbuchbilder PRIVATE eb_optionen eb_grafik eb_oberflaeche)
if(MSVC)
  target_compile_definitions(handbuchbilder PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()

# Die Anleitung muss sich auf jeder Plattform so spielen lassen, wie sie dasteht
file(MAKE_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/probe")
add_test(NAME handbuch COMMAND handbuchbilder "${CMAKE_CURRENT_BINARY_DIR}/probe")

# Die PDFs entstehen nur, wo Typst installiert ist
find_program(EB_TYPST typst)
file(RELATIVE_PATH eb_bilder "${CMAKE_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
if(NOT EB_TYPST OR NOT TARGET altkarte_amiga OR CMAKE_CROSSCOMPILING OR eb_bilder MATCHES "^\\.\\.")
  message(STATUS "Handbuch: keine PDFs, dazu Typst installieren und in bau/ bauen")
  return()
endif()

file(GLOB eb_kapitel CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/*.typ"
  "${CMAKE_CURRENT_SOURCE_DIR}/de/*.typ" "${CMAKE_CURRENT_SOURCE_DIR}/en/*.typ")
file(GLOB eb_handbuchdaten CONFIGURE_DEPENDS "${CMAKE_SOURCE_DIR}/daten/spiel/*.txt"
  "${CMAKE_SOURCE_DIR}/daten/karte/staedte.txt" "${CMAKE_SOURCE_DIR}/daten/karte/szenario.txt"
  "${CMAKE_SOURCE_DIR}/daten/texte/*.txt" "${CMAKE_SOURCE_DIR}/daten/projekt.txt")
add_custom_command(OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/werte.json"
  COMMAND handbuchbilder "${CMAKE_CURRENT_BINARY_DIR}"
  COMMAND altkarte_amiga handbuch "${CMAKE_CURRENT_BINARY_DIR}"
  COMMAND altkarte_aga handbuch "${CMAKE_CURRENT_BINARY_DIR}"
  COMMAND altkarte_atari handbuch "${CMAKE_CURRENT_BINARY_DIR}"
  DEPENDS handbuchbilder altkarte_amiga altkarte_aga altkarte_atari
  VERBATIM)
foreach(sprache de en)
  set(pdf "${CMAKE_CURRENT_BINARY_DIR}/handbuch-${sprache}.pdf")
  # Nur die Schriften aus Typst selbst, damit das Ergebnis überall gleich aussieht
  add_custom_command(OUTPUT "${pdf}"
    COMMAND "${EB_TYPST}" compile --root "${CMAKE_SOURCE_DIR}" --ignore-system-fonts
      --input "sprache=${sprache}" --input "bilder=/${eb_bilder}"
      "${CMAKE_CURRENT_SOURCE_DIR}/handbuch.typ" "${pdf}"
    DEPENDS "${CMAKE_CURRENT_BINARY_DIR}/werte.json" ${eb_kapitel} ${eb_handbuchdaten}
    VERBATIM)
  list(APPEND eb_pdfs "${pdf}")
endforeach()
add_custom_target(handbuch ALL DEPENDS ${eb_pdfs})
# Passt die Anleitung nach einer Änderung an den Preisen nicht mehr, soll
# wenigstens das Spiel zum Ausprobieren schon fertig sein
add_dependencies(handbuch eb_spiel)
