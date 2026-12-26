find_package(SDL3 3.4 REQUIRED CONFIG)

add_executable(eb_spiel WIN32 main.c eb_bild.c eb_ablage_sdl.c eb_ton_sdl.c
  "${CMAKE_SOURCE_DIR}/werkzeuge/vorfuehrung.c" "${CMAKE_SOURCE_DIR}/werkzeuge/strecke.c")
target_include_directories(eb_spiel PRIVATE "${CMAKE_BINARY_DIR}/erzeugt" "${CMAKE_SOURCE_DIR}/werkzeuge")
target_link_libraries(eb_spiel PRIVATE eb_optionen eb_grafik eb_ton eb_oberflaeche SDL3::SDL3)

if(WIN32)
  # Symbol, Name und Version in der EXE-Datei. Windows verlangt vier Zahlen
  enable_language(RC)
  string(REGEX MATCHALL "[0-9]+" eb_zahlen "${EB_PROJEKT_version}")
  list(APPEND eb_zahlen 0 0 0 0)
  list(SUBLIST eb_zahlen 0 4 eb_zahlen)
  list(JOIN eb_zahlen "," EB_VERSION_ZAHLEN)
  set(eb_windows "${CMAKE_SOURCE_DIR}/plattform/windows")
  configure_file("${eb_windows}/eb_spiel.rc.in" "${EB_ERZEUGT}/eb_spiel.rc" @ONLY)
  configure_file("${eb_windows}/liesmich.txt.in" "${CMAKE_BINARY_DIR}/paket/liesmich.txt" @ONLY)
  if(EB_WANDLER)
    set(eb_symbolwerkzeug "${EB_WANDLER}/programmsymbol")
  else()
    set(eb_symbolwerkzeug programmsymbol)
  endif()
  add_custom_command(OUTPUT "${EB_ERZEUGT}/symbol.ico"
    COMMAND ${eb_symbolwerkzeug} windows "${EB_ERZEUGT}/symbol.ico"
    DEPENDS ${eb_symbolwerkzeug}
    VERBATIM)
  set_source_files_properties("${EB_ERZEUGT}/eb_spiel.rc" PROPERTIES OBJECT_DEPENDS "${EB_ERZEUGT}/symbol.ico")
  target_sources(eb_spiel PRIVATE "${EB_ERZEUGT}/eb_spiel.rc" "${EB_ERZEUGT}/symbol.ico")
  # SDL3.dll muss neben dem Programm liegen
  add_custom_command(TARGET eb_spiel POST_BUILD
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:SDL3::SDL3>" "$<TARGET_FILE_DIR:eb_spiel>")
endif()

if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
  foreach(datei liesmich.txt menue-eintrag.sh)
    configure_file("${CMAKE_SOURCE_DIR}/plattform/linux/${datei}.in" "${CMAKE_BINARY_DIR}/paket/${datei}" @ONLY)
  endforeach()
endif()

if(APPLE AND CMAKE_OSX_DEPLOYMENT_TARGET)
  # Vorlagen für die App ausfüllen, zusammengesetzt wird sie in bauen.sh
  set(eb_mac "${CMAKE_SOURCE_DIR}/plattform/mac")
  string(REPLACE "&" "&amp;" EB_XML_NAME_DE "${EB_PROJEKT_name_de}")
  configure_file("${eb_mac}/Info.plist.in" "${CMAKE_BINARY_DIR}/mac/Info.plist" @ONLY)
  configure_file("${eb_mac}/liesmich.txt.in" "${CMAKE_BINARY_DIR}/mac/liesmich.txt" @ONLY)
  foreach(sprache de en)
    set(EB_NAME "${EB_PROJEKT_name_${sprache}}")
    configure_file("${eb_mac}/InfoPlist.strings.in"
      "${CMAKE_BINARY_DIR}/mac/${sprache}.lproj/InfoPlist.strings" @ONLY)
  endforeach()
endif()
