local colors = include("colors.lua")
local icons = include("icons.lua")

local ui = {}

function ui.hud(player, wave, score, best)
    colors.set("hpBg")
    gfx.rectangle("fill", 20, 20, 150, 16, 4)
    local health = math.max(0, player.health / player.max_health)
    gfx.setColor(1.0 - health, health * 0.9, 0.3, 0.9)
    gfx.rectangle("fill", 20, 20, 150 * health, 16, 4)
    colors.set("hpBorder")
    gfx.rectangle("line", 20, 20, 150, 16, 4)

    colors.set("heartIcon")
    for i = 1, player.lives do
        gfx.print(icons.heart, 20 + (i - 1) * 20, 42, "regular")
    end

    colors.set("scoreText")
    gfx.printf(string.format("SCORE: %06d", score), 0, 18, 800, "center", "bold")
    colors.set("highScoreText")
    gfx.printf(string.format("HIGH: %06d", best), 0, 38, 800, "center", "small")
    colors.set("waveText")
    gfx.printf(icons.rocket .. " WAVE " .. wave, 800 - 160, 18, 140, "right", "bold")

    local y = 40
    if player.weapon_time > 0 then
        colors.set("activeTriple")
        local label = string.format("%s %s (%ds)", icons.triple, player.weapon:match("[^:]*$"):upper(), math.ceil(player.weapon_time))
        gfx.printf(label, 800 - 240, y, 220, "right", "medium")
        y = y + 20
    end
    if player.shield > 0 then
        colors.set("activeShield")
        local label = string.format("%s SHIELD (%ds)", icons.shield, math.ceil(player.shield))
        gfx.printf(label, 800 - 240, y, 220, "right", "medium")
    end
end

function ui.menu(footnote)
    if footnote then
        colors.set("highScoreText")
        gfx.printf(footnote, 0, 510, 800, "center", "small")
    end
    local pulse = 1 + 0.04 * math.sin(app.time() * 4)
    gfx.push()
    gfx.translate(400, 175)
    gfx.scale(pulse, pulse)
    colors.set("titleText")
    gfx.printf(icons.rocket .. " COSMIC DEFENDER " .. icons.rocket, -400, -20, 800, "center", "title")
    gfx.pop()

    local x, y, width, height = 140, 225, 520, 220
    colors.set("menuBoxBg")
    gfx.rectangle("fill", x, y, width, height, 8)
    colors.set("menuBoxBorder")
    gfx.rectangle("line", x, y, width, height, 8)

    colors.set("menuTextPrimary")
    gfx.printf("CONTROLS & POWER-UPS", 0, y + 10, 800, "center", "bold")

    local rows = {
        { icons.keyboard .. "  WASD / Arrows", "Move Spaceship" },
        { icons.mouse .. "  Mouse Cursor", "Aim Plasma Cannon" },
        { icons.laser .. "  Space / Click", "Fire Lasers" },
        { icons.chip .. "  F1 / F2 / F3", "Toggle CRT / Bloom / Chromatic" },
        { icons.pause .. "  P / ESC", "Pause Game" },
        { icons.quit .. "  Q / ESC", "Quit Game (from Title)" },
    }
    colors.set("menuTextBody")
    for i, row in ipairs(rows) do
        local ry = y + 34 + (i - 1) * 21
        gfx.print(row[1], x + 24, ry, "medium")
        gfx.print(":", x + 215, ry, "medium")
        gfx.print(row[2], x + 235, ry, "medium")
    end

    colors.set("menuTextFooter")
    gfx.printf(icons.heart .. " Health    " .. icons.triple .. " Triple Shot    " .. icons.shield .. " Energy Shield",
        0, y + 188, 800, "center", "medium")

    if math.floor(app.time() * 2) % 2 == 0 then
        colors.set("menuPrompt")
        gfx.printf("PRESS SPACE / ENTER TO START  \u{2022}  PRESS Q / ESC TO QUIT", 0, 475, 800, "center", "bold")
    end
end

function ui.overlay(title, subtitle)
    colors.set("overlayBg")
    gfx.rectangle("fill", 0, 0, 800, 600)
    colors.set("pauseHeader")
    gfx.printf(title, 0, 250, 800, "center", "large")
    colors.set("menuTextPrimary", 0.9)
    gfx.printf(subtitle, 0, 310, 800, "center", "regular")
end

function ui.banner(text, remaining, duration)
    if remaining <= 0 then return end
    local progress = 1 - remaining / duration
    local alpha = 1.0
    if progress < 0.2 then
        alpha = progress / 0.2
    elseif progress > 0.7 then
        alpha = (1.0 - progress) / 0.3
    end
    alpha = math.max(0, math.min(1, alpha))
    local scale = 1.0 + 0.12 * math.sin(progress * math.pi)

    gfx.push()
    gfx.translate(400, 280)
    gfx.scale(scale, scale)
    colors.set("menuBoxBg", alpha * 0.85)
    gfx.rectangle("fill", -400, -45, 800, 90)
    colors.set("titleText", alpha * 0.9)
    gfx.rectangle("fill", -400, -45, 800, 2)
    gfx.rectangle("fill", -400, 43, 800, 2)
    colors.set("black", alpha * 0.9)
    gfx.printf(text, -398, -33, 800, "center", "title")
    colors.set("titleText", alpha)
    gfx.printf(text, -400, -35, 800, "center", "title")
    colors.set("menuPrompt", alpha)
    gfx.printf("PREPARE FOR BATTLE!", -400, 12, 800, "center", "bold")
    gfx.pop()
end

function ui.toast(text, opacity)
    if opacity <= 0 then return end
    colors.set("menuBoxBg", opacity * 0.9)
    gfx.rectangle("fill", 230, 18, 340, 32, 6)
    colors.set("menuBoxBorder", opacity)
    gfx.rectangle("line", 230, 18, 340, 32, 6)
    colors.set("white", opacity)
    gfx.printf(text, 0, 24, 800, "center", "medium")
end

function ui.console(lines)
    gfx.setColor(0, 0, 0, 0.85)
    gfx.rectangle("fill", 0, 0, 800, 340)
    colors.set("menuBoxBorder")
    gfx.rectangle("fill", 0, 340, 800, 2)
    colors.set("waveText")
    gfx.print("CONSOLE  (F4 to close)", 12, 8, "bold")
    colors.set("menuTextBody")
    local y = 36
    for i = math.max(1, #lines - 17), #lines do
        -- One row per entry: tracebacks are cut at the first line break.
        gfx.print(lines[i]:match("[^\n]*"):sub(1, 105), 12, y, "small")
        y = y + 16
    end
end

return ui
