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

## Building

```sh
git submodule update --init
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build
./build/terra
```

CMake fetches Lua and raylib. Linux also needs
`libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev xxd`.
Add `-DTERRA_DEV=ON` to read scripts from `game/` instead of packing them into
the binary.

## Layout

```
host/     C++: window, rendering, sound, entities, collisions, bindings
game/     Lua: the game itself
assets/   font and shaders, packed into the binary
tests/    scripted games, run by `terra --test`
docs/     design
```
