cmake_minimum_required(VERSION 3.16)

project(CartesiaPP VERSION 0.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

if(POLICY CMP0169)
    # Keep FetchContent_Populate for header-only dependencies without adding subdirectories.
    cmake_policy(SET CMP0169 OLD)
endif()

# ---------------------------------------------------------------------------
# Options
# ---------------------------------------------------------------------------

option(CARTESIAPP_BUILD_SAMPLES "Build CartesiaPP sample applications" ON)
message(STATUS "CARTESIAPP_BUILD_SAMPLES: ${CARTESIAPP_BUILD_SAMPLES}")

# ---------------------------------------------------------------------------
# Third-party dependencies (all fetched via CMake — no vcpkg, no Boost)
# ---------------------------------------------------------------------------

# spdlog
if(NOT TARGET spdlog::spdlog)
    find_package(spdlog 1.15 CONFIG QUIET NO_CMAKE_PACKAGE_REGISTRY NO_CMAKE_SYSTEM_PACKAGE_REGISTRY)
endif()
if(NOT TARGET spdlog::spdlog)
    FetchContent_Declare(
        spdlog
        GIT_REPOSITORY https://github.com/gabime/spdlog.git
        GIT_TAG        v1.15.0
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(spdlog)
endif()

# nlohmann/json
if(NOT TARGET nlohmann_json::nlohmann_json)
    find_package(nlohmann_json 3.12 CONFIG QUIET NO_CMAKE_PACKAGE_REGISTRY NO_CMAKE_SYSTEM_PACKAGE_REGISTRY)
endif()
if(NOT TARGET nlohmann_json::nlohmann_json)
    FetchContent_Declare(
        nlohmann_json
        GIT_REPOSITORY https://github.com/nlohmann/json.git
        GIT_TAG        v3.12.0
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(nlohmann_json)
endif()

# mbedTLS — TLS backend for curl and libwebsockets on every non-Windows platform
# (Windows uses Schannel/WinHTTP instead). Fetching from source keeps the build
# self-contained instead of depending on a system/Homebrew OpenSSL. We never fetch
# blindly: look for a target or libraries the consuming project already provides
# first, and only build our own from source if nothing turns up.
option(CARTESIAPP_FETCH_MBEDTLS "Fetch and build mbedTLS from source when none is found" ON)

if(NOT WIN32 AND NOT TARGET mbedtls)
    find_path(MBEDTLS_INCLUDE_DIR mbedtls/ssl.h)
    find_library(MBEDTLS_LIBRARY mbedtls)
    find_library(MBEDX509_LIBRARY mbedx509)
    find_library(MBEDCRYPTO_LIBRARY mbedcrypto)

    if(NOT (MBEDTLS_INCLUDE_DIR AND MBEDTLS_LIBRARY AND MBEDX509_LIBRARY AND MBEDCRYPTO_LIBRARY))
        if(NOT CARTESIAPP_FETCH_MBEDTLS)
            message(FATAL_ERROR
                "CARTESIAPP_FETCH_MBEDTLS is OFF but no mbedTLS was found. Provide an "
                "'mbedtls' target, or set MBEDTLS_INCLUDE_DIR, MBEDTLS_LIBRARY, "
                "MBEDX509_LIBRARY and MBEDCRYPTO_LIBRARY yourself.")
        endif()

        set(ENABLE_PROGRAMS OFF CACHE BOOL "" FORCE)
        set(ENABLE_TESTING OFF CACHE BOOL "" FORCE)
        set(MBEDTLS_FATAL_WARNINGS OFF CACHE BOOL "" FORCE)
        set(USE_SHARED_MBEDTLS_LIBRARY OFF CACHE BOOL "" FORCE)
        set(USE_STATIC_MBEDTLS_LIBRARY ON CACHE BOOL "" FORCE)
        set(DISABLE_PACKAGE_CONFIG_AND_INSTALL ON CACHE BOOL "" FORCE)
        FetchContent_Declare(
            mbedtls
            GIT_REPOSITORY https://github.com/Mbed-TLS/mbedtls.git
            GIT_TAG        v3.6.2
            GIT_SHALLOW    TRUE
        )
        FetchContent_MakeAvailable(mbedtls)
        set(MBEDTLS_INCLUDE_DIR "${mbedtls_SOURCE_DIR}/include" CACHE PATH "" FORCE)
        set(MBEDTLS_LIBRARY mbedtls CACHE STRING "" FORCE)
        set(MBEDX509_LIBRARY mbedx509 CACHE STRING "" FORCE)
        set(MBEDCRYPTO_LIBRARY mbedcrypto CACHE STRING "" FORCE)
    endif()
endif()

# libcurl — built from source when no system copy is found; TLS backend is
# platform-dependent (Schannel on Windows, mbedTLS elsewhere).
if(NOT TARGET libcurl)
    find_package(CURL 8.11 QUIET NO_CMAKE_PACKAGE_REGISTRY NO_CMAKE_SYSTEM_PACKAGE_REGISTRY)
    if(TARGET CURL::libcurl)
        add_library(libcurl ALIAS CURL::libcurl)
    endif()
endif()

if(NOT TARGET libcurl)
    # NOTE: curl's own option is "USE_LIBIDN2" (no CURL_ prefix) — unlike most
    # of its other USE_* flags.
    set(USE_LIBIDN2 OFF CACHE BOOL "" FORCE)
    set(CURL_ENABLE_EXPORT_TARGET OFF CACHE BOOL "" FORCE)
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(BUILD_EXAMPLES   OFF CACHE BOOL "" FORCE)
    set(BUILD_LIBCURL_DOCS OFF CACHE BOOL "" FORCE)
    set(BUILD_MISC_DOCS OFF CACHE BOOL "" FORCE)
    set(BUILD_CURL_EXE    OFF CACHE BOOL "" FORCE)
    set(BUILD_TESTING     OFF CACHE BOOL "" FORCE)
    set(ENABLE_MANUAL     OFF CACHE BOOL "" FORCE)
    set(CURL_USE_LIBSSH2  OFF CACHE BOOL "" FORCE)
    if(WIN32)
        set(CURL_USE_SCHANNEL ON  CACHE BOOL "" FORCE)
        set(CURL_USE_OPENSSL  OFF CACHE BOOL "" FORCE)
        set(CURL_USE_MBEDTLS  OFF CACHE BOOL "" FORCE)
    else()
        set(CURL_USE_SCHANNEL OFF CACHE BOOL "" FORCE)
        set(CURL_USE_OPENSSL  OFF CACHE BOOL "" FORCE)
        set(CURL_USE_MBEDTLS  ON  CACHE BOOL "" FORCE)
    endif()

    FetchContent_Declare(
        CURL
        GIT_REPOSITORY https://github.com/curl/curl.git
        GIT_TAG        curl-8_11_1
        GIT_SHALLOW    TRUE
    )
    FetchContent_MakeAvailable(CURL)
endif()

# libwebsockets — cross-platform WebSocket transport (non-Windows only; Windows
# uses the native WinHTTP WebSocket API instead)
if(NOT WIN32)
    find_package(libwebsockets QUIET CONFIG NO_CMAKE_PACKAGE_REGISTRY NO_CMAKE_SYSTEM_PACKAGE_REGISTRY)
endif()

if(NOT WIN32 AND NOT TARGET websockets)
    set(LWS_WITH_SHARED           OFF CACHE BOOL "" FORCE)
    set(LWS_WITHOUT_TESTAPPS      ON  CACHE BOOL "" FORCE)
    set(LWS_WITHOUT_TEST_SERVER   ON  CACHE BOOL "" FORCE)
    set(LWS_WITHOUT_TEST_CLIENT   ON  CACHE BOOL "" FORCE)
    set(LWS_WITHOUT_TEST_PING     ON  CACHE BOOL "" FORCE)
    set(LWS_WITHOUT_TEST_ECHO     ON  CACHE BOOL "" FORCE)
    set(LWS_WITH_MINIMAL_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(LWS_WITH_SSL              ON  CACHE BOOL "" FORCE)
    set(LWS_WITH_CLIENT           ON  CACHE BOOL "" FORCE)
    set(LWS_WITH_SERVER           OFF CACHE BOOL "" FORCE)
    set(LWS_WITH_HTTP2            OFF CACHE BOOL "" FORCE)
    set(LWS_ROLE_WS               ON  CACHE BOOL "" FORCE)
    set(LWS_ROLE_H1               ON  CACHE BOOL "" FORCE)
    set(LWS_ROLE_H2               OFF CACHE BOOL "" FORCE)
    set(LWS_WITH_LIBUV            OFF CACHE BOOL "" FORCE)
    set(LWS_WITH_LIBEVENT         OFF CACHE BOOL "" FORCE)
    set(LWS_WITH_LIBEV            OFF CACHE BOOL "" FORCE)
    set(LWS_WITH_EXPORT_LWSTARGETS OFF CACHE BOOL "" FORCE)

    set(LWS_WITH_OPENSSL   OFF CACHE BOOL "" FORCE)
    set(LWS_WITH_BORINGSSL OFF CACHE BOOL "" FORCE)
    set(LWS_WITH_MBEDTLS   ON  CACHE BOOL "" FORCE)
    set(LWS_MBEDTLS_INCLUDE_DIRS "${MBEDTLS_INCLUDE_DIR}" CACHE STRING "" FORCE)
    set(LWS_MBEDTLS_LIBRARIES "${MBEDTLS_LIBRARY}" "${MBEDX509_LIBRARY}" "${MBEDCRYPTO_LIBRARY}" CACHE STRING "" FORCE)

    FetchContent_Declare(
        libwebsockets
        GIT_REPOSITORY https://github.com/warmcat/libwebsockets.git
        GIT_TAG        v4.3.3
        GIT_SHALLOW    TRUE
        PATCH_COMMAND  ${CMAKE_COMMAND} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/patch-libwebsockets-mbedtls-extensions.cmake
    )
    # libwebsockets v4.3.3 declares cmake_minimum_required < 3.5, which CMake 4.x removed.
    set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
    FetchContent_MakeAvailable(libwebsockets)
    unset(CMAKE_POLICY_VERSION_MINIMUM)

    if(TARGET websockets)
        # lib/tls/mbedtls/mbedtls-extensions.c calls mbedtls_x509_get_name(), which
        # mbedTLS declares only in its private library/x509_internal.h (not shipped
        # publicly). The symbol still links fine — libwebsockets v4.3.3 predates
        # mbedTLS 3.6's header split — so just relax the implicit-declaration error
        # for this one vendored target instead of patching mbedTLS or lws sources.
        target_compile_options(websockets PRIVATE -Wno-implicit-function-declaration)
    endif()
endif()

# CA bundle for mbedTLS — mbedTLS (our TLS backend everywhere except Windows) ships
# with no built-in trust anchors, so curl/libwebsockets need an explicit CA bundle
# to verify a handshake. Downloaded once into the build tree rather than committed
# to source, since Mozilla's bundle changes over time; re-run cmake with an empty
# build directory to refresh it.
if(NOT WIN32)
    set(CARTESIAPP_CACERT_PATH "${CMAKE_BINARY_DIR}/certs/cacert.pem")
    if(NOT EXISTS "${CARTESIAPP_CACERT_PATH}")
        message(STATUS "Downloading CA bundle (cacert.pem) for mbedTLS...")
        file(DOWNLOAD
            https://curl.se/ca/cacert.pem
            "${CARTESIAPP_CACERT_PATH}"
            TLS_VERIFY ON
            STATUS CARTESIAPP_CACERT_DOWNLOAD_STATUS
        )
        list(GET CARTESIAPP_CACERT_DOWNLOAD_STATUS 0 CARTESIAPP_CACERT_DOWNLOAD_CODE)
        if(NOT CARTESIAPP_CACERT_DOWNLOAD_CODE EQUAL 0)
            list(GET CARTESIAPP_CACERT_DOWNLOAD_STATUS 1 CARTESIAPP_CACERT_DOWNLOAD_MESSAGE)
            file(REMOVE "${CARTESIAPP_CACERT_PATH}")
            message(FATAL_ERROR "Failed to download CA bundle (cacert.pem): ${CARTESIAPP_CACERT_DOWNLOAD_MESSAGE}")
        endif()
    endif()
endif()

# cppcodec — header-only base64 codec used for TTS/STT websocket audio payloads
find_path(CARTESIAPP_CPPCODEC_INCLUDE_DIR NAMES cppcodec/base64_rfc4648.hpp)
if(NOT CARTESIAPP_CPPCODEC_INCLUDE_DIR)
    FetchContent_Declare(
        cppcodec
        GIT_REPOSITORY https://github.com/tplgy/cppcodec.git
        GIT_TAG        v0.2
        GIT_SHALLOW    TRUE
    )
    FetchContent_GetProperties(cppcodec)
    if(NOT cppcodec_POPULATED)
        FetchContent_Populate(cppcodec)
    endif()
    set(CARTESIAPP_CPPCODEC_INCLUDE_DIR "${cppcodec_SOURCE_DIR}")
endif()
add_library(cppcodec INTERFACE)
target_include_directories(cppcodec INTERFACE ${CARTESIAPP_CPPCODEC_INCLUDE_DIR})

# CLI11 — header-only argument parsing library, used by the sample applications
if(CARTESIAPP_BUILD_SAMPLES)
    if(NOT TARGET CLI11::CLI11)
        find_package(CLI11 2.4 CONFIG QUIET NO_CMAKE_PACKAGE_REGISTRY NO_CMAKE_SYSTEM_PACKAGE_REGISTRY)
    endif()
    if(NOT TARGET CLI11::CLI11)
        FetchContent_Declare(
            cli11
            GIT_REPOSITORY https://github.com/CLIUtils/CLI11.git
            GIT_TAG        v2.4.2
            GIT_SHALLOW    TRUE
        )
        FetchContent_MakeAvailable(cli11)
    endif()
endif()

# ---------------------------------------------------------------------------
# Library
# ---------------------------------------------------------------------------

add_subdirectory(lib/cartesiapp)

# ---------------------------------------------------------------------------
# Samples
# ---------------------------------------------------------------------------

if(CARTESIAPP_BUILD_SAMPLES)
    add_subdirectory(samples)
endif()
