add_library(eb_kern STATIC eb_kern.c eb_ausweiche.c eb_bank.c eb_bau.c eb_boerse.c eb_crc32.c eb_gegner.c eb_geld.c eb_kalender.c eb_karte.c eb_kreuzung.c eb_nachricht.c eb_netz.c eb_rang.c eb_spieldaten.c
  eb_stadt.c eb_stand.c eb_szenario.c eb_telegraf.c eb_uebernahme.c eb_wegsuche.c eb_welt.c eb_zufall.c eb_zug.c eb_zugfolge.c)
target_include_directories(eb_kern PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(eb_kern PRIVATE eb_optionen)
if(NOT MSVC)
  # Im Kern sind Compiler-Erweiterungen verboten.
  target_compile_options(eb_kern PRIVATE -pedantic-errors)
endif()
