-- Milestone 1 placeholder: a ship you can steer. The host calls update and draw.

local ship = { x = 400, y = 500, speed = 300 }

local function axis(negative, positive)
    return (input.isDown(positive) and 1 or 0) - (input.isDown(negative) and 1 or 0)
end

return {
    update = function(dt)
        if input.isDown("escape") then app.quit() end
        ship.x = math.max(16, math.min(784, ship.x + axis("left", "right") * ship.speed * dt))
        ship.y = math.max(16, math.min(584, ship.y + axis("up", "down") * ship.speed * dt))
    end,

    draw = function()
        gfx.clear(0.04, 0.04, 0.08)
        gfx.setColor(0.4, 0.9, 1.0)
        gfx.circle("fill", ship.x, ship.y, 16)
        gfx.setColor(1.0, 0.9, 0.3)
        gfx.rectangle("line", 8, 8, 784, 584)
        gfx.setColor(1.0, 1.0, 1.0, 0.8)
        gfx.print("Cosmic Defender - arrows move, Esc quits", 20, 20, 20)
    end,
}
