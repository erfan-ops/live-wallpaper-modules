cmake_minimum_required(VERSION 3.28)
project(WebWallpaperModule LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# --------------------------------------------------------------------------
# MSVC runtime — static CRT (matching video / delaunay-flow modules)
# --------------------------------------------------------------------------
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# --------------------------------------------------------------------------
# Compiler flags (matching video module conventions)
# --------------------------------------------------------------------------
add_compile_options(/W3 /sdl /permissive- /MP /Oi /Ot)

# --------------------------------------------------------------------------
# Sources
# --------------------------------------------------------------------------
file(GLOB_RECURSE SOURCES src/*.cpp)

# --------------------------------------------------------------------------
# DLL target  →  module.dll
# --------------------------------------------------------------------------
add_library(module SHARED ${SOURCES})

set_target_properties(module PROPERTIES
    OUTPUT_NAME "module"
    PREFIX      ""
    SUFFIX      ".dll"
)

target_include_directories(module PRIVATE include/)

# --------------------------------------------------------------------------
# WebView2 SDK  (vcpkg — provides unofficial::webview2::webview2)
# --------------------------------------------------------------------------
find_package(unofficial-webview2 CONFIG REQUIRED)
target_link_libraries(module PRIVATE
    unofficial::webview2::webview2
    ole32.lib
    shlwapi.lib
    version.lib
)

# --------------------------------------------------------------------------
# Post-build — copy resource files next to module.dll
# --------------------------------------------------------------------------
add_custom_command(TARGET module POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        "${CMAKE_SOURCE_DIR}/resource/module.json"
        "${CMAKE_SOURCE_DIR}/resource/schema.json"
        "${CMAKE_SOURCE_DIR}/resource/settings.json"
        "${CMAKE_SOURCE_DIR}/resource/preview.png"
        "$<TARGET_FILE_DIR:module>"
    COMMAND_EXPAND_LISTS
)

# --------------------------------------------------------------------------
# Post-build — copy runtime DLLs (e.g. WebView2Loader.dll from vcpkg)
# --------------------------------------------------------------------------
add_custom_command(TARGET module POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        $<TARGET_RUNTIME_DLLS:module>
        $<TARGET_FILE_DIR:module>
    COMMAND_EXPAND_LISTS
)
