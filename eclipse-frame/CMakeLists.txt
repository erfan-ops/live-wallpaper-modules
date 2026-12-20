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

set(SHADER_FILES
    ${CMAKE_SOURCE_DIR}/shaders/main.vert
    ${CMAKE_SOURCE_DIR}/shaders/main.frag
    ${CMAKE_SOURCE_DIR}/shaders/bginit.vert
    ${CMAKE_SOURCE_DIR}/shaders/bginit.frag
    ${CMAKE_SOURCE_DIR}/shaders/bg.vert
    ${CMAKE_SOURCE_DIR}/shaders/bg.frag
)

set(GENERATED_SHADER_HEADER
    ${CMAKE_BINARY_DIR}/generated/shaders.hpp
)

string(REPLACE ";" "|" SHADER_FILES_ARG "${SHADER_FILES}")

add_custom_command(
    OUTPUT ${GENERATED_SHADER_HEADER}
    COMMAND ${CMAKE_COMMAND}
        -DINPUT_FILES="${SHADER_FILES_ARG}"
        -DOUTPUT_FILE=${GENERATED_SHADER_HEADER}
        -P ${CMAKE_SOURCE_DIR}/cmake/embed_shaders.cmake
    DEPENDS ${SHADER_FILES}
    COMMENT "Embedding GLSL shaders into header"
)

add_custom_target(generate_shaders DEPENDS ${GENERATED_SHADER_HEADER})

set(APP_SOURCES
    src/module.cpp
    src/settings.cpp
    src/star.cpp
    src/shader_utils.cpp
    src/application.cpp
    src/renderer.cpp
    src/star_system.cpp
    src/raii.cpp
    include/glad/glad.c
)

set(EXTRA_FILES
    resource/settings.json
    resource/module.json
    resource/preview.png
    shaders/vertex.glsl
    shaders/fragment.glsl
)

add_library(module SHARED ${APP_SOURCES})

set_target_properties(module PROPERTIES
    OUTPUT_NAME "module"
    PREFIX ""
    SUFFIX ".dll"
)

add_dependencies(module generate_shaders)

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
        ${CMAKE_SOURCE_DIR}/resource/preview.png
        $<TARGET_FILE_DIR:module>/preview.png
)

add_custom_command(TARGET module POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
    $<TARGET_RUNTIME_DLLS:module>
    $<TARGET_FILE_DIR:module>
    COMMAND_EXPAND_LISTS
)
