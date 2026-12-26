add_library(eb_grafik STATIC eb_grafik.c eb_landschaft.c eb_bauten.c eb_lokbild.c eb_schmuck.c eb_szene.c eb_symbol.c)
target_include_directories(eb_grafik PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(eb_grafik PUBLIC eb_oberflaeche PRIVATE eb_optionen)
