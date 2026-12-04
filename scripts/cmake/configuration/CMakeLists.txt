# Standalone Native configuration component: no window toolkit required.
cmake_minimum_required(VERSION 3.20)
project(native_configuration LANGUAGES CXX)
get_filename_component(NATIVE_ROOT "${CMAKE_CURRENT_LIST_DIR}/../../.." ABSOLUTE)
set(core "${NATIVE_ROOT}/lib/native")
add_library(native_configuration STATIC
    "${core}/configuration.cpp" "${core}/configuration_defaults.cpp"
    "${core}/app_identity.cpp" "${core}/text_util.cpp")
target_compile_features(native_configuration PUBLIC cxx_std_20)
target_include_directories(native_configuration PUBLIC "${NATIVE_ROOT}/include")
find_package(Threads REQUIRED)
target_link_libraries(native_configuration PUBLIC Threads::Threads)
if(WIN32)
    target_sources(native_configuration PRIVATE "${core}/platforms/windows/configuration.cpp")
    target_link_libraries(native_configuration PUBLIC advapi32)
elseif(APPLE)
    target_sources(native_configuration PRIVATE "${core}/platforms/mac/configuration.cpp")
    target_link_libraries(native_configuration PUBLIC "-framework CoreFoundation")
elseif(CMAKE_SYSTEM_NAME STREQUAL "Haiku")
    target_sources(native_configuration PRIVATE "${core}/platforms/haiku/configuration.cpp"
        "${core}/platforms/posix/configuration_file.cpp")
    target_link_libraries(native_configuration PUBLIC be)
else()
    target_sources(native_configuration PRIVATE "${core}/platforms/linux/configuration.cpp"
        "${core}/platforms/posix/configuration_file.cpp")
endif()
