cmake_minimum_required(VERSION 3.31)

list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/CMake")
find_package(ECode REQUIRED)

project(ShaderToyEACP VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

option(SHADERTOY_UNITY_BUILD "Compile ShaderToyEACP libraries as CMake unity builds" OFF)



# eacp's Web.cmake sets the exception model for eacp's own directory only, and
# every object in a web link has to share it - this project's and ECode's too.
if (EMSCRIPTEN)
    add_compile_options(-fwasm-exceptions)
    add_link_options(-fwasm-exceptions)
endif ()

include(ShadertoyTargets)

# eacp only runs this for itself when it is the top-level project, so a consumer
# has to call it or the Apple deployment target and bundle plist template are
# never set. It reads them out of *this* project's CMake directory, which is why
# macOSBundleInfo.plist.in is vendored here alongside CPM.
if (PROJECT_IS_TOP_LEVEL)
    eacp_default_setup()
endif ()

set(CMAKE_CXX_STANDARD 20)
add_subdirectory(Lib)

# The transpiler runs as a build step for the ports below, so it is built
# whether or not the examples are. A cross build - the web one - cannot run what
# it compiles, so it takes the tools from a native build directory instead.
if (CMAKE_CROSSCOMPILING)
    shadertoy_import_host_tools()
else ()
    add_subdirectory(Tools)
endif ()

option(SHADERTOY_ENABLE_EXAMPLES "Enable Examples for ShaderToyEACP" ${PROJECT_IS_TOP_LEVEL})

if (SHADERTOY_ENABLE_EXAMPLES)
    # Only the apps read it, and only one of them - the Gallery, which shows a
    # shader's GLSL beside the C++ it converted to. A build configured for the
    # transpiler and the scan alone should not be fetching tree-sitter, so the
    # fetch is here rather than beside eacp's.
    find_package(ECode REQUIRED)

    add_subdirectory(Apps)
endif ()

set(shadertoy_tests_default ${PROJECT_IS_TOP_LEVEL})

if (CMAKE_CROSSCOMPILING)
    set(shadertoy_tests_default OFF)
endif ()

option(SHADERTOY_ENABLE_TESTS "Enable Tests for ShaderToyEACP" ${shadertoy_tests_default})

if (SHADERTOY_ENABLE_TESTS)
    enable_testing()
    add_subdirectory(Tests)
endif ()
