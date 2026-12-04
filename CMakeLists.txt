cmake_minimum_required(VERSION 3.21)
project(Triangle LANGUAGES C)

# Keep the DLL beside the test executable that loads it on Windows.
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")

if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
    # Exact predicates depend on the ordering of floating-point operations.
    add_compile_options(/fp:strict)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS)
elseif(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    add_compile_options(-ffp-contract=off)
endif()
if(WIN32)
    add_compile_definitions(NO_TIMER)
elseif(UNIX)
    link_libraries(m)
endif()

add_library(triangle_object OBJECT triangle.c)
target_compile_definitions(triangle_object PRIVATE TRILIBRARY)
set_target_properties(triangle_object PROPERTIES POSITION_INDEPENDENT_CODE ON)

add_library(triangle SHARED $<TARGET_OBJECTS:triangle_object>)
target_include_directories(triangle PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
if(WIN32)
    target_sources(triangle PRIVATE triangle.def)
endif()

add_library(triangle_static STATIC $<TARGET_OBJECTS:triangle_object>)
target_include_directories(triangle_static PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
set_target_properties(triangle_static PROPERTIES OUTPUT_NAME triangle-static)

add_executable(triangle_cli triangle.c)
set_target_properties(triangle_cli PROPERTIES
    OUTPUT_NAME triangle
    PDB_NAME triangle-cli)

add_executable(tricall tricall.c)
target_link_libraries(tricall PRIVATE triangle_static)

include(CTest)
if(BUILD_TESTING)
    add_subdirectory(test)
endif()
