cmake_minimum_required(VERSION 3.20)
project(native LANGUAGES CXX)

include(CTest)

option(NATIVE_BUILD_SDK "Build release SDK packages without Vision or tools" OFF)
set(NATIVE_SDK_VERSION "" CACHE STRING "SDK release tag (vMAJOR.MINOR.PATCH)")
set(NATIVE_SDK_ID "" CACHE STRING "SDK target and architecture identifier")

# build/cmake is the dependency-free host control tree for Docker targets.
# Backend libraries and programs are configured in their own build trees
# inside the selected images.
set(native_docker_control_default OFF)
if(CMAKE_BINARY_DIR STREQUAL "${CMAKE_SOURCE_DIR}/build/cmake")
    set(native_docker_control_default ON)
endif()
option(NATIVE_DOCKER_CONTROL_ONLY
    "Configure only the host-side Docker orchestration targets"
    ${native_docker_control_default})

# Objective-C++ must be enabled at the project scope because its sources
# are attached to the native target from platform subdirectories.
if(APPLE)
    enable_language(OBJCXX)
endif()

# Keep every configure and build artifact under the approved root build
# directory. This check applies only when native is the top-level project.
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    get_filename_component(native_source_dir
        "${CMAKE_SOURCE_DIR}" REALPATH)
    get_filename_component(native_binary_dir
        "${CMAKE_BINARY_DIR}" REALPATH)
    set(native_build_prefix "${native_source_dir}/build/")
    string(FIND
        "${native_binary_dir}/"
        "${native_build_prefix}"
        native_build_prefix_position)
    if(NOT native_build_prefix_position EQUAL 0)
        message(FATAL_ERROR
            "Build directory must be inside ${native_source_dir}/build")
    endif()
endif()

# Use the C++ version required by the architectural standard.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_OBJCXX_STANDARD 20)
set(CMAKE_OBJCXX_STANDARD_REQUIRED ON)
set(CMAKE_OBJCXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Some Apple SDKs still gate C++20 cooperative threads behind libc++'s
# experimental library. Apply the option to all C++/Objective-C++ targets,
# including standalone tests, only when the ordinary library lacks them.
if(APPLE)
    include(CheckCXXSourceCompiles)
    set(native_thread_probe "
        #include <thread>
        #include <stop_token>
        int main() {
            std::jthread worker([](std::stop_token) {});
            worker.request_stop();
        }")
    check_cxx_source_compiles("${native_thread_probe}"
        NATIVE_HAS_CXX20_THREADS)
    if(NOT NATIVE_HAS_CXX20_THREADS)
        set(native_saved_required_flags "${CMAKE_REQUIRED_FLAGS}")
        string(APPEND CMAKE_REQUIRED_FLAGS " -fexperimental-library")
        check_cxx_source_compiles("${native_thread_probe}"
            NATIVE_HAS_EXPERIMENTAL_CXX20_THREADS)
        set(CMAKE_REQUIRED_FLAGS "${native_saved_required_flags}")
        if(NOT NATIVE_HAS_EXPERIMENTAL_CXX20_THREADS)
            message(FATAL_ERROR
                "The Apple SDK must provide std::jthread and std::stop_token")
        endif()
        add_compile_options(-fexperimental-library)
        add_link_options(-fexperimental-library)
    endif()
endif()


option(NATIVE_ENABLE_DEVELOPER_CHECKS
    "Enable full GCC warnings and hosted debug sanitizers"
    ON)

# An interface target applies the same diagnostics to the library and to
# every program that links it. Cross-builds keep warnings but omit hosted
# sanitizers, which are not guaranteed in target runtimes.
add_library(native_developer_options INTERFACE)
if(NATIVE_ENABLE_DEVELOPER_CHECKS AND
   CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_compile_options(native_developer_options INTERFACE
        $<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-pedantic>
        $<$<COMPILE_LANGUAGE:OBJCXX>:-Wall;-Wextra;-pedantic>
    )

    if(NOT CMAKE_CROSSCOMPILING)
        target_compile_options(native_developer_options INTERFACE
            $<$<AND:$<CONFIG:Debug>,$<COMPILE_LANGUAGE:CXX>>:-g>
            $<$<AND:$<CONFIG:Debug>,$<COMPILE_LANGUAGE:CXX>>:-fsanitize=address,undefined>
            $<$<AND:$<CONFIG:Debug>,$<COMPILE_LANGUAGE:OBJCXX>>:-g>
            $<$<AND:$<CONFIG:Debug>,$<COMPILE_LANGUAGE:OBJCXX>>:-fsanitize=address,undefined>
        )
        target_link_options(native_developer_options INTERFACE
            $<$<CONFIG:Debug>:-fsanitize=address,undefined>
        )
    endif()
endif()

# Detect if we are building on Haiku
if(CMAKE_SYSTEM_NAME STREQUAL "Haiku")
    set(HAIKU TRUE)
endif()

if(UNIX AND NOT APPLE AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    find_program(DOCKER_EXECUTABLE docker)

    set(DOCKER_TAG "latest" CACHE STRING "Docker tag used for Linux toolkit build images")
    set(DOCKER_TAG_HAIKU "1.1.0" CACHE STRING "Docker tag used for the Haiku cross-build image")
    # Migrate the former locally built SDK image in existing control trees so
    # F5 and CMake select the published release image. Preserve explicitly
    # customized images.
    if(DOCKER_IMAGE_GEMIX STREQUAL "wischner/gcc-x86_64-gemix:gem-v1.0.0")
        unset(DOCKER_IMAGE_GEMIX CACHE)
    endif()
    set(DOCKER_IMAGE_GEMIX "wischner/gcc-x86_64-gemix:${DOCKER_TAG}" CACHE STRING "Docker image for GEMix builds")
    set(DOCKER_IMAGE_X11 "wischner/gcc-x86_64-linux-x11:${DOCKER_TAG}" CACHE STRING "Docker image for X11 builds")
    set(DOCKER_IMAGE_SDL2 "wischner/gcc-x86_64-linux-sdl:${DOCKER_TAG}" CACHE STRING "Docker image for SDL2 builds")
    set(DOCKER_IMAGE_OPENMOTIF "wischner/gcc-x86_64-linux-motif:${DOCKER_TAG}" CACHE STRING "Docker image for OpenMotif builds")
    # Upgrade stock defaults to the aligned-button SDK; preserve custom images.
    if(DOCKER_IMAGE_OPENLOOK STREQUAL "wischner/gcc-x86_64-linux-openlook:latest"
       OR DOCKER_IMAGE_OPENLOOK STREQUAL "wischner/gcc-x86_64-linux-openlook:1.4.0"
       OR DOCKER_IMAGE_OPENLOOK STREQUAL "native-openlook-sdk:1"
       OR DOCKER_IMAGE_OPENLOOK STREQUAL "native-openlook-sdk:2")
        unset(DOCKER_IMAGE_OPENLOOK CACHE)
    endif()
    set(DOCKER_IMAGE_OPENLOOK
        "native-openlook-sdk:3"
        CACHE STRING
        "Docker image for OpenLook/XView builds")
    if(DOCKER_IMAGE_WMAKER STREQUAL "wischner/gcc-x86_64-linux-window-maker:${DOCKER_TAG}")
        unset(DOCKER_IMAGE_WMAKER CACHE)
    endif()
    set(DOCKER_IMAGE_WMAKER
        "native-wmaker-sdk:1"
        CACHE STRING
        "Docker image for Window Maker/WINGs builds")
    set(DOCKER_IMAGE_WINDOWS_MINGW "native-windows-winui-sdk:24.04" CACHE STRING "Docker image for Windows MinGW/WinUI builds")
    if(DOCKER_IMAGE_WINDOWS_MINGW STREQUAL "wischner/gcc-x86_64-windows-mingw-w64:${DOCKER_TAG}")
        set(DOCKER_IMAGE_WINDOWS_MINGW "native-windows-winui-sdk:24.04" CACHE STRING "Docker image for Windows MinGW/WinUI builds" FORCE)
    endif()
    set(DOCKER_IMAGE_HAIKU "wischner/gcc-x86_64-haiku:${DOCKER_TAG_HAIKU}" CACHE STRING "Docker image for Haiku cross-builds")

    set(DOCKER_IMAGE_WAYLAND "native-wayland-sdk:24.04" CACHE STRING
        "Locally built GTK 4.14 and Granite 7 Docker SDK")

    set(DOCKER_IMAGE_AMIGA
        "wischner/gcc-m68k-amiga@sha256:7622740b8aaa5c1a5444ec3ccf04e9506f71375300b0946e1382d67c56692cff"
        CACHE STRING "Amiga compiler image for runtime qualification")

    if(DOCKER_EXECUTABLE)
        execute_process(
            COMMAND id -u
            OUTPUT_VARIABLE HOST_UID
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )
        execute_process(
            COMMAND id -g
            OUTPUT_VARIABLE HOST_GID
            OUTPUT_STRIP_TRAILING_WHITESPACE
        )

        # This qualifies the runtime only; it does not advertise a UI backend.
        add_custom_target(docker-amiga-check
            COMMAND ${DOCKER_EXECUTABLE} run --rm
                -u ${HOST_UID}:${HOST_GID}
                -v ${CMAKE_SOURCE_DIR}:${CMAKE_SOURCE_DIR}
                -w ${CMAKE_SOURCE_DIR}
                ${DOCKER_IMAGE_AMIGA}
                cmake -S ${CMAKE_SOURCE_DIR}/tests/amiga_toolchain
                    -B ${CMAKE_SOURCE_DIR}/build/amiga-toolchain
                    -DCMAKE_TOOLCHAIN_FILE=${CMAKE_SOURCE_DIR}/scripts/cmake/toolchain-amiga.cmake
            COMMAND ${DOCKER_EXECUTABLE} run --rm
                -u ${HOST_UID}:${HOST_GID}
                -v ${CMAKE_SOURCE_DIR}:${CMAKE_SOURCE_DIR}
                -w ${CMAKE_SOURCE_DIR}
                ${DOCKER_IMAGE_AMIGA}
                cmake --build ${CMAKE_SOURCE_DIR}/build/amiga-toolchain
            USES_TERMINAL
            COMMENT "Qualifying Amiga C++20 runtime (not a Native backend)")

        function(add_docker_cmake_build_target target_name build_dir image)
            set(cmake_args ${ARGN})
            set(build_args)
            list(APPEND cmake_args -DNATIVE_BUILD_SDK=${NATIVE_BUILD_SDK}
                -DBUILD_TESTING=${BUILD_TESTING})
            if(NATIVE_BUILD_SDK)
                set(build_args --parallel 2)
                list(APPEND cmake_args
                    -DNATIVE_SDK_VERSION=${NATIVE_SDK_VERSION}
                    -DNATIVE_SDK_ID=${NATIVE_SDK_ID}
                    -DBUILD_TESTING=OFF)
            endif()
            set(has_explicit_build_type FALSE)

            foreach(cmake_arg IN LISTS cmake_args)
                if(cmake_arg MATCHES "^-DCMAKE_BUILD_TYPE=")
                    set(has_explicit_build_type TRUE)
                    break()
                endif()
            endforeach()

            if(NOT has_explicit_build_type)
                list(APPEND cmake_args
                    -DCMAKE_BUILD_TYPE=$<IF:$<BOOL:${CMAKE_BUILD_TYPE}>,${CMAKE_BUILD_TYPE},Debug>)
            endif()

            add_custom_target(${target_name}
                COMMAND ${CMAKE_COMMAND}
                    "-DNATIVE_DOCKER_EXECUTABLE=${DOCKER_EXECUTABLE}"
                    "-DNATIVE_DOCKER_USER=${HOST_UID}:${HOST_GID}"
                    "-DNATIVE_DOCKER_IMAGE=${image}"
                    "-DNATIVE_DOCKER_SOURCE=${CMAKE_SOURCE_DIR}"
                    "-DNATIVE_DOCKER_BUILD=${CMAKE_SOURCE_DIR}/${build_dir}"
                    "-DNATIVE_DOCKER_CONFIGURE_ARGS=${cmake_args}"
                    "-DNATIVE_DOCKER_BUILD_ARGS=${build_args}"
                    -P ${CMAKE_SOURCE_DIR}/scripts/cmake/docker-build.cmake
                USES_TERMINAL
                VERBATIM
                COMMENT "Building ${target_name} with Docker image ${image}"
            )
        endfunction()

        add_custom_target(docker-wayland-sdk
            COMMAND ${DOCKER_EXECUTABLE} build -t ${DOCKER_IMAGE_WAYLAND}
                -f ${CMAKE_SOURCE_DIR}/scripts/linux/wayland/Dockerfile
                ${CMAKE_SOURCE_DIR}/scripts/linux/wayland
            USES_TERMINAL)
        add_custom_target(docker-win-sdk
            COMMAND ${DOCKER_EXECUTABLE} build -t ${DOCKER_IMAGE_WINDOWS_MINGW}
                -f ${CMAKE_SOURCE_DIR}/scripts/windows/winui/Dockerfile
                ${CMAKE_SOURCE_DIR}/scripts/windows/winui
            USES_TERMINAL)
        add_custom_target(docker-openlook-sdk
            COMMAND ${DOCKER_EXECUTABLE} build -t native-openlook-sdk:3
                -f ${CMAKE_SOURCE_DIR}/scripts/linux/openlook/Dockerfile
                ${CMAKE_SOURCE_DIR}/scripts/linux/openlook
            USES_TERMINAL)
        add_custom_target(docker-wmaker-sdk
            COMMAND ${DOCKER_EXECUTABLE} build -t native-wmaker-sdk:1
                -f ${CMAKE_SOURCE_DIR}/scripts/linux/wmaker/Dockerfile
                ${CMAKE_SOURCE_DIR}/scripts/linux/wmaker
            USES_TERMINAL)
        add_docker_cmake_build_target(docker-wayland build/linux-wayland
            ${DOCKER_IMAGE_WAYLAND} -DTOOLKIT=WAYLAND)
        add_docker_cmake_build_target(docker-elementary build/linux-elementary
            ${DOCKER_IMAGE_WAYLAND} -DTOOLKIT=ELEMENTARY)
        add_dependencies(docker-wayland docker-wayland-sdk)
        add_dependencies(docker-elementary docker-wayland-sdk)

        add_docker_cmake_build_target(docker-gemix build/linux-gemix ${DOCKER_IMAGE_GEMIX}
            -DTOOLKIT=GEMIX)
        add_docker_cmake_build_target(docker-gemix-gemd build/linux-gemix-gemd ${DOCKER_IMAGE_GEMIX}
            -DTOOLKIT=GEMIX -DGEMIX_USE_GEMD=ON)
        add_docker_cmake_build_target(docker-x11 build/linux-x11 ${DOCKER_IMAGE_X11}
            -DTOOLKIT=X11)
        add_docker_cmake_build_target(docker-sdl2 build/linux-sdl2 ${DOCKER_IMAGE_SDL2}
            -DTOOLKIT=SDL2)
        add_docker_cmake_build_target(docker-openmotif build/linux-openmotif ${DOCKER_IMAGE_OPENMOTIF}
            -DTOOLKIT=MOTIF)
        add_docker_cmake_build_target(
            docker-openlook
            build/linux-openlook
            ${DOCKER_IMAGE_OPENLOOK}
            -DTOOLKIT=OPENLOOK)
        if(DOCKER_IMAGE_OPENLOOK STREQUAL "native-openlook-sdk:3")
            add_dependencies(docker-openlook docker-openlook-sdk)
        endif()
        add_docker_cmake_build_target(
            docker-wmaker
            build/linux-wmaker
            ${DOCKER_IMAGE_WMAKER}
            -DTOOLKIT=WMAKER)
        if(DOCKER_IMAGE_WMAKER STREQUAL "native-wmaker-sdk:1")
            add_dependencies(docker-wmaker docker-wmaker-sdk)
        endif()
        add_docker_cmake_build_target(docker-win build/windows-mingw-w64 ${DOCKER_IMAGE_WINDOWS_MINGW}
            -DCMAKE_TOOLCHAIN_FILE=${CMAKE_SOURCE_DIR}/scripts/cmake/toolchain-mingw.cmake)
        add_dependencies(docker-win docker-win-sdk)
        add_docker_cmake_build_target(docker-haiku build/haiku ${DOCKER_IMAGE_HAIKU}
            -DCMAKE_TOOLCHAIN_FILE=${CMAKE_SOURCE_DIR}/scripts/cmake/toolchain-haiku.cmake)
    endif()
endif()

if(NATIVE_DOCKER_CONTROL_ONLY)
    return()
endif()

# Build the library before programs that consume it.
add_subdirectory(lib/native)
include(scripts/cmake/native-program-icon.cmake)
if(CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    if(NATIVE_BUILD_SDK)
        include(scripts/release/sdk.cmake)
    else()
        add_subdirectory(src)
        add_subdirectory(tools)
        if(BUILD_TESTING)
            add_subdirectory(tests)
        endif()
    endif()
endif()
