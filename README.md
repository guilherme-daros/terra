# Cosmic Defender

A 2D arcade space shooter, and a showcase for
[luakit](https://github.com/guilherme-daros/luakit): a C++ engine on raylib that
embeds Lua 5.4, with the whole game written in Lua against it.

## Controls

| Key | Action |
| --- | --- |
| WASD / arrows | Move |
| Mouse | Aim |
| Space / left click | Fire |
| 1-4, C | Choose a ship |
| P / Esc | Pause |
| F1 / F2 / F3 | CRT, bloom, chromatic aberration |
| F4 | Console: mods loaded, errors, `print` |

## Mods

Put a folder or zip in `mods/` beside the game. [mods/README.md](mods/README.md)
shows how to write one; `terra --dev` reloads mods as you save them.

## Playing

Every CI run on a pull request or `master` attaches a ready-to-run archive for
Linux (x86-64, glibc 2.35 or newer) and Windows (x86-64). Unpack it and run
`terra`.

## Building

```sh
git submodule update --init
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build
./build/terra
```

CMake fetches Lua, raylib and PhysFS. Linux also needs
`libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev xxd`.
Add `-DTERRA_DEV=ON` to read scripts from `game/` instead of packing them into
the binary.

## Layout

```
host/     C++: window, rendering, sound, entities, collisions, bindings
game/     Lua: the game itself
mods/     sample mods, the mod guide, type definitions
assets/   font and shaders, packed into the binary
tests/    scripted games, run by `terra --test`
docs/     design
```
