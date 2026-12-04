target_sources(native PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/glsl_context.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/image_codec.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/filesystem.cpp
)

find_package(PNG REQUIRED)
find_package(JPEG REQUIRED)

target_link_libraries(native PRIVATE PNG::PNG JPEG::JPEG)

if(NOT TOOLKIT STREQUAL "SDL2" AND NOT TOOLKIT STREQUAL "GEMIX"
   AND NOT TOOLKIT STREQUAL "WAYLAND" AND NOT TOOLKIT STREQUAL "ELEMENTARY")
    target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../toolkits/x_keyboard.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../../toolkits/x_window_title.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/../../toolkits/x_window_icon.cpp)
endif()

target_link_libraries(native PRIVATE ${CMAKE_DL_LIBS})

target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/font_locations.cpp)

# Persistent settings use OS storage independently of the UI toolkit.
target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/configuration.cpp)
target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../posix/configuration_file.cpp)
