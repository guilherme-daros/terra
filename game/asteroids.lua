local colors = include("colors.lua")

game.enemy {
    id = "asteroid_large",
    radius = 32,
    hp = 3,
    score = 100,
    contact_damage = 32 * 0.8,

    spawn = function(self)
        local heading, speed = math.random() * math.pi * 2, math.random(40, 90)
        self.vx, self.vy = math.cos(heading) * speed, math.sin(heading) * speed
        self.angle = math.random() * math.pi * 2
        self.spin = (math.random() - 0.5) * 2.5
        local points = {}
        for i = 0, 7 do
            local at, reach = i * math.pi / 4, self.radius * (0.75 + math.random() * 0.4)
            points[#points + 1] = math.cos(at) * reach
            points[#points + 1] = math.sin(at) * reach
        end
        self.points = points
    end,

    update = function(self, dt)
        self.angle = self.angle + self.spin * dt
        local r = self.radius
        if self.x < -r then self.x = 800 + r end
        if self.x > 800 + r then self.x = -r end
        if self.y < -r then self.y = 600 + r end
        if self.y > 600 + r then self.y = -r end
    end,

    draw = function(self)
        gfx.setColor(table.unpack(colors.asteroidFill))
        gfx.polygon("fill", self.points)
        gfx.setColor(table.unpack(colors.asteroidLine))
        gfx.polygon("line", self.points)
    end,
}
