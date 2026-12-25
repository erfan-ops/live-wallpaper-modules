cmake_minimum_required(VERSION 3.30)

set(VCPKG_TARGET_TRIPLET x64-windows-static CACHE STRING "")
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(AsciiEyeModule LANGUAGES CXX C)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(SHADER_FILES
    ${CMAKE_SOURCE_DIR}/shaders/quad.vert
    ${CMAKE_SOURCE_DIR}/shaders/eye.frag
    ${CMAKE_SOURCE_DIR}/shaders/ascii.frag
    ${CMAKE_SOURCE_DIR}/shaders/ascii_target.frag
    ${CMAKE_SOURCE_DIR}/shaders/ascii_template.frag
    ${CMAKE_SOURCE_DIR}/shaders/ascii_select.frag
    ${CMAKE_SOURCE_DIR}/shaders/bloom_bright.frag
    ${CMAKE_SOURCE_DIR}/shaders/bloom_downsample.frag
    ${CMAKE_SOURCE_DIR}/shaders/bloom_blur.frag
    ${CMAKE_SOURCE_DIR}/shaders/bloom_composite.frag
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
    DEPENDS ${SHADER_FILES} ${CMAKE_SOURCE_DIR}/cmake/embed_shaders.cmake
    COMMENT "Embedding GLSL shaders into header"
)

add_custom_target(generate_shaders DEPENDS ${GENERATED_SHADER_HEADER})

set(GENERATED_RESOURCE_HEADER
    ${CMAKE_BINARY_DIR}/generated/glyph_atlas_data.hpp
)

add_custom_command(
    OUTPUT ${GENERATED_RESOURCE_HEADER}
    COMMAND ${CMAKE_COMMAND}
        -DPNG_FILE=${CMAKE_SOURCE_DIR}/resource/glyph_atlas.png
        -DJSON_FILE=${CMAKE_SOURCE_DIR}/resource/glyph_atlas.json
        -DOUTPUT_FILE=${GENERATED_RESOURCE_HEADER}
        -P ${CMAKE_SOURCE_DIR}/cmake/embed_resources.cmake
    DEPENDS
        ${CMAKE_SOURCE_DIR}/resource/glyph_atlas.png
        ${CMAKE_SOURCE_DIR}/resource/glyph_atlas.json
        ${CMAKE_SOURCE_DIR}/cmake/embed_resources.cmake
    COMMENT "Embedding glyph atlas resources into header"
)

add_custom_target(generate_resources DEPENDS ${GENERATED_RESOURCE_HEADER})

set(APP_SOURCES
    src/module.cpp
    src/settings.cpp
    src/shader_utils.cpp
    src/application.cpp
    src/renderer.cpp
    src/ascii_renderer.cpp
    src/bloom_renderer.cpp
    src/glyph_atlas.cpp
    src/raii.cpp
    src/stb_image.cpp
    include/glad/glad.c
)

add_library(module SHARED ${APP_SOURCES})

set_target_properties(module PROPERTIES
    OUTPUT_NAME "module"
    PREFIX ""
    SUFFIX ".dll"
)

add_dependencies(module generate_shaders generate_resources)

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
        GLFW_INCLUDE_NONE
    )

    target_compile_options(module PRIVATE
        /W3
        /permissive-
        /MP
        $<$<CONFIG:Release>:
            /O2
            /Oi
            /Ot
            /GT
            /fp:fast
            /arch:AVX2
            /GL
            /DNDEBUG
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

    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "$<IF:$<CONFIG:Debug>,${CMAKE_SOURCE_DIR}/vcpkg_installed/x64-windows/debug/bin/glfw3.dll,${CMAKE_SOURCE_DIR}/vcpkg_installed/x64-windows/bin/glfw3.dll>"
        $<TARGET_FILE_DIR:module>
)
