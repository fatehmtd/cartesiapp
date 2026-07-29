add_executable(CartesiaPP_Sample_Access_Token main.cpp)

target_link_libraries(CartesiaPP_Sample_Access_Token
    PRIVATE
    cartesiapp
    spdlog::spdlog
    nlohmann_json::nlohmann_json
    CLI11::CLI11
)

install(TARGETS CartesiaPP_Sample_Access_Token
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib)
