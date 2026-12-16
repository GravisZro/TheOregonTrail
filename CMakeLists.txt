cmake_minimum_required(VERSION 3.16)
project(oregontrail C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(PkgConfig REQUIRED)
pkg_check_modules(SDL2 REQUIRED sdl2)

enable_language(C)
add_library(ot_core STATIC
    src/game.cpp
    src/asset_loader.cpp
    src/assets_data.cpp
    src/opl_emu.cpp
    src/nuked/opl3.c
)
target_include_directories(ot_core PUBLIC src src/nuked)

add_executable(oregontrail
    src/main.cpp
    src/sound.cpp
)
target_include_directories(oregontrail PRIVATE src src/nuked ${SDL2_INCLUDE_DIRS})
target_link_libraries(oregontrail PRIVATE ot_core ${SDL2_LIBRARIES})
target_link_directories(oregontrail PRIVATE ${SDL2_LIBRARY_DIRS})
target_compile_options(oregontrail PRIVATE ${SDL2_CFLAGS_OTHER})

# Test probe executable exposes reconstructed pure functions to the Python
# Unicorn comparison harness.
add_executable(ot_probe tests/probe.cpp)
target_link_libraries(ot_probe PRIVATE ot_core)

enable_testing()
add_test(NAME original_comparison
         COMMAND ${CMAKE_COMMAND} -E env
                 OT_PROBE=$<TARGET_FILE:ot_probe>
                 OT_UNPACKED=${CMAKE_SOURCE_DIR}/re/oregon_unpacked.bin
                 python3 ${CMAKE_SOURCE_DIR}/tests/test_against_original.py)
add_test(NAME core_unit_tests COMMAND $<TARGET_FILE:ot_probe> unit)
