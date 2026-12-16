# A crash, missing executable, unrelated failure, or unexpectedly successful
# mutant must not count as evidence that clockwise rotation was detected.
execute_process(
    COMMAND "${TEST_EXE}"
    RESULT_VARIABLE status
    OUTPUT_VARIABLE output
    ERROR_VARIABLE errors
    TIMEOUT 10
)
message(STATUS "${output}${errors}")
if(NOT "${status}" STREQUAL "1")
    message(FATAL_ERROR "Expected numerical-test exit 1; got '${status}'.")
endif()
string(FIND "${errors}" "FAIL [ccw.vector.90.y]" vector_failure)
string(FIND "${errors}" "FAIL [ccw.matrix.90.b]" matrix_failure)
if(vector_failure EQUAL -1 OR matrix_failure EQUAL -1)
    message(FATAL_ERROR "Mutant failed, but the specific vector and matrix direction checks did not both fail.")
endif()
message(STATUS "Clockwise mutant rejected by independent direction checks.")
