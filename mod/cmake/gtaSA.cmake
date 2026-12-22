# #####################################################################
# ########################## GTA San Andreas ##########################
set(CHAOS_SA ${PROJECT_NAME}.SA)

file(GLOB_RECURSE SA_SOURCES CONFIGURE_DEPENDS
    src/TrilogyChaosMod.cpp
    src/shared/*.cpp
    src/shared/*.h
    src/shared/*.hpp
    src/gtasa/*.cpp
    src/gtasa/*.h
    src/gtasa/*.hpp
)

add_library(${CHAOS_SA} SHARED ${SA_SOURCES})

set_target_properties(${CHAOS_SA} PROPERTIES SUFFIX ".asi")

include(GenerateExportHeader)
generate_export_header(${CHAOS_SA}
    EXPORT_MACRO_NAME ${PROJECT_NAME}_API
)

target_include_directories(${CHAOS_SA} PUBLIC
    "src/"
    "src/shared"
    "src/gtasa"
    ${CMAKE_CURRENT_BINARY_DIR}
)

target_link_directories(${CHAOS_SA} PUBLIC
    "${chaosmod_upstream_SOURCE_DIR}/lib"
)
target_include_directories(${CHAOS_SA} PUBLIC "${chaosmod_upstream_SOURCE_DIR}/lib")

# Información de versión del .asi
set(MOD_VERSION_RC "${CMAKE_CURRENT_BINARY_DIR}/version.rc")
string(REPLACE "." "," MOD_EDITION_COMMAS "${MOD_EDITION}")
configure_file("${CMAKE_CURRENT_SOURCE_DIR}/version.rc.in" "${MOD_VERSION_RC}" @ONLY)
target_sources(${CHAOS_SA} PRIVATE "${MOD_VERSION_RC}")

# Tampoco la ruta del .pdb (los __FILE__ se recortan en CMakeLists.txt; los de Plugin.lib, en preparar-plugin-sdk.ps1)
target_link_options(${CHAOS_SA} PRIVATE /PDBALTPATH:%_PDB%)

target_link_libraries(${CHAOS_SA} PUBLIC 
    PluginSDK::gtasa 
    dxsdk 
    nlohmann_json 
    ixwebsocket 
    minhook 
    efsw
    lsm 
    bass
)

target_compile_definitions(${CHAOS_SA} PUBLIC NOMINMAX)

# Include global definitions like colors
target_precompile_headers(
    ${CHAOS_SA}
    PUBLIC
    src/shared/_include/Definitions.h
    src/shared/_include/cpptoml.h
    "${chaosmod_upstream_SOURCE_DIR}/lib/bass.h"
)

# Include specific libraries for easier use
target_precompile_headers(
    ${CHAOS_SA}
    PRIVATE
    <plugin.h>
    <nlohmann/json.hpp>
)