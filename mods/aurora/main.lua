-- A ship, a weapon, and the powerup that arms it. Shows a mod split over two
-- files, with an image and a sound of its own.
include("ship.lua")

local glyph = gfx.image("images/spread.png")
audio.laser("fan", 900, 300, 0.1)

game.weapon {
    id = "fan",
    interval = 0.22,
    fire = function(ship)
        for i = -2, 2 do
            local angle = ship.angle + i * 0.16
            local bullet = world.spawn("bullet", ship.x, ship.y)
            bullet.angle = angle
            bullet.vx, bullet.vy = math.cos(angle) * 700, math.sin(angle) * 700
        end
        audio.play("fan")
    end,
}

game.powerup {
    id = "fan",
    radius = 12,
    spawn = function(self)
        self.vy = 30
    end,
    update = function(self, dt)
        self.life = self.life - dt
        if self.life <= 0 or self.y > 630 then self:remove() end
    end,
    draw = function()
        gfx.setColor(0.7, 0.4, 1.0, 0.9)
        gfx.circle("fill", 0, 0, 12)
        gfx.setColor(1, 1, 1)
        gfx.draw(glyph, 0, 0)
    end,
    apply = function(player)
        player.weapon = "fan"
        player.weapon_time = 8
        audio.play("powerup")
    end,
}
