cmake_minimum_required(VERSION 4.0)
project(slight)

include(FetchContent)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(SDLSHADERCROSS_VENDORED ON)
set(SDLSHADERCROSS_DXC OFF)

find_package(Vulkan REQUIRED COMPONENTS glslc)


FetchContent_Declare(
  SDL3
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG main
  OVERRIDE_FIND_PACKAGE
)

FetchContent_Declare(
  SDL_shadercross
  GIT_REPOSITORY https://github.com/libsdl-org/SDL_shadercross.git
  GIT_TAG main
)

FetchContent_MakeAvailable(SDL3 SDL_shadercross)


add_custom_command(
    OUTPUT "${CMAKE_BINARY_DIR}/main.vert.spv"
    COMMAND Vulkan::glslc -fshader-stage=vertex
      "${CMAKE_SOURCE_DIR}/shaders/main.vert"
      -o "${CMAKE_BINARY_DIR}/main.vert.spv"
    DEPENDS "shaders/main.vert"
)

add_custom_command(
    OUTPUT "${CMAKE_BINARY_DIR}/main.frag.spv"
    COMMAND Vulkan::glslc -fshader-stage=fragment
      "${CMAKE_SOURCE_DIR}/shaders/main.frag"
      -o "${CMAKE_BINARY_DIR}/main.frag.spv"
    DEPENDS "shaders/main.frag"
)


add_executable(slight
  src/main.c
)

target_link_libraries(slight PRIVATE
  SDL3::SDL3
  SDL3_shadercross::SDL3_shadercross
)

add_custom_target(shaders DEPENDS
  "${CMAKE_BINARY_DIR}/main.vert.spv"
  "${CMAKE_BINARY_DIR}/main.frag.spv"
)

add_dependencies(slight shaders)
