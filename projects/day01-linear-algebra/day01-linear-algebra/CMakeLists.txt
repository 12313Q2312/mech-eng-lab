cmake_minimum_required(VERSION 3.15)
project(day01_linear_algebra LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(linear_math STATIC vec2.cpp mat2.cpp)
target_include_directories(linear_math PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
add_executable(linear_demo main.cpp)
target_link_libraries(linear_demo PRIVATE linear_math)

include(CTest)
if(BUILD_TESTING)
    add_executable(linear_tests tests/test_math.cpp)
    target_link_libraries(linear_tests PRIVATE linear_math)
    add_test(NAME linear_math COMMAND linear_tests)

    # Generate an isolated clockwise mutant from the real source. No tracked
    # source is changed, and the mutant is never linked into linear_demo.
    set(rotation_source "${CMAKE_CURRENT_SOURCE_DIR}/mat2.cpp")
    set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${rotation_source}")
    file(READ "${rotation_source}" original)
    string(REPLACE "return Mat2(c, -s, s, c);" "return Mat2(c, s, -s, c);" mutant "${original}")
    if(mutant STREQUAL original)
        message(FATAL_ERROR "Rotation mutation site changed; review the fault-injection test.")
    endif()
    set(mutant_source "${CMAKE_CURRENT_BINARY_DIR}/mat2_clockwise.cpp")
    file(WRITE "${mutant_source}" "${mutant}")
    add_executable(linear_tests_clockwise tests/test_math.cpp vec2.cpp "${mutant_source}")
    target_include_directories(linear_tests_clockwise PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
    add_test(NAME detects_clockwise_rotation
        COMMAND "${CMAKE_COMMAND}" "-DTEST_EXE=$<TARGET_FILE:linear_tests_clockwise>"
                -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_mutant.cmake")
endif()
