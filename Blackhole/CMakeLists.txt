cmake_minimum_required(VERSION 3.15)

project(module LANGUAGES CXX)

set(BLACKHOLE_LIB_DIR "${CMAKE_SOURCE_DIR}/lib")

file(GLOB SRC_FILES
  "${PROJECT_SOURCE_DIR}/src/*.h"
  "${PROJECT_SOURCE_DIR}/src/*.cpp"
  "${PROJECT_SOURCE_DIR}/src/*.c"
  "${PROJECT_SOURCE_DIR}/src/*.cc"
  "${PROJECT_SOURCE_DIR}/src/*.hpp")

file(GLOB SHADER_FILES
  "${CMAKE_SOURCE_DIR}/shader/*.glsl"
  "${CMAKE_SOURCE_DIR}/shader/*.vert"
  "${CMAKE_SOURCE_DIR}/shader/*.frag"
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

add_library(${CMAKE_PROJECT_NAME} SHARED ${SRC_FILES})

add_dependencies(${CMAKE_PROJECT_NAME} generate_shaders)

target_include_directories(${CMAKE_PROJECT_NAME} PRIVATE
    ${CMAKE_SOURCE_DIR}/include
    ${CMAKE_SOURCE_DIR}/headers
    ${CMAKE_SOURCE_DIR}/src
    ${CMAKE_BINARY_DIR}/generated
)

target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE
    opengl32
    "${BLACKHOLE_LIB_DIR}/glew32.lib"
    "${BLACKHOLE_LIB_DIR}/glfw3_mt.lib"
)

target_compile_features(${CMAKE_PROJECT_NAME} PRIVATE cxx_std_17)

# Statically link the Visual C++ runtime so users don't need vc_redist
set_property(TARGET ${CMAKE_PROJECT_NAME} PROPERTY
    MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

add_custom_command(
  TARGET ${CMAKE_PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy
          "${BLACKHOLE_LIB_DIR}/glew32.dll"
          "$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>")

add_custom_command(
  TARGET ${CMAKE_PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/assets"
          "$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>/assets")

add_custom_command(
  TARGET ${CMAKE_PROJECT_NAME}
  POST_BUILD
  COMMAND ${CMAKE_COMMAND} -E copy_directory "${PROJECT_SOURCE_DIR}/resource/"
          "$<TARGET_FILE_DIR:${CMAKE_PROJECT_NAME}>")
