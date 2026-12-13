# terra on raylib and luakit

Status: all six milestones built. The LÖVE version lives on in `master`'s history.

## Building

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build
./build/terra
```

Linux needs `libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev
libgl1-mesa-dev xxd`. Add `-DTERRA_DEV=ON` to read scripts from `game/` instead
of packing them into the binary.

## Goal

Make `terra` a showcase for `luakit`: a C++ game that embeds Lua 5.4, ships as a
binary, and lets players load mods. LÖVE goes away.

## Decisions

| Topic | Choice |
| --- | --- |
| Window, drawing, sound, input | raylib |
| Split | C++ engine and heavy work; gameplay and UI in Lua |
| Mods | Add new content; installed as a folder or a zip |
| Platforms | Linux and Windows |
| Location | `raylib-host` branch; `master` stays playable on LÖVE |

## Layout

```
host/         C++: main loop, bindings, mod loader
game/         Lua: the base game, packed into the executable
mods/         sample mods, shipped beside the executable
assets/       fonts and shaders
```

Dependencies: Lua 5.4.8 (static) and raylib 5.5, pinned and fetched by CMake, and
the `luakit` submodule. PhysFS (reads folders and zips the same way) is added in
milestone 4.

## Who does what

**C++:** window and frame loop, drawing, shaders and post-processing, sound
synthesis, input, starfield, collision grid, particles, mod loading, hot reload.

**Lua:** player, enemies, bullets, weapons, powerups, waves, scoring, menus and
HUD.

The game is about 2,500 lines today, and most of the gameplay Lua carries over.
What changes:

- `love.graphics.*` becomes a bound `gfx.*` module with similar names, to keep
  the port mechanical.
- `math.atan2` becomes `math.atan` (two places), and the `ffi` paths go.
- The three shaders are rewritten as GLSL 330 fragment shaders.

## Mods

A mod is a folder or zip in `mods/`, next to the executable or in the player's
data directory.

```
wasp.zip
  mod.lua       return { id = "wasp", name = "Wasp swarm", version = "1.0", api = 1 }
  main.lua      registers content
  images/ sounds/
```

```lua
game.enemy {
  id = "wasp", radius = 10, hp = 1, score = 150,
  update = function(self, dt) local player = world.player() --[[ steer at it ]] end,
  draw = function(self) gfx.circle("fill", 0, 0, self.radius) end,
}

game.wave {
  id = "swarm", after = 2,
  run = function(wave)
    for _ = 1, 8 do
      wave:spawn("wasp")
      wave:sleep(0.3)        -- yields; C++ resumes the coroutine
    end
  end,
}
```

A mod can register enemies, bullets, weapons, ships, powerups and waves. It
cannot replace built-in content. The base game registers its own through the same
calls, so it is the reference example. Ids are namespaced by mod (`wasp:wasp`);
inside a mod the short name means the mod's own. `api` lets the game refuse a mod
written for a different version. `mods/wasp` and `mods/aurora` are samples.

## Running mods safely

- One `Interpreter` with a memory cap and an instruction budget (`Limits`).
- Each mod gets its own `make_env`: no `io`, `os`, `package`, `require`,
  `debug`, `load`, `dofile` or `loadfile`.
- Source only. A mod runs its other files with `include("x.lua")`, which reads
  from its own folder or zip and nowhere else. It returns nothing: files share the
  mod's globals.
- A mod's `spawn` hook runs at the next frame when the game creates its entity.
- **The host calls each mod hook itself** through `Function::call`. The budget is
  per call from C++, so a hook called from inside base-game Lua would share the
  game's budget, and its error would abort the whole frame.
- A mod that errors or exceeds its budget is switched off, with the traceback
  shown in an in-game console. The game keeps running.

Limits of this protection, to state in the player-facing docs:

- The memory cap is shared, so one greedy mod can starve the others.
- A mod can change anything a script can reach on a game object, including the
  base game's: mods can cheat, or break the base game's entities.
- Time inside a single C function is not bounded.
- Images and sounds from mods are parsed by C decoders.
- It reduces risk. It is not a guarantee that a hostile mod is harmless.

## What shows off which luakit feature

| Feature | Where |
| --- | --- |
| Classes, properties, enums, inheritance | `Entity`, `Enemy`, `Bullet`, weapon and powerup kinds |
| Ownership modes and invalidation | entities the engine lends to scripts and later destroys |
| `Function` callbacks | content hooks (`update`, `draw`, `on_death`) |
| `Coroutine`, `yielding` | wave and boss scripts |
| `Limits`, `make_env` | mod sandbox |
| `emit_module` | `--emit-defs` writes type stubs so editors complete the mod API |
| `luakit_embed_dir` | base game inside the executable; read from disk in Debug |

**Hot reload:** in developer mode, a changed file in a mod *folder* reruns that
mod in a fresh environment after removing what it had registered. Zips are not
watched. Live enemies keep running and pick up the new hooks by id.

## Fixed on the way

From the review of the LÖVE version: frame-wide colour tint, collision index
shifting, instant restart after game over, shake while invulnerable, ship
reversal on long frames, frozen particles on game over, aim drifting under the
CRT curve.

## Milestones

1. **Skeleton:** window, frame loop, embedded Lua, CI building on Linux and
   Windows.
2. **Playable core:** player, bullets, one enemy, collisions.
3. **Full port:** all content, UI, sound, shaders.
4. **Mods:** loader, sandbox, zips, wave coroutines, two sample mods.
5. **Author tools:** type stubs, hot reload, console, mod guide.
6. **Release:** packaged builds for both platforms.

## Risks

- **Windows.** `luakit`'s CI runs only on Ubuntu, so Windows support is
  untested. Milestone 1 finds out early; any fix lands in `luakit`.
- **Looks.** raylib draws thick lines, concave polygons, text and blending
  differently from LÖVE. The port needs side-by-side checks by eye, and the
  Nerd Font icons must be listed when the font is loaded.
