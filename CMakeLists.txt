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
    src/game.h
    src/game_data.h
    src/ugdata.h
    src/ugdata.cpp
    src/uui.h
    src/uui.cpp
    src/usetup.h
    src/usetup.cpp
    src/utravel.h
    src/utravel.cpp
    src/uriver.h
    src/uriver.cpp
    src/uarrival.h
    src/uarrival.cpp
    src/uhunt.h
    src/uhunt.cpp
    src/helpers.h
    src/helpers.cpp
    src/re_runtime.h
    src/re_runtime.cpp
    src/re_graphics.h
    src/re_graphics.cpp
    src/real48.h
    src/real48.cpp
    src/save_format.h
    src/save_format.cpp
    src/asset_loader.h
    src/asset_loader.cpp
    src/assets_data.h
    src/assets_data.cpp
    src/opl_emu.h
    src/opl_emu.cpp
    src/nuked/opl3.c
    src/nuked/opl3.h
    src/nuked/wf_rom.h
)
target_include_directories(ot_core PUBLIC src src/nuked ${SDL2_INCLUDE_DIRS})
target_compile_definitions(ot_core PRIVATE OT_CORE_ONLY)

add_library(ot_app STATIC
    src/globals.h
    src/globals.cpp
    src/render.h
    src/render.cpp
    src/app_runner.h
    src/app_runner.cpp
    src/oregon.h
    src/oregon.cpp
    src/uui.h
    src/uui.cpp
    src/uoptions.h
    src/uoptions.cpp
    src/umgmt.h
    src/umgmt.cpp
    src/ulearn.h
    src/ulearn.cpp
    src/usave.h
    src/usave.cpp
    src/usetup.h
    src/usetup.cpp
    src/uimage.h
    src/uimage.cpp
    src/uriver.h
    src/uriver.cpp
    src/utravel.h
    src/utravel.cpp
    src/uarrival.h
    src/uarrival.cpp
    src/uhunt.h
    src/uhunt.cpp
    src/sound.h
    src/sound.cpp
)
target_include_directories(ot_app PUBLIC src src/nuked ${SDL2_INCLUDE_DIRS})
target_compile_definitions(ot_app PRIVATE OT_APP_ONLY)
target_link_libraries(ot_app PUBLIC ot_core ${SDL2_LIBRARIES})
target_link_directories(ot_app PUBLIC ${SDL2_LIBRARY_DIRS})
target_compile_options(ot_app PUBLIC ${SDL2_CFLAGS_OTHER})

# Self-contained Pascal-mirroring implementation.  ot_pascal_core is the
# platform-neutral game/library code; ot_pascal_sdl2 supplies the SDL2
# implementation of the host, render and sound APIs.  Neither target
# references any src/ translation unit.
add_library(ot_pascal_core STATIC
    src/pascal/pascal.h
    src/pascal/ds.h
    src/pascal/ds.cpp
    src/pascal/upcx_globals.h
    src/pascal/bridge.h
    src/pascal/bridge.cpp
    src/pascal/app_helpers.h
    src/pascal/uhunt.h
    src/pascal/uhunt.cpp
    src/pascal/uimage.h
    src/pascal/uimage.cpp
    src/pascal/uui.h
    src/pascal/uui.cpp
    src/pascal/uarrival.h
    src/pascal/uarrival.cpp
    src/pascal/uriver.h
    src/pascal/uriver.cpp
    src/pascal/uoptions.h
    src/pascal/uoptions.cpp
    src/pascal/umgmt.h
    src/pascal/umgmt.cpp
    src/pascal/ulearn.h
    src/pascal/ulearn.cpp
    src/pascal/usave.h
    src/pascal/usave.cpp
    src/pascal/usetup.h
    src/pascal/usetup.cpp
    src/pascal/utravel.h
    src/pascal/utravel.cpp
    src/pascal/oregon.h
    src/pascal/oregon.cpp
    src/pascal/lib/real48.h
    src/pascal/lib/real48.cpp
    src/pascal/lib/asset_loader.h
    src/pascal/lib/asset_loader.cpp
    src/pascal/lib/assets_data.h
    src/pascal/lib/assets_data.cpp
    src/pascal/lib/save_format.h
    src/pascal/lib/save_format.cpp
    src/pascal/lib/game_data.h
    src/pascal/lib/game.h
    src/pascal/lib/game.cpp
    src/pascal/lib/globals.h
    src/pascal/lib/globals.cpp
    src/pascal/lib/render.h
    src/pascal/lib/sound.h
    src/pascal/lib/platform.h
    src/pascal/lib/opl_emu.h
    src/pascal/lib/opl_emu.cpp
    src/pascal/lib/helpers.h
    src/pascal/lib/helpers.cpp
    src/pascal/lib/nuked/opl3.c
    src/pascal/lib/nuked/opl3.h
    src/pascal/lib/nuked/wf_rom.h
)
target_include_directories(ot_pascal_core PUBLIC src/pascal src/pascal/lib src/pascal/lib/nuked)

# Platform backend: the only target with SDL headers and libraries.
add_library(ot_pascal_sdl2 OBJECT
    src/pascal/platform/sdl2/platform.cpp
    src/pascal/platform/sdl2/render.cpp
    src/pascal/platform/sdl2/sound.cpp
)
target_include_directories(ot_pascal_sdl2 PUBLIC src/pascal src/pascal/lib src/pascal/lib/nuked src/pascal/platform/sdl2 ${SDL2_INCLUDE_DIRS})
target_link_libraries(ot_pascal_sdl2 PUBLIC ${SDL2_LIBRARIES})
target_link_directories(ot_pascal_sdl2 PUBLIC ${SDL2_LIBRARY_DIRS})
target_compile_options(ot_pascal_sdl2 PUBLIC ${SDL2_CFLAGS_OTHER})

add_executable(oregontrail_pascal src/pascal/platform/sdl2/main.cpp)
target_link_libraries(oregontrail_pascal PRIVATE ot_pascal_core ot_pascal_sdl2)
# GLFW/OpenGL backend.  OpenGL and GLFW are shared system libraries;
# miniaudio is compiled from the submodule as a static library.
option(OT_BUILD_GL "Build the GLFW/OpenGL platform backend" ON)
if(OT_BUILD_GL)
    find_package(glfw3 REQUIRED)
    find_package(OpenGL REQUIRED)
    find_package(Threads REQUIRED)

    add_library(miniaudio STATIC
        src/pascal/platform/miniaudio/miniaudio.c
    )
    target_include_directories(miniaudio PUBLIC src/pascal/platform/miniaudio)
    target_link_libraries(miniaudio PUBLIC Threads::Threads ${CMAKE_DL_LIBS} m)

    add_library(ot_pascal_gl OBJECT
        src/pascal/platform/gl/platform.cpp
        src/pascal/platform/gl/render.cpp
        src/pascal/platform/gl/sound.cpp
    )
    target_include_directories(ot_pascal_gl PUBLIC
        src/pascal
        src/pascal/lib
        src/pascal/lib/nuked
        src/pascal/platform/gl
        src/pascal/platform/miniaudio
    )
    target_link_libraries(ot_pascal_gl PUBLIC OpenGL::GL glfw miniaudio)

    add_executable(oregontrail_gl src/pascal/platform/gl/main.cpp)
    target_link_libraries(oregontrail_gl PRIVATE ot_pascal_core ot_pascal_gl)
endif()

add_executable(oregontrail
    src/main.h
    src/main.cpp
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
add_executable(ot_ufont_test tests/ufont_test.c)
target_include_directories(ot_ufont_test PRIVATE tests/ufont_stub)
target_compile_options(ot_ufont_test PRIVATE -m32 -Dfar=)
target_link_options(ot_ufont_test PRIVATE -m32)
add_test(NAME ufont_unit_tests COMMAND $<TARGET_FILE:ot_ufont_test>)
add_executable(ot_bgi_test tests/bgi_test.c)
add_test(NAME bgi_unit_tests COMMAND $<TARGET_FILE:ot_bgi_test>)
add_test(NAME assembly_audit COMMAND $<TARGET_FILE:ot_audit> ${CMAKE_SOURCE_DIR})
add_test(NAME unicorn_playthrough_validation
         COMMAND $<TARGET_FILE:playthrough_test> ${CMAKE_SOURCE_DIR}/original/v2.0 ${CMAKE_SOURCE_DIR}/re/oregon_unpacked.bin)
