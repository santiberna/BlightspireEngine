### PROJECT ###
cmake_minimum_required(VERSION 3.24)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(CMAKE_POLICY_DEFAULT_CMP0077 NEW)
set(CMAKE_BUILD_RPATH "$ORIGIN")

project(BlightspireEngine)

### COMPILATION SETTINGS ###

option(WARNINGS_AS_ERRORS "Enable warnings as errors" OFF)
option(BB_DEVELOPMENT "Enable debug/development functionality" ON)
option(COMPILE_TESTS "Compile with Unit Tests" ON)
option(COMPILE_SHADERS "Compile all GLSL shaders as part of build step" ON)

### COMPILE OPTIMIZATIONS (OFF by default cause they may cause issues) ###

option(ENABLE_PCH "Compile with precompiled header" OFF)
option(ENABLE_UNITY "Compile using Unity Builds" OFF)

### HELPERS AND INCLUDES

include(FetchContent)
include(cmake/config_helpers.cmake)
include(cmake/code_modules.cmake)
include(cmake/flags_target.cmake)

if (WARNINGS_AS_ERRORS)
    message(STATUS "### Warnings are enabled as Errors")
endif ()

if (ENABLE_PCH)
    message(STATUS "### Compiling with Precompiled Headers")
endif ()

if (ENABLE_UNITY)
    message(STATUS "### Compiling with Unity (Jumbo) builds")
endif ()

if (COMPILE_TESTS)
    message(STATUS "### Unit Tests are enabled")
    enable_testing()
    add_subdirectory(tests)
endif ()

# Add external dependencies
add_subdirectory(external)

# Add engine library
add_subdirectory(engine)

### SHADERS COMPILE STEP ###
if (COMPILE_SHADERS)
    message(STATUS "### GLSL shaders will be compiled on build")
    add_subdirectory(shaders)
endif ()

if (COMPILE_SHADERS)
    message(STATUS "### Slang shaders will be compiled on build")
    add_subdirectory(slang_shaders)
endif ()

### GAMES ###
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
add_subdirectory(games/blightspire)
