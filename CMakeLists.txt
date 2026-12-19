cmake_minimum_required(VERSION 3.20)
project(imforge VERSION 1.0.0 LANGUAGES CXX)

set(IMFORGE_IMGUI_DIR "" CACHE PATH "Path to Dear ImGui source")
set(IMFORGE_IMGUI_TARGET "imgui" CACHE STRING "Existing Dear ImGui CMake target")
option(IMFORGE_BUILD_TESTS "Build headless tests" OFF)
option(IMFORGE_BUILD_EXAMPLE "Build the Win32/D3D11 example" OFF)

if(NOT TARGET "${IMFORGE_IMGUI_TARGET}")
    if(NOT IMFORGE_IMGUI_DIR OR NOT EXISTS "${IMFORGE_IMGUI_DIR}/imgui.h")
        message(FATAL_ERROR "Provide IMFORGE_IMGUI_DIR or an existing IMFORGE_IMGUI_TARGET.")
    endif()
    add_library(imforge_imgui STATIC
        "${IMFORGE_IMGUI_DIR}/imgui.cpp"
        "${IMFORGE_IMGUI_DIR}/imgui_draw.cpp"
        "${IMFORGE_IMGUI_DIR}/imgui_tables.cpp"
        "${IMFORGE_IMGUI_DIR}/imgui_widgets.cpp"
    )
    target_include_directories(imforge_imgui PUBLIC "${IMFORGE_IMGUI_DIR}")
    target_compile_features(imforge_imgui PUBLIC cxx_std_11)
    set(IMFORGE_IMGUI_TARGET imforge_imgui)
endif()

add_library(imforge STATIC
    src/core.cpp
    src/layout.cpp
    src/draw.cpp
    src/widgets.cpp
    src/components.cpp
)
add_library(imforge::imforge ALIAS imforge)
include(GNUInstallDirs)
target_include_directories(imforge PUBLIC
    "$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>"
    "$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>")
target_link_libraries(imforge PUBLIC "$<BUILD_INTERFACE:${IMFORGE_IMGUI_TARGET}>")
target_compile_features(imforge PUBLIC cxx_std_20)
set_target_properties(imforge PROPERTIES CXX_EXTENSIONS OFF)

function(imforge_warnings target)
    if(MSVC)
        target_compile_options(${target} PRIVATE /EHsc /W4 /permissive- /utf-8)
    else()
        target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endfunction()

imforge_warnings(imforge)

option(IMFORGE_INSTALL "Install the wrapper and CMake package" ON)
if(IMFORGE_INSTALL)
    include(CMakePackageConfigHelpers)
    set(imforge_package_dir "${CMAKE_INSTALL_LIBDIR}/cmake/imforge")
    configure_package_config_file(cmake/imforgeConfig.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/imforgeConfig.cmake" INSTALL_DESTINATION "${imforge_package_dir}")
    write_basic_package_version_file("${CMAKE_CURRENT_BINARY_DIR}/imforgeConfigVersion.cmake"
        COMPATIBILITY SameMajorVersion)
    install(TARGETS imforge EXPORT imforgeTargets ARCHIVE DESTINATION "${CMAKE_INSTALL_LIBDIR}")
    install(DIRECTORY include/imforge DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
    install(EXPORT imforgeTargets NAMESPACE imforge:: DESTINATION "${imforge_package_dir}")
    install(FILES "${CMAKE_CURRENT_BINARY_DIR}/imforgeConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/imforgeConfigVersion.cmake" DESTINATION "${imforge_package_dir}")
endif()

if(IMFORGE_BUILD_TESTS)
    enable_testing()
    add_executable(imforge_tests tests/tests.cpp)
    target_link_libraries(imforge_tests PRIVATE imforge::imforge)
    imforge_warnings(imforge_tests)
    add_test(NAME imforge_tests COMMAND imforge_tests)
endif()

if(IMFORGE_BUILD_EXAMPLE)
    if(NOT WIN32 OR NOT EXISTS "${IMFORGE_IMGUI_DIR}/backends/imgui_impl_win32.cpp")
        message(FATAL_ERROR "The example requires Windows and IMFORGE_IMGUI_DIR with the Dear ImGui backends.")
    endif()
    add_executable(imforge_example WIN32
        examples/win32.cpp
        examples/demo.cpp
        "${IMFORGE_IMGUI_DIR}/backends/imgui_impl_win32.cpp"
        "${IMFORGE_IMGUI_DIR}/backends/imgui_impl_dx11.cpp"
    )
    target_include_directories(imforge_example PRIVATE "${IMFORGE_IMGUI_DIR}/backends")
    target_compile_definitions(imforge_example PRIVATE UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX)
    target_link_libraries(imforge_example PRIVATE imforge::imforge d3d11 dxgi d3dcompiler dwmapi imm32)
    if(IMFORGE_BUILD_TESTS)
        add_test(NAME imforge_showcase COMMAND imforge_example --smoke)
        set_tests_properties(imforge_showcase PROPERTIES TIMEOUT 30)
    endif()
    if(MSVC)
        target_compile_options(imforge_example PRIVATE /EHsc /utf-8)
    endif()
endif()
