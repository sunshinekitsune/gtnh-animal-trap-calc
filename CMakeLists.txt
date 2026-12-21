cmake_minimum_required(VERSION 3.25)

project(gtnh_animal_trap_calc LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Always generate build/compile_commands.json for clangd
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_executable(${PROJECT_NAME}
  src/main.cpp
  src/grid.cpp
  src/serialize.cpp
  src/solver.cpp
  src/ui.cpp
)

target_include_directories(${PROJECT_NAME} PRIVATE
  "${CMAKE_CURRENT_SOURCE_DIR}/src"
)

if(MSVC)
  target_compile_options(${PROJECT_NAME} PRIVATE /W4)
else()
  target_compile_options(${PROJECT_NAME} PRIVATE
    -Wall
    -Wextra
    -Wpedantic
    -Wshadow
    -Wconversion
  )
endif()

include(FetchContent)
set(RAYLIB_VERSION 6.2)
set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  raylib
  GIT_REPOSITORY https://github.com/raysan5/raylib.git
  GIT_TAG "${RAYLIB_VERSION}"
  GIT_SHALLOW TRUE
  SYSTEM
  FIND_PACKAGE_ARGS
)
FetchContent_MakeAvailable(raylib)

# Suppress Clang warning in raylib's raudio
if(TARGET raylib)
  get_target_property(_raylib_imported raylib IMPORTED)
  if(NOT _raylib_imported)
    target_compile_options(raylib PRIVATE
      $<$<C_COMPILER_ID:Clang,AppleClang>:-Wno-tautological-compare>
    )
  endif()
endif()

target_link_libraries(${PROJECT_NAME} PRIVATE raylib)

if(APPLE)
  target_link_libraries(${PROJECT_NAME} PRIVATE
    "-framework IOKit"
    "-framework Cocoa"
    "-framework OpenGL"
  )
endif()
