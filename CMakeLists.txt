cmake_minimum_required(VERSION 3.16)
project(oregontrail C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

enable_language(C)

# Link-time optimization for the statically linked core and backend objects.
option(OT_ENABLE_LTO "Enable interprocedural optimization (LTO)" ON)
set(OT_IPO_SUPPORTED FALSE)
if(OT_ENABLE_LTO)
    include(CheckIPOSupported)
    check_ipo_supported(RESULT OT_IPO_SUPPORTED OUTPUT OT_IPO_ERROR LANGUAGES C CXX)
    if(NOT OT_IPO_SUPPORTED)
        message(WARNING "LTO requested but not supported: ${OT_IPO_ERROR}")
    endif()
endif()

function(ot_enable_lto target)
    if(OT_IPO_SUPPORTED)
        set_property(TARGET ${target} PROPERTY INTERPROCEDURAL_OPTIMIZATION TRUE)
    endif()
endfunction()

# UPX is applied as a post-link step so the shipped executables are packed.
option(OT_ENABLE_UPX "Pack executables with UPX" ON)
set(OT_UPX_AVAILABLE FALSE)
if(OT_ENABLE_UPX)
    find_program(UPX_EXECUTABLE upx)
    if(UPX_EXECUTABLE)
        set(OT_UPX_AVAILABLE TRUE)
    else()
        message(WARNING "UPX requested but not found; executables will not be packed")
    endif()
endif()

function(ot_enable_upx target)
    if(OT_UPX_AVAILABLE)
        add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${UPX_EXECUTABLE}" --best --lzma "$<TARGET_FILE:${target}>"
            COMMENT "Packing ${target} with UPX"
            VERBATIM)
    endif()
endfunction()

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
ot_enable_lto(ot_pascal_core)

if(NOT WIN32)

# SDL2 platform backend.  SDL2 is optional: it is discovered when
# available, but the executable is excluded from the default build and is
# built only when explicitly requested.
set(OT_SDL2_AVAILABLE FALSE)
find_package(PkgConfig QUIET)
if(PkgConfig_FOUND)
    pkg_check_modules(SDL2 QUIET sdl2)
endif()
if(SDL2_FOUND)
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

    ot_enable_lto(ot_pascal_sdl2)

    add_executable(oregontrail_sdl2 src/platform/sdl2/main.cpp)
    target_link_libraries(oregontrail_sdl2 PRIVATE ot_pascal_core ot_pascal_sdl2)
    set_target_properties(oregontrail_sdl2 PROPERTIES EXCLUDE_FROM_ALL TRUE)
    ot_enable_lto(oregontrail_sdl2)
    ot_enable_upx(oregontrail_sdl2)
    set(OT_SDL2_AVAILABLE TRUE)
else()
    add_custom_target(oregontrail_sdl2
        COMMAND ${CMAKE_COMMAND} -E echo
                "SDL2 backend not built: SDL2 was not found at configure time."
        COMMAND ${CMAKE_COMMAND} -E false
        VERBATIM)
endif()

# GLFW/OpenGL backend.  OpenGL and GLFW are shared system libraries.  The
# Linux audio backend is selected below: ALSA by default, with PulseAudio and
# JACK as fallbacks.
option(OT_BUILD_GL "Build the GLFW/OpenGL platform backend" ON)
if(OT_BUILD_GL)
    find_package(glfw3 REQUIRED)
    find_package(OpenGL REQUIRED)
    find_package(Threads REQUIRED)
    find_package(PkgConfig REQUIRED)

    set(OT_AUDIO_BACKEND "auto" CACHE STRING
        "Linux audio backend: auto, alsa, pulseaudio, jack")
    set_property(CACHE OT_AUDIO_BACKEND PROPERTY STRINGS
        auto alsa pulseaudio jack)

    set(OT_AUDIO_SELECTED "")
    if(OT_AUDIO_BACKEND STREQUAL "auto")
        pkg_check_modules(OT_ALSA QUIET alsa)
        if(OT_ALSA_FOUND)
            set(OT_AUDIO_SELECTED alsa)
        else()
            pkg_check_modules(OT_PULSE QUIET libpulse-simple)
            if(OT_PULSE_FOUND)
                set(OT_AUDIO_SELECTED pulseaudio)
            else()
                pkg_check_modules(OT_JACK QUIET jack)
                if(OT_JACK_FOUND)
                    set(OT_AUDIO_SELECTED jack)
                endif()
            endif()
        endif()
    else()
        set(OT_AUDIO_SELECTED "${OT_AUDIO_BACKEND}")
    endif()

    if(OT_AUDIO_SELECTED STREQUAL "alsa")
        pkg_check_modules(OT_AUDIO REQUIRED alsa)
    elseif(OT_AUDIO_SELECTED STREQUAL "pulseaudio")
        pkg_check_modules(OT_AUDIO REQUIRED libpulse-simple)
    elseif(OT_AUDIO_SELECTED STREQUAL "jack")
        pkg_check_modules(OT_AUDIO REQUIRED jack)
    else()
        message(FATAL_ERROR
            "No Linux audio backend available; tried ALSA, PulseAudio and JACK")
    endif()
    message(STATUS "Linux audio backend: ${OT_AUDIO_SELECTED}")

    add_library(ot_pascal_gl OBJECT
        src/platform/gl/platform.cpp
        src/platform/gl/render.cpp
        src/platform/audio/opl_sound.cpp
        src/platform/audio/${OT_AUDIO_SELECTED}.cpp
    )
    target_include_directories(ot_pascal_gl PUBLIC
        src
        src/lib
        src/lib/opl3
        src/platform/gl
        src/platform/audio
        ${OT_AUDIO_INCLUDE_DIRS}
    )
    target_link_libraries(ot_pascal_gl PUBLIC OpenGL::GL glfw ${OT_AUDIO_LIBRARIES} Threads::Threads)
    target_link_directories(ot_pascal_gl PUBLIC ${OT_AUDIO_LIBRARY_DIRS})
    target_compile_options(ot_pascal_gl PUBLIC ${OT_AUDIO_CFLAGS_OTHER})
    ot_enable_lto(ot_pascal_gl)

    add_executable(oregontrail src/platform/gl/main.cpp)
    target_link_libraries(oregontrail PRIVATE ot_pascal_core ot_pascal_gl)
    ot_enable_lto(oregontrail)
    ot_enable_upx(oregontrail)
endif()

else() # WIN32

# Native Windows backend: GDI graphics, WinMM audio, user32 input.
option(OT_BUILD_WIN32 "Build the native Windows platform backend" ON)
if(OT_BUILD_WIN32)
    add_library(ot_pascal_win32 OBJECT
        src/platform/win32/platform.cpp
        src/platform/win32/render.cpp
        src/platform/win32/sound.cpp
    )
    target_include_directories(ot_pascal_win32 PUBLIC
        src
        src/lib
        src/lib/opl3
        src/platform/win32
    )
    # Constrain the GDI/user32 declarations to the Windows 2000 API surface.
    set_source_files_properties(src/platform/win32/render.cpp
        PROPERTIES COMPILE_DEFINITIONS "_WIN32_WINNT=0x0500;WINVER=0x0500")
    target_link_libraries(ot_pascal_win32 PUBLIC user32 gdi32 winmm)
    ot_enable_lto(ot_pascal_win32)

    add_executable(oregontrail src/platform/win32/main.cpp)
    target_link_libraries(oregontrail PRIVATE ot_pascal_core ot_pascal_win32)
    set_target_properties(oregontrail PROPERTIES WIN32_EXECUTABLE TRUE)
    if(MINGW)
        # Avoid requiring MinGW runtime DLLs beside the native executable.
        target_link_options(oregontrail PRIVATE -static -static-libgcc -static-libstdc++)
    endif()
    ot_enable_lto(oregontrail)
    ot_enable_upx(oregontrail)
endif()

endif() # WIN32

# CMake reserves the lowercase "all" target for the default build.  The
# default build is GL-only; this aggregate builds every backend that was
# enabled at configure time.
set(OT_ALL_BACKEND_TARGETS)
if(TARGET oregontrail)
    list(APPEND OT_ALL_BACKEND_TARGETS oregontrail)
endif()
if(OT_SDL2_AVAILABLE)
    list(APPEND OT_ALL_BACKEND_TARGETS oregontrail_sdl2)
endif()
if(OT_ALL_BACKEND_TARGETS)
    add_custom_target(all_backends DEPENDS ${OT_ALL_BACKEND_TARGETS})
endif()

if(NOT WIN32)
enable_testing()
add_executable(ot_ufont_test tests/ufont_test.c)
set_target_properties(ot_ufont_test PROPERTIES EXCLUDE_FROM_ALL TRUE)
target_include_directories(ot_ufont_test PRIVATE tests/ufont_stub)
target_compile_options(ot_ufont_test PRIVATE -m32 -Dfar=)
target_link_options(ot_ufont_test PRIVATE -m32)
add_test(NAME ufont_unit_tests COMMAND $<TARGET_FILE:ot_ufont_test>)

add_executable(ot_bgi_test tests/bgi_test.c)
set_target_properties(ot_bgi_test PROPERTIES EXCLUDE_FROM_ALL TRUE)
add_test(NAME bgi_unit_tests COMMAND $<TARGET_FILE:ot_bgi_test>)

add_custom_target(tests DEPENDS ot_ufont_test ot_bgi_test)
endif() # NOT WIN32
