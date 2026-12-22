set(USE_ZLIB false)
set(USE_TLS true CACHE BOOL "" FORCE)
set(USE_MBED_TLS true CACHE BOOL "" FORCE)
set(IXWEBSOCKET_INSTALL OFF CACHE BOOL "" FORCE)

include(FetchContent)

FetchContent_Declare(mbedtls
    URL https://github.com/Mbed-TLS/mbedtls/archive/refs/tags/v3.4.0.tar.gz
    URL_HASH SHA256=1b899f355022e8d02c4d313196a0a16af86c5a692456fa99d302915b8cf0320a)
set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(mbedtls)

set(MBEDTLS_FOUND TRUE CACHE BOOL "" FORCE)
set(MBEDTLS_INCLUDE_DIRS "${CMAKE_BINARY_DIR}/_deps/mbedtls-src/include" CACHE STRING "" FORCE)
set(MBEDTLS_LIBRARIES mbedcrypto mbedtls mbedx509 CACHE STRING "" FORCE)

FetchContent_Declare(ixwebsocket
	URL https://github.com/machinezone/IXWebSocket/archive/refs/tags/v11.4.6.tar.gz
	URL_HASH SHA256=c024334f8e45980836c67008979a884d6dcc5ef067dd2eb1fa7241f4c17ddc32)

message("Fetching IXwebsocket from GitHub...")
FetchContent_MakeAvailable(ixwebsocket)

target_compile_definitions(ixwebsocket PUBLIC -D_WINSOCKAPI_)
target_compile_definitions(ixwebsocket PRIVATE IXWEBSOCKET_USE_MBED_TLS_MIN_VERSION_3)
