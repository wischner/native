add_library(native STATIC)

target_compile_features(native PUBLIC cxx_std_20)
target_link_libraries(native PUBLIC native_developer_options)

# CMake does not add an Objective-C++ standard flag for every compiler it
# supports. Enforce the architectural C++20 requirement for those sources.
if(CMAKE_OBJCXX_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(native PRIVATE
        $<$<COMPILE_LANGUAGE:OBJCXX>:-std=c++20>
    )
endif()

target_include_directories(native
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/include>
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_BINARY_DIR}
)

# Embed the generic filesystem PNGs in the static library. Platform-native
# icons are preferred at runtime, so these assets are fallback data only.
set(native_generic_icon_directory
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/bootstrap-icons/filesystem)
set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS
    ${native_generic_icon_directory}/file.png
    ${native_generic_icon_directory}/folder.png
)
file(READ
    ${native_generic_icon_directory}/file.png
    native_generic_file_png
    HEX
)
file(READ
    ${native_generic_icon_directory}/folder.png
    native_generic_directory_png
    HEX
)
string(REGEX REPLACE
    "([0-9a-f][0-9a-f])"
    "0x\\1,"
    native_generic_file_png
    "${native_generic_file_png}"
)
string(REGEX REPLACE
    "([0-9a-f][0-9a-f])"
    "0x\\1,"
    native_generic_directory_png
    "${native_generic_directory_png}"
)
configure_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/generic_file_icon_data.h.in
    ${CMAKE_CURRENT_BINARY_DIR}/generic_file_icon_data.h
    @ONLY
)

# Add backend-neutral native source files.
target_sources(native PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/wnd_focus.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/app_identity.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/configuration.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/configuration_defaults.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/resources.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/resources_io.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/resources_manifest.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/resource_json.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/resource_context.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/geometry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/border.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/events.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/input_state.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/mouse.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/shader_package.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/shader_executor.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/glsl_package.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/glsl_api.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/glsl_renderer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/shader_view.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/shader_schedule.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ui_dispatch.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/audio_out.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/process.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/connection.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/custom_control.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/collection_view.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/font.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/portable_font.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/portable_font_data.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/installed_fonts.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/img.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/image_filters.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/software_image.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/software_text.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/rotated_text.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/screen.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/emulated_tree.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/wnd_peer.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/wnd.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/panel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/property_grid.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/date_time.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/date_picker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/time_picker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/picker_controls.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/settings_sidebar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/property_drop_down.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/combo_picker_field.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/toolbar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/canvas.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/non_client.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/ruler.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/status_bar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tab_strip.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/password_edit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tab_view.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tab_view_selection.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/split_view.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/app_wnd.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/window_icon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/owned_wnd.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/modeless_wnd.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/modal_wnd.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/message_box_icons.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/file_dialog.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/file_dialog_accept.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/file_filter_match.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/file_icon.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/special_directory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/directory_dialog.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/open_file_dialog.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/save_file_dialog.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/clipboard.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/text_util.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/text_edit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/code_document.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/code_edit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/combo_box.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/code_render.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/control_render_access.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/button.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/check.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/radio.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/list.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/accordion.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/icon_view.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/tree_view.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/collection_render.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/classic_scrollbar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/table_model.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/table_store.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/table_search.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/table_visible_rows.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/table_view.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/table_view_model.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/table_render.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/table_input.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/theme.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/input_geometry.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/app.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/gpx.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/gpx_wnd.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/menu_shortcut.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/menu.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/layout.cpp
)

if(NOT HAIKU)
    target_sources(native PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/check_drawing.cpp
    )
endif()

if(NOT TOOLKIT STREQUAL "GEMIX" OR WIN32 OR APPLE OR HAIKU)
    target_sources(native PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/status_bar_host_default.cpp)
endif()

# GEM, GTK, AppKit and WinUI supply established command artwork; the other
# backends have no desktop catalog and leave fallbacks to applications.
if(HAIKU OR (NOT WIN32 AND NOT APPLE AND
             NOT TOOLKIT MATCHES "^(GEMIX|WAYLAND|ELEMENTARY)$"))
    target_sources(native PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/standard_icon_default.cpp)
endif()

# GEMix and OPEN LOOK publish canvas scroll state to native scrollbars.
if(NOT TOOLKIT MATCHES "^(GEMIX|OPENLOOK)$" OR WIN32 OR APPLE OR HAIKU)
    target_sources(native PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/canvas_scrollbars_default.cpp)
endif()

if(NOT WIN32)
    target_sources(native PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/status_bar_peer_default.cpp
    )
endif()

if(NOT WIN32 AND NOT APPLE AND NOT HAIKU AND NOT TOOLKIT STREQUAL "WAYLAND"
   AND NOT TOOLKIT STREQUAL "ELEMENTARY" AND NOT TOOLKIT STREQUAL "X11" AND NOT TOOLKIT STREQUAL "SDL2" AND NOT TOOLKIT STREQUAL "OPENLOOK" AND NOT TOOLKIT MATCHES "^(WMAKER|MOTIF|GEMIX)$")
    target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/picker_peer_default.cpp)
endif()
if(NOT WIN32 AND NOT APPLE AND NOT HAIKU AND NOT TOOLKIT STREQUAL "ELEMENTARY" AND NOT TOOLKIT STREQUAL "X11" AND NOT TOOLKIT STREQUAL "SDL2" AND NOT TOOLKIT STREQUAL "OPENLOOK" AND NOT TOOLKIT MATCHES "^(WMAKER|MOTIF|GEMIX)$")
    if(NOT WIN32 AND NOT APPLE AND NOT HAIKU AND TOOLKIT MATCHES "^(X11|OPENLOOK|WMAKER)$")
        target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/settings_peer_list.cpp)
    else()
        target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/settings_peer_default.cpp)
    endif()
endif()

# Configure Unix toolkit libraries before the shared Linux codec libraries.
# This matches native XView client link order on Tribblix; its notifier
# interposes select and depends on that order to reach the libc system call
# from inside the notification loop.
if(NOT WIN32 AND NOT HAIKU AND NOT APPLE)
    add_subdirectory(toolkits)
endif()

add_subdirectory(platforms)

if(NOT HAIKU)
    target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/ui_startup.cpp)
endif()

if(NOT APPLE AND NOT HAIKU AND NOT WIN32)
    target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/toolbar_peer_default.cpp)
endif()

if(TOOLKIT MATCHES "^(WMAKER|MOTIF|GEMIX)$")
    target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/combo_picker.cpp)
    if(NOT TOOLKIT STREQUAL "WMAKER")
        target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/settings_peer_classic.cpp)
    endif()
endif()

if(NOT TOOLKIT MATCHES "^(WMAKER|MOTIF|GEMIX)$" OR WIN32 OR APPLE OR HAIKU)
    target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/combo_picker_default.cpp)
endif()

# Backend identity is private metadata, never a public preprocessor API.
set(native_resource_toolkit "")
set(native_resource_color "color")
if(WIN32)
    set(native_resource_platform "windows")
elseif(APPLE)
    set(native_resource_platform "macos")
elseif(HAIKU)
    set(native_resource_platform "haiku")
else()
    set(native_resource_platform "linux")
    string(TOLOWER "${TOOLKIT}" native_resource_toolkit)
    if(TOOLKIT STREQUAL "X11")
        set(native_resource_color "monochrome")
    endif()
endif()
set_source_files_properties(resource_context.cpp PROPERTIES
    COMPILE_DEFINITIONS
    "NATIVE_RESOURCE_PLATFORM=\"${native_resource_platform}\";NATIVE_RESOURCE_TOOLKIT=\"${native_resource_toolkit}\";NATIVE_RESOURCE_COLOR=\"${native_resource_color}\"")
