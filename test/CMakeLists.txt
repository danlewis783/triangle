function(add_cli_test name)
    add_test(NAME "${name}"
        COMMAND "${CMAKE_COMMAND}"
            "-Dmesher=$<TARGET_FILE:triangle_cli>"
            "-Dsample=${PROJECT_SOURCE_DIR}/A.poly"
            "-Doutput_dir=${CMAKE_CURRENT_BINARY_DIR}/$<CONFIG>/${name}"
            "-Dswitches=${ARGN}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/check-cli.cmake")
endfunction()

add_cli_test(cli_sample)
add_cli_test(cli_quality -pq30a5C)
add_test(NAME static_sample COMMAND tricall)

if(WIN32)
    add_executable(msvc-dll msvc-dll.c)
    target_link_libraries(msvc-dll PRIVATE triangle)
    add_test(NAME dll_smoke COMMAND msvc-dll)
endif()
