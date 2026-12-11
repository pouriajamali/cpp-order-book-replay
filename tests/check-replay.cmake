execute_process(COMMAND "${PROGRAM}" "${FIXTURE}.csv"
    RESULT_VARIABLE exit_code
    OUTPUT_VARIABLE actual
    ERROR_VARIABLE errors)

file(READ "${FIXTURE}.expected.csv" expected)
string(REPLACE "\r\n" "\n" expected "${expected}")
string(REPLACE "\r\n" "\n" actual "${actual}")
if(NOT actual STREQUAL expected)
    message(FATAL_ERROR "Unexpected replay output\nExpected:\n${expected}\nActual:\n${actual}")
endif()

if(EXISTS "${FIXTURE}.expected.err")
    file(READ "${FIXTURE}.expected.err" expected_error)
    string(REPLACE "\r\n" "\n" expected_error "${expected_error}")
    string(REPLACE "\r\n" "\n" errors "${errors}")
    if(NOT exit_code STREQUAL "2" OR NOT errors STREQUAL expected_error)
        message(FATAL_ERROR "Expected an input error. Exit: ${exit_code}. Stderr: ${errors}")
    endif()
elseif(NOT exit_code STREQUAL "0" OR NOT errors STREQUAL "")
    message(FATAL_ERROR "Expected a successful replay. Exit: ${exit_code}. Stderr: ${errors}")
endif()
