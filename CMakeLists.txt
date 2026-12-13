cmake_minimum_required(VERSION 3.25)
project(terra LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(TERRA_DEV "Read Lua scripts from disk instead of packing them into the binary" OFF)

if(MSVC)
  # Lua raises errors with longjmp, which MSVC runs as an unwind. /EHsc tells the
  # compiler that extern "C" functions never throw, so it omits what that unwind
  # needs and the program aborts on the first Lua error.
  string(REPLACE "/EHsc" "/EHs" CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS}")
endif()

# A packaged game should run on a machine that has no compiler runtimes.
set(CMAKE_POLICY_DEFAULT_CMP0091 NEW)  # also inside the dependencies
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
option(TERRA_WINDOWED "Windows: do not open a console beside the game" OFF)

include(cmake/deps.cmake)
include(cmake/assets.cmake)

# luakit is header-only. Its own CMakeLists looks for an installed Lua, which we
# do not want, so only its include directory and embed helper are used.
set(LUAKIT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/native/external/luakit/lib")
include("${LUAKIT_DIR}/cmake/luakit-embed.cmake")

add_executable(terra host/main.cpp host/api.cpp host/engine.cpp host/gfx.cpp host/input.cpp host/testing.cpp
  host/world.cpp host/audio.cpp host/effects.cpp host/fonts.cpp
  host/postfx.cpp host/mods.cpp)
target_include_directories(terra SYSTEM PRIVATE "${LUAKIT_DIR}")
target_link_libraries(terra PRIVATE lua54 raylib physfs-static)
target_include_directories(terra SYSTEM PRIVATE "${physfs_SOURCE_DIR}/src")

if(MSVC)
  target_compile_options(terra PRIVATE /W4 /Zi)
  target_link_options(terra PRIVATE /DEBUG)  # symbols for crash reports
else()
  target_compile_options(terra PRIVATE -Wall -Wextra)
endif()

if(TERRA_DEV)
  set(embed_mode file)
else()
  set(embed_mode source)
endif()
luakit_embed_dir(TARGET terra SOURCE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/game" NAMESPACE game MODE ${embed_mode})

foreach(shader copy bloom chromatic crt)
  terra_embed(terra ${shader}_fs "${CMAKE_CURRENT_SOURCE_DIR}/assets/shaders/${shader}.fs")
endforeach()
terra_embed(terra font_regular_ttf "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/JetBrainsMonoNerdFont-Regular.ttf")
terra_embed(terra font_bold_ttf "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts/JetBrainsMonoNerdFont-Bold.ttf")

# Sample mods sit beside the executable, where the game looks for them.
add_custom_command(
  TARGET terra
  POST_BUILD
  COMMAND "${CMAKE_COMMAND}" -E copy_directory "${CMAKE_CURRENT_SOURCE_DIR}/mods" "$<TARGET_FILE_DIR:terra>/mods")

if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
  target_link_options(terra PRIVATE -static-libstdc++ -static-libgcc)
endif()
if(MSVC AND TERRA_WINDOWED)
  set_target_properties(terra PROPERTIES WIN32_EXECUTABLE ON)
  target_link_options(terra PRIVATE /ENTRY:mainCRTStartup)
endif()

include(cmake/package.cmake)

enable_testing()
# The committed type definitions must match the bindings.
add_test(NAME defs COMMAND "${CMAKE_COMMAND}" "-DTERRA=$<TARGET_FILE:terra>" "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}"
         "-DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/defs" -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/check-defs.cmake")
add_test(
  NAME make-test-mods
  COMMAND "${CMAKE_COMMAND}" "-DSOURCE=${CMAKE_CURRENT_SOURCE_DIR}" "-DOUTPUT=${CMAKE_CURRENT_BINARY_DIR}/test-mods" -P
          "${CMAKE_CURRENT_SOURCE_DIR}/cmake/test-mods.cmake")
set_tests_properties(make-test-mods PROPERTIES FIXTURES_SETUP test-mods)
# Scripted tests run without a window, so they work on CI machines.
file(GLOB tests CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/tests/*.lua")
# render.lua needs a window; package.lua runs against an installed copy.
list(FILTER tests EXCLUDE REGEX "/(render|package)\\.lua$")
foreach(test IN LISTS tests)
  get_filename_component(name "${test}" NAME_WE)
  if(name STREQUAL "mods")
    add_test(NAME ${name} COMMAND terra --mods "${CMAKE_CURRENT_BINARY_DIR}/test-mods" --test "${test}")
    set_tests_properties(${name} PROPERTIES FIXTURES_REQUIRED test-mods)
  elseif(name STREQUAL "reload")
    add_test(NAME ${name} COMMAND terra --dev --mods "${CMAKE_CURRENT_BINARY_DIR}/test-mods-live" --test "${test}")
    set_tests_properties(
      ${name} PROPERTIES FIXTURES_REQUIRED test-mods ENVIRONMENT "TERRA_LIVE=${CMAKE_CURRENT_BINARY_DIR}/test-mods-live/live")
  else()
    add_test(NAME ${name} COMMAND terra --mods none --test "${test}")
  endif()
endforeach()
