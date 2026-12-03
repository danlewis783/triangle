add_executable(test_triangle test_triangle.c unity/unity.c)
target_include_directories(test_triangle PRIVATE unity)
target_link_libraries(test_triangle PRIVATE triangle_static)
add_test(NAME unit COMMAND test_triangle)

add_executable(golden_runner golden_runner.c scenarios.c)
target_link_libraries(golden_runner PRIVATE triangle_static)

# These two harnesses include triangle.c to exercise internal predicates.
add_executable(predicate_oracle predicate_oracle.c)
target_include_directories(predicate_oracle PRIVATE "${PROJECT_SOURCE_DIR}")
add_executable(contract_validator contract_validator.c scenarios.c)
target_include_directories(contract_validator PRIVATE "${PROJECT_SOURCE_DIR}")
add_test(NAME mesh_contract COMMAND contract_validator)

add_test(NAME golden_outputs
    COMMAND "${CMAKE_COMMAND}"
        "-Dgolden_runner=$<TARGET_FILE:golden_runner>"
        "-Dpredicate_oracle=$<TARGET_FILE:predicate_oracle>"
        "-Dactual_dir=${CMAKE_CURRENT_BINARY_DIR}/golden-actual/$<CONFIG>"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/check-golden.cmake")

add_executable(phase_runner phase_runner.c scenarios.c)
target_link_libraries(phase_runner PRIVATE triangle_static)

if(WIN32)
    add_executable(msvc-dll msvc-dll.c)
    target_link_libraries(msvc-dll PRIVATE triangle)
    add_test(NAME dll_smoke COMMAND msvc-dll)
endif()
