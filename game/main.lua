-- The base game. The host calls update, collide, background and overlay.

include("player.lua")
include("asteroids.lua")

local score = 0

local function spawn_field()
    for _ = 1, 4 do
        local x = math.random() < 0.5 and -30 or 830
        world.spawn("asteroid_large", x, math.random(0, 600))
    end
end

local function restart()
    score = 0
    world.clear()
    world.spawn("player", 400, 300)
    spawn_field()
end

restart()

return {
    update = function()
        if world.count("enemy") == 0 then spawn_field() end
        return true
    end,

    collide = function(a, b)
        if a.kind == "bullet" then
            a:remove()
            if b.kind == "enemy" then
                b.hp = b.hp - 1
                if b.hp <= 0 then
                    score = score + b.score
                    b:destroy()
                end
                return
            end
        end
        -- What is left runs into the player.
        if b:hurt(a.kind == "bullet" and 20 or a.contact_damage) and b.health <= 0 then
            b.lives = b.lives - 1
            if b.lives <= 0 then
                restart()
            else
                b.health, b.invulnerable = b.max_health, 2.0
            end
        elseif b.invulnerable <= 0 then
            b.invulnerable = 0.8
        end
    end,

    keypressed = function(key)
        if key == "escape" then app.quit() end
    end,

    mousepressed = function() end,

    background = function()
        gfx.clear(0.04, 0.04, 0.08)
        return true
    end,

    overlay = function()
        local player = world.player()
        gfx.setColor(1, 1, 1, 0.95)
        gfx.print(string.format("SCORE: %06d", score), 20, 20, 20)
        if player then
            gfx.print(string.format("HEALTH %d   LIVES %d", math.ceil(player.health), player.lives), 20, 46, 20)
        end
    end,

    score = function() return score end,
}
