# Compose the language, standard host and first-party tools independently of applications.
cmake_minimum_required(VERSION 3.16)
project(strix LANGUAGES CXX)

option(STRIX_EXPERIMENTAL_CORE "Enable observation of host-driven action sequences" OFF)
include(CTest)
include(cmake/EmbedSources.cmake)

add_library(strix_language STATIC)
target_compile_features(strix_language PUBLIC cxx_std_17)
target_include_directories(strix_language PUBLIC src library "${PROJECT_BINARY_DIR}/generated")

add_library(strix_runtime STATIC)

add_subdirectory(src/frontend)
add_subdirectory(src/language)
add_subdirectory(library)
add_subdirectory(src/interpreter)
add_subdirectory(src/discovery)
add_subdirectory(src/compiler)
add_subdirectory(src/runtime)

# The full embedding API supports compiling additional source into an existing World.
add_library(strix_core STATIC src/application/extension.cpp)
target_link_libraries(strix_core PUBLIC strix_compiler strix_runtime)

add_subdirectory(src/inspection)
add_subdirectory(src/application)

add_library(strix_host STATIC src/application/host.cpp)
target_link_libraries(strix_host PUBLIC strix_application)

# Preserve the paths used by existing launch commands and editor clients.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}")
add_subdirectory(tools/terminal)
add_subdirectory(tools/repl)
add_subdirectory(tools/inspector)
add_subdirectory(tools/cli)
add_subdirectory(tools/editor)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
