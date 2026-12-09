# CUI++ - OOP C++ wrapper for CUI
# =================================
# Builds a header-only CUI++ interface library plus example apps.
# The CUI library itself is compiled from its source tree. By default CUI++ looks
# for a sibling checkout at ../CUI; no package manager or network access is needed
# once both repositories are on disk.
#
# Configure:
#   cmake -S . -B build -DCUI_SOURCE_DIR=../CUI
#   cmake --build build
#
# CUI_SOURCE_DIR may point at any directory that contains CUI's CMakeLists.txt.
# It can also be supplied through the CUI_SOURCE_DIR environment variable.

cmake_minimum_required(VERSION 3.14)
project(cuiplusplus
    VERSION 0.1.0
    DESCRIPTION "OOP C++ wrapper for the CUI immediate-mode UI library"
    LANGUAGES C CXX)

# ---- language standard: pure C++11, works on MSVC / MinGW / GCC / Clang ----
if(NOT CMAKE_CXX_STANDARD)
    set(CMAKE_CXX_STANDARD 11)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CUIXX_BUILD_EXAMPLES "Build the CUI++ example programs" ON)
option(CUIXX_BUILD_SHARED_CUI "Build CUI itself as a shared library" OFF)
option(CUIXX_BUILD_SVG_TOOLS "Build the build-time SVG -> .cuivg compiler" ON)
# Some MinGW toolchains ship without the LTO plugin, while CUI enables -flto for
# Release by default. Keep LTO disabled by default for portability; turn this off
# explicitly on toolchains that support it.
option(CUIXX_DISABLE_CUI_LTO "Disable CUI's LTO flags (for toolchains without LTO support)" ON)

# ---- locate the CUI source tree --------------------------------------------
set(CUI_SOURCE_DIR "" CACHE PATH "Path to the CUI source tree (contains CMakeLists.txt)")
if(NOT CUI_SOURCE_DIR AND DEFINED ENV{CUI_SOURCE_DIR} AND EXISTS "$ENV{CUI_SOURCE_DIR}/CMakeLists.txt")
    set(CUI_SOURCE_DIR "$ENV{CUI_SOURCE_DIR}" CACHE PATH "Path to the CUI source tree" FORCE)
    message(STATUS "CUI++: using CUI source from CUI_SOURCE_DIR environment variable")
endif()
if(NOT CUI_SOURCE_DIR)
    # Look for a CUI checkout next to this repository.
    get_filename_component(_parent "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
    foreach(_guess "${_parent}/CUI" "${_parent}/CUI-master")
        if(EXISTS "${_guess}/CMakeLists.txt")
            set(CUI_SOURCE_DIR "${_guess}" CACHE PATH "Path to the CUI source tree" FORCE)
            message(STATUS "CUI++: auto-detected CUI source at ${CUI_SOURCE_DIR}")
            break()
        endif()
    endforeach()
endif()

if(NOT CUI_SOURCE_DIR OR NOT EXISTS "${CUI_SOURCE_DIR}/CMakeLists.txt")
    message(FATAL_ERROR
        "CUI++: CUI source tree not found.\n"
        "Clone CUI next to this repository as ../CUI, or pass\n"
        "-DCUI_SOURCE_DIR=<path> pointing at a directory containing CUI's CMakeLists.txt.")
endif()

# Build CUI with only the app layer; examples/tests off (avoid name clashes).
set(CUI_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(CUI_BUILD_TESTS    OFF CACHE BOOL "" FORCE)
set(CUI_WITH_APP       ON  CACHE BOOL "" FORCE)
set(CUI_BUILD_SHARED   ${CUIXX_BUILD_SHARED_CUI} CACHE BOOL "" FORCE)

if(CUIXX_DISABLE_CUI_LTO AND MINGW)
    # CUI keys its -flto flags off the MINGW variable; hiding it for the
    # subdirectory keeps the build portable across toolchains.
    set(MINGW FALSE)
endif()

add_subdirectory("${CUI_SOURCE_DIR}" "${CMAKE_CURRENT_BINARY_DIR}/cui")

# ---- CUI++ header-only interface library -----------------------------------
add_library(cuiplusplus INTERFACE)
target_include_directories(cuiplusplus INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>)
target_link_libraries(cuiplusplus INTERFACE cui::cui)
target_compile_features(cuiplusplus INTERFACE cxx_std_11)
add_library(cuiplusplus::cuiplusplus ALIAS cuiplusplus)

# ---- build-time SVG compiler + binary icon assets --------------------------
set(CUIXX_CUIVG_FILES "")
if(CUIXX_BUILD_SVG_TOOLS)
    add_executable(cuixx_svg_compile tools/svg_compile.cpp)
    target_include_directories(cuixx_svg_compile PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/include
        ${CUI_SOURCE_DIR}/include)

    file(GLOB CUIXX_ICON_SVGS "${CMAKE_CURRENT_SOURCE_DIR}/assets/icons/*.svg")
    foreach(_svg ${CUIXX_ICON_SVGS})
        get_filename_component(_name "${_svg}" NAME_WE)
        set(_out "${CMAKE_CURRENT_BINARY_DIR}/${_name}.cuivg")
        add_custom_command(
            OUTPUT "${_out}"
            COMMAND cuixx_svg_compile "${_svg}" "${_out}" --quality 3
            DEPENDS cuixx_svg_compile "${_svg}"
            COMMENT "Compiling SVG ${_name} -> .cuivg"
            VERBATIM)
        list(APPEND CUIXX_CUIVG_FILES "${_out}")
    endforeach()
    add_custom_target(cuixx_icons DEPENDS ${CUIXX_CUIVG_FILES})
endif()

# ---- examples ---------------------------------------------------------------
if(CUIXX_BUILD_EXAMPLES)
    function(cuixx_example name source)
        add_executable(${name} ${source})
        target_link_libraries(${name} PRIVATE cuiplusplus::cuiplusplus)
        # Reuse CUI's helper: no console window on Windows + small release binary.
        if(COMMAND cui_app_target)
            cui_app_target(${name})
        elseif(WIN32)
            set_target_properties(${name} PROPERTIES WIN32_EXECUTABLE ON)
        endif()
    endfunction()

    cuixx_example(cuixx_hello     examples/hello.cpp)
    cuixx_example(cuixx_immediate examples/immediate.cpp)
    cuixx_example(cuixx_text      examples/text.cpp)
    cuixx_example(cuixx_buttons   examples/buttons.cpp)
    cuixx_example(cuixx_selection examples/selection.cpp)
    cuixx_example(cuixx_input     examples/input.cpp)
    cuixx_example(cuixx_select    examples/select.cpp)
    cuixx_example(cuixx_navigation examples/navigation.cpp)
    cuixx_example(cuixx_menus     examples/menus.cpp)
    cuixx_example(cuixx_dialogs   examples/dialogs.cpp)
    cuixx_example(cuixx_data      examples/data.cpp)
    cuixx_example(cuixx_charts    examples/charts.cpp)
    cuixx_example(cuixx_tools     examples/tools.cpp)
    cuixx_example(cuixx_conversation examples/conversation.cpp)
    cuixx_example(cuixx_grid      examples/grid.cpp)
    cuixx_example(cuixx_planning  examples/planning.cpp)
    cuixx_example(cuixx_chrome    examples/chrome.cpp)
    cuixx_example(cuixx_disclosure examples/disclosure.cpp)
    cuixx_example(cuixx_inputs    examples/inputs.cpp)
    cuixx_example(cuixx_canvas    examples/canvas.cpp)
    cuixx_example(cuixx_svg       examples/svg.cpp)
    cuixx_example(cuixx_binding   examples/binding.cpp)
    cuixx_example(cuixx_binding_showcase examples/binding_showcase.cpp)
    cuixx_example(cuixx_framework_showcase examples/framework_showcase.cpp)
    cuixx_example(cuixx_framework_p2_showcase examples/framework_p2_showcase.cpp)
    if(CUIXX_BUILD_SVG_TOOLS)
        cuixx_example(cuixx_svg_binary examples/svg_binary.cpp)
        target_compile_definitions(cuixx_svg_binary PRIVATE
            CUIXX_ICON_DIR="${CMAKE_CURRENT_BINARY_DIR}")
        add_dependencies(cuixx_svg_binary cuixx_icons)

        # Showcase combining text SVG and build-time compiled .cuivg assets.
        cuixx_example(cuixx_svg_showcase examples/svg_showcase.cpp)
        target_compile_definitions(cuixx_svg_showcase PRIVATE
            CUIXX_SVG_SRC_DIR="${CMAKE_CURRENT_SOURCE_DIR}/assets/icons"
            CUIXX_ICON_DIR="${CMAKE_CURRENT_BINARY_DIR}")
        add_dependencies(cuixx_svg_showcase cuixx_icons)
    endif()
    cuixx_example(cuixx_nodes     examples/nodes.cpp)
    cuixx_example(cuixx_motion    examples/motion.cpp)
    cuixx_example(cuixx_media     examples/media.cpp)
    cuixx_example(cuixx_network   examples/network.cpp)
    cuixx_example(cuixx_profiling examples/profiling.cpp)
    cuixx_example(cuixx_review    examples/review.cpp)
    cuixx_example(cuixx_query     examples/query.cpp)
    cuixx_example(cuixx_visual    examples/visual.cpp)
    cuixx_example(cuixx_devpanels examples/devpanels.cpp)
    cuixx_example(cuixx_foundations examples/foundations.cpp)
    cuixx_example(cuixx_injection  examples/injection.cpp)
    cuixx_example(cuixx_extras     examples/extras.cpp)
    cuixx_example(cuixx_embedded   examples/embedded.cpp)
    cuixx_example(cuixx_studio     examples/studio.cpp)
endif()

# Automated smoke test (hidden window, self-quitting) - no display needed.
option(CUIXX_BUILD_TESTS "Build the CUI++ smoke test" ON)
if(CUIXX_BUILD_TESTS)
    add_executable(cuixx_smoke tests/smoke.cpp)
    target_link_libraries(cuixx_smoke PRIVATE cuiplusplus::cuiplusplus)
    add_executable(cuixx_svg_test tests/svg_test.cpp)
    target_link_libraries(cuixx_svg_test PRIVATE cuiplusplus::cuiplusplus)
    add_executable(cuixx_binding_test tests/binding_test.cpp)
    target_link_libraries(cuixx_binding_test PRIVATE cuiplusplus::cuiplusplus)
    add_executable(cuixx_framework_test tests/framework_test.cpp)
    target_link_libraries(cuixx_framework_test PRIVATE cuiplusplus::cuiplusplus)
    add_executable(cuixx_framework_p2_test tests/framework_p2_test.cpp)
    target_link_libraries(cuixx_framework_p2_test PRIVATE cuiplusplus::cuiplusplus)
    if(CUIXX_BUILD_SVG_TOOLS)
        add_executable(cuixx_svg_binary_test tests/svg_binary_test.cpp)
        target_link_libraries(cuixx_svg_binary_test PRIVATE cuiplusplus::cuiplusplus)
        target_compile_definitions(cuixx_svg_binary_test PRIVATE
            CUIXX_CUIVG_DIR="${CMAKE_CURRENT_BINARY_DIR}")
        add_dependencies(cuixx_svg_binary_test cuixx_icons)
    endif()
    if(MSVC)
        target_compile_definitions(cuixx_smoke PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_definitions(cuixx_svg_test PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_definitions(cuixx_binding_test PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_definitions(cuixx_framework_test PRIVATE _CRT_SECURE_NO_WARNINGS)
        target_compile_definitions(cuixx_framework_p2_test PRIVATE _CRT_SECURE_NO_WARNINGS)
        if(TARGET cuixx_svg_binary_test)
            target_compile_definitions(cuixx_svg_binary_test PRIVATE _CRT_SECURE_NO_WARNINGS)
        endif()
    endif()
endif()

message(STATUS "CUI++ configured: C++${CMAKE_CXX_STANDARD}, CUI at ${CUI_SOURCE_DIR}")

# ---- install / package export -------------------------------------------
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/include/cui++"
        DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}")
install(TARGETS cuiplusplus EXPORT cuiplusplusTargets)
install(EXPORT cuiplusplusTargets
        NAMESPACE cuiplusplus::
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/cuiplusplus")

file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/cuiplusplusConfig.cmake"
    "include(CMakeFindDependencyMacro)\n"
    "find_dependency(cui)\n"
    "include(\"\${CMAKE_CURRENT_LIST_DIR}/cuiplusplusTargets.cmake\")\n")
write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/cuiplusplusConfigVersion.cmake"
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion)
install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/cuiplusplusConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/cuiplusplusConfigVersion.cmake"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/cuiplusplus")
