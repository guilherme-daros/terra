# Writing a mod

A mod is a folder, or a zip of one's contents, in `mods/` beside the game (or in
the game's user data folder:
`~/.local/share/CosmicDefender/mods` on Linux,
`%APPDATA%\terra\CosmicDefender\mods` on Windows). The two here, `wasp` and `aurora`, are complete
examples.

```
mymod/
  mod.lua     return { id = "mymod", name = "My mod", version = "1.0", api = 1 }
  main.lua    registers what the mod adds
```

`id` is 1-32 characters of `a-z`, `0-9` and `_`. A zip holds these files at its
top level, not inside a folder.

## Trying it out

Run the game with `terra --dev`: saving a file in a mod folder reloads that mod
while you play. Press **F4** for the console, which shows what loaded, what was
switched off and why, and anything you `print`. Zips are not reloaded.

For completion and type checking, open `mods/` in an editor with the Lua language
server; `.luarc.json` points it at `defs/`.

## What you can add

```lua
game.enemy {
    id = "blob", radius = 12, hp = 2, score = 50, contact_damage = 10,
    update = function(self, dt)
        local player = world.player()
        if player then self.vx = (player.x - self.x) * 0.5 end
        self.vy = 40
    end,
    draw = function(self)
        gfx.setColor(0.4, 0.9, 0.5)
        gfx.circle("fill", 0, 0, self.radius)
    end,
}

game.wave {
    id = "blobs", after = 1,
    run = function(wave)
        for _ = 1, wave.number do
            wave:spawn("blob")
            wave:sleep(1)
        end
    end,
}
```

Also `game.bullet`, `game.weapon`, `game.ship` and `game.powerup`; see
`aurora/` for a weapon, the powerup that arms it, and a ship.

- Inside your mod `"blob"` means your blob. Elsewhere it is `"mymod:blob"`.
- Register things while the mod loads, not later.
- You can store your own fields on an entity: `self.phase = 0`.
- An enemy stays until something destroys or removes it. Remove your own when
  they leave the screen, or the wave never ends.
- A wave script is stopped after 60 seconds.

## Limits

Your code runs in a sandbox: there is no `io`, `os`, `require` or `load`, and
drawing works only inside a `draw` hook. An error, or a hook that runs too long,
switches your mod off and leaves the game running.
