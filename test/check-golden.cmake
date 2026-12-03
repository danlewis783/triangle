cmake_minimum_required(VERSION 3.21)

set(golden_dir "${CMAKE_CURRENT_LIST_DIR}/golden")
file(GLOB expected_files LIST_DIRECTORIES false RELATIVE "${golden_dir}"
    "${golden_dir}/*.txt")
if(NOT expected_files)
    message(FATAL_ERROR "No golden baselines found in ${golden_dir}")
endif()

file(MAKE_DIRECTORY "${actual_dir}")
file(GLOB stale_files LIST_DIRECTORIES false "${actual_dir}/*.txt")
if(stale_files)
    file(REMOVE ${stale_files})
endif()

execute_process(COMMAND "${golden_runner}" "${actual_dir}"
    COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${predicate_oracle}" "${actual_dir}"
    COMMAND_ERROR_IS_FATAL ANY)

file(GLOB actual_files LIST_DIRECTORIES false RELATIVE "${actual_dir}"
    "${actual_dir}/*.txt")
foreach(filename IN LISTS expected_files)
    if(NOT filename IN_LIST actual_files)
        message(SEND_ERROR "Missing golden output: ${filename}")
        continue()
    endif()
    file(READ "${golden_dir}/${filename}" expected)
    file(READ "${actual_dir}/${filename}" actual)
    string(REPLACE "\r\n" "\n" expected "${expected}")
    string(REPLACE "\r\n" "\n" actual "${actual}")
    if(NOT actual STREQUAL expected)
        message(SEND_ERROR "Golden output differs: ${actual_dir}/${filename}")
    endif()
endforeach()

foreach(filename IN LISTS actual_files)
    if(NOT filename IN_LIST expected_files)
        message(SEND_ERROR "Unexpected golden output: ${actual_dir}/${filename}")
    endif()
endforeach()
