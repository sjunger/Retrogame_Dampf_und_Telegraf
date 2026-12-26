# Führt PROGRAMM aus und vergleicht die Ausgabe mit der Datei REFERENZ.
execute_process(COMMAND "${PROGRAMM}" OUTPUT_FILE "${AUSGABE}" RESULT_VARIABLE ergebnis)
if(NOT ergebnis EQUAL 0)
  message(FATAL_ERROR "Programm endete mit Fehler: ${ergebnis}")
endif()
# Zeilenenden dürfen sich unterscheiden (Windows)
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E compare_files --ignore-eol "${AUSGABE}" "${REFERENZ}"
  RESULT_VARIABLE ergebnis)
if(NOT ergebnis EQUAL 0)
  message(FATAL_ERROR "Prüfsummen weichen von der Referenz ab: ${AUSGABE}")
endif()
