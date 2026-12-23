cmake_minimum_required(VERSION 3.28)

project(VideoModule
    VERSION 1.0
    LANGUAGES CXX
)


# --------------------------------------------------
# Configuration
# --------------------------------------------------

set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)


# --------------------------------------------------
# Compiler options
# --------------------------------------------------

add_compile_options(
    /W3
    /sdl
    /permissive-
    /fp:fast
    /arch:AVX2
    /Oi
    /Ot
    /GT
    /GL
    /MP
)


# --------------------------------------------------
# Source files
# --------------------------------------------------

file(GLOB_RECURSE MODULE_SOURCES
    CONFIGURE_DEPENDS
    ${CMAKE_SOURCE_DIR}/src/*.cpp
)


add_library(module SHARED
    ${MODULE_SOURCES}

    resource/settings.json
    resource/schema.json
    resource/module.json
    resource/preview.png
)


# --------------------------------------------------
# Include directories
# --------------------------------------------------

target_include_directories(module PRIVATE
    ${CMAKE_SOURCE_DIR}/include
)


# --------------------------------------------------
# Link libraries
# --------------------------------------------------

target_link_libraries(module PRIVATE

    # FFmpeg
    ${CMAKE_SOURCE_DIR}/lib/avcodec.lib
    ${CMAKE_SOURCE_DIR}/lib/avformat.lib
    ${CMAKE_SOURCE_DIR}/lib/avutil.lib
    ${CMAKE_SOURCE_DIR}/lib/swscale.lib
    ${CMAKE_SOURCE_DIR}/lib/swresample.lib

    # Direct3D 11
    d3d11.lib
    dxgi.lib
    dxguid.lib
    d3dcompiler.lib

    # Windows Multimedia
    ole32.lib
)


# --------------------------------------------------
# DLL naming
# --------------------------------------------------

set_target_properties(module PROPERTIES
    OUTPUT_NAME "module"
    PREFIX ""
    SUFFIX ".dll"
)


# --------------------------------------------------
# MSVC configuration
# --------------------------------------------------

if(MSVC)

    target_compile_definitions(module PRIVATE
        _UNICODE
        UNICODE
        NOMINMAX
    )


    target_compile_options(module PRIVATE

        $<$<CONFIG:Release>:
            /O2
            /Ot
            /fp:fast
            /DNDEBUG
            /GL
        >

        $<$<CONFIG:Debug>:
            /Od
            /RTC1
            /D_DEBUG
            /Zi
        >
    )


    target_link_options(module PRIVATE

        $<$<CONFIG:Release>:
            /LTCG
            /OPT:REF
            /OPT:ICF
            /INCREMENTAL:NO
            /RELEASE
        >

        $<$<CONFIG:Debug>:
            /DEBUG
            /INCREMENTAL
        >
    )

endif()


# --------------------------------------------------
# Copy module resources
# --------------------------------------------------

add_custom_command(TARGET module POST_BUILD

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/resource/module.json
        $<TARGET_FILE_DIR:module>/module.json


    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/resource/schema.json
        $<TARGET_FILE_DIR:module>/schema.json


    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/resource/settings.json
        $<TARGET_FILE_DIR:module>/settings.json


    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/resource/preview.png
        $<TARGET_FILE_DIR:module>/preview.png
)


# --------------------------------------------------
# Copy FFmpeg runtime DLLs
# --------------------------------------------------

add_custom_command(TARGET module POST_BUILD

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/bin/avcodec-63.dll
        $<TARGET_FILE_DIR:module>/

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/bin/avformat-63.dll
        $<TARGET_FILE_DIR:module>/

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/bin/avutil-61.dll
        $<TARGET_FILE_DIR:module>/

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/bin/swresample-7.dll
        $<TARGET_FILE_DIR:module>/

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/bin/swscale-10.dll
        $<TARGET_FILE_DIR:module>/

    COMMAND_EXPAND_LISTS
)


