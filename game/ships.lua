local colors = include("colors.lua")

local function shape(mode, color, points)
    colors.set(color)
    gfx.polygon(mode, points)
end

game.ship {
    id = "stealth",
    name = "Diamond Stealth",
    draw = function()
        local hull = { 22, 0, -4, -18, -16, -10, -8, 0, -16, 10, -4, 18 }
        shape("fill", { 0.18, 0.22, 0.28 }, hull)
        shape("line", { 0.3, 0.95, 1.0 }, hull)
        gfx.line(22, 0, -8, 0)
        gfx.line(8, -8, -4, -18)
        gfx.line(8, 8, -4, 18)
    end,
}

game.ship {
    id = "dreadnought",
    name = "Navy Dreadnought",
    draw = function()
        local hull = { 18, 0, 10, -14, -10, -14, -16, -8, -16, 8, -10, 14, 10, 14 }
        shape("fill", { 0.15, 0.45, 0.75 }, hull)
        shape("fill", { 0.1, 0.3, 0.55 }, { 4, -16, -8, -16, -12, -10, 0, -10 })
        gfx.polygon("fill", { 4, 16, -8, 16, -12, 10, 0, 10 })
        shape("line", "playerHullLine", hull)
        colors.set("playerCockpit")
        gfx.rectangle("fill", -2, -3, 8, 6, 2)
    end,
}

game.ship {
    id = "strike",
    name = "Twin-Hull Strike",
    draw = function()
        local upper = { 22, -11, 22, -7, -14, -7, -14, -11 }
        local lower = { 22, 7, 22, 11, -14, 11, -14, 7 }
        local body = { 6, -8, -10, -8, -10, 8, 6, 8 }
        shape("fill", { 0.95, 0.55, 0.15 }, upper)
        gfx.polygon("fill", lower)
        gfx.polygon("fill", body)
        shape("line", "playerHullLine", upper)
        gfx.polygon("line", lower)
        gfx.polygon("line", body)
        colors.set({ 1.0, 0.9, 0.2 })
        gfx.circle("fill", -2, 0, 5)
    end,
}

game.ship {
    id = "interceptor",
    name = "Delta Interceptor",
    draw = function()
        local nose = { 22, -4, 26, -2, 10, 0, 26, 2, 22, 4, -4, 0 }
        local wings = { 12, 0, -14, -18, -6, -8, -12, 0, -6, 8, -14, 18 }
        shape("fill", "playerHullFill", nose)
        gfx.polygon("fill", wings)
        shape("line", "playerHullLine", wings)
        gfx.polygon("line", { 22, -4, 26, -2, 10, 0, 26, 2, 22, 4 })
        colors.set("playerCockpit")
        gfx.ellipse("fill", 2, 0, 5, 3)
    end,
}
