cmake_minimum_required(VERSION 3.30)

set(VCPKG_TARGET_TRIPLET x64-windows-static CACHE STRING "")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(icons LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_INTERPROCEDURAL_OPTIMIZATION_RELEASE ON)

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

set(APP_SOURCES
    src/main.cpp
)

add_executable(module ${APP_SOURCES})

target_include_directories(module PRIVATE
    ${CMAKE_SOURCE_DIR}/src
    "C:\\Program Files\\Microsoft Visual Studio\\2022\\Enterprise\\VC\\Tools\\MSVC\\14.44.35207\\atlmfc\\include"
)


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
