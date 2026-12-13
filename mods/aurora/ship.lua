game.ship {
    id = "aurora",
    name = "Aurora",
    draw = function()
        local hull = { 22, 0, 2, -6, -10, -16, -6, -4, -14, 0, -6, 4, -10, 16, 2, 6 }
        gfx.setColor(0.35, 0.15, 0.6)
        gfx.polygon("fill", hull)
        gfx.setColor(0.6, 1.0, 0.8)
        gfx.polygon("line", hull)
        gfx.circle("fill", 4, 0, 3)
    end,
}
