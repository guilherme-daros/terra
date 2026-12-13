# Third-party dependencies, pinned by hash and built from source so that Linux
# and Windows get the same versions.

include(FetchContent)

FetchContent_Declare(
  lua
  URL https://www.lua.org/ftp/lua-5.4.8.tar.gz
  URL_HASH SHA256=4f18ddae154e793e46eeab727c59ef1c0c0c2b744e7b94219710d76f530629ae
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE)
# The Lua tarball has no CMakeLists, so this only downloads and unpacks it.
FetchContent_MakeAvailable(lua)

file(GLOB lua_sources "${lua_SOURCE_DIR}/src/*.c")
list(REMOVE_ITEM lua_sources "${lua_SOURCE_DIR}/src/lua.c" "${lua_SOURCE_DIR}/src/luac.c")
add_library(lua54 STATIC ${lua_sources})
target_include_directories(lua54 SYSTEM PUBLIC "${lua_SOURCE_DIR}/src")
if(UNIX)
  target_compile_definitions(lua54 PRIVATE LUA_USE_POSIX)
  target_link_libraries(lua54 PUBLIC m)
endif()

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
  raylib
  URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
  URL_HASH SHA256=aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  SYSTEM)
FetchContent_MakeAvailable(raylib)

set(PHYSFS_BUILD_SHARED OFF CACHE BOOL "" FORCE)
set(PHYSFS_BUILD_TEST OFF CACHE BOOL "" FORCE)
set(PHYSFS_BUILD_DOCS OFF CACHE BOOL "" FORCE)
set(PHYSFS_DISABLE_INSTALL ON CACHE BOOL "" FORCE)
set(PHYSFS_TARGETNAME_UNINSTALL physfs_uninstall CACHE STRING "" FORCE)  # raylib has one too
# Mods are folders or zips. Every other archive format is code that would parse
# untrusted files for no reason.
foreach(format 7Z GRP WAD HOG MVL QPAK SLB ISO9660 VDF)
  set(PHYSFS_ARCHIVE_${format} OFF CACHE BOOL "" FORCE)
endforeach()
set(CMAKE_POLICY_VERSION_MINIMUM 3.5)  # PhysFS asks for an older CMake than CMake 4 accepts
FetchContent_Declare(
  physfs
  URL https://github.com/icculus/physfs/archive/refs/tags/release-3.2.0.tar.gz
  URL_HASH SHA256=1991500eaeb8d5325e3a8361847ff3bf8e03ec89252b7915e1f25b3f8ab5d560
  DOWNLOAD_EXTRACT_TIMESTAMP TRUE
  SYSTEM)
FetchContent_MakeAvailable(physfs)
