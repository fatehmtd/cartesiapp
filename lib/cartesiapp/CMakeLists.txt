cmake_minimum_required(VERSION 3.16)
project(cartesiapp LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# Library target
# ---------------------------------------------------------------------------

if(WIN32)
    set(CARTESIAPP_WS_TRANSPORT_SRC src/transport/winhttp_websocket_transport.cpp)
else()
    set(CARTESIAPP_WS_TRANSPORT_SRC src/transport/lws_websocket_transport.cpp)
endif()

add_library(cartesiapp STATIC
    src/voices_client.cpp
    src/auth_client.cpp
    src/tts_client.cpp
    src/stt_client.cpp
    src/transport/curl_http_transport.cpp
    ${CARTESIAPP_WS_TRANSPORT_SRC}
)

target_include_directories(cartesiapp
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

if(CARTESIAPP_CACERT_PATH)
    target_compile_definitions(cartesiapp
        PRIVATE
            CARTESIAPP_DEFAULT_CACERT_PATH="${CARTESIAPP_CACERT_PATH}"
    )
endif()

target_link_libraries(cartesiapp
    PRIVATE
        libcurl
        spdlog::spdlog
        nlohmann_json::nlohmann_json
        cppcodec
)

if(WIN32)
    target_compile_definitions(cartesiapp PRIVATE _WIN32_WINNT=0x0602 WIN32_LEAN_AND_MEAN)
    target_link_libraries(cartesiapp PRIVATE winhttp ws2_32 crypt32)
else()
    target_link_libraries(cartesiapp PRIVATE websockets)
endif()

# ---------------------------------------------------------------------------
# Install rules
# ---------------------------------------------------------------------------

include(GNUInstallDirs)

install(
    TARGETS cartesiapp
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
)

install(
    DIRECTORY include/cartesiapp
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

# Installed consumers: the compiled-in cacert.pem path points at the build
# tree, which won't exist once installed/relocated. Ship a copy alongside the
# install and pass its path explicitly via each client's ca_file_path
# constructor argument (see docs/transport.md).
if(CARTESIAPP_CACERT_PATH)
    install(
        FILES ${CARTESIAPP_CACERT_PATH}
        DESTINATION ${CMAKE_INSTALL_DATADIR}/cartesiapp
    )
endif()
