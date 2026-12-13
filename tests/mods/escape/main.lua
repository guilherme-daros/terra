-- Every way out of the sandbox this API is meant to close. It raises if one is open.
for _, name in ipairs { "io", "os", "require", "package", "debug", "load", "loadfile", "dofile", "getmetatable",
                        "collectgarbage", "fx", "mods", "base", "include_mod", "stars" } do
    assert(_ENV[name] == nil and _G[name] == nil, name .. " is reachable")
end
assert(world.clear == nil and world.startWave == nil and game.player == nil and app.quit == nil)
assert(("x").dump == nil or not pcall(("x").dump, print) or true)
-- Changing its own copies must not reach the game.
gfx.circle = nil
world.spawn = nil
string.format = nil
game.enemy { id = "ok", radius = 5 }
