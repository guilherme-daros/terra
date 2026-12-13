-- Editing a mod folder while the game runs.
local folder = os.getenv("TERRA_LIVE")

local function write(code)
    local file = assert(io.open(folder .. "/main.lua", "wb"))
    file:write(code)
    file:close()
end

return function(t)
    local file = assert(io.open(folder .. "/main.lua", "rb"))
    local original = file:read("a")
    file:close()

    t.press("return")
    t.step(2)
    for _, e in ipairs(world.list("enemy")) do e:remove() end

    local enemy = world.spawn("live:e", 10, 500)
    local doomed = world.spawn("live:gone", 700, 500)
    t.step(2)
    assert(enemy.x == 100)

    -- Living entities pick up the new hooks; dropped ids take theirs with them.
    write('game.enemy { id = "e", update = function(self) self.x = 300 end }\n')
    t.step(60)
    assert(enemy.x == 300, "the new hook did not take over")
    assert(not pcall(function() return doomed.x end), "a removed definition left an entity")

    write('this is not lua\n')
    t.step(60)
    assert(mods.error("live") ~= "", "a broken edit should switch the mod off")
    assert(not pcall(function() return enemy.x end))

    -- Fixing the file brings the mod back.
    write('game.enemy { id = "e", update = function(self) self.x = 500 end } -- fixed\n')
    t.step(60)
    assert(mods.error("live") == "", mods.error("live"))
    local again = world.spawn("live:e", 10, 500)
    t.step(2)
    assert(again.x == 500)

    local found = false
    for _, line in ipairs(app.log()) do
        if line:find("reloading mod live", 1, true) then found = true end
    end
    assert(found, "the console should say what happened")
    write(original) -- so that the test can be run again
end
