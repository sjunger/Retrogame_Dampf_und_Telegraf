add_library(eb_ton STATIC eb_toene.c eb_mischer.c)
target_include_directories(eb_ton PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(eb_ton PUBLIC eb_oberflaeche PRIVATE eb_optionen)

add_executable(klangprobe klangprobe.c)
target_link_libraries(klangprobe PRIVATE eb_optionen eb_ton)
if(MSVC)
  target_compile_definitions(klangprobe PRIVATE _CRT_SECURE_NO_WARNINGS)
endif()
