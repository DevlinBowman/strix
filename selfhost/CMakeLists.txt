# Build the bootstrap tool independently, using the same libraries as the
# native interpreter. The normal project build never depends on this tool.
cmake_minimum_required(VERSION 3.16)
project(strix_bootstrap LANGUAGES CXX)

function(import_strix)
    set(BUILD_TESTING OFF)
    add_subdirectory(.. native EXCLUDE_FROM_ALL)
endfunction()

import_strix()

add_library(bootstrap_graph STATIC tool/graph.cpp tool/program.cpp)
target_link_libraries(bootstrap_graph PUBLIC strix_interpreter)

add_library(bootstrap_native STATIC tool/native.cpp)
target_link_libraries(bootstrap_native PUBLIC bootstrap_graph strix_project strix_compiler)

# A previous build's image can compile the next generation without building
# the original compiler. Keep the input image separate from this build's output.
set(STRIX_SEED_IMAGE "" CACHE FILEPATH "Trusted compiler.inc from a previous Strix build")
set(image "${CMAKE_CURRENT_BINARY_DIR}/compiler.inc")
add_executable(strix-seed tool/seed.cpp)
target_compile_definitions(strix-seed PRIVATE STRIX_SELFHOST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(STRIX_SEED_IMAGE)
    get_filename_component(seed "${STRIX_SEED_IMAGE}" REALPATH)
    if(NOT EXISTS "${seed}" OR IS_DIRECTORY "${seed}" OR seed STREQUAL image OR seed STREQUAL "${image}.new")
        message(FATAL_ERROR "STRIX_SEED_IMAGE must name an existing image in a separate build directory")
    endif()
    target_sources(strix-seed PRIVATE tool/image.cpp)
    target_compile_definitions(strix-seed PRIVATE STRIX_SEED_IMAGE="${seed}")
    target_link_libraries(strix-seed PRIVATE bootstrap_graph strix_project)
else()
    target_link_libraries(strix-seed PRIVATE bootstrap_native)
endif()

# Ask the project reader for the source set on every build. This notices
# deleted modules without maintaining another copy of the project manifest.
add_custom_target(compile_strix
    COMMAND strix-seed "${image}.new"
    COMMAND "${CMAKE_COMMAND}" -E copy_if_different "${image}.new" "${image}"
    BYPRODUCTS "${image}" "${image}.new"
    VERBATIM
)

add_library(bootstrap_image STATIC tool/image.cpp)
add_dependencies(bootstrap_image compile_strix)
target_include_directories(bootstrap_image PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(bootstrap_image PUBLIC bootstrap_graph)

add_executable(strix-bootstrap tool/main.cpp tool/compare.cpp)
target_compile_definitions(strix-bootstrap PRIVATE STRIX_SELFHOST_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(strix-bootstrap PRIVATE bootstrap_image bootstrap_native strix_inspection)

include(CTest)
if(BUILD_TESTING)
    # The seed builds the image. This process must be able to rebuild it
    # and run the next generation without linking the C++ compiler.
    add_executable(strix-rebuild-check checks/rebuild.cpp)
    target_link_libraries(strix-rebuild-check PRIVATE bootstrap_image strix_project)
    add_dependencies(strix-bootstrap strix-rebuild-check)
    add_test(NAME standalone_rebuild COMMAND strix-rebuild-check "${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME rebuild_compiler COMMAND strix-bootstrap check)
    add_test(
        NAME compare_functions
        COMMAND strix-bootstrap check
            ../tests/fixtures/functions/numbers.strix
            ../tests/selfhost/functions.strix
            checks/span.strix
            checks/collections.strix
            checks/slots.strix
            checks/inference.strix
            frontend/precedence.strix
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
    add_test(
        NAME graph_execution
        COMMAND "${CMAKE_COMMAND}" "-DTOOL=$<TARGET_FILE:strix-bootstrap>" -P checks/graph.cmake
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    )
endif()
