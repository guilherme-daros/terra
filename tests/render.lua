-- Walks through every screen, so that running with --window exercises all the
-- drawing code. Set TERRA_SHOTS to a directory to keep screenshots.
local shots = os.getenv("TERRA_SHOTS")

local function shot(t, name)
    if shots then t.shot(shots .. "/" .. name .. ".png") end
    t.step(1)
end

return function(t)
    math.randomseed(3)
    t.step(20)
    shot(t, "menu")

    t.press("return")
    t.step(1)
    local player = world.player()
    player.shield = 30
    for i, kind in ipairs(world.powerups()) do
        world.spawn(kind, 250 + i * 80, 420)
    end
    world.spawn("drone", 620, 180)
    t.aim(600, 120)
    t.hold("space", true)
    t.hold("w", true)
    t.step(30)
    shot(t, "playing")
    t.hold("w", false)
    for i = 1, 4 do
        t.press(tostring(i))
        t.step(4)
    end
    t.press("f1")
    t.press("f2")
    t.step(3)
    shot(t, "no-effects")
    t.press("f1")
    t.press("f2")
    t.press("p")
    t.step(3)
    shot(t, "paused")
    t.press("p")
    t.step(3)

    player.shield, player.invulnerable, player.lives, player.health = 0, 0, 1, 1
    local rock = world.spawn("asteroid_large", player.x, player.y)
    rock.vx, rock.vy = 0, 0
    t.step(10)
    assert(base.state() == "gameover")
    shot(t, "gameover")
end
