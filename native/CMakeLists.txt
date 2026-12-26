# Ridge Racer, the native port. native/build.sh wraps configure and build.
#
#   rrconvert      the disc converter, a tool of the machine that builds
#   gen/rr_data.c  the game's tables, lifted from the user's BOOT.BIN
#   rrdata         rrdata.bin, the user's disc converted once
#   ridgeracer     the game
cmake_minimum_required(VERSION 3.20)
project(RidgeRacer C)

if(IOS)
    enable_language(OBJC)
    set(def_render metal)
    set(def_host ios)
elseif(ANDROID)
    set(def_render vulkan)
    set(def_host android)
elseif(APPLE)
    enable_language(OBJC)
    set(def_render metal)
    set(def_host macos)
elseif(WIN32)
    enable_language(RC)
    set(def_render d3d)
    set(def_host windows)
else()
    set(def_render vulkan)
    set(def_host linux)
endif()

get_filename_component(RR_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
set(RR_RENDER ${def_render} CACHE STRING "renderer: metal, vulkan, d3d or null")
set_property(CACHE RR_RENDER PROPERTY STRINGS metal vulkan d3d null)
set(RR_HOST ${def_host} CACHE STRING "window, sound and input: ${def_host} or null")
set(RR_ISO "${RR_ROOT}/references/Ridge Racer (USA) (En,Fr,De,Es,It).iso" CACHE FILEPATH "the user's disc")
set(RR_BOOT "${RR_ROOT}/orig/us/BOOT.BIN" CACHE FILEPATH "the program on that disc")
set(RR_DATAFILE "" CACHE FILEPATH "an rrdata.bin made before, used in place of converting the disc")
set(RR_HOST_CC cc CACHE STRING "C compiler of the building machine, for rrconvert in a cross build")
option(RR_NO_MEDIA "leave music and movies out of rrdata.bin" OFF)
option(RR_ALLOW_MISSING "build while parts of the game are still missing (liftdata.py --allow-missing)" OFF)
set(RR_TABLES_DIR "" CACHE PATH "what tools/liftdata.py --tables made: the game's tables come from rrdata.bin (the builder)")
set(RR_SDL3_DIR "" CACHE PATH "SDL 3 with include/ and lib/libSDL3.a; empty: the system's")

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
# The game's arithmetic is the original's: nothing here may let the compiler change a result.
set(CMAKE_C_FLAGS_RELEASE "-O2 -g")
set(CMAKE_OBJC_FLAGS_RELEASE "-O2 -g")
set(CMAKE_C_STANDARD 17)
set(CMAKE_C_EXTENSIONS ON)
set(CMAKE_OBJC_STANDARD 17)
set(CMAKE_OBJC_EXTENSIONS ON)
# A plain char has a sign, as on the PSP, on x86 and on a Mac: on Linux and Android for ARM it would have none.
set(RR_FLAGS -Wall -Wno-unused-function -ffp-contract=off -fno-strict-aliasing -fsigned-char)
if(CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64|amd64)$" AND NOT CMAKE_OSX_ARCHITECTURES)
    list(APPEND RR_FLAGS -march=x86-64-v2)
endif()
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# ---- the converter -------------------------------------------------------------------------------
file(GLOB convert_src CONFIGURE_DEPENDS convert/*.c)
file(GLOB_RECURSE headers CONFIGURE_DEPENDS include/*.h platform/*.h convert/*.h)
set(convert_all ${convert_src} "${CMAKE_CURRENT_SOURCE_DIR}/platform/audio/flac.c")
set(convert_inc include platform convert)
if(CMAKE_CROSSCOMPILING)
    set(rrconvert "${CMAKE_BINARY_DIR}/host-tools/rrconvert")
    file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/host-tools")
    add_custom_command(OUTPUT "${rrconvert}"
        COMMAND ${RR_HOST_CC} -std=gnu17 -O2 -g -Wall -Wno-unused-function -ffp-contract=off -fno-strict-aliasing
                -fsigned-char -I include -I platform -I convert ${convert_all} -o "${rrconvert}" -lm -lpthread
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        DEPENDS ${convert_all} ${headers} COMMENT "Building rrconvert for this machine" VERBATIM)
    add_custom_target(rrconvert DEPENDS "${rrconvert}")
else()
    add_executable(rrconvert EXCLUDE_FROM_ALL ${convert_all})
    target_include_directories(rrconvert PRIVATE ${convert_inc})
    target_compile_options(rrconvert PRIVATE ${RR_FLAGS})
    if(NOT WIN32)
        target_link_libraries(rrconvert PRIVATE m)
    endif()
    find_package(Threads REQUIRED)
    target_link_libraries(rrconvert PRIVATE Threads::Threads)
    set(rrconvert "$<TARGET_FILE:rrconvert>")
endif()

# ---- rrdata.bin ----------------------------------------------------------------------------------
set(rrdata "${CMAKE_BINARY_DIR}/rrdata.bin")
if(RR_DATAFILE)
    add_custom_command(OUTPUT "${rrdata}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${RR_DATAFILE}" "${rrdata}"
        COMMAND ${CMAKE_COMMAND} -E touch "${rrdata}"
        DEPENDS "${RR_DATAFILE}" COMMENT "Taking rrdata.bin from ${RR_DATAFILE}" VERBATIM)
else()
    set(no_media "")
    if(RR_NO_MEDIA)
        set(no_media --no-media)
    endif()
    add_custom_command(OUTPUT "${rrdata}"
        COMMAND "${rrconvert}" "${RR_ISO}" "${rrdata}" ${no_media}
        DEPENDS rrconvert "${rrconvert}" "${RR_ISO}" COMMENT "Converting the disc" VERBATIM USES_TERMINAL)
endif()
add_custom_target(rrdata DEPENDS "${rrdata}")

# ---- the lifted tables ---------------------------------------------------------------------------
file(GLOB_RECURSE game_src CONFIGURE_DEPENDS src/*.c)
file(GLOB_RECURSE game_headers CONFIGURE_DEPENDS include/*.h src/*.h)
if(RR_TABLES_DIR)
    set(rr_data "${RR_TABLES_DIR}/rr_tables.c" "${RR_TABLES_DIR}/rr_tables_store.c")
else()
find_package(Python3 REQUIRED COMPONENTS Interpreter)
set(rr_data "${CMAKE_BINARY_DIR}/gen/rr_data.c")
set(allow_missing "")
if(RR_ALLOW_MISSING)
    set(allow_missing --allow-missing)
endif()
add_custom_command(OUTPUT "${rr_data}"
    COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_BINARY_DIR}/gen"
    # (layout32.sh makes the small headers that liftdata.py compiles with)
    COMMAND sh tools/layout32.sh include/rr/rr_types.h
    COMMAND Python3::Interpreter tools/liftdata.py "${RR_BOOT}" "${rr_data}" ${allow_missing}
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    DEPENDS "${RR_BOOT}" tools/liftdata.py tools/layout32.sh ${game_src} ${game_headers}
    COMMENT "Lifting the game's tables" VERBATIM)
endif()

# ---- the game ------------------------------------------------------------------------------------
file(GLOB platform_src CONFIGURE_DEPENDS platform/gfx/*.c platform/audio/*.c platform/movie/*.c platform/os/*.c
     platform/render/${RR_RENDER}/*.c platform/render/${RR_RENDER}/*.m)
if(WIN32)
    set(host_src platform/host/win32/host_win32.c)
else()
    set(host_src platform/host/posix/host_posix.c)
endif()
if(RR_HOST STREQUAL "null")
    list(APPEND host_src platform/host/null/host_null.c)
elseif(RR_HOST STREQUAL "macos")
    list(APPEND host_src platform/host/macos/host_macos.m platform/host/apple/apple_pads.m)
elseif(RR_HOST STREQUAL "ios")
    list(APPEND host_src platform/host/ios/host_ios.m platform/host/ios/near_ios.m platform/host/ios/direct_ios.m
         platform/host/near/near.c platform/host/apple/apple_pads.m)
elseif(RR_HOST STREQUAL "android")
    list(APPEND host_src platform/host/android/host_android.c platform/host/android/near_android.c platform/host/near/near.c)
elseif(RR_HOST STREQUAL "windows")
    list(APPEND host_src platform/host/windows/host_windows.c platform/host/sdl/sdl_pads.c)
elseif(RR_HOST STREQUAL "linux")
    list(APPEND host_src platform/host/linux/host_linux.c platform/host/sdl/sdl_pads.c)
else()
    message(FATAL_ERROR "RR_HOST is ${RR_HOST}: ${def_host} or null")
endif()
if(WIN32)
    list(APPEND host_src platform/host/windows/game.rc)
    set_source_files_properties(platform/host/windows/game.rc PROPERTIES
        INCLUDE_DIRECTORIES "${CMAKE_CURRENT_SOURCE_DIR}/platform/host/windows;${CMAKE_CURRENT_SOURCE_DIR}/icon"
        OBJECT_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/platform/host/windows/game.manifest;${CMAKE_CURRENT_SOURCE_DIR}/icon/windows.ico")
endif()

if(ANDROID)
    add_library(ridgeracer SHARED)       # loaded by the app's activity
else()
    add_executable(ridgeracer)
endif()
target_sources(ridgeracer PRIVATE ${game_src} ${platform_src} ${host_src} ${rr_data})
target_include_directories(ridgeracer PRIVATE include platform)
if(RR_TABLES_DIR)
    target_compile_definitions(ridgeracer PRIVATE RR_TABLES_DATA=1)
endif()
target_compile_options(ridgeracer PRIVATE
    "$<$<COMPILE_LANGUAGE:C,OBJC>:${RR_FLAGS}>" "$<$<COMPILE_LANGUAGE:OBJC>:-fobjc-arc>")

if(RR_HOST STREQUAL "linux" OR RR_HOST STREQUAL "windows" OR (RR_RENDER STREQUAL "vulkan" AND NOT APPLE AND NOT ANDROID))
    if(RR_SDL3_DIR)
        target_include_directories(ridgeracer SYSTEM PRIVATE "${RR_SDL3_DIR}/include")
        target_link_libraries(ridgeracer PRIVATE "${RR_SDL3_DIR}/lib/libSDL3.a")
    else()
        find_package(SDL3 REQUIRED)
        target_link_libraries(ridgeracer PRIVATE SDL3::SDL3)
    endif()
endif()
if(RR_RENDER STREQUAL "vulkan" AND NOT ANDROID)
    find_package(Vulkan REQUIRED)
    target_link_libraries(ridgeracer PRIVATE Vulkan::Vulkan)
endif()

if(IOS)
    set_target_properties(ridgeracer PROPERTIES MACOSX_BUNDLE OFF)   # ios/build.sh puts the app together
    foreach(f Foundation UIKit AVFoundation AudioToolbox CoreBluetooth CoreGraphics CoreHaptics GameController Network
              QuartzCore Metal)
        target_link_libraries(ridgeracer PRIVATE "-framework ${f}")
    endforeach()
    target_link_libraries(ridgeracer PRIVATE objc)
elseif(ANDROID)
    target_link_libraries(ridgeracer PRIVATE android vulkan aaudio log m)
    target_link_options(ridgeracer PRIVATE -Wl,-z,max-page-size=16384)
elseif(APPLE)
    foreach(f Cocoa AudioToolbox CoreAudio CoreHaptics GameController QuartzCore Metal)
        target_link_libraries(ridgeracer PRIVATE "-framework ${f}")
    endforeach()
elseif(WIN32)
    # Direct3D and DXGI are loaded at run time: the program starts on a Windows without D3D 12
    target_link_libraries(ridgeracer PRIVATE ws2_32 gdi32 user32 shell32 ole32 uuid kernel32 winmm imm32 oleaut32
                          version advapi32 setupapi)
    target_link_options(ridgeracer PRIVATE -static -mwindows)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(ridgeracer PRIVATE Threads::Threads ${CMAKE_DL_LIBS} m rt)
    target_link_options(ridgeracer PRIVATE -static-libgcc)
    configure_file(icon/linux.png "${CMAKE_BINARY_DIR}/icon.png" COPYONLY)     # the window's, beside the game
endif()
