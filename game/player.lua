local colors = include("colors.lua")

local ACCELERATION, DRAG = 650, 4.5
local FIRE_INTERVAL, BULLET_SPEED = 0.15, 850

local function axis(a, b, c, d)
    return ((input.isDown(c) or input.isDown(d)) and 1 or 0) - ((input.isDown(a) or input.isDown(b)) and 1 or 0)
end

local function shoot(self, angle)
    local bullet = world.spawn("bullet", self.x, self.y)
    bullet.angle = angle
    bullet.vx, bullet.vy = math.cos(angle) * BULLET_SPEED, math.sin(angle) * BULLET_SPEED
end

game.player {
    id = "player",
    radius = 16,

    spawn = function(self)
        self.invulnerable = 2.0
        self.cooldown = 0
    end,

    update = function(self, dt)
        local mx, my = axis("a", "left", "d", "right"), axis("w", "up", "s", "down")
        if mx ~= 0 and my ~= 0 then
            mx, my = mx * 0.7071, my * 0.7071
        end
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

        self.invulnerable = math.max(0, self.invulnerable - dt)
        self.cooldown = self.cooldown - dt
        if (input.mouseDown() or input.isDown("space")) and self.cooldown <= 0 then
            self.cooldown = FIRE_INTERVAL
            shoot(self, self.angle)
        end
    end,

    draw = function(self)
        if self.invulnerable > 0 and math.floor(app.time() * 15) % 2 == 0 then
            gfx.setColor(table.unpack(colors.playerShield))
            gfx.circle("fill", 0, 0, self.radius + 4)
        end
        local hull = { 22, 0, -4, -18, -16, -10, -8, 0, -16, 10, -4, 18 }
        gfx.setColor(table.unpack(colors.playerFill))
        gfx.polygon("fill", hull)
        gfx.setColor(table.unpack(colors.playerLine))
        gfx.polygon("line", hull)
        gfx.line(22, 0, -8, 0)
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
        gfx.setLineWidth(5)
        gfx.setColor(color[1], color[2], color[3], 0.35)
        gfx.line(-length, 0, 0, 0)
        gfx.setLineWidth(2.5)
        gfx.setColor(color[1], color[2], color[3], 0.95)
        gfx.line(-length, 0, 0, 0)
        gfx.setLineWidth(1)
        gfx.setColor(1, 1, 1, 0.9)
        gfx.line(-length + 3, 0, 0, 0)
    end,
}
