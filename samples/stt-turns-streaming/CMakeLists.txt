add_executable(CartesiaPP_Sample_STT_Turns_Streaming main.cpp)
add_dependencies(CartesiaPP_Sample_STT_Turns_Streaming copy_data_folder)

target_link_libraries(CartesiaPP_Sample_STT_Turns_Streaming
    PRIVATE
    cartesiapp
    spdlog::spdlog
    nlohmann_json::nlohmann_json
    CLI11::CLI11
)

install(TARGETS CartesiaPP_Sample_STT_Turns_Streaming
    RUNTIME DESTINATION bin
    LIBRARY DESTINATION lib)
