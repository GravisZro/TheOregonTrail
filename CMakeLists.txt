cmake_minimum_required(VERSION 3.16)
project(oregontrail C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

enable_language(C)

# Platform-neutral Pascal-mirroring game and library code.
add_library(ot_pascal_core STATIC
    src/pascal.h
    src/ds.h
    src/ds.cpp
    src/upcx_globals.h
    src/bridge.h
    src/bridge.cpp
    src/app_helpers.h
    src/uhunt.h
    src/uhunt.cpp
    src/uimage.h
    src/uimage.cpp
    src/uui.h
    src/uui.cpp
    src/uarrival.h
    src/uarrival.cpp
    src/uriver.h
    src/uriver.cpp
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
    src/utravel.h
    src/utravel.cpp
    src/oregon.h
    src/oregon.cpp
    src/lib/real48.h
    src/lib/real48.cpp
    src/lib/asset_loader.h
    src/lib/asset_loader.cpp
    src/lib/assets_data.h
    src/lib/assets_data.cpp
    src/lib/save_format.h
    src/lib/save_format.cpp
    src/lib/game_data.h
    src/lib/game.h
    src/lib/game.cpp
    src/lib/globals.h
    src/lib/globals.cpp
    src/lib/render.h
    src/lib/sound.h
    src/lib/platform.h
    src/lib/opl_emu.h
    src/lib/opl_emu.cpp
    src/lib/helpers.h
    src/lib/helpers.cpp
    src/lib/opl3/opl3.c
    src/lib/opl3/opl3.h
    src/lib/opl3/wf_rom.h
)
target_include_directories(ot_pascal_core PUBLIC
    src
    src/lib
    src/lib/opl3
)

# SDL2 platform backend.  Optional: GL-only builds can disable it.
option(OT_BUILD_SDL2 "Build the SDL2 platform backend" ON)
if(OT_BUILD_SDL2)
    find_package(PkgConfig REQUIRED)
    pkg_check_modules(SDL2 REQUIRED sdl2)

    add_library(ot_pascal_sdl2 OBJECT
        src/platform/sdl2/platform.cpp
        src/platform/sdl2/render.cpp
        src/platform/sdl2/sound.cpp
    )
    target_include_directories(ot_pascal_sdl2 PUBLIC
        src
        src/lib
        src/lib/opl3
        src/platform/sdl2
        ${SDL2_INCLUDE_DIRS}
    )
    target_link_libraries(ot_pascal_sdl2 PUBLIC ${SDL2_LIBRARIES})
    target_link_directories(ot_pascal_sdl2 PUBLIC ${SDL2_LIBRARY_DIRS})
    target_compile_options(ot_pascal_sdl2 PUBLIC ${SDL2_CFLAGS_OTHER})

    add_executable(oregontrail_sdl2 src/platform/sdl2/main.cpp)
    target_link_libraries(oregontrail_sdl2 PRIVATE ot_pascal_core ot_pascal_sdl2)
endif()

# GLFW/OpenGL backend.  OpenGL and GLFW are shared system libraries;
# miniaudio is compiled from the submodule as a static library.
option(OT_BUILD_GL "Build the GLFW/OpenGL platform backend" ON)
if(OT_BUILD_GL)
    find_package(glfw3 REQUIRED)
    find_package(OpenGL REQUIRED)
    find_package(Threads REQUIRED)

    add_library(miniaudio STATIC
        src/platform/miniaudio/miniaudio.c
    )
    target_include_directories(miniaudio PUBLIC src/platform/miniaudio)
    target_link_libraries(miniaudio PUBLIC Threads::Threads ${CMAKE_DL_LIBS} m)

    add_library(ot_pascal_gl OBJECT
        src/platform/gl/platform.cpp
        src/platform/gl/render.cpp
        src/platform/gl/sound.cpp
    )
    target_include_directories(ot_pascal_gl PUBLIC
        src
        src/lib
        src/lib/opl3
        src/platform/gl
        src/platform/miniaudio
    )
    target_link_libraries(ot_pascal_gl PUBLIC OpenGL::GL glfw miniaudio)

    add_executable(oregontrail src/platform/gl/main.cpp)
    target_link_libraries(oregontrail PRIVATE ot_pascal_core ot_pascal_gl)
endif()

enable_testing()
add_executable(ot_ufont_test tests/ufont_test.c)
target_include_directories(ot_ufont_test PRIVATE tests/ufont_stub)
target_compile_options(ot_ufont_test PRIVATE -m32 -Dfar=)
target_link_options(ot_ufont_test PRIVATE -m32)
add_test(NAME ufont_unit_tests COMMAND $<TARGET_FILE:ot_ufont_test>)

add_executable(ot_bgi_test tests/bgi_test.c)
add_test(NAME bgi_unit_tests COMMAND $<TARGET_FILE:ot_bgi_test>)
