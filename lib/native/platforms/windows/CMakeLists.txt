# lib/native/platforms/windows/CMakeLists.txt

enable_language(RC)
# Resources must be linked into the consuming executable, not discarded
# inside the static library. Common Controls v6 supplies native visual styles.
target_sources(native INTERFACE ${CMAKE_CURRENT_LIST_DIR}/visual_styles.rc)

target_sources(native PRIVATE
    ${CMAKE_CURRENT_LIST_DIR}/glsl_context.cpp
    ${CMAKE_CURRENT_LIST_DIR}/theme.cpp
    ${CMAKE_CURRENT_LIST_DIR}/screen.cpp
    ${CMAKE_CURRENT_LIST_DIR}/wnd.cpp
    ${CMAKE_CURRENT_LIST_DIR}/app_wnd.cpp
    ${CMAKE_CURRENT_LIST_DIR}/app.cpp
    ${CMAKE_CURRENT_LIST_DIR}/main.cpp
    ${CMAKE_CURRENT_LIST_DIR}/font.cpp
    ${CMAKE_CURRENT_LIST_DIR}/gpx_wnd.cpp
    ${CMAKE_CURRENT_LIST_DIR}/gpx_img.cpp
    ${CMAKE_CURRENT_LIST_DIR}/img.cpp
    ${CMAKE_CURRENT_LIST_DIR}/image_codec.cpp
    ${CMAKE_CURRENT_LIST_DIR}/filesystem.cpp
    ${CMAKE_CURRENT_LIST_DIR}/globals.cpp
    ${CMAKE_CURRENT_LIST_DIR}/menu.cpp
    ${CMAKE_CURRENT_LIST_DIR}/message_box.cpp
    ${CMAKE_CURRENT_LIST_DIR}/status_bar.cpp
    ${CMAKE_CURRENT_LIST_DIR}/standard_icon.cpp
    ${CMAKE_CURRENT_LIST_DIR}/button.cpp
    ${CMAKE_CURRENT_LIST_DIR}/combo_box.cpp
    ${CMAKE_CURRENT_LIST_DIR}/pickers.cpp
    ${CMAKE_CURRENT_LIST_DIR}/settings_sidebar.cpp
    ${CMAKE_CURRENT_LIST_DIR}/check.cpp
    ${CMAKE_CURRENT_LIST_DIR}/radio.cpp
    ${CMAKE_CURRENT_LIST_DIR}/list.cpp
    ${CMAKE_CURRENT_LIST_DIR}/accordion.cpp
    ${CMAKE_CURRENT_LIST_DIR}/surfaces.cpp
    ${CMAKE_CURRENT_LIST_DIR}/tab_view.cpp
    ${CMAKE_CURRENT_LIST_DIR}/split_view.cpp
    ${CMAKE_CURRENT_LIST_DIR}/icon_view.cpp
    ${CMAKE_CURRENT_LIST_DIR}/tree_view.cpp
    ${CMAKE_CURRENT_LIST_DIR}/table_view.cpp
    ${CMAKE_CURRENT_LIST_DIR}/table_grid.cpp
    ${CMAKE_CURRENT_LIST_DIR}/clipboard.cpp
    ${CMAKE_CURRENT_LIST_DIR}/text_edit.cpp
    ${CMAKE_CURRENT_LIST_DIR}/code_edit.cpp
    ${CMAKE_CURRENT_LIST_DIR}/file_dialog.cpp
    ${CMAKE_CURRENT_LIST_DIR}/directory_dialog.cpp
    ${CMAKE_CURRENT_LIST_DIR}/open_file_dialog.cpp
    ${CMAKE_CURRENT_LIST_DIR}/save_file_dialog.cpp
)

# Every Windows peer uses the wide Win32 API.  Keep generic common-control
# helper macros (TabCtrl_*, ListView_*, and related notifications) on their
# Unicode variants as well; mixing LVITEMW/TCITEMW structures with the ANSI
# macros truncates labels to their first character.
target_compile_definitions(native PRIVATE UNICODE _UNICODE
    _WIN32_WINNT=0x0A00)

find_path(NATIVE_WINUI_INCLUDE_DIR winrt/Microsoft.UI.Xaml.Controls.h
    PATHS /opt/native-winui/include NO_CMAKE_FIND_ROOT_PATH REQUIRED)
find_file(NATIVE_WINUI_BOOTSTRAP Microsoft.WindowsAppRuntime.Bootstrap.dll
    PATHS /opt/native-winui/runtime NO_CMAKE_FIND_ROOT_PATH REQUIRED)
target_include_directories(native SYSTEM PRIVATE ${NATIVE_WINUI_INCLUDE_DIR})
target_link_libraries(native PRIVATE runtimeobject oleaut32)
add_custom_target(native_winui_runtime ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory ${CMAKE_BINARY_DIR}/src ${CMAKE_BINARY_DIR}/tests
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${NATIVE_WINUI_BOOTSTRAP} ${CMAKE_BINARY_DIR}/src/
    COMMAND ${CMAKE_COMMAND} -E copy_if_different ${NATIVE_WINUI_BOOTSTRAP} ${CMAKE_BINARY_DIR}/tests/)
add_dependencies(native native_winui_runtime)

# Windows windowing, graphics, registry, shell, COM, and codec libraries.
target_link_libraries(native PRIVATE
    user32
    gdi32
    msimg32
    advapi32
    shell32
    ole32
    gdiplus
    comctl32
    uxtheme
)

target_link_libraries(native PRIVATE opengl32)
target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/toolbar.cpp)

target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/font_locations.cpp)

# Persistent settings use OS storage independently of the UI toolkit.
target_sources(native PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/configuration.cpp)
