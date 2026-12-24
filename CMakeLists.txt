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
add_library(ot_core STATIC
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
target_include_directories(ot_core PUBLIC
    src
    src/lib
    src/lib/opl3
)
ot_enable_lto(ot_core)

set(OT_AUDIO_BACKEND "auto" CACHE STRING
    "Audio backend: auto or wasapi/dsound/winmm/coreaudio/sndio/audio4/oss/pulseaudio/alsa/jack/aaudio/opensl/webaudio/custom/null")
set_property(CACHE OT_AUDIO_BACKEND PROPERTY STRINGS
    auto wasapi dsound winmm coreaudio sndio audio4 oss pulseaudio alsa
    jack aaudio opensl webaudio custom null)

find_program(OT_PYTHON3 NAMES python3 python)
if(NOT OT_PYTHON3)
    message(FATAL_ERROR "python3 is required to prepare the miniaudio core")
endif()

function(ot_select_audio_backend)
    set(selected "")
    if(ARGV0)
        # A video backend can force its required audio backend.
        set(selected "${ARGV0}")
    elseif(NOT OT_AUDIO_BACKEND STREQUAL "auto")
        set(selected "${OT_AUDIO_BACKEND}")
    elseif(WIN32)
        # Keep the Windows 2000-compatible WinMM path by default; WASAPI and
        # DirectSound are available with -DOT_AUDIO_BACKEND=wasapi/dsound.
        set(selected winmm)
    elseif(APPLE)
        set(selected coreaudio)
    elseif(ANDROID)
        set(selected aaudio)
    elseif(EMSCRIPTEN)
        set(selected webaudio)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "Linux")
        find_library(OT_ALSA_LIBRARY asound)
        if(OT_ALSA_LIBRARY)
            set(selected alsa)
        else()
            find_library(OT_PULSE_LIBRARY pulse)
            if(OT_PULSE_LIBRARY)
                set(selected pulseaudio)
            else()
                find_library(OT_JACK_LIBRARY jack)
                if(OT_JACK_LIBRARY)
                    set(selected jack)
                elseif(EXISTS "/dev/dsp")
                    set(selected oss)
                else()
                    set(selected null)
                endif()
            endif()
        endif()
    elseif(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD" OR
           CMAKE_SYSTEM_NAME STREQUAL "DragonFly")
        # FreeBSD uses OSS.
        set(selected oss)
    elseif(CMAKE_SYSTEM_NAME STREQUAL "OpenBSD")
        # OpenBSD prefers sndio, with audio(4) as the fallback.
        find_library(OT_SNDIO_LIBRARY sndio)
        if(OT_SNDIO_LIBRARY)
            set(selected sndio)
        elseif(EXISTS "/dev/audio")
            set(selected audio4)
        else()
            set(selected null)
        endif()
    elseif(CMAKE_SYSTEM_NAME STREQUAL "NetBSD")
        # NetBSD uses audio(4).
        if(EXISTS "/dev/audio")
            set(selected audio4)
        else()
            set(selected null)
        endif()
    elseif(CMAKE_SYSTEM_NAME MATCHES "BSD")
        find_library(OT_SNDIO_LIBRARY sndio)
        if(OT_SNDIO_LIBRARY)
            set(selected sndio)
        elseif(EXISTS "/dev/audio")
            set(selected audio4)
        elseif(EXISTS "/dev/dsp")
            set(selected oss)
        else()
            set(selected null)
        endif()
    else()
        set(selected null)
    endif()

    if(NOT EXISTS "${CMAKE_SOURCE_DIR}/miniaudio/miniaudio.h")
        message(FATAL_ERROR
            "miniaudio is required for audio; clone it into ${CMAKE_SOURCE_DIR}/miniaudio")
    endif()

    set(source "src/platform/audio/${selected}.c")
    if(NOT EXISTS "${CMAKE_SOURCE_DIR}/${source}")
        message(FATAL_ERROR "Unknown audio backend '${selected}'")
    endif()

    execute_process(
        COMMAND ${OT_PYTHON3}
                ${CMAKE_SOURCE_DIR}/tools/extract_miniaudio_backends.py
                ${CMAKE_SOURCE_DIR}/miniaudio/miniaudio.h
                ${CMAKE_SOURCE_DIR}/src/platform/audio
                ${CMAKE_BINARY_DIR}/miniaudio_core.h
        RESULT_VARIABLE OT_MINIAUDIO_RESULT)
    if(NOT OT_MINIAUDIO_RESULT EQUAL 0)
        message(FATAL_ERROR "Failed to prepare the miniaudio core header")
    endif()

    string(TOUPPER "${selected}" OT_AUDIO_MACRO)
    set(OT_AUDIO_DEFINE "MA_ENABLE_${OT_AUDIO_MACRO}")
    set(OT_AUDIO_DEFINE "${OT_AUDIO_DEFINE}" PARENT_SCOPE)
    set_source_files_properties(src/platform/audio/miniaudio_impl.c PROPERTIES
        COMPILE_DEFINITIONS "MA_ENABLE_ONLY_SPECIFIC_BACKENDS;${OT_AUDIO_DEFINE}")

    message(STATUS "Audio backend: ${selected}")
    set(OT_AUDIO_SELECTED "${selected}" PARENT_SCOPE)
    set(OT_AUDIO_SOURCE "${source}" PARENT_SCOPE)
endfunction()

# A video backend selects the matching input backend.  This keeps the
# pairing explicit: GL -> GLFW, Core Graphics -> Core Graphics, X11 -> X11,
# SDL2 -> SDL2.
function(ot_input_source_for_video video out)
    if(video STREQUAL "gl")
        set(source "src/platform/input/glfw.cpp")
    elseif(video STREQUAL "coregraphics")
        set(source "src/platform/input/coregraphics.mm")
    elseif(video STREQUAL "x11")
        set(source "src/platform/input/x11.cpp")
    elseif(video STREQUAL "sdl2")
        set(source "src/platform/input/sdl2.cpp")
    else()
        message(FATAL_ERROR "Unknown video backend '${video}'")
    endif()
    set(${out} "${source}" PARENT_SCOPE)
endfunction()

# SDL2 platform backend.  SDL2 is optional: it is discovered when
# available, but the executable is excluded from the default build and is
# built only when explicitly requested.
set(OT_SDL2_AVAILABLE FALSE)
if(CMAKE_CROSSCOMPILING)
    set(SDL2_FOUND FALSE)
    message(STATUS
        "SDL2 backend not built: cross-compiling without a target SDL2 package")
else()
    find_package(PkgConfig QUIET)
    if(PkgConfig_FOUND)
        pkg_check_modules(SDL2 QUIET sdl2)
    endif()
    if(NOT SDL2_FOUND)
        find_package(SDL2 QUIET)
    endif()
endif()
if(SDL2_FOUND)
    ot_input_source_for_video(sdl2 OT_INPUT_SOURCE)
    add_library(ot_sdl2 OBJECT
        src/platform/sdl2/platform.cpp
        src/platform/video/sdl2.cpp
        ${OT_INPUT_SOURCE}
        src/platform/audio/sdl2.cpp
    )
    set_target_properties(ot_sdl2 PROPERTIES EXCLUDE_FROM_ALL TRUE)
    target_include_directories(ot_sdl2 PUBLIC
        src
        src/lib
        src/lib/opl3
        src/platform/sdl2
        src/platform/video
        src/platform/input
        src/platform/audio
        ${SDL2_INCLUDE_DIRS}
    )
    target_link_libraries(ot_sdl2 PUBLIC ${SDL2_LIBRARIES})
    if(TARGET SDL2::SDL2)
        target_link_libraries(ot_sdl2 PUBLIC SDL2::SDL2)
    endif()
    target_link_directories(ot_sdl2 PUBLIC ${SDL2_LIBRARY_DIRS})
    target_compile_options(ot_sdl2 PUBLIC ${SDL2_CFLAGS_OTHER})

    ot_enable_lto(ot_sdl2)

    add_executable(oregontrail_sdl2 src/platform/sdl2/main.cpp)
    target_link_libraries(oregontrail_sdl2 PRIVATE ot_core ot_sdl2)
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
set(OT_GL_AVAILABLE FALSE)
if(OT_BUILD_GL)
    if(CMAKE_CROSSCOMPILING)
        set(glfw3_FOUND FALSE)
        message(STATUS
            "GLFW backend not built: cross-compiling without a target GLFW package")
    else()
        find_package(glfw3 QUIET)
    endif()
    if(glfw3_FOUND)
        find_package(OpenGL REQUIRED)
        find_package(Threads REQUIRED)
        find_package(PkgConfig QUIET)

        ot_select_audio_backend()
        ot_input_source_for_video(gl OT_INPUT_SOURCE)

        add_library(ot_gl OBJECT
            src/platform/gl/platform.cpp
            src/platform/video/opengl.cpp
            ${OT_INPUT_SOURCE}
            src/platform/audio/opl_sound.cpp
            src/platform/audio/miniaudio_impl.c
        )
        set_target_properties(ot_gl PROPERTIES EXCLUDE_FROM_ALL TRUE)
        if(WIN32 AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
            # MinGW's LTO intermediate for the miniaudio amalgamation is very
            # large; keep it out of LTO on Windows.
            set_source_files_properties(src/platform/audio/miniaudio_impl.c
                PROPERTIES COMPILE_OPTIONS "-fno-lto")
        endif()
        target_include_directories(ot_gl PUBLIC
            src
            src/lib
            src/lib/opl3
            src/platform/gl
            src/platform/video
            src/platform/input
            src/platform/audio
            ${CMAKE_BINARY_DIR}
            ${CMAKE_CURRENT_SOURCE_DIR}/miniaudio
        )
        target_link_libraries(ot_gl PUBLIC
            OpenGL::GL glfw Threads::Threads ${CMAKE_DL_LIBS} m)
        if(WIN32)
            target_link_libraries(ot_gl PUBLIC winmm)
        endif()
        if(APPLE)
            target_link_libraries(ot_gl PUBLIC
                "-framework AudioToolbox" "-framework AudioUnit"
                "-framework CoreAudio" "-framework CoreFoundation")
        endif()
        ot_enable_lto(ot_gl)

        if(WIN32)
            add_executable(oregontrail_gl src/platform/gl/main.cpp)
            target_link_libraries(oregontrail_gl PRIVATE ot_core ot_gl)
            set_target_properties(oregontrail_gl PROPERTIES EXCLUDE_FROM_ALL TRUE)
            ot_enable_lto(oregontrail_gl)
            ot_enable_upx(oregontrail_gl)
        else()
            add_executable(oregontrail src/platform/gl/main.cpp)
            target_link_libraries(oregontrail PRIVATE ot_core ot_gl)
            ot_enable_lto(oregontrail)
            ot_enable_upx(oregontrail)
            add_custom_target(oregontrail_gl DEPENDS oregontrail)
        endif()
        set(OT_GL_AVAILABLE TRUE)
    else()
        if(WIN32)
            add_custom_target(oregontrail_gl
                COMMAND ${CMAKE_COMMAND} -E echo
                        "GLFW backend not built: GLFW was not found at configure time."
                COMMAND ${CMAKE_COMMAND} -E false
                VERBATIM)
        else()
            add_custom_target(oregontrail
                COMMAND ${CMAKE_COMMAND} -E echo
                        "GLFW backend not built: GLFW was not found at configure time."
                COMMAND ${CMAKE_COMMAND} -E false
                VERBATIM)
            add_custom_target(oregontrail_gl
                COMMAND ${CMAKE_COMMAND} -E echo
                        "GLFW backend not built: GLFW was not found at configure time."
                COMMAND ${CMAKE_COMMAND} -E false
                VERBATIM)
        endif()
    endif()
endif()

if(NOT WIN32)

# Native X11 backend.  Optional: built on request when the X11 development
# libraries are available.
set(OT_X11_AVAILABLE FALSE)
option(OT_BUILD_X11 "Build the native X11 platform backend" ON)
find_package(X11 QUIET)
if(OT_BUILD_X11 AND X11_FOUND)
    ot_select_audio_backend()
    ot_input_source_for_video(x11 OT_INPUT_SOURCE)

    add_library(ot_x11 OBJECT
        src/platform/x11/platform.cpp
        src/platform/video/x11.cpp
        ${OT_INPUT_SOURCE}
        src/platform/audio/opl_sound.cpp
        src/platform/audio/miniaudio_impl.c
    )
    set_target_properties(ot_x11 PROPERTIES EXCLUDE_FROM_ALL TRUE)
    target_include_directories(ot_x11 PUBLIC
        src
        src/lib
        src/lib/opl3
        src/platform/x11
        src/platform/video
        src/platform/input
        src/platform/audio
        ${CMAKE_BINARY_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/miniaudio
    )
    target_link_libraries(ot_x11 PUBLIC X11::X11 Threads::Threads ${CMAKE_DL_LIBS} m)
    if(APPLE)
        target_link_libraries(ot_x11 PUBLIC
            "-framework AudioToolbox" "-framework AudioUnit"
            "-framework CoreAudio" "-framework CoreFoundation")
    endif()
    ot_enable_lto(ot_x11)

    add_executable(oregontrail_x11 src/platform/x11/main.cpp)
    target_link_libraries(oregontrail_x11 PRIVATE ot_core ot_x11)
    set_target_properties(oregontrail_x11 PROPERTIES EXCLUDE_FROM_ALL TRUE)
    ot_enable_lto(oregontrail_x11)
    ot_enable_upx(oregontrail_x11)
    set(OT_X11_AVAILABLE TRUE)
else()
    add_custom_target(oregontrail_x11
        COMMAND ${CMAKE_COMMAND} -E echo
                "X11 backend not built: X11 was not found at configure time."
        COMMAND ${CMAKE_COMMAND} -E false
        VERBATIM)
endif()

# Native macOS backend: Core Audio for sound and Core Graphics for video.
# Optional: built on request on macOS.
set(OT_MACOS_AVAILABLE FALSE)
if(APPLE)
    enable_language(OBJCXX)
    option(OT_BUILD_COREGRAPHICS "Build the macOS Core Graphics backend" ON)
    if(OT_BUILD_COREGRAPHICS)
        find_package(Threads REQUIRED)
        if(NOT OT_AUDIO_BACKEND STREQUAL "auto" AND
           NOT OT_AUDIO_BACKEND STREQUAL "coreaudio")
            message(WARNING
                "Core Graphics requires Core Audio; the build will use Core Audio (OT_AUDIO_BACKEND=${OT_AUDIO_BACKEND} is ignored).")
        endif()
        ot_select_audio_backend(coreaudio)
        ot_input_source_for_video(coregraphics OT_INPUT_SOURCE)

        add_library(ot_coregraphics OBJECT
            src/platform/macos/platform.cpp
            src/platform/video/coregraphics.mm
            ${OT_INPUT_SOURCE}
            src/platform/audio/opl_sound.cpp
            src/platform/audio/miniaudio_impl.c
        )
        set_target_properties(ot_coregraphics PROPERTIES EXCLUDE_FROM_ALL TRUE)
        set_source_files_properties(
            src/platform/video/coregraphics.mm
            src/platform/input/coregraphics.mm
            PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
        target_include_directories(ot_coregraphics PUBLIC
            src
            src/lib
            src/lib/opl3
            src/platform/macos
            src/platform/video
            src/platform/input
            src/platform/audio
            ${CMAKE_BINARY_DIR}
            ${CMAKE_SOURCE_DIR}/miniaudio
        )
        target_link_libraries(ot_coregraphics PUBLIC
            "-framework Cocoa"
            "-framework CoreGraphics"
            "-framework AudioToolbox"
            "-framework AudioUnit"
            "-framework CoreAudio"
            "-framework CoreFoundation"
            Threads::Threads
            m
        )
        ot_enable_lto(ot_coregraphics)

        add_executable(oregontrail_macos src/platform/macos/main.cpp)
        target_link_libraries(oregontrail_macos PRIVATE ot_core ot_coregraphics)
        set_target_properties(oregontrail_macos PROPERTIES EXCLUDE_FROM_ALL TRUE)
        ot_enable_lto(oregontrail_macos)
        ot_enable_upx(oregontrail_macos)
        add_custom_target(oregontrail_coregraphics DEPENDS oregontrail_macos)
        set(OT_MACOS_AVAILABLE TRUE)
    else()
        add_custom_target(oregontrail_macos
            COMMAND ${CMAKE_COMMAND} -E echo
                    "Core Graphics backend disabled at configure time."
            COMMAND ${CMAKE_COMMAND} -E false
            VERBATIM)
        add_custom_target(oregontrail_coregraphics
            COMMAND ${CMAKE_COMMAND} -E echo
                    "Core Graphics backend disabled at configure time."
            COMMAND ${CMAKE_COMMAND} -E false
            VERBATIM)
    endif()
else()
    add_custom_target(oregontrail_macos
        COMMAND ${CMAKE_COMMAND} -E echo
                "Core Graphics backend is macOS-only."
        COMMAND ${CMAKE_COMMAND} -E false
        VERBATIM)
    add_custom_target(oregontrail_coregraphics
        COMMAND ${CMAKE_COMMAND} -E echo
                "Core Graphics backend is macOS-only."
        COMMAND ${CMAKE_COMMAND} -E false
        VERBATIM)
endif()

# BSD native targets use the shared X11 video and input backends.  The
# audio backend is selected per platform by ot_select_audio_backend().
set(OT_PLATFORM_TARGET "")
if(CMAKE_SYSTEM_NAME STREQUAL "FreeBSD" OR CMAKE_SYSTEM_NAME STREQUAL "DragonFly")
    if(TARGET ot_x11)
        add_executable(oregontrail_freebsd src/platform/x11/main.cpp)
        target_link_libraries(oregontrail_freebsd PRIVATE ot_core ot_x11)
        set_target_properties(oregontrail_freebsd PROPERTIES EXCLUDE_FROM_ALL TRUE)
        ot_enable_lto(oregontrail_freebsd)
        ot_enable_upx(oregontrail_freebsd)
        set(OT_PLATFORM_TARGET oregontrail_freebsd)
    else()
        add_custom_target(oregontrail_freebsd
            COMMAND ${CMAKE_COMMAND} -E echo
                    "X11 backend is required for the FreeBSD target."
            COMMAND ${CMAKE_COMMAND} -E false
            VERBATIM)
    endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "OpenBSD")
    if(TARGET ot_x11)
        add_executable(oregontrail_openbsd src/platform/x11/main.cpp)
        target_link_libraries(oregontrail_openbsd PRIVATE ot_core ot_x11)
        set_target_properties(oregontrail_openbsd PROPERTIES EXCLUDE_FROM_ALL TRUE)
        ot_enable_lto(oregontrail_openbsd)
        ot_enable_upx(oregontrail_openbsd)
        set(OT_PLATFORM_TARGET oregontrail_openbsd)
    else()
        add_custom_target(oregontrail_openbsd
            COMMAND ${CMAKE_COMMAND} -E echo
                    "X11 backend is required for the OpenBSD target."
            COMMAND ${CMAKE_COMMAND} -E false
            VERBATIM)
    endif()
elseif(CMAKE_SYSTEM_NAME STREQUAL "NetBSD")
    if(TARGET ot_x11)
        add_executable(oregontrail_netbsd src/platform/x11/main.cpp)
        target_link_libraries(oregontrail_netbsd PRIVATE ot_core ot_x11)
        set_target_properties(oregontrail_netbsd PROPERTIES EXCLUDE_FROM_ALL TRUE)
        ot_enable_lto(oregontrail_netbsd)
        ot_enable_upx(oregontrail_netbsd)
        set(OT_PLATFORM_TARGET oregontrail_netbsd)
    else()
        add_custom_target(oregontrail_netbsd
            COMMAND ${CMAKE_COMMAND} -E echo
                    "X11 backend is required for the NetBSD target."
            COMMAND ${CMAKE_COMMAND} -E false
            VERBATIM)
    endif()
endif()

else() # WIN32

# Native Windows backend: GDI graphics, user32 input, selected audio backend.
option(OT_BUILD_WIN32 "Build the native Windows platform backend" ON)
if(OT_BUILD_WIN32)
    ot_select_audio_backend()

    add_library(ot_win32 OBJECT
        src/platform/win32/platform.cpp
        src/platform/video/gdi.cpp
        src/platform/audio/opl_sound.cpp
        src/platform/audio/miniaudio_impl.c
    )
    if(WIN32 AND CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
        set_source_files_properties(src/platform/audio/miniaudio_impl.c
            PROPERTIES COMPILE_OPTIONS "-fno-lto")
    endif()
    target_include_directories(ot_win32 PUBLIC
        src
        src/lib
        src/lib/opl3
        src/platform/win32
        src/platform/video
        src/platform/audio
        ${CMAKE_BINARY_DIR}
        ${CMAKE_SOURCE_DIR}/miniaudio
    )
    # Constrain the GDI/user32 declarations to the Windows 2000 API surface.
    set_source_files_properties(src/platform/video/gdi.cpp
        PROPERTIES COMPILE_DEFINITIONS "_WIN32_WINNT=0x0500;WINVER=0x0500")
    target_link_libraries(ot_win32 PUBLIC user32 gdi32 m)
    if(OT_AUDIO_SELECTED STREQUAL "winmm")
        target_link_libraries(ot_win32 PUBLIC winmm)
    elseif(OT_AUDIO_SELECTED STREQUAL "wasapi")
        target_link_libraries(ot_win32 PUBLIC ole32 uuid avrt)
    elseif(OT_AUDIO_SELECTED STREQUAL "dsound")
        target_link_libraries(ot_win32 PUBLIC dsound ole32 uuid)
    endif()
    ot_enable_lto(ot_win32)

    add_executable(oregontrail src/platform/win32/main.cpp)
    target_link_libraries(oregontrail PRIVATE ot_core ot_win32)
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
if(WIN32 AND OT_GL_AVAILABLE)
    list(APPEND OT_ALL_BACKEND_TARGETS oregontrail_gl)
endif()
if(OT_SDL2_AVAILABLE)
    list(APPEND OT_ALL_BACKEND_TARGETS oregontrail_sdl2)
endif()
if(OT_X11_AVAILABLE)
    list(APPEND OT_ALL_BACKEND_TARGETS oregontrail_x11)
endif()
if(OT_MACOS_AVAILABLE)
    list(APPEND OT_ALL_BACKEND_TARGETS oregontrail_macos)
endif()
if(OT_PLATFORM_TARGET)
    list(APPEND OT_ALL_BACKEND_TARGETS ${OT_PLATFORM_TARGET})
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
