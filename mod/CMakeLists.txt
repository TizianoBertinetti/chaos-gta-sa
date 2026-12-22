cmake_minimum_required(VERSION 3.16)
project(TrilogyChaosMod)

# Edición para Chaos GTA SA (ver CAMBIOS.md). La versión es la del Cargo.toml del repo.
file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/../Cargo.toml" CARGO_VERSION_LINE
     REGEX "^version *= *\"[0-9]+\\.[0-9]+\\.[0-9]+\"" LIMIT_COUNT 1)
string(REGEX REPLACE ".*\"([0-9.]+)\".*" "\\1" MOD_EDITION "${CARGO_VERSION_LINE}")
if(NOT MOD_EDITION)
  message(FATAL_ERROR "No se encontró la versión en ../Cargo.toml")
endif()

# C++23
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POLICY_VERSION_MINIMUM 3.11)

if(CMAKE_VERSION VERSION_GREATER_EQUAL "3.24.0")
	cmake_policy(SET CMP0135 NEW)
endif()

if(MSVC_VERSION GREATER_EQUAL "1900")
  set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
  add_definitions(-D_CRT_SECURE_NO_WARNINGS)
  add_compile_options(/Zc:preprocessor /Zm500)

  # Sin rutas de la PC que compila en los __FILE__ (también los de las dependencias,
  # por eso va antes de traerlas): /d1trimfile les saca el principio.
  foreach(RUTA "${CMAKE_CURRENT_SOURCE_DIR}/.." "${CMAKE_BINARY_DIR}" "$ENV{PLUGIN_SDK_DIR}")
    get_filename_component(RUTA "${RUTA}" ABSOLUTE)
    file(TO_NATIVE_PATH "${RUTA}" RUTA)
    add_compile_options("/d1trimfile:${RUTA}")
  endforeach()
endif()

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake/")

find_package(PluginSDK REQUIRED COMPONENTS gtasa)

# Include cmakes
include(cmake/DirectXSDK.cmake)
include(cmake/upstream.cmake)

include(cmake/nlohmannJSON.cmake)
include(cmake/IXWebSocket.cmake)
include(cmake/minhook.cmake)
include(cmake/efsw.cmake)
include(cmake/libsharedmemory.cmake)

if (NOT PluginSDK_gtasa_FOUND)
  message(FATAL_ERROR "Falta Plugin.lib de plugin-sdk (ver PLUGIN_SDK_DIR en CAMBIOS.md)")
endif()
include(cmake/gtaSA.cmake)

configure_file("${CMAKE_CURRENT_SOURCE_DIR}/src/shared/util/Version.h.in"
	"${CMAKE_CURRENT_BINARY_DIR}/util/Version.h")
