-- Mods load from folders and zips; a failing one is switched off and the game
-- carries on.
return function(t)
    math.randomseed(1)
    local function loaded(id) assert(mods.error(id) == "", id .. ": " .. mods.error(id)) end
    local function failed(id, why)
        local message = mods.error(id)
        assert(message ~= "", id .. " should have been switched off")
        assert(message:find(why, 1, true), id .. ": " .. message)
    end

    loaded("wasp")
    loaded("aurora")
    loaded("zipped")
    loaded("escape")
    failed("broken_load", "deliberate")
    failed("hog", "memory")
    failed("bad_api", "different version")
    failed("bad_path", "cannot read")

    t.press("return")
    t.step(5)
    -- These two only fail once their enemies start updating.
    failed("broken_update", "broken_update/main.lua")
    failed("runaway", "instruction")
    assert(base.state() == "playing")
    assert(world.count("enemy") >= 5, "the base wave did not arrive")

    -- The game's own functions are untouched by the mod that nilled its copies.
    assert(gfx.circle and world.spawn and string.format)

    local player = world.player()
    player.shield = 1000
    for _, e in ipairs(world.list("enemy")) do e:remove() end

    local packed = world.spawn("zipped:packed", 100, 100)
    assert(packed.type == "zipped:packed" and packed.hp == 2)
    packed:remove()

    -- A mod's powerup arms the ship with the mod's weapon.
    world.spawn("aurora:fan", player.x, player.y)
    t.step(3)
    assert(player.weapon == "aurora:fan", "weapon is " .. player.weapon)
    t.hold("space", true)
    t.step(2)
    t.hold("space", false)
    assert(world.count("bullet") >= 5, "fan weapon did not fire")

    -- Its ship is among those to choose from.
    for _ = 1, 8 do
        t.press("c")
        t.step(1)
        if player.ship == "aurora:aurora" then break end
    end
    assert(player.ship == "aurora:aurora")

    -- The second wave brings the swarm, a wasp at a time.
    for _, e in ipairs(world.list("enemy")) do e:remove() end
    t.step(150)
    assert(base.wave() == 2)
    local function wasps()
        local n = 0
        for _, e in ipairs(world.list("enemy")) do
            if e.type == "wasp:wasp" then n = n + 1 end
        end
        return n
    end
    assert(wasps() == 0, "the swarm should wait")
    t.step(200)
    local first = wasps()
    assert(first >= 1, "no wasps")
    t.step(60)
    assert(wasps() > first, "wasps should keep arriving")
    loaded("wasp")
end
