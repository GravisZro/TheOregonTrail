cmake_minimum_required(VERSION 3.16)
project(oregontrail_pascal LANGUAGES NONE)

# Standalone CMake project for the reconstructed Turbo Pascal 5.0 sources.
#
# Usage:
#   cmake -S pascal -B pascal/build
#   cmake --build pascal/build --target v20
#   cmake --build pascal/build --target v21
#
# Each target stages its source tree into the CMake binary directory, copies
# the TP 5.0 toolchain next to it, runs build.bat inside headless DOSBox, and
# copies the resulting OREGON.EXE / OREGON.MAP into:
#
#   <build>/out/v2.0/OREGON.EXE
#   <build>/out/v2.1/OREGON.EXE
#
# The build logs are kept under <build>/out/<version>/logs/.

find_program(DOSBOX_EXECUTABLE NAMES dosbox dosbox-x)
if(NOT DOSBOX_EXECUTABLE)
    message(FATAL_ERROR
        "DOSBox was not found.  Set -DDOSBOX_EXECUTABLE=/path/to/dosbox.")
endif()

set(TP5_COMPILER_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/../other/compiler"
    CACHE PATH "Directory containing TPC.EXE, TURBO.TPL and GRAPH.TPU")

foreach(tool TPC.EXE TURBO.TPL GRAPH.TPU)
    if(NOT EXISTS "${TP5_COMPILER_DIR}/${tool}")
        message(FATAL_ERROR
            "Turbo Pascal 5.0 toolchain file not found: "
            "${TP5_COMPILER_DIR}/${tool}\n"
            "Set -DTP5_COMPILER_DIR=<dir> to the directory containing "
            "TPC.EXE, TURBO.TPL and GRAPH.TPU.")
    endif()
endforeach()

set(TP5_BUILD_DRIVER "${CMAKE_CURRENT_SOURCE_DIR}/cmake/build_tp5.cmake")
if(NOT EXISTS "${TP5_BUILD_DRIVER}")
    message(FATAL_ERROR "Missing build driver: ${TP5_BUILD_DRIVER}")
endif()

function(add_oregontrail_tp5_target target version)
    set(source_dir "${CMAKE_CURRENT_SOURCE_DIR}/${version}")
    if(NOT IS_DIRECTORY "${source_dir}")
        message(FATAL_ERROR "Missing Pascal source directory: ${source_dir}")
    endif()

    set(stage_dir "${CMAKE_CURRENT_BINARY_DIR}/stage/${version}")
    set(output_dir "${CMAKE_CURRENT_BINARY_DIR}/out/${version}")
    set(output_exe "${output_dir}/OREGON.EXE")

    # Everything in the version tree participates: sources, build.bat, the
    # stub directory, prebuilt TPU/OBJ/ASM artifacts, and the v2.1 lib/ tree.
    file(GLOB_RECURSE version_inputs CONFIGURE_DEPENDS "${source_dir}/*")

    add_custom_command(
        OUTPUT "${output_exe}"
        COMMAND "${CMAKE_COMMAND}"
                "-DSTAGE=${stage_dir}"
                "-DSOURCE_DIR=${source_dir}"
                "-DVERSION=${version}"
                "-DOUTPUT_DIR=${output_dir}"
                "-DDOSBOX=${DOSBOX_EXECUTABLE}"
                "-DTP5_COMPILER_DIR=${TP5_COMPILER_DIR}"
                -P "${TP5_BUILD_DRIVER}"
        DEPENDS
            ${version_inputs}
            "${TP5_COMPILER_DIR}/TPC.EXE"
            "${TP5_COMPILER_DIR}/TURBO.TPL"
            "${TP5_COMPILER_DIR}/GRAPH.TPU"
            "${TP5_BUILD_DRIVER}"
        BYPRODUCTS "${output_dir}/OREGON.MAP"
        WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}"
        COMMENT "Building OREGON.EXE for ${version} with Turbo Pascal 5.0"
        VERBATIM)

    add_custom_target(${target} DEPENDS "${output_exe}")
    set_target_properties(${target} PROPERTIES
        OREGONTRAIL_OUTPUT "${output_exe}")
endfunction()

add_oregontrail_tp5_target(v20 v2.0)
add_oregontrail_tp5_target(v21 v2.1)

add_custom_target(pascal_all DEPENDS v20 v21)
