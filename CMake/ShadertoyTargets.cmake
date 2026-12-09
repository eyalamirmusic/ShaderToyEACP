function(shadertoy_enable_unity_build target)
    if (SHADERTOY_UNITY_BUILD)
        set_target_properties(${target} PROPERTIES UNITY_BUILD ON)
    endif ()
endfunction()

# The build steps' tools, for a build that cannot run what it compiles. The web
# build compiles to wasm, and a shadertoy-transpile compiled that way is not a
# program the host can run - nor could a wasm shadertoy-scan start the compiler
# it measures with. So a cross build takes both from a native build directory,
# built first, under the same target names the build steps already use:
#
#   cmake -G Ninja -B build -DSHADERTOY_UNITY_BUILD=OFF
#   cmake --build build --target shadertoy-transpile shadertoy-scan
#   emcmake cmake -G Ninja -B build-web -DSHADERTOY_HOST_TOOLS_DIR=$PWD/build
#
# The scan then measures the external corpus with the native compiler and
# flags, which is the same front end the web build compiles the survivors with.
function(shadertoy_import_host_tools)
    set(SHADERTOY_HOST_TOOLS_DIR "" CACHE PATH
            "Native ShaderToyEACP build directory holding the transpiler and the scan")

    if (NOT SHADERTOY_HOST_TOOLS_DIR)
        message(FATAL_ERROR
                "A cross build runs the transpiler and the scan on the host: build "
                "shadertoy-transpile and shadertoy-scan in a native build directory "
                "and pass it as -DSHADERTOY_HOST_TOOLS_DIR=<dir>.")
    endif ()

    foreach (tool IN ITEMS Transpile/shadertoy-transpile Scan/shadertoy-scan)
        get_filename_component(name "${tool}" NAME)
        set(location "${SHADERTOY_HOST_TOOLS_DIR}/Tools/${tool}${CMAKE_HOST_EXECUTABLE_SUFFIX}")

        if (NOT EXISTS "${location}")
            message(FATAL_ERROR "No ${name} at ${location}: build it in "
                    "${SHADERTOY_HOST_TOOLS_DIR} first.")
        endif ()

        add_executable(${name} IMPORTED GLOBAL)
        set_target_properties(${name} PROPERTIES
                IMPORTED_LOCATION "${location}"
                CROSSCOMPILING_EMULATOR "")
    endforeach ()
endfunction()

# Converts a Shadertoy GLSL file into a generated header at build time and puts
# it on the target's include path, so an app consumes a .glsl the way it would
# any other source file:
#
#   shadertoy_add_port(PlasmaPort GLSL Plasma.glsl NAME Plasma)
#   ...
#   Shadertoy::Ports::Plasma shader;
#
# The conversion fails the build when the shader needs something the EDSL cannot
# express yet, which is deliberate: a port that quietly drew the wrong thing
# would be worse than one that does not build. Pass FORCE to generate anyway
# while a gap is being worked on.
function(shadertoy_add_port target)
    cmake_parse_arguments(ARG "FORCE" "GLSL;NAME" "" ${ARGN})

    get_filename_component(source "${ARG_GLSL}" ABSOLUTE)
    set(directory "${CMAKE_CURRENT_BINARY_DIR}/${target}-ports")
    set(generated "${directory}/${ARG_NAME}.h")

    # The same conversion's other output: both texts as data, for an app that
    # shows the shader beside the C++ it became. One command rather than two,
    # since the second would have to convert the shader again to write it.
    set(listing "${directory}/${ARG_NAME}Listing.h")

    set(force_flag "")
    if (ARG_FORCE)
        set(force_flag "--force")
    endif ()

    add_custom_command(
            OUTPUT "${generated}" "${listing}"
            COMMAND ${CMAKE_COMMAND} -E make_directory "${directory}"
            COMMAND shadertoy-transpile "${source}"
                    -o "${generated}" --listing "${listing}"
                    --name "${ARG_NAME}" ${force_flag}
            DEPENDS shadertoy-transpile "${source}"
            COMMENT "Transpiling ${ARG_NAME} from ${ARG_GLSL}"
            VERBATIM)

    # Listed as sources so the custom command is scheduled, but never compiled
    # on their own - they are headers the target's own sources include.
    set_source_files_properties("${generated}" "${listing}" PROPERTIES
            GENERATED TRUE HEADER_FILE_ONLY TRUE)

    target_sources(${target} PRIVATE "${generated}" "${listing}")
    target_include_directories(${target} PRIVATE "${directory}")
endfunction()

# The whole of "Measure a corpus" as a build step: scan the shaders the coverage
# tables are measured over, register what survived, and put the registration on
# the target's include path.
#
#   shadertoy_add_measured_corpus(Gallery)
#
# What it adds is measured rather than guaranteed, which is why it is a
# different function from the one above: a port added by shadertoy_add_port
# fails the build if it stops compiling, and a corpus most of which does not
# convert cannot keep that rule.
#
# It does not fetch. The corpus is committed, so a clone has every shader this
# measures before it has a build directory - which is the only version of this
# that cannot quietly show 28 shaders while claiming 204, since there is no
# step left to have silently not happened. Growing the corpus past what is
# committed is `shadertoy-fetch`, run by hand; see the corpus-fetch target.
#
# Scanning stays per build directory, because what converts and then compiles is
# a fact about this compiler and these flags, and re-runs whenever the shaders or
# the transpiler being measured change.
#
# The compiler is the other step that could silently not have happened, and on a
# machine whose driver is cl's it did: a scan whose flags never reached it
# compiles nothing and registers nothing, and this adds no entries rather than
# failing. So shadertoy-scan compiles a shader of its own before it measures
# anything, and a probe that cannot take that one fails here instead.
function(shadertoy_add_measured_corpus target)
    set(shaders "${CMAKE_SOURCE_DIR}/Corpus/External")
    set(registered "${CMAKE_BINARY_DIR}/MeasuredCorpus")

    # The shaders themselves are the dependency: adding one to the corpus is
    # what should re-measure it, and CONFIGURE_DEPENDS is what notices.
    file(GLOB corpus CONFIGURE_DEPENDS "${shaders}/*.glsl")

    add_custom_command(
            OUTPUT "${registered}/ExternalCorpus.h"
            COMMAND shadertoy-scan "${shaders}"
                    --out "${registered}"
                    --register "${registered}/Survivors.cmake"
            DEPENDS shadertoy-scan ${corpus}
            COMMENT "Scanning the measured corpus, and registering what compiles"
            VERBATIM
            USES_TERMINAL)

    set_source_files_properties("${registered}/ExternalCorpus.h" PROPERTIES
            GENERATED TRUE HEADER_FILE_ONLY TRUE)

    target_sources(${target} PRIVATE "${registered}/ExternalCorpus.h")
    target_include_directories(${target} PRIVATE "${registered}")
endfunction()
