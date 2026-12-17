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
    src/ugdata.cpp
    src/uui.cpp
    src/usetup.cpp
    src/utravel.cpp
    src/uriver.cpp
    src/uarrival.cpp
    src/uhunt.cpp
    src/re_runtime.cpp
    src/re_graphics.cpp
    src/real48.cpp
    src/save_format.cpp
    src/asset_loader.cpp
    src/assets_data.cpp
    src/opl_emu.cpp
    src/nuked/opl3.c
)
target_include_directories(ot_core PUBLIC src src/nuked)
target_compile_definitions(ot_core PRIVATE OT_CORE_ONLY)

add_library(ot_app STATIC
    src/main.cpp
    src/oregon.cpp
    src/uui.cpp
    src/uoptions.cpp
    src/umgmt.cpp
    src/ulearn.cpp
    src/usave.cpp
    src/usetup.cpp
    src/uimage.cpp
    src/uriver.cpp
    src/utravel.cpp
    src/uarrival.cpp
    src/uhunt.cpp
    src/sound.cpp
)
target_include_directories(ot_app PUBLIC src src/nuked ${SDL2_INCLUDE_DIRS})
target_compile_definitions(ot_app PRIVATE OT_APP_ONLY)
target_link_libraries(ot_app PUBLIC ot_core ${SDL2_LIBRARIES})
target_link_directories(ot_app PUBLIC ${SDL2_LIBRARY_DIRS})
target_compile_options(ot_app PUBLIC ${SDL2_CFLAGS_OTHER})

add_executable(oregontrail
    src/main_entry.cpp
)
target_link_libraries(oregontrail PRIVATE ot_app)

# Core unit tests and C++ parity tests using libunicorn directly.
add_executable(ot_probe tests/probe.cpp)
target_link_libraries(ot_probe PRIVATE ot_core)

find_library(UNICORN_LIBRARY NAMES unicorn REQUIRED)
find_path(UNICORN_INCLUDE_DIR NAMES unicorn/unicorn.h REQUIRED)
add_executable(ot_parity tests/parity_test.cpp)
target_include_directories(ot_parity PRIVATE ${UNICORN_INCLUDE_DIR})
target_link_libraries(ot_parity PRIVATE ot_core ${UNICORN_LIBRARY})

enable_testing()
add_executable(ot_audit tests/audit_test.cpp)
add_executable(playthrough_test tests/playthrough_test.cpp)
target_include_directories(playthrough_test PRIVATE ${UNICORN_INCLUDE_DIR})
target_link_libraries(playthrough_test PRIVATE ot_app ${UNICORN_LIBRARY})
add_test(NAME original_comparison
         COMMAND $<TARGET_FILE:ot_parity> ${CMAKE_SOURCE_DIR}/re/oregon_unpacked.bin)
add_test(NAME core_unit_tests COMMAND $<TARGET_FILE:ot_probe> unit)
add_test(NAME assembly_audit COMMAND $<TARGET_FILE:ot_audit> ${CMAKE_SOURCE_DIR})
add_test(NAME unicorn_playthrough_validation
         COMMAND $<TARGET_FILE:playthrough_test> ${CMAKE_SOURCE_DIR}/original ${CMAKE_SOURCE_DIR}/re/oregon_unpacked.bin)
