-- Powerups, enemy fire, waves, pause, game over and menus.
local function clear_enemies()
    for _, e in ipairs(world.list("enemy")) do e:remove() end
end

return function(t)
    math.randomseed(1) -- drops and spawn points are otherwise different each run
    t.click()
    t.step(1)
    assert(base.state() == "playing" and base.wave() == 1)
    local player = world.player()

    player.health = 30
    world.spawn("health", player.x, player.y)
    world.spawn("triple", player.x, player.y)
    world.spawn("shield", player.x, player.y)
    t.step(2)
    assert(player.health == 70, "health powerup")
    assert(player.weapon == "triple" and player.weapon_time > 9, "triple powerup")
    assert(player.shield > 5, "shield powerup")

    clear_enemies()
    t.hold("space", true)
    t.step(1)
    t.hold("space", false)
    assert(world.count("bullet") == 3, "triple shot")

    -- A shielded ship is not hurt, and its weapon reverts in time.
    local rock = world.spawn("asteroid_small", player.x, player.y)
    t.step(2)
    -- (The rock may drop a health powerup, so health can only have gone up.)
    assert(player.health >= 70, "a shielded ship was hurt")
    assert(not pcall(function() return rock.alive end), "a small rock breaks on the shield")
    clear_enemies()
    -- One parked rock holds the wave open while the timers run out.
    local parked = world.spawn("asteroid_large", 40, 40)
    parked.vx, parked.vy = 0, 0
    t.step(700)
    assert(player.weapon == "" and player.shield == 0, "timers")

    -- Clearing a wave starts the next, which adds drones; drones shoot.
    clear_enemies()
    t.step(150)
    assert(base.wave() == 2, "no second wave")
    local drones = 0
    for _, e in ipairs(world.list("enemy")) do
        if e.type == "drone" then drones = drones + 1 end
    end
    assert(drones == 1, "wave 2 should have a drone")

    player.invulnerable = 0
    local hostile = world.spawn("bullet", player.x, player.y)
    hostile.hostile = true
    t.step(1)
    assert(player.health == 50, "enemy bullet damage")

    t.press("p")
    t.step(1)
    assert(base.state() == "paused")
    t.press("p")
    t.step(1)

    t.press("3")
    t.step(1)
    assert(player.ship == "strike", "ship selection")

    player.lives, player.health, player.invulnerable = 1, 5, 0
    clear_enemies()
    local killer = world.spawn("asteroid_large", player.x, player.y)
    killer.vx, killer.vy = 0, 0
    t.step(2)
    assert(base.state() == "gameover", "no game over")

    -- Firing at the moment of death must not skip the screen.
    t.click()
    t.press("space")
    t.step(1)
    assert(base.state() == "gameover", "restarted at once")
    t.step(60)
    t.press("m")
    t.step(1)
    assert(base.state() == "menu")
    t.press("escape")
    t.step(1)
end
