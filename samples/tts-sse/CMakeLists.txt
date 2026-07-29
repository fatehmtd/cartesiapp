add_executable(CartesiaPP_Sample_TTS_SSE main.cpp)

target_link_libraries(CartesiaPP_Sample_TTS_SSE
    PRIVATE
    cartesiapp
    spdlog::spdlog
    nlohmann_json::nlohmann_json
    CLI11::CLI11
)

install(TARGETS CartesiaPP_Sample_TTS_SSE
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib)
