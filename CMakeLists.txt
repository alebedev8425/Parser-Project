# CS 4450 Parser Project. The ANTLR tool jar and C++ runtime are fetched
# automatically on the first configure; only a C++17 compiler and a JRE are needed.

cmake_minimum_required(VERSION 3.22)

project(ParserProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(ANTLR_VERSION "4.13.2" CACHE STRING "ANTLR version used for tool and runtime")

# 1. The ANTLR tool (a Java jar) -- turns the .g4 files into C++
find_package(Java COMPONENTS Runtime REQUIRED)

set(ANTLR_JAR "${CMAKE_CURRENT_SOURCE_DIR}/tools/antlr-${ANTLR_VERSION}-complete.jar")
if(NOT EXISTS "${ANTLR_JAR}")
    message(STATUS "Downloading ANTLR ${ANTLR_VERSION} tool to tools/")
    file(DOWNLOAD
        "https://www.antlr.org/download/antlr-${ANTLR_VERSION}-complete.jar"
        "${ANTLR_JAR}"
        SHOW_PROGRESS
        STATUS ANTLR_JAR_STATUS)
    list(GET ANTLR_JAR_STATUS 0 ANTLR_JAR_RESULT)
    if(NOT ANTLR_JAR_RESULT EQUAL 0)
        file(REMOVE "${ANTLR_JAR}")
        message(FATAL_ERROR "Could not download the ANTLR jar. See tools/README.md "
                            "for the manual download instructions.")
    endif()
endif()

# 2. The ANTLR C++ runtime -- linked into the parser executable
set(ANTLR4_INSTALL OFF CACHE BOOL "" FORCE)
set(ANTLR_BUILD_CPP_TESTS OFF CACHE BOOL "" FORCE)
set(ANTLR_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(ANTLR_BUILD_STATIC ON CACHE BOOL "" FORCE)
set(WITH_DEMO OFF CACHE BOOL "" FORCE)

include(FetchContent)
FetchContent_Declare(antlr4_runtime
    URL "https://www.antlr.org/download/antlr4-cpp-runtime-${ANTLR_VERSION}-source.zip")
FetchContent_MakeAvailable(antlr4_runtime)

set(ANTLR4_INCLUDE_DIR "${antlr4_runtime_SOURCE_DIR}/runtime/src")

# 3. Generate the lexer and parser from the grammars
set(GRAMMAR_DIR "${CMAKE_CURRENT_SOURCE_DIR}/grammar")
set(GENERATED_DIR "${CMAKE_CURRENT_BINARY_DIR}/generated")

set(LEXER_OUTPUTS
    "${GENERATED_DIR}/PythonLexer.cpp"
    "${GENERATED_DIR}/PythonLexer.h"
    "${GENERATED_DIR}/PythonLexer.tokens")

set(PARSER_OUTPUTS
    "${GENERATED_DIR}/PythonParser.cpp"
    "${GENERATED_DIR}/PythonParser.h"
    "${GENERATED_DIR}/PythonParserListener.cpp"
    "${GENERATED_DIR}/PythonParserListener.h"
    "${GENERATED_DIR}/PythonParserBaseListener.cpp"
    "${GENERATED_DIR}/PythonParserBaseListener.h")

add_custom_command(
    OUTPUT ${LEXER_OUTPUTS}
    COMMAND "${CMAKE_COMMAND}" -E make_directory "${GENERATED_DIR}"
    COMMAND "${Java_JAVA_EXECUTABLE}" -jar "${ANTLR_JAR}"
            -Dlanguage=Cpp -o "${GENERATED_DIR}" PythonLexer.g4
    WORKING_DIRECTORY "${GRAMMAR_DIR}"
    DEPENDS "${GRAMMAR_DIR}/PythonLexer.g4" "${ANTLR_JAR}"
    COMMENT "ANTLR: generating lexer from PythonLexer.g4"
    VERBATIM)

add_custom_command(
    OUTPUT ${PARSER_OUTPUTS}
    COMMAND "${Java_JAVA_EXECUTABLE}" -jar "${ANTLR_JAR}"
            -Dlanguage=Cpp -o "${GENERATED_DIR}" -lib "${GENERATED_DIR}" PythonParser.g4
    WORKING_DIRECTORY "${GRAMMAR_DIR}"
    DEPENDS "${GRAMMAR_DIR}/PythonParser.g4" "${GENERATED_DIR}/PythonLexer.tokens" "${ANTLR_JAR}"
    COMMENT "ANTLR: generating parser from PythonParser.g4"
    VERBATIM)

add_custom_target(generate_parser DEPENDS ${LEXER_OUTPUTS} ${PARSER_OUTPUTS})

# 4. The parser executable
add_executable(pyparse
    src/main.cpp
    src/PythonLexerBase.cpp
    ${LEXER_OUTPUTS}
    ${PARSER_OUTPUTS})

set_source_files_properties(${LEXER_OUTPUTS} ${PARSER_OUTPUTS} PROPERTIES GENERATED TRUE)
add_dependencies(pyparse generate_parser)

target_include_directories(pyparse PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${GENERATED_DIR}"
    "${ANTLR4_INCLUDE_DIR}")

target_link_libraries(pyparse PRIVATE antlr4_static)

if(MSVC)
    # ANTLR 4.13.2 uses std::chrono in its profiler without including <chrono>.
    target_compile_options(antlr4_static PRIVATE /FIchrono)

    # Match ANTLR's runtime selection to avoid mixing /MT and /MD at link time.
    if(WITH_STATIC_CRT)
        set_property(TARGET pyparse PROPERTY MSVC_RUNTIME_LIBRARY
            "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    else()
        set_property(TARGET pyparse PROPERTY MSVC_RUNTIME_LIBRARY
            "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
    endif()
endif()

# 5. Tests -- every file directly under tests/ must parse cleanly
enable_testing()

file(GLOB TEST_INPUTS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.py")
foreach(TEST_INPUT IN LISTS TEST_INPUTS)
    get_filename_component(TEST_NAME "${TEST_INPUT}" NAME_WE)
    add_test(NAME parse_${TEST_NAME}
             COMMAND pyparse "${TEST_INPUT}" --quiet)
endforeach()
