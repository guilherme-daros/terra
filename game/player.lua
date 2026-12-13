local colors = include("colors.lua")

local ACCELERATION, DRAG = 650, 4.5
local BULLET_SPEED = 850

local function axis(a, b, c, d)
    return ((input.isDown(c) or input.isDown(d)) and 1 or 0) - ((input.isDown(a) or input.isDown(b)) and 1 or 0)
end

local function shot(ship, angle)
    local bullet = world.spawn("bullet", ship.x, ship.y)
    bullet.angle = angle
    bullet.vx, bullet.vy = math.cos(angle) * BULLET_SPEED, math.sin(angle) * BULLET_SPEED
end

game.weapon {
    id = "single",
    interval = 0.15,
    fire = function(ship)
        shot(ship, ship.angle)
        audio.play("shoot")
    end,
}

game.weapon {
    id = "triple",
    interval = 0.15,
    fire = function(ship)
        for i = -1, 1 do shot(ship, ship.angle + i * 0.2) end
        audio.play("shoot")
    end,
}

game.player {
    id = "player",
    radius = 16,

    spawn = function(self)
        self.invulnerable = 2.0
    end,

    update = function(self, dt)
        local mx, my = axis("a", "left", "d", "right"), axis("w", "up", "s", "down")
        if mx ~= 0 and my ~= 0 then
            mx, my = mx * 0.7071, my * 0.7071
        end
        self.accelerating = mx ~= 0 or my ~= 0
        -- The exponential form stays stable however long the frame was.
        local damping = math.exp(-DRAG * dt)
        self.vx = (self.vx + mx * ACCELERATION * dt) * damping
        self.vy = (self.vy + my * ACCELERATION * dt) * damping

        local r = self.radius
        if self.x < r then self.x, self.vx = r, 0 end
        if self.x > 800 - r then self.x, self.vx = 800 - r, 0 end
        if self.y < r then self.y, self.vy = r, 0 end
        if self.y > 600 - r then self.y, self.vy = 600 - r, 0 end

        local ax, ay = input.mousePosition()
        self.angle = math.atan(ay - self.y, ax - self.x)
        self.firing = input.mouseDown() or input.isDown("space")

        if self.accelerating and math.random() < 0.6 then
            colors.burst(self.x - math.cos(self.angle) * 12, self.y - math.sin(self.angle) * 12,
                1, "thrusterSpark", 40, 100, 0.1, 0.3, 3)
        end
    end,

    -- Effects under the hull; the engine draws the selected ship on top.
    draw = function(self)
        if (self.invulnerable > 0 or self.shield > 0) and math.floor(app.time() * 15) % 2 == 0 then
            colors.set("playerShield")
            gfx.circle("line", 0, 0, self.radius + 6)
            gfx.circle("fill", 0, 0, self.radius + 4)
        end
        if self.accelerating then
            colors.set("flameOuter")
            gfx.polygon("fill", { -12, -5, -22 - math.random(0, 5), 0, -12, 5 })
            colors.set("flameInner")
            gfx.polygon("fill", { -12, -3, -17 - math.random(0, 3), 0, -12, 3 })
        end
    end,
}

game.bullet {
    id = "bullet",
    radius = 3,

    update = function(self)
        if self.x < -20 or self.x > 820 or self.y < -20 or self.y > 620 then self:remove() end
    end,

    draw = function(self)
        local color = self.hostile and colors.bulletEnemy or colors.bulletPlayer
        local length = self.hostile and 12 or 16
        gfx.setLineWidth(self.hostile and 4 or 5)
        colors.set(color, 0.35)
        gfx.line(-length, 0, 0, 0)
        gfx.setLineWidth(self.hostile and 2 or 2.5)
        colors.set(color, 0.95)
        gfx.line(-length, 0, 0, 0)
        gfx.setLineWidth(1)
        colors.set("white", 0.9)
        gfx.line(-length + 3, 0, 0, 0)
    end,
}
