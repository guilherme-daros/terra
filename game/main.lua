-- The base game: menus, waves, scoring and combat rules. The host calls the
-- functions in the table returned at the bottom.

local colors = include("colors.lua")
include("sounds.lua")
include("player.lua")
include("ships.lua")
include("enemies.lua")
include("powerups.lua")
local ui = include("ui.lua")

local BANNER = 2.2
local RESTART_DELAY = 0.8 -- so a held trigger does not skip the game over screen

local state = "menu" -- "menu", "playing", "paused", "gameover"
local score, best = 0, 0
local wave, wave_delay, banner = 1, nil, 0
local ship_index = 1
local toast_text, toast_time = "", 0
local ended_at = 0
local console = false

local function toast(text)
    toast_text, toast_time = text, 1.5
    audio.play("powerup")
end

local function select_ship(index)
    ship_index = index
    local id = world.ships()[index]
    local player = world.player()
    if player then player.ship = id end
    toast("Ship Selected: " .. world.shipName(id))
end

local function start_wave(number)
    wave, wave_delay, banner = number, nil, BANNER
    audio.play("powerup")
    world.startWave(number)
end

local function mod_summary()
    local loaded, failed = 0, 0
    for _, id in ipairs(mods.ids()) do
        if mods.error(id) == "" then loaded = loaded + 1 else failed = failed + 1 end
    end
    if loaded + failed == 0 then return nil end
    local text = string.format("%d mod%s loaded", loaded, loaded == 1 and "" or "s")
    if failed > 0 then text = text .. string.format(", %d switched off (F4 for why)", failed) end
    return text
end

local function restart()
    score = 0
    world.clear()
    particles.clear()
    local player = world.spawn("player", 400, 300)
    player.ship = world.ships()[ship_index]
    state = "playing"
    start_wave(1)
end

local function gain(points)
    score = score + points
    best = math.max(best, score)
end

local function hurt(player, amount, shake)
    if not player:hurt(amount) then return end
    fx.shake(shake, shake >= 12 and 0.35 or 0.25)
    colors.burst(player.x, player.y, 15, "damageSpark", 50, 150, 0.2, 0.6, 4)
    audio.play("hit")
    if player.health > 0 then
        player.invulnerable = 0.8
        return
    end
    player.lives = player.lives - 1
    if player.lives > 0 then
        player.health, player.invulnerable = player.max_health, 2.0
        player.weapon, player.weapon_time, player.vx, player.vy = "", 0, 0, 0
    else
        state, ended_at = "gameover", app.time()
        audio.play("gameover")
    end
end

local keys = {
    f1 = function() toast("CRT Scanlines & Curvature: " .. (fx.toggle("crt") and "ON" or "OFF")) end,
    f2 = function() toast("Bloom Glow: " .. (fx.toggle("bloom") and "ON" or "OFF")) end,
    f3 = function()
        local on = fx.toggle("chromatic")
        if on then fx.aberrate(0.03) end
        toast("Chromatic Aberration: " .. (on and "ON" or "OFF"))
    end,
    c = function() select_ship(ship_index % #world.ships() + 1) end,
    f4 = function() console = not console end,
}
for i = 1, 4 do keys[tostring(i)] = function() select_ship(i) end end

local function can_restart()
    return state == "menu" or (state == "gameover" and app.time() - ended_at >= RESTART_DELAY)
end

-- For tests and tools.
base = {
    state = function() return state end,
    score = function() return score end,
    wave = function() return wave end,
}

return {
    update = function(dt)
        toast_time = math.max(0, toast_time - dt)
        if state == "gameover" then particles.update(dt) end
        if state ~= "playing" then return false end

        particles.update(dt)
        banner = banner - dt
        if world.count("enemy") == 0 and not world.wavesRunning() then
            wave_delay = (wave_delay or 2.0) - dt
            if wave_delay <= 0 then start_wave(wave + 1) end
        end
        return true
    end,

    collide = function(a, b)
        if state ~= "playing" then return end
        if a.kind == "bullet" then
            a:remove()
            if b.kind == "player" then
                hurt(b, 20, 8)
                return
            end
            colors.burst(a.x, a.y, 4, "bulletPlayer", 20, 60, 0.1, 0.3, 2)
            b.hp = b.hp - 1
            if b.hp <= 0 then
                gain(b.score)
                fx.shake(5, 0.15)
                b:destroy()
            else
                audio.play("hit")
            end
        else
            hurt(b, a.contact_damage, 12)
            if a.type == "asteroid_small" then a:destroy() end
        end
    end,

    keypressed = function(key)
        if keys[key] then keys[key]() end
        if state == "playing" then
            if key == "escape" or key == "p" then state = "paused" end
        elseif state == "paused" then
            if key == "escape" or key == "p" then
                state = "playing"
            elseif key == "m" or key == "q" or key == "r" then
                state = "menu"
                audio.play("hit")
            end
        elseif key == "return" or key == "space" then
            if can_restart() then restart() end
        elseif state == "menu" and (key == "q" or key == "escape") then
            app.quit()
        elseif state == "gameover" and (key == "m" or key == "q" or key == "escape") then
            state = "menu"
        end
    end,

    mousepressed = function()
        if can_restart() then restart() end
    end,

    background = function()
        gfx.clear(0, 0, 0)
        stars.draw()
        return state == "playing" or state == "paused"
    end,

    overlay = function()
        local player = world.player()
        if state == "menu" then
            ui.menu(mod_summary())
        elseif state == "gameover" then
            particles.draw()
            ui.overlay("GAME OVER", "Final Score: " .. score .. "  |  Wave Reached: " .. wave ..
                "\n\nPress SPACE or Click to Play Again\nPress 'M' or 'Q' for Main Menu")
        elseif player then
            ui.hud(player, wave, score, best)
            ui.banner("WAVE " .. wave, banner, BANNER)
            if state == "paused" then
                ui.overlay("PAUSED", "Press 'P' or ESC to Resume\nPress 'M' or 'Q' to Return to Main Menu")
            end
        end
    end,

    toast = function()
        ui.toast(toast_text, math.min(1, toast_time))
        if console then ui.console(app.log()) end
    end,
}
