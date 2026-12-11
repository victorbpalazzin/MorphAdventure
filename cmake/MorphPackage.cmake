# Regras de instalação e pacote ZIP (CPack). Usadas por scripts/package/.
# O pacote contém apenas executáveis e instruções; o HTML de referência
# continua no repositório e não é substituído.

if(NOT MORPH_BUILD_GAME)
    return()
endif()

set(_morph_package_targets morph-core-shell)
if(TARGET morph-adventure)
    list(APPEND _morph_package_targets morph-adventure)
endif()

install(TARGETS ${_morph_package_targets} RUNTIME DESTINATION .)
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/scripts/package/LEIA-ME.txt" DESTINATION .)
if(TARGET morph-adventure)
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/ui" DESTINATION assets)
endif()
# Áudio: o jogo procura <pasta do executável>/assets/audio (caminho relativo, portátil).
if(TARGET morph-adventure AND EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio")
    install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/music" "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/sfx"
            DESTINATION assets/audio)
    install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/assets/audio/CREDITOS.txt" DESTINATION .)
endif()

if(CMAKE_SYSTEM_PROCESSOR)
    string(TOLOWER "${CMAKE_SYSTEM_PROCESSOR}" _morph_arch)
else()
    set(_morph_arch "unknown")
endif()

if(_morph_arch MATCHES "^(amd64|x86_64)$")
    set(_morph_arch "x64")
endif()
set(_morph_edition "Arcade")
if(MORPH_EDUCATIONAL)
    set(_morph_edition "Educativo")
endif()
set(CPACK_PACKAGE_NAME "MorphAdventure-${_morph_edition}")
set(CPACK_PACKAGE_VERSION "${PROJECT_VERSION}")
set(CPACK_PACKAGE_FILE_NAME "${CPACK_PACKAGE_NAME}-v${PROJECT_VERSION}-${CMAKE_SYSTEM_NAME}-${_morph_arch}")
set(CPACK_GENERATOR "ZIP")
set(CPACK_INCLUDE_TOPLEVEL_DIRECTORY ON)
set(CPACK_PACKAGE_DIRECTORY "${CMAKE_BINARY_DIR}/package")
include(CPack)
