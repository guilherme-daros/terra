# What a player gets: `cmake --install <build> --component game --prefix <dir>`.
install(TARGETS terra RUNTIME DESTINATION . COMPONENT game)
install(DIRECTORY mods/ DESTINATION mods COMPONENT game)
install(FILES README.md LICENSE.md docs/THIRD_PARTY.md DESTINATION . COMPONENT game)
install(
  FILES "${raylib_SOURCE_DIR}/LICENSE"
  DESTINATION licenses
  RENAME raylib.txt
  COMPONENT game)
install(
  FILES "${raylib_SOURCE_DIR}/src/external/glfw/LICENSE.md"
  DESTINATION licenses
  RENAME glfw.md
  COMPONENT game)
install(
  FILES "${physfs_SOURCE_DIR}/LICENSE.txt"
  DESTINATION licenses
  RENAME physfs.txt
  COMPONENT game)
install(
  FILES assets/fonts/OFL.txt
  DESTINATION licenses
  RENAME jetbrains-mono.txt
  COMPONENT game)
