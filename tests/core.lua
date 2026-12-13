-- Player, shooting, damage and entity lifetime.
local function clear_enemies()
    for _, e in ipairs(world.list("enemy")) do e:remove() end
end

return function(t)
    assert(base.state() == "menu")
    t.press("return")
    t.step(1)
    assert(base.state() == "playing")

    local player = world.player()
    assert(player and player.health == 100 and player.lives == 3)
    clear_enemies()

    -- A field set by a script survives garbage collection.
    player.tag = "kept"
    player = nil
    collectgarbage()
    collectgarbage()
    player = world.player()
    assert(player.tag == "kept", "instance fields were lost")

    -- Movement: holding right moves right, and a long frame never reverses it.
    local x = player.x
    t.hold("d", true)
    t.step(30)
    t.hold("d", false)
    assert(player.x > x, "the ship did not move")
    assert(player.vx >= 0, "drag reversed the ship")

    -- Shooting an asteroid: three hits destroy it, score, and split it.
    clear_enemies()
    local rock = world.spawn("asteroid_large", player.x, player.y - 150)
    rock.vx, rock.vy = 0, 0
    local other = world.spawn("asteroid_large", 100, 500)
    other.vx, other.vy = 0, 0
    t.aim(player.x, 0)
    t.hold("space", true)
    t.step(30)
    t.hold("space", false)
    assert(not pcall(function() return rock.hp end), "a destroyed entity should be unusable")
    assert(other.hp == 3, "bullets hit the wrong asteroid")
    assert(base.score() >= 100, "no score")
    local children = 0
    for _, e in ipairs(world.list("enemy")) do
        if e.type ~= "asteroid_large" then children = children + 1 end
    end
    assert(children > 0, "the asteroid did not split")

    -- Running into an asteroid hurts once, then the ship is briefly immune.
    clear_enemies()
    t.step(1)
    player.invulnerable = 0
    other = world.spawn("asteroid_large", player.x, player.y)
    other.vx, other.vy = 0, 0
    t.step(2)
    assert(player.health < 100, "contact did no damage")
    local after = player.health
    t.step(5)
    assert(player.health == after, "damage during invulnerability")
end
