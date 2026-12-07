# Amiga runtime qualification is a standalone project in amiga_toolchain/,
# invoked by docker-amiga-check before a Native backend can be configured.
# It must not be registered as an existing backend's runtime test.
# The SDK link probe is configured separately by scripts/release/sdk.cmake
# when NATIVE_BUILD_SDK is ON; it must never execute on a cross-build host.
find_program(NATIVE_TEST_PYTHON python3)
if(NATIVE_TEST_PYTHON)
    add_test(NAME native_sdk_package_tests
        COMMAND ${NATIVE_TEST_PYTHON}
            ${CMAKE_CURRENT_SOURCE_DIR}/native_sdk_package_tests.py)
endif()

add_executable(native_core_tests
    native_core_tests.cpp
    ${PROJECT_SOURCE_DIR}/lib/native/connection.cpp
    ${PROJECT_SOURCE_DIR}/lib/native/file_filter_match.cpp
    ${PROJECT_SOURCE_DIR}/lib/native/geometry.cpp
)

target_include_directories(native_core_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/include
    ${PROJECT_SOURCE_DIR}/lib/native
)

target_link_libraries(native_core_tests PRIVATE
    native_developer_options
)

add_test(NAME native_core_tests COMMAND native_core_tests)

if(APPLE)
    add_executable(native_mac_runtime_tests native_mac_runtime_tests.mm
        native_mac_presentation_checks.mm
        native_mac_file_dialog_checks.mm
        native_mac_navigation_checks.mm
        ${PROJECT_SOURCE_DIR}/src/vision_properties.cpp
        ${PROJECT_SOURCE_DIR}/src/vision_settings.cpp
        ${PROJECT_SOURCE_DIR}/src/navigation_icons.cpp)
    target_include_directories(native_mac_runtime_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_mac_runtime_tests PRIVATE
        native native_developer_options "-framework AppKit")
    add_test(NAME native_mac_runtime_tests COMMAND native_mac_runtime_tests)
    add_test(NAME native_mac_file_dialog_tests COMMAND native_mac_runtime_tests --file-dialogs)
    add_test(NAME native_mac_table_header_tests COMMAND native_mac_runtime_tests --table-headers)
    set_tests_properties(native_mac_runtime_tests native_mac_table_header_tests native_mac_file_dialog_tests PROPERTIES TIMEOUT 30)
endif()

if(UNIX AND TOOLKIT STREQUAL "OPENLOOK")
    add_executable(native_openlook_property_tests native_openlook_property_tests.cpp)
    target_include_directories(native_openlook_property_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_openlook_property_tests PRIVATE native native_developer_options)
    add_test(NAME native_openlook_property_tests COMMAND native_openlook_property_tests)
    set_tests_properties(native_openlook_property_tests PROPERTIES TIMEOUT 20)
    add_executable(native_openlook_table_lifecycle_tests native_openlook_table_lifecycle_tests.cpp)
    target_include_directories(native_openlook_table_lifecycle_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_openlook_table_lifecycle_tests PRIVATE
        native native_developer_options ${CMAKE_DL_LIBS})
    add_test(NAME native_openlook_table_lifecycle_tests COMMAND native_openlook_table_lifecycle_tests)
    set_tests_properties(native_openlook_table_lifecycle_tests PROPERTIES TIMEOUT 15)
    add_executable(native_openlook_runtime_tests native_openlook_runtime_tests.cpp native_openlook_control_checks.cpp
        native_openlook_desktop_checks.cpp native_openlook_file_dialog_checks.cpp
        native_openlook_form_checks.cpp ${PROJECT_SOURCE_DIR}/src/vision_edit_form.cpp)
    target_include_directories(native_openlook_runtime_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_openlook_runtime_tests PRIVATE
        native native_developer_options ${CMAKE_DL_LIBS})
    add_test(NAME native_openlook_file_dialog_tests COMMAND native_openlook_runtime_tests --file-dialogs)
    add_test(NAME native_openlook_runtime_tests COMMAND native_openlook_runtime_tests)
    add_test(NAME native_openlook_selection_tests
        COMMAND native_openlook_runtime_tests --selection-only)
    add_test(NAME native_openlook_split_tests
        COMMAND native_openlook_runtime_tests --split-layout)
    add_test(NAME native_openlook_focus_handoff_tests
        COMMAND native_openlook_runtime_tests --focus-handoff)
    add_test(NAME native_openlook_form_tests
        COMMAND native_openlook_runtime_tests --edit-form)
    add_test(NAME native_openlook_desktop_tests
        COMMAND native_openlook_runtime_tests --desktop-controls)
    add_test(NAME native_openlook_canvas_scrollbar_tests
        COMMAND native_openlook_runtime_tests --canvas-scrollbars)
    set_tests_properties(native_openlook_runtime_tests native_openlook_file_dialog_tests native_openlook_split_tests
        native_openlook_desktop_tests native_openlook_focus_handoff_tests
        native_openlook_form_tests
        native_openlook_selection_tests
        native_openlook_canvas_scrollbar_tests
        PROPERTIES TIMEOUT 30)
    # UAT-COL-005 in the real olwm/Xephyr session: Vision's collection window
    # is used, then closed with olwm's window-menu Quit. The XTest runtime
    # ships without headers, so the driver declares the two calls it uses.
    find_library(NATIVE_XTST_LIBRARY NAMES Xtst libXtst.so.6)
    find_program(NATIVE_XVFB_RUN xvfb-run)
    find_program(NATIVE_OPENLOOK_SESSION openlook-xephyr PATHS /usr/openwin/bin)
    find_program(NATIVE_PYTHON python3)
    if(NATIVE_XTST_LIBRARY AND NATIVE_XVFB_RUN AND NATIVE_OPENLOOK_SESSION AND NATIVE_PYTHON)
        add_executable(native_x_input_driver native_x_input_driver.cpp)
        target_link_libraries(native_x_input_driver PRIVATE X11 ${NATIVE_XTST_LIBRARY})
        add_test(NAME native_openlook_session_tests
            COMMAND ${NATIVE_XVFB_RUN} -a -s "-screen 0 1100x820x24" ${NATIVE_PYTHON}
                ${CMAKE_CURRENT_SOURCE_DIR}/native_openlook_session_tests.py
                $<TARGET_FILE:native_x_input_driver> $<TARGET_FILE:vision>
                ${CMAKE_CURRENT_BINARY_DIR}/openlook-session)
        set_tests_properties(native_openlook_session_tests PROPERTIES TIMEOUT 120)
        # COL-001: retire the frame's focus indicator before its focused
        # panels/editors, including after calendar and time-step input.
        add_test(NAME native_openlook_settings_quit_tests
            COMMAND ${NATIVE_XVFB_RUN} -a -s "-screen 0 1100x820x24" ${NATIVE_PYTHON}
                ${CMAKE_CURRENT_SOURCE_DIR}/native_openlook_session_tests.py
                $<TARGET_FILE:native_x_input_driver> $<TARGET_FILE:vision>
                ${CMAKE_CURRENT_BINARY_DIR}/openlook-settings-session settings)
        add_test(NAME native_openlook_pickers_quit_tests
            COMMAND ${NATIVE_XVFB_RUN} -a -s "-screen 0 1100x820x24" ${NATIVE_PYTHON}
                ${CMAKE_CURRENT_SOURCE_DIR}/native_openlook_session_tests.py
                $<TARGET_FILE:native_x_input_driver> $<TARGET_FILE:vision>
                ${CMAKE_CURRENT_BINARY_DIR}/openlook-pickers-session pickers)
        set_tests_properties(native_openlook_settings_quit_tests
            native_openlook_pickers_quit_tests PROPERTIES TIMEOUT 120)
    endif()
endif()

if(UNIX AND TOOLKIT STREQUAL "MOTIF")
    add_executable(native_motif_runtime_tests native_motif_runtime_tests.cpp
        native_motif_control_checks.cpp)
    target_include_directories(native_motif_runtime_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_motif_runtime_tests PRIVATE
        native native_developer_options)
    add_test(NAME native_motif_runtime_tests COMMAND native_motif_runtime_tests)
    add_test(NAME native_motif_split_tests
        COMMAND native_motif_runtime_tests --split-layout)
    set_tests_properties(native_motif_runtime_tests native_motif_split_tests
        PROPERTIES TIMEOUT 30)
endif()

if(WIN32)
    add_executable(native_windows_runtime_tests native_windows_runtime_tests.cpp)
    target_include_directories(native_windows_runtime_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_compile_definitions(native_windows_runtime_tests PRIVATE
        UNICODE _UNICODE _WIN32_WINNT=0x0601)
    target_link_libraries(native_windows_runtime_tests PRIVATE
        native native_developer_options uxtheme)
    add_test(NAME native_windows_runtime_tests COMMAND native_windows_runtime_tests)
    set_tests_properties(native_windows_runtime_tests PROPERTIES TIMEOUT 30)
endif()

add_executable(native_window_api_tests
    native_window_api_tests.cpp
    native_image_filter_checks.cpp
)

target_link_libraries(native_window_api_tests PRIVATE
    native
    native_developer_options
)
# 2: GEM's Ted masks; 1: a complete desktop command-icon catalog; 0: none.
if(NOT WIN32 AND NOT APPLE AND NOT HAIKU AND TOOLKIT STREQUAL "GEMIX")
    target_compile_definitions(native_window_api_tests PRIVATE NATIVE_TEST_ICON_CATALOG=2)
elseif(WIN32 OR APPLE OR (NOT HAIKU AND TOOLKIT MATCHES "^(WAYLAND|ELEMENTARY)$"))
    target_compile_definitions(native_window_api_tests PRIVATE NATIVE_TEST_ICON_CATALOG=1)
endif()

if(UNIX AND TOOLKIT STREQUAL "GEMIX" AND GEMIX_USE_GEMD)
    set(gemd_runner bash ${PROJECT_SOURCE_DIR}/scripts/gemix/gemd-session.sh)
endif()
add_test(NAME native_window_api_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_window_api_tests>)
add_test(NAME native_file_filter_api_tests COMMAND ${gemd_runner} $<TARGET_FILE:native_window_api_tests> --file-dialogs)
add_test(NAME native_image_filter_tests
    COMMAND $<TARGET_FILE:native_window_api_tests> --image-filters)

add_test(NAME native_tab_order_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_window_api_tests> --tab-order)

add_executable(native_menu_runtime_tests native_menu_runtime_tests.cpp
    native_canvas_keyboard_checks.cpp)
target_include_directories(native_menu_runtime_tests PRIVATE
    $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
target_link_libraries(native_menu_runtime_tests PRIVATE native native_developer_options)
if(APPLE)
    set_source_files_properties(native_menu_runtime_tests.cpp
        native_canvas_keyboard_checks.cpp PROPERTIES LANGUAGE OBJCXX)
    target_link_libraries(native_menu_runtime_tests PRIVATE "-framework AppKit")
elseif(NOT WIN32 AND NOT HAIKU)
    target_compile_definitions(native_menu_runtime_tests PRIVATE MENU_TEST_${TOOLKIT})
    if(TOOLKIT STREQUAL "WAYLAND" OR TOOLKIT STREQUAL "ELEMENTARY")
        target_link_libraries(native_menu_runtime_tests PRIVATE PkgConfig::GTK4)
    endif()
endif()
if(TOOLKIT STREQUAL "GEMIX")
    target_link_options(native_menu_runtime_tests PRIVATE "-Wl,--wrap=menu_bar")
endif()
add_test(NAME native_menu_runtime_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_menu_runtime_tests>)
set_tests_properties(native_menu_runtime_tests PROPERTIES TIMEOUT 30
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;GEM_RASTA_INVERSE=off;GEM_RASTA_FRAMEBUFFER=/tmp/native-menu.fb;GEM_RASTA_PORT=5024")

add_executable(native_ruler_toolbar_tests native_ruler_toolbar_tests.cpp)
target_link_libraries(native_ruler_toolbar_tests PRIVATE native native_developer_options)
add_test(NAME native_ruler_toolbar_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_ruler_toolbar_tests>)
set_tests_properties(native_ruler_toolbar_tests PROPERTIES TIMEOUT 30
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

add_executable(native_owned_teardown_tests native_owned_teardown_tests.cpp)
target_include_directories(native_owned_teardown_tests PRIVATE
    $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
target_link_libraries(native_owned_teardown_tests PRIVATE native native_developer_options)
add_test(NAME native_owned_teardown_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_owned_teardown_tests>)
set_tests_properties(native_owned_teardown_tests PROPERTIES TIMEOUT 30
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

add_executable(native_inspector_tests native_inspector_tests.cpp)
target_link_libraries(native_inspector_tests PRIVATE native native_developer_options)
add_test(NAME native_inspector_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_inspector_tests>)

add_executable(native_settings_tests native_settings_tests.cpp)
target_link_libraries(native_settings_tests PRIVATE native native_developer_options)
target_include_directories(native_settings_tests PRIVATE
    $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
if(APPLE)
    set_source_files_properties(native_settings_tests.cpp PROPERTIES LANGUAGE OBJCXX)
    target_link_libraries(native_settings_tests PRIVATE "-framework AppKit")
elseif(HAIKU)
    target_include_directories(native_settings_tests SYSTEM PRIVATE ${HAIKU_SHARED_INCLUDE})
elseif(TOOLKIT STREQUAL "X11")
    target_compile_definitions(native_settings_tests PRIVATE NATIVE_SETTINGS_X11)
elseif(TOOLKIT STREQUAL "WAYLAND" OR TOOLKIT STREQUAL "ELEMENTARY")
    target_link_libraries(native_settings_tests PRIVATE PkgConfig::GTK4)
    target_compile_definitions(native_settings_tests PRIVATE NATIVE_SETTINGS_GTK)
endif()
add_test(NAME native_settings_model_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_settings_tests>)
add_test(NAME native_settings_runtime_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_settings_tests> --runtime)
set_tests_properties(native_settings_model_tests native_settings_runtime_tests PROPERTIES
    TIMEOUT 30 ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;ASAN_OPTIONS=detect_leaks=0;GEM_RASTA_INVERSE=off;GEM_RASTA_FRAMEBUFFER=/tmp/native-settings.fb;GEM_RASTA_PORT=5018;GEM_VDI_WIDTH=904;GEM_VDI_HEIGHT=900")

if(NOT APPLE AND NOT TOOLKIT STREQUAL "GEMIX"
   AND NOT TOOLKIT STREQUAL "WAYLAND" AND NOT TOOLKIT STREQUAL "ELEMENTARY")
    add_executable(native_inspector_runtime_tests
        native_inspector_runtime_tests.cpp inspector_input.cpp)
    target_include_directories(native_inspector_runtime_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_compile_definitions(native_inspector_runtime_tests PRIVATE INSPECTOR_${TOOLKIT})
    target_link_libraries(native_inspector_runtime_tests PRIVATE
        native native_developer_options ${CMAKE_DL_LIBS})
    add_test(NAME native_inspector_runtime_tests COMMAND native_inspector_runtime_tests)
    set_tests_properties(native_inspector_runtime_tests PROPERTIES TIMEOUT 30
        ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
endif()

add_executable(vision_table_uat_tests
    vision_table_uat_tests.cpp
    ../src/vision_table_models.cpp
)
target_link_libraries(vision_table_uat_tests PRIVATE native native_developer_options)
add_test(NAME vision_table_uat_tests COMMAND vision_table_uat_tests)

add_executable(native_table_model_tests
    native_table_model_tests.cpp
)

target_link_libraries(native_table_model_tests PRIVATE
    native
    native_developer_options
)

add_test(NAME native_table_model_tests COMMAND native_table_model_tests)

add_executable(native_code_document_tests
    native_code_document_tests.cpp
)

target_include_directories(native_code_document_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/lib/native
)

target_link_libraries(native_code_document_tests PRIVATE
    native
    native_developer_options
)

add_test(NAME native_code_document_tests
    COMMAND native_code_document_tests)

add_executable(native_collection_runtime_tests
    native_collection_runtime_tests.cpp
)

if(UNIX AND TOOLKIT STREQUAL "GEMIX")
    if(GEMIX_USE_GEMD)
        find_program(GEMIX_XVFB_RUN xvfb-run REQUIRED)
        find_program(GEMIX_PYTHON python3 REQUIRED)
        add_test(NAME native_gemix_session_tests
            COMMAND ${GEMIX_XVFB_RUN} -a ${GEMIX_PYTHON}
                ${CMAKE_CURRENT_SOURCE_DIR}/native_gemix_session_tests.py
                ${PROJECT_SOURCE_DIR}/scripts/gemix/rasta-session.sh
                $<TARGET_FILE:vision>
                ${CMAKE_CURRENT_BINARY_DIR}/rasta-desktop.png)
        set_tests_properties(native_gemix_session_tests PROPERTIES TIMEOUT 40)
    endif()
    add_executable(native_gemix_input_tests native_gemix_input_tests.cpp
        native_gemix_control_checks.cpp native_gemix_scroll_checks.cpp
        native_gemix_form_checks.cpp)
    target_include_directories(native_gemix_input_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_gemix_input_tests PRIVATE native native_developer_options)
    add_test(NAME native_gemix_input_tests
        COMMAND ${gemd_runner} $<TARGET_FILE:native_gemix_input_tests>)
    set_tests_properties(native_gemix_input_tests PROPERTIES TIMEOUT 60 ENVIRONMENT
        "GEM_RASTA_FRAMEBUFFER=/tmp/native-gemix-input-tests.fb;GEM_RASTA_PORT=5012;GEM_VDI_WIDTH=904;GEM_VDI_HEIGHT=900;GEM_RASTA_INVERSE=off;ASAN_OPTIONS=detect_leaks=0")
    # Encoder parity uses Vision's resgen output; no AES session is needed.
    add_executable(native_gemix_program_icon_tests
        native_gemix_program_icon_tests.cpp)
    target_link_libraries(native_gemix_program_icon_tests PRIVATE
        native native_developer_options)
    if(TARGET vision_program_icon)
        add_dependencies(native_gemix_program_icon_tests vision_program_icon)
    endif()
    add_test(NAME native_gemix_program_icon_tests
        COMMAND native_gemix_program_icon_tests
            ${PROJECT_SOURCE_DIR}/src/assets/navigation/gear.png
            ${CMAKE_BINARY_DIR}/share/gem/icons/vision.rsc
            ${CMAKE_CURRENT_BINARY_DIR}/program-icon-scratch)
    set_tests_properties(native_gemix_program_icon_tests PROPERTIES
        ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")

    add_executable(native_gemix_runtime_tests native_gemix_runtime_tests.cpp
        native_gemix_color_checks.cpp)
    target_include_directories(native_gemix_runtime_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_gemix_runtime_tests PRIVATE native native_developer_options)
    if(GEMIX_USE_GEMD)
        add_test(NAME native_gemix_runtime_tests
            COMMAND ${gemd_runner} $<TARGET_FILE:native_gemix_runtime_tests>)
    else()
        add_test(NAME native_gemix_runtime_tests COMMAND native_gemix_runtime_tests)
    endif()
    set_tests_properties(native_gemix_runtime_tests PROPERTIES ENVIRONMENT
        "GEM_RASTA_FRAMEBUFFER=/tmp/native-gemix-tests.fb;GEM_RASTA_PORT=5001;GEM_VDI_WIDTH=904;GEM_VDI_HEIGHT=900;GEM_RASTA_INVERSE=off;ASAN_OPTIONS=detect_leaks=0")
    add_test(NAME native_gemix_chrome_tests
        COMMAND ${gemd_runner} $<TARGET_FILE:native_gemix_runtime_tests> --chrome-only)
    add_test(NAME native_gemix_color_tests
        COMMAND ${gemd_runner} $<TARGET_FILE:native_gemix_runtime_tests> --bgra-only)
    set_tests_properties(native_gemix_color_tests PROPERTIES TIMEOUT 30 ENVIRONMENT
        "GEM_RASTA_FRAMEBUFFER=/tmp/native-gemix-color-tests.fb;GEM_RASTA_PORT=5014;GEM_VDI_WIDTH=904;GEM_VDI_HEIGHT=900;GEM_RASTA_INVERSE=off;ASAN_OPTIONS=detect_leaks=0")
    set_tests_properties(native_gemix_chrome_tests PROPERTIES TIMEOUT 30 ENVIRONMENT
        "GEM_RASTA_FRAMEBUFFER=/tmp/native-gemix-chrome-tests.fb;GEM_RASTA_PORT=5013;GEM_VDI_WIDTH=904;GEM_VDI_HEIGHT=900;GEM_RASTA_INVERSE=off;ASAN_OPTIONS=detect_leaks=0")
    set_tests_properties(native_window_api_tests PROPERTIES ENVIRONMENT
        "GEM_RASTA_FRAMEBUFFER=/tmp/native-gemix-api-tests.fb;GEM_RASTA_PORT=5001;GEM_VDI_WIDTH=904;GEM_VDI_HEIGHT=900;GEM_RASTA_INVERSE=off;ASAN_OPTIONS=detect_leaks=0")
    set_tests_properties(native_gemix_runtime_tests native_window_api_tests
        PROPERTIES TIMEOUT 30)
endif()

target_link_libraries(native_collection_runtime_tests PRIVATE
    native
    native_developer_options
)
target_include_directories(native_collection_runtime_tests PRIVATE
    $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)

if(APPLE OR (UNIX AND (TOOLKIT STREQUAL "MOTIF" OR TOOLKIT STREQUAL "OPENLOOK")))
    add_test(NAME native_collection_runtime_tests
        COMMAND native_collection_runtime_tests)
    set_tests_properties(native_collection_runtime_tests PROPERTIES
        TIMEOUT 30 ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")
endif()

if(UNIX AND TOOLKIT STREQUAL "X11")
    add_executable(native_x11_runtime_tests native_x11_runtime_tests.cpp
        native_x11_control_checks.cpp)
    target_include_directories(native_x11_runtime_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_x11_runtime_tests PRIVATE native native_developer_options
        ${CMAKE_DL_LIBS})
    add_test(NAME native_x11_runtime_tests COMMAND native_x11_runtime_tests)
    set_tests_properties(native_x11_runtime_tests PROPERTIES TIMEOUT 20
        ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")
    add_executable(native_x11_scrollbar_tests native_x11_scrollbar_tests.cpp)
    target_include_directories(native_x11_scrollbar_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_x11_scrollbar_tests PRIVATE native native_developer_options
        ${CMAKE_DL_LIBS})
    add_test(NAME native_x11_scrollbar_tests COMMAND native_x11_scrollbar_tests)
    set_tests_properties(native_x11_scrollbar_tests PROPERTIES TIMEOUT 20
        ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0")
endif()

if(UNIX AND NOT APPLE AND TOOLKIT STREQUAL "SDL2")
    add_executable(native_sdl_control_tests native_sdl_control_tests.cpp)
    target_include_directories(native_sdl_control_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_sdl_control_tests PRIVATE native native_developer_options)
    target_compile_definitions(native_sdl_control_tests PRIVATE
        $<TARGET_PROPERTY:native,COMPILE_DEFINITIONS>)
    add_test(NAME native_sdl_control_tests COMMAND native_sdl_control_tests)
    set_tests_properties(native_sdl_control_tests PROPERTIES TIMEOUT 20
        ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

    add_executable(native_canvas_input_tests native_canvas_input_tests.cpp)
    target_include_directories(native_canvas_input_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_canvas_input_tests PRIVATE
        native native_developer_options)
    add_test(NAME native_canvas_input_tests COMMAND native_canvas_input_tests)
    set_tests_properties(native_canvas_input_tests PROPERTIES
        TIMEOUT 20 ENVIRONMENT
        "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

    add_executable(native_sdl_canvas_input_tests
        native_sdl_canvas_input_tests.cpp)
    target_include_directories(native_sdl_canvas_input_tests PRIVATE
        ${CMAKE_SOURCE_DIR}/lib/native)
    target_link_libraries(native_sdl_canvas_input_tests PRIVATE
        native native_developer_options)
    add_test(NAME native_sdl_canvas_input_tests
        COMMAND native_sdl_canvas_input_tests)
    set_tests_properties(native_sdl_canvas_input_tests PROPERTIES
        TIMEOUT 20 ENVIRONMENT
        "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

    add_executable(native_sdl_presentation_tests
        native_sdl_presentation_tests.cpp)
    target_include_directories(native_sdl_presentation_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_sdl_presentation_tests PRIVATE
        native native_developer_options)
    add_test(NAME native_sdl_presentation_tests
        COMMAND native_sdl_presentation_tests)
    set_tests_properties(native_sdl_presentation_tests PROPERTIES
        TIMEOUT 15 ENVIRONMENT
        "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

    add_executable(native_sdl_composition_tests
        native_sdl_composition_tests.cpp)
    target_include_directories(native_sdl_composition_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_sdl_composition_tests PRIVATE
        native native_developer_options)
    add_test(NAME native_sdl_composition_tests
        COMMAND native_sdl_composition_tests)
    set_tests_properties(native_sdl_composition_tests PROPERTIES
        TIMEOUT 15 ENVIRONMENT
        "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")

    add_test(NAME native_collection_runtime_tests
        COMMAND native_collection_runtime_tests)
    set_tests_properties(native_collection_runtime_tests PROPERTIES
        ENVIRONMENT "SDL_VIDEODRIVER=dummy;ASAN_OPTIONS=detect_leaks=0")

    add_executable(native_surface_runtime_tests
        native_surface_runtime_tests.cpp
    )

    target_link_libraries(native_surface_runtime_tests PRIVATE
        native
        native_developer_options
    )

    add_test(NAME native_surface_runtime_tests
        COMMAND native_surface_runtime_tests)
    set_tests_properties(native_surface_runtime_tests PROPERTIES
        ENVIRONMENT "SDL_VIDEODRIVER=dummy;ASAN_OPTIONS=detect_leaks=0")

    add_executable(native_modal_runtime_tests
        native_modal_runtime_tests.cpp
    )

    target_link_libraries(native_modal_runtime_tests PRIVATE
        native
        native_developer_options
    )

    add_test(NAME native_modal_runtime_tests
        COMMAND native_modal_runtime_tests)
    set(native_lsan_options
        "suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan-suppressions.txt")
    set_tests_properties(native_modal_runtime_tests PROPERTIES
        ENVIRONMENT
            "SDL_VIDEODRIVER=dummy;LSAN_OPTIONS=${native_lsan_options}")
endif()

foreach(infinity_test native_infinity_tests native_audio_queue_tests native_process_tests)
    add_executable(${infinity_test} ${infinity_test}.cpp)
    target_include_directories(${infinity_test} PRIVATE ${PROJECT_SOURCE_DIR}/lib/native)
    target_link_libraries(${infinity_test} PRIVATE native native_developer_options)
    add_test(NAME ${infinity_test} COMMAND ${infinity_test})
    set_tests_properties(${infinity_test} PROPERTIES TIMEOUT 30)
endforeach()

if(TOOLKIT STREQUAL "SDL2")
    add_executable(native_keyboard_runtime_tests native_keyboard_runtime_tests.cpp)
    target_include_directories(native_keyboard_runtime_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_keyboard_runtime_tests PRIVATE native native_developer_options)
    add_test(NAME native_keyboard_runtime_tests COMMAND native_keyboard_runtime_tests)
    set_tests_properties(native_keyboard_runtime_tests PROPERTIES TIMEOUT 20 ENVIRONMENT
        "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;SDL_AUDIODRIVER=dummy")
endif()

add_executable(native_mouse_shader_tests native_mouse_shader_tests.cpp)
target_include_directories(native_mouse_shader_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/lib/native)
target_compile_definitions(native_mouse_shader_tests PRIVATE
    NATIVE_TEST_DATA="${PROJECT_SOURCE_DIR}/tests/data")
target_link_libraries(native_mouse_shader_tests PRIVATE native native_developer_options)
add_test(NAME native_mouse_shader_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_mouse_shader_tests>)

add_executable(native_terminal_screen_tests
    native_terminal_screen_tests.cpp
    ${PROJECT_SOURCE_DIR}/src/terminal_screen.cpp)
target_include_directories(native_terminal_screen_tests PRIVATE
    ${PROJECT_SOURCE_DIR}/src ${PROJECT_SOURCE_DIR}/lib/native)
target_compile_definitions(native_terminal_screen_tests PRIVATE
    NATIVE_TERMINAL_ASSETS="${PROJECT_SOURCE_DIR}/src/assets/retro-terminal")
target_link_libraries(native_terminal_screen_tests PRIVATE native native_developer_options)
add_test(NAME native_terminal_screen_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_terminal_screen_tests>)

if(UNIX AND NOT APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "Haiku")
    add_test(NAME native_retro_terminal_smoke
        COMMAND ${gemd_runner} $<TARGET_FILE:vision> --retro-terminal --terminal-smoke)
    set_tests_properties(native_retro_terminal_smoke PROPERTIES TIMEOUT 30
        ENVIRONMENT "ASAN_OPTIONS=detect_leaks=0;SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software")
endif()

# Driver fixtures exercise context ownership without a desktop or GPU.
if(UNIX AND NOT APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "Haiku")
    add_library(native_glsl_context_fixture SHARED
        native_glsl_context_fixture.cpp)
    target_link_libraries(native_glsl_context_fixture PRIVATE
        native_developer_options)
    set_target_properties(native_glsl_context_fixture PROPERTIES
        OUTPUT_NAME EGL SOVERSION 1
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}/glsl-fixture")
    add_custom_command(TARGET native_glsl_context_fixture POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E create_symlink
            libEGL.so.1
            "${CMAKE_CURRENT_BINARY_DIR}/glsl-fixture/libGLX.so.0")
    add_executable(native_glsl_context_tests native_glsl_context_tests.cpp)
    target_include_directories(native_glsl_context_tests PRIVATE
        ${PROJECT_SOURCE_DIR}/lib/native)
    target_link_libraries(native_glsl_context_tests PRIVATE
        native native_glsl_context_fixture native_developer_options)
    if(TOOLKIT STREQUAL "WAYLAND" OR TOOLKIT STREQUAL "ELEMENTARY")
        target_compile_definitions(native_glsl_context_tests PRIVATE NATIVE_TEST_WAYLAND_ONLY)
    endif()
    add_test(NAME native_glsl_context_tests COMMAND native_glsl_context_tests)
    set_tests_properties(native_glsl_context_tests PROPERTIES TIMEOUT 15
        ENVIRONMENT
            "LD_LIBRARY_PATH=${CMAKE_CURRENT_BINARY_DIR}/glsl-fixture;ASAN_OPTIONS=detect_leaks=0")
endif()

if(WIN32 OR APPLE)
    add_executable(native_desktop_glsl_context_tests
        native_desktop_glsl_context_tests.cpp)
    target_include_directories(native_desktop_glsl_context_tests PRIVATE
        ${PROJECT_SOURCE_DIR}/lib/native)
    target_link_libraries(native_desktop_glsl_context_tests PRIVATE
        native native_developer_options)
    add_test(NAME native_desktop_glsl_context_tests
        COMMAND native_desktop_glsl_context_tests)
    set_tests_properties(native_desktop_glsl_context_tests PROPERTIES
        TIMEOUT 15 SKIP_RETURN_CODE 77)
endif()

add_executable(native_lifecycle_tests native_lifecycle_tests.cpp)
target_link_libraries(native_lifecycle_tests PRIVATE native native_developer_options)
add_test(NAME native_lifecycle_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_lifecycle_tests>)

add_executable(native_glsl_renderer_tests native_glsl_renderer_tests.cpp)
target_include_directories(native_glsl_renderer_tests PRIVATE ${PROJECT_SOURCE_DIR}/lib/native)
target_link_libraries(native_glsl_renderer_tests PRIVATE native native_developer_options)
add_test(NAME native_glsl_renderer_tests
    COMMAND $<TARGET_FILE:native_glsl_renderer_tests>)
set_tests_properties(native_glsl_renderer_tests PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)

# These SDK-only controls prove the narrow exceptions used by native runtime
# tests. Native ownership leaks, including XView menu items, remain visible.
if(TOOLKIT STREQUAL "MOTIF" OR TOOLKIT STREQUAL "OPENLOOK")
    if(TOOLKIT STREQUAL "MOTIF")
        set(allocation_toolkit motif)
        set(allocation_libraries Xm Xt X11)
        set(allocation_runtime native_motif_runtime_tests)
    else()
        set(allocation_toolkit openlook)
        set(allocation_libraries xview olgx X11)
        set(allocation_runtime native_openlook_runtime_tests)
    endif()
    set(allocation_probe native_${allocation_toolkit}_allocation_tests)
    add_executable(${allocation_probe} ${allocation_probe}.cpp)
    target_include_directories(${allocation_probe} PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    if(TOOLKIT STREQUAL "OPENLOOK")
        target_link_directories(${allocation_probe} PRIVATE /usr/openwin/lib)
    endif()
    target_link_libraries(${allocation_probe} PRIVATE
        native_developer_options ${allocation_libraries})
    if(TOOLKIT STREQUAL "OPENLOOK")
        set(allocation_last_scenario 4)
    else()
        set(allocation_last_scenario 2)
    endif()
    foreach(scenario RANGE 0 ${allocation_last_scenario})
        add_test(NAME ${allocation_probe}_${scenario}
            COMMAND ${allocation_probe} ${scenario})
        set_tests_properties(${allocation_probe}_${scenario} PROPERTIES
            ENVIRONMENT "ASAN_OPTIONS=fast_unwind_on_malloc=0;LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan-${allocation_toolkit}-suppressions.txt")
    endforeach()
    set_tests_properties(${allocation_runtime} PROPERTIES
        ENVIRONMENT "ASAN_OPTIONS=fast_unwind_on_malloc=0;LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan-${allocation_toolkit}-suppressions.txt")
endif()

find_package(Threads REQUIRED)
add_executable(native_worker_shutdown_tests native_worker_shutdown_tests.cpp
    ${PROJECT_SOURCE_DIR}/src/worker_shutdown.cpp)
target_link_libraries(native_worker_shutdown_tests PRIVATE native_developer_options Threads::Threads)
add_test(NAME native_worker_shutdown_tests COMMAND native_worker_shutdown_tests)
set_tests_properties(native_worker_shutdown_tests PROPERTIES TIMEOUT 15)

add_executable(native_close_runtime_tests native_close_runtime_tests.cpp)
if(APPLE)
    set_source_files_properties(native_close_runtime_tests.cpp PROPERTIES LANGUAGE OBJCXX)
endif()
target_include_directories(native_close_runtime_tests PRIVATE
    $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
target_compile_definitions(native_close_runtime_tests PRIVATE NATIVE_CLOSE_${TOOLKIT})
if(TOOLKIT STREQUAL "WAYLAND" OR TOOLKIT STREQUAL "ELEMENTARY")
    target_link_libraries(native_close_runtime_tests PRIVATE PkgConfig::GTK4)
endif()
target_link_libraries(native_close_runtime_tests PRIVATE native native_developer_options)
add_test(NAME native_close_runtime_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_close_runtime_tests>)
# UAT-COL-005: a used collection window closed by the window manager must
# disappear as a whole native window and leave its owner running.
add_test(NAME native_owned_close_runtime_tests
    COMMAND ${gemd_runner} $<TARGET_FILE:native_close_runtime_tests> --owned-collections)
set_tests_properties(native_close_runtime_tests native_owned_close_runtime_tests
    PROPERTIES TIMEOUT 20)
if(TOOLKIT STREQUAL "SDL2")
    set_tests_properties(native_close_runtime_tests native_owned_close_runtime_tests PROPERTIES
        ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan-suppressions.txt")
endif()

# Mesa's software driver retains tiny unload bookkeeping records after dlclose.
# Keep its code mapped during this real-driver regression so those SDK records
# retain their real roots/symbols. Native allocations remain under LeakSanitizer;
# no leak suppression or detect_leaks=0 is applied to the renderer test.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux" AND NOT CMAKE_CROSSCOMPILING AND
   NATIVE_ENABLE_DEVELOPER_CHECKS AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND
   CMAKE_BUILD_TYPE STREQUAL "Debug")
    find_file(native_test_mesa_driver swrast_dri.so
        PATHS /usr/lib/x86_64-linux-gnu/dri /usr/lib64/dri /usr/lib/dri
        NO_DEFAULT_PATH)
    if(native_test_mesa_driver)
        execute_process(COMMAND ${CMAKE_CXX_COMPILER} -print-file-name=libasan.so
            OUTPUT_VARIABLE native_test_asan_library OUTPUT_STRIP_TRAILING_WHITESPACE)
        set_tests_properties(native_glsl_renderer_tests PROPERTIES
            ENVIRONMENT "LD_PRELOAD=${native_test_asan_library}:${native_test_mesa_driver}")
    endif()
endif()

if(TOOLKIT STREQUAL "WMAKER")
    add_executable(native_wmaker_repaint_tests native_wmaker_repaint_tests.cpp)
    target_include_directories(native_wmaker_repaint_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_wmaker_repaint_tests PRIVATE
        native native_developer_options)
    add_test(NAME native_wmaker_repaint_tests COMMAND native_wmaker_repaint_tests)
    set_tests_properties(native_wmaker_repaint_tests PROPERTIES TIMEOUT 20)
endif()

if(TOOLKIT STREQUAL "WMAKER")
    add_executable(native_wmaker_allocation_tests native_wmaker_allocation_tests.cpp)
    target_include_directories(native_wmaker_allocation_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_directories(native_wmaker_allocation_tests PRIVATE ${WINGS_LIBRARY_DIRS})
    target_link_libraries(native_wmaker_allocation_tests PRIVATE
        native_developer_options ${WINGS_LIBRARIES} X11)
    add_test(NAME native_wmaker_allocation_tests COMMAND native_wmaker_allocation_tests)
endif()

if(HAIKU)
    add_executable(native_haiku_glsl_context_tests native_haiku_glsl_context_tests.cpp)
    target_include_directories(native_haiku_glsl_context_tests PRIVATE
        ${PROJECT_SOURCE_DIR}/lib/native)
    target_link_libraries(native_haiku_glsl_context_tests PRIVATE native native_developer_options)
    add_test(NAME native_haiku_glsl_context_tests COMMAND native_haiku_glsl_context_tests)
    set_tests_properties(native_haiku_glsl_context_tests PROPERTIES TIMEOUT 30 SKIP_RETURN_CODE 77)
    # Mesa 22.0.5 llvmpipe's Haiku JIT crashes; softpipe is verified.
    set_tests_properties(native_haiku_glsl_context_tests native_glsl_renderer_tests
        PROPERTIES ENVIRONMENT "GALLIUM_DRIVER=softpipe")

    add_executable(native_haiku_dispatch_tests native_haiku_dispatch_tests.cpp)
    target_include_directories(native_haiku_dispatch_tests PRIVATE
        "${PROJECT_SOURCE_DIR}/lib/native")
    target_link_libraries(native_haiku_dispatch_tests PRIVATE native native_developer_options)
    add_test(NAME native_haiku_dispatch_tests COMMAND native_haiku_dispatch_tests)
    set_tests_properties(native_haiku_dispatch_tests PROPERTIES TIMEOUT 30)
endif()

if(TOOLKIT STREQUAL "WMAKER")
    set_tests_properties(native_close_runtime_tests native_owned_close_runtime_tests
        native_wmaker_allocation_tests PROPERTIES
        ENVIRONMENT "ASAN_OPTIONS=fast_unwind_on_malloc=0;LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan-wmaker-suppressions.txt")
    # Precise allocation unwinding makes the leak-checked close run take
    # 14-20 seconds; keep a margin instead of the shared 20-second limit.
    set_tests_properties(native_close_runtime_tests native_owned_close_runtime_tests
        PROPERTIES TIMEOUT 60)
endif()

if(TOOLKIT STREQUAL "WAYLAND" OR TOOLKIT STREQUAL "ELEMENTARY")
    add_executable(native_wayland_runtime_tests native_wayland_runtime_tests.cpp
        native_gtk_theme_tests.cpp)
    target_include_directories(native_wayland_runtime_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_wayland_runtime_tests PRIVATE native
        native_developer_options PkgConfig::GTK4 PkgConfig::SOURCEVIEW)
    if(TOOLKIT STREQUAL "ELEMENTARY")
        target_link_libraries(native_wayland_runtime_tests PRIVATE PkgConfig::GRANITE)
        target_compile_definitions(native_wayland_runtime_tests PRIVATE NATIVE_TEST_ELEMENTARY)
    endif()
    add_test(NAME native_wayland_runtime_tests COMMAND native_wayland_runtime_tests)
    add_test(NAME native_collection_runtime_tests COMMAND native_collection_runtime_tests)
    set_tests_properties(native_collection_runtime_tests PROPERTIES TIMEOUT 30)
    set_tests_properties(native_wayland_runtime_tests PROPERTIES TIMEOUT 20)
endif()

if(UNIX AND NOT APPLE AND TOOLKIT MATCHES "^(WMAKER|MOTIF|GEMIX)$")
    add_executable(native_classic_control_tests native_classic_control_tests.cpp)
    target_include_directories(native_classic_control_tests PRIVATE
        $<TARGET_PROPERTY:native,INCLUDE_DIRECTORIES>)
    target_link_libraries(native_classic_control_tests PRIVATE native native_developer_options ${CMAKE_DL_LIBS})
    target_compile_definitions(native_classic_control_tests PRIVATE NATIVE_TEST_${TOOLKIT})
    add_test(NAME native_classic_control_tests COMMAND ${gemd_runner} $<TARGET_FILE:native_classic_control_tests>)
    set_tests_properties(native_classic_control_tests PROPERTIES TIMEOUT 40)
    if(NOT TOOLKIT STREQUAL "GEMIX")
        add_test(NAME native_file_dialog_tests COMMAND native_classic_control_tests --file-dialogs)
        set_tests_properties(native_file_dialog_tests PROPERTIES TIMEOUT 40)
    endif()
    if(TOOLKIT STREQUAL "GEMIX")
        set_tests_properties(native_classic_control_tests PROPERTIES ENVIRONMENT
            "GEM_RASTA_FRAMEBUFFER=/tmp/native-classic-gem-tests.fb;GEM_RASTA_PORT=5022;GEM_VDI_WIDTH=904;GEM_VDI_HEIGHT=900;GEM_RASTA_INVERSE=off;ASAN_OPTIONS=detect_leaks=0")
    elseif(TOOLKIT STREQUAL "WMAKER")
        target_sources(native_classic_control_tests PRIVATE native_wmaker_control_checks.cpp)
        set_tests_properties(native_classic_control_tests native_file_dialog_tests PROPERTIES ENVIRONMENT
            "ASAN_OPTIONS=fast_unwind_on_malloc=0;LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan-wmaker-suppressions.txt")
    else()
        set_tests_properties(native_classic_control_tests native_file_dialog_tests PROPERTIES ENVIRONMENT
            "ASAN_OPTIONS=fast_unwind_on_malloc=0;LSAN_OPTIONS=suppressions=${CMAKE_CURRENT_SOURCE_DIR}/lsan-motif-suppressions.txt")
    endif()
endif()

# Resource storage and selection need no display server.
add_executable(native_resources_tests native_resources_tests.cpp)
target_link_libraries(native_resources_tests PRIVATE native)
add_test(NAME native_resources_tests COMMAND native_resources_tests
    ${CMAKE_CURRENT_BINARY_DIR}/resource-tests)

# A target-built rc can execute during a build only on hosted toolchains.
if(NOT CMAKE_CROSSCOMPILING)
    set(resource_fixture ${CMAKE_CURRENT_SOURCE_DIR}/data/resources)
    set(resource_generated ${CMAKE_CURRENT_BINARY_DIR}/embedded_resources)
    add_custom_command(
        OUTPUT ${resource_generated}.cpp ${resource_generated}.resources
        COMMAND $<TARGET_FILE:native_rc> ${resource_fixture}/manifest.json
            -o ${resource_generated}.resources --cpp ${resource_generated}.cpp
        DEPENDS native_rc ${resource_fixture}/manifest.json
            ${resource_fixture}/hello.txt ${resource_fixture}/mono.txt
        VERBATIM)
    add_executable(native_resources_embed_tests
        native_resources_embed_tests.cpp ${resource_generated}.cpp)
    target_link_libraries(native_resources_embed_tests PRIVATE native)
    add_test(NAME native_resources_embed_tests COMMAND native_resources_embed_tests
        ${resource_generated}.resources)
    add_test(NAME native_rc_help COMMAND native_rc --help)
    add_test(NAME native_rc_bad_arguments COMMAND native_rc)
    set_tests_properties(native_rc_bad_arguments PROPERTIES WILL_FAIL TRUE)
endif()

# A public-API acceptance window also offers a deterministic smoke mode.
add_test(NAME native_new_features_smoke
    COMMAND ${gemd_runner} $<TARGET_FILE:vision> --new-features --features-smoke)
set_tests_properties(native_new_features_smoke PROPERTIES TIMEOUT 30
    ENVIRONMENT "SDL_VIDEODRIVER=dummy;SDL_RENDER_DRIVER=software;GEM_RASTA_INVERSE=off;GEM_RASTA_FRAMEBUFFER=/tmp/native-features.fb;GEM_RASTA_PORT=5026")

# Pure value/cache tests use an instrumented backend; storage tests below
# exercise the real platform service without opening a UI window.
add_executable(native_configuration_tests
    native_configuration_tests.cpp
    ${PROJECT_SOURCE_DIR}/lib/native/app_identity.cpp
    ${PROJECT_SOURCE_DIR}/lib/native/configuration.cpp
    ${PROJECT_SOURCE_DIR}/lib/native/configuration_defaults.cpp
    ${PROJECT_SOURCE_DIR}/lib/native/text_util.cpp)
target_include_directories(native_configuration_tests PRIVATE ${PROJECT_SOURCE_DIR}/include)
target_link_libraries(native_configuration_tests PRIVATE native_developer_options Threads::Threads)
add_test(NAME native_configuration_tests COMMAND native_configuration_tests)
set_tests_properties(native_configuration_tests PROPERTIES TIMEOUT 20)

add_executable(native_configuration_storage_tests native_configuration_storage_tests.cpp)
target_link_libraries(native_configuration_storage_tests PRIVATE native native_developer_options)
add_test(NAME native_configuration_storage_tests COMMAND native_configuration_storage_tests)
set_tests_properties(native_configuration_storage_tests PROPERTIES TIMEOUT 30)
