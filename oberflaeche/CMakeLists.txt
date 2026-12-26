add_library(eb_oberflaeche STATIC
  eb_ansicht.c eb_anzeige.c eb_aufgabenfenster.c eb_bankfenster.c eb_bauplan.c eb_blatt.c eb_boersenfenster.c eb_fenster.c eb_zugfenster.c eb_kacheln.c eb_steuerung.c
  eb_auslastung.c eb_hinweis.c eb_klang.c eb_menue.c eb_overlay.c eb_rangfenster.c eb_spiel.c eb_spielleisten.c eb_spielstand.c eb_zeitung.c eb_symbole.c eb_text.c eb_texte_fest.c eb_zeiger.c
  "${EB_ERZEUGT}/eb_texte_daten.c" "${EB_ERZEUGT}/eb_schrift.c"
  "${EB_ERZEUGT}/eb_daten_texte.c")
add_dependencies(eb_oberflaeche eb_daten)
target_include_directories(eb_oberflaeche PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}" "${EB_ERZEUGT}")
target_link_libraries(eb_oberflaeche PUBLIC eb_kern eb_standarddaten PRIVATE eb_optionen)
