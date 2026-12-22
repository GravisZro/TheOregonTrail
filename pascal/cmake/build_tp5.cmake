# Build driver invoked by pascal/CMakeLists.txt.
#
# Required -D variables:
#   STAGE            staging directory for one Pascal version
#   SOURCE_DIR       source directory (pascal/v2.0 or pascal/v2.1)
#   VERSION          human-readable version string (v2.0/v2.1)
#   OUTPUT_DIR       directory for OREGON.EXE, OREGON.MAP and logs
#   DOSBOX           DOSBox executable
#   TP5_COMPILER_DIR directory containing TPC.EXE, TURBO.TPL, GRAPH.TPU

foreach(required STAGE SOURCE_DIR VERSION OUTPUT_DIR DOSBOX TP5_COMPILER_DIR)
    if(NOT DEFINED ${required} OR "${${required}}" STREQUAL "")
        message(FATAL_ERROR "build_tp5.cmake: ${required} is not set")
    endif()
endforeach()

foreach(required_file
        "${TP5_COMPILER_DIR}/TPC.EXE"
        "${TP5_COMPILER_DIR}/TURBO.TPL"
        "${TP5_COMPILER_DIR}/GRAPH.TPU")
    if(NOT EXISTS "${required_file}")
        message(FATAL_ERROR "build_tp5.cmake: missing ${required_file}")
    endif()
endforeach()

set(output_exe "${OUTPUT_DIR}/OREGON.EXE")
set(output_map "${OUTPUT_DIR}/OREGON.MAP")
file(REMOVE "${output_exe}" "${output_map}")

message(STATUS "Staging Turbo Pascal ${VERSION} sources in ${STAGE}")
file(REMOVE_RECURSE "${STAGE}")
file(MAKE_DIRECTORY "${STAGE}")
file(COPY "${SOURCE_DIR}/." DESTINATION "${STAGE}")

# The default build only needs the compiler, RTL and compiler-supplied Graph
# unit; the prebuilt library TPU/OBJ files come from the source tree.
file(COPY
    "${TP5_COMPILER_DIR}/TPC.EXE"
    "${TP5_COMPILER_DIR}/TURBO.TPL"
    "${TP5_COMPILER_DIR}/GRAPH.TPU"
    DESTINATION "${STAGE}")

message(STATUS "Running build.bat for ${VERSION} in DOSBox")
execute_process(
    COMMAND "${CMAKE_COMMAND}" -E env "SDL_VIDEODRIVER=dummy"
            "${DOSBOX}" -conf "/dev/null"
            -c "mount c ${STAGE}"
            -c "c:"
            -c "build.bat"
            -c "exit"
    WORKING_DIRECTORY "${STAGE}"
    RESULT_VARIABLE dosbox_result
    OUTPUT_VARIABLE dosbox_stdout
    ERROR_VARIABLE dosbox_stderr
    TIMEOUT 600)

file(GLOB build_logs "${STAGE}/*.LOG")
set(log_dump "")
foreach(log IN LISTS build_logs)
    file(READ "${log}" log_text)
    string(APPEND log_dump "\n--- ${log} ---\n${log_text}")
endforeach()

if(NOT dosbox_result EQUAL 0)
    message(FATAL_ERROR
        "DOSBox exited with ${dosbox_result} while building ${VERSION}."
        "\n${dosbox_stdout}\n${dosbox_stderr}${log_dump}")
endif()

if(NOT EXISTS "${STAGE}/OREGON.EXE")
    message(FATAL_ERROR
        "TP5 ${VERSION} build did not produce OREGON.EXE."
        "\n${dosbox_stdout}\n${dosbox_stderr}${log_dump}")
endif()

# Fail on compiler errors even if BUILD.BAT's control flow swallowed a bad
# ERRORLEVEL (DOS batch files always exit with status 0 here).
foreach(log IN LISTS build_logs)
    file(READ "${log}" log_text)
    if(log_text MATCHES "Error [0-9]+:|Fatal [0-9]+:")
        message(FATAL_ERROR
            "TP5 ${VERSION} compilation failed according to ${log}:"
            "\n${log_text}")
    endif()
endforeach()

file(MAKE_DIRECTORY "${OUTPUT_DIR}" "${OUTPUT_DIR}/logs")
file(COPY "${STAGE}/OREGON.EXE" DESTINATION "${OUTPUT_DIR}")
if(EXISTS "${STAGE}/OREGON.MAP")
    file(COPY "${STAGE}/OREGON.MAP" DESTINATION "${OUTPUT_DIR}")
endif()
if(build_logs)
    file(COPY ${build_logs} DESTINATION "${OUTPUT_DIR}/logs")
endif()

message(STATUS "Built ${output_exe}")
