# Prüft, dass textwandler Fehler in den Texten erkennt.
# Aufruf mit -DWANDLER=... -DDATEN=... -DORDNER=...
file(MAKE_DIRECTORY "${ORDNER}")

# Ersetzt in einer Datei einen Text und erwartet die angegebene Meldung
function(erwarte beschreibung datei alt neu meldung)
  foreach(d schrift/schrift.txt texte/felder.txt projekt.txt texte/de.txt texte/en.txt)
    get_filename_component(kurz "${d}" NAME)
    file(READ "${DATEN}/${d}" inhalt)
    if(kurz STREQUAL datei)
      string(REPLACE "${alt}" "${neu}" geaendert "${inhalt}")
      if(geaendert STREQUAL inhalt AND NOT alt STREQUAL "")
        message(FATAL_ERROR "${beschreibung}: \"${alt}\" steht nicht in ${datei}")
      endif()
      set(inhalt "${geaendert}")
    endif()
    file(WRITE "${ORDNER}/${kurz}" "${inhalt}")
  endforeach()
  execute_process(
    COMMAND "${WANDLER}" schrift.txt felder.txt projekt.txt de.txt en.txt .
    WORKING_DIRECTORY "${ORDNER}"
    RESULT_VARIABLE ergebnis OUTPUT_VARIABLE ausgabe ERROR_VARIABLE ausgabe)
  if(meldung STREQUAL "")
    if(NOT ergebnis EQUAL 0)
      message(FATAL_ERROR "${beschreibung}: sollte gelingen\n${ausgabe}")
    endif()
  else()
    string(FIND "${ausgabe}" "${meldung}" stelle)
    if(ergebnis EQUAL 0 OR stelle EQUAL -1)
      message(FATAL_ERROR "${beschreibung}: Meldung \"${meldung}\" erwartet\n${ausgabe}")
    endif()
  endif()
  message(STATUS "ok: ${beschreibung}")
endfunction()

erwarte("unveränderte Texte" "" "" "" "")
erwarte("Text fehlt" en.txt "TXT_WALD             = Forest" "" "TXT_WALD fehlt")
erwarte("Text zu breit" de.txt "= Abbrechen" "= Diesen Vorgang abbrechen" "Punkte breit")
erwarte("zu viele Zeilen" en.txt "= Cancel" "= Can\\ncel" "Zeilen, Platz ist für")
erwarte("Zeichen fehlt in der Schrift" de.txt "= Wald" "= Wałd" "fehlt in der Schrift")
erwarte("Platzhalter vergessen" en.txt "{1} days ago" "days ago" "Platzhalter passen nicht")
erwarte("Name nicht in felder.txt" de.txt "TXT_BERG " "TXT_BERGE " "steht nicht in felder.txt")
erwarte("Einzahl ohne Mehrzahl" felder.txt "TXT_TAGE_MEHR" "TXT_TAGE_VIEL" "direkt untereinander")
erwarte("Muster der Schrift beschädigt" schrift.txt "\n####. .###. ####. .####" "\n###. .###. ####. .####" "falsches Muster")
