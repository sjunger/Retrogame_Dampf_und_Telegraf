# Füllt eine Vorlage mit den Angaben aus daten/projekt.txt:
#   cmake -DVORLAGE=... -DZIEL=... [-DNAME=Wert ...] -P werkzeuge/ausfuellen.cmake
file(STRINGS "${CMAKE_CURRENT_LIST_DIR}/../daten/projekt.txt" zeilen ENCODING UTF-8)
foreach(zeile IN LISTS zeilen)
  if(zeile MATCHES "^([a-z_]+) *= *(.+)$")
    set(EB_PROJEKT_${CMAKE_MATCH_1} "${CMAKE_MATCH_2}")
  endif()
endforeach()
string(REPLACE "&" "&amp;" EB_HTML_NAME_DE "${EB_PROJEKT_name_de}")
string(REPLACE "&" "&amp;" EB_HTML_NAME_EN "${EB_PROJEKT_name_en}")
configure_file("${VORLAGE}" "${ZIEL}" @ONLY)
