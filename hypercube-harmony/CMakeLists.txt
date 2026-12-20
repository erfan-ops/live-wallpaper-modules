cmake_minimum_required(VERSION 3.30)

set(VCPKG_TARGET_TRIPLET x64-windows-static CACHE STRING "")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(Delaunay-Flow-Module LANGUAGES CXX C)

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
    src/application.cpp
    src/background.cpp
    src/module.cpp
    src/projection.cpp
    src/raii.cpp
    src/rendering.cpp
    src/rotation.cpp
    src/settings.cpp
)

set(EXTRA_FILES
    resource/settings.json
    resource/module.json
    resource/schema.json
    resource/preview.jpg
)

add_library(module SHARED ${APP_SOURCES})

set_target_properties(module PROPERTIES
    OUTPUT_NAME "module"
    PREFIX ""
    SUFFIX ".dll"
)

target_include_directories(module PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/headers
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_BINARY_DIR}/generated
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

find_package(OpenGL REQUIRED)

set(glfw3_DIR "${CMAKE_SOURCE_DIR}/vcpkg_installed/x64-windows/share/glfw3")
find_package(glfw3 CONFIG REQUIRED)

target_link_libraries(module PRIVATE
    OpenGL::GL
    glfw
)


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
        ${CMAKE_SOURCE_DIR}/resource/preview.jpg
        $<TARGET_FILE_DIR:module>/preview.jpg
)

add_custom_command(TARGET module POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    $<TARGET_RUNTIME_DLLS:module>
    $<TARGET_FILE_DIR:module>
    COMMAND_EXPAND_LISTS
)
