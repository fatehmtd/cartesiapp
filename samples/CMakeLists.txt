# Create a custom target to copy the shared sample data folder (runs only once)
add_custom_target(copy_data_folder ALL
    COMMAND ${CMAKE_COMMAND} -E remove_directory ${CMAKE_CURRENT_BINARY_DIR}/data
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_CURRENT_SOURCE_DIR}/data
        ${CMAKE_CURRENT_BINARY_DIR}/data
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/data
    COMMENT "Copying sample data folder to binary directory"
)

add_subdirectory(tts-bytes)
add_subdirectory(tts-sse)
add_subdirectory(tts-streaming)
add_subdirectory(stt-file)
add_subdirectory(stt-streaming)
add_subdirectory(stt-turns-streaming)
add_subdirectory(access-token)
