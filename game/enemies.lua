local colors = include("colors.lua")

local DROP_CHANCE = 0.15

-- What every enemy does when destroyed.
local function explode(self, color, sparks)
    audio.play("explosion")
    colors.burst(self.x, self.y, sparks, color, 40, 180, 0.3, 0.8, 3)
    if math.random() < DROP_CHANCE then
        local kinds = world.powerups()
        world.spawn(kinds[math.random(#kinds)], self.x, self.y)
    end
end

local function asteroid(id, radius, hp, score, slowest, fastest, child)
    game.enemy {
        id = id,
        radius = radius,
        hp = hp,
        score = score,
        contact_damage = radius * 0.8,

        spawn = function(self)
            local heading, speed = math.random() * math.pi * 2, math.random(slowest, fastest)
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
            colors.set("asteroidFill", 0.9)
            gfx.polygon("fill", self.points)
            colors.set("asteroidLine")
            gfx.polygon("line", self.points)
        end,

        death = function(self)
            explode(self, "asteroidFill", 15)
            if child then
                world.spawn(child, self.x, self.y)
                world.spawn(child, self.x, self.y)
            end
        end,
    }
end

asteroid("asteroid_large", 32, 3, 100, 40, 90, "asteroid_medium")
asteroid("asteroid_medium", 20, 2, 50, 80, 140, "asteroid_small")
asteroid("asteroid_small", 12, 1, 25, 130, 220, nil)

game.enemy {
    id = "drone",
    radius = 14,
    hp = 4,
    score = 250,
    contact_damage = 25,

    spawn = function(self)
        self.reload = math.random() * 2.0 + 1.0
    end,

    update = function(self, dt)
        local player = world.player()
        if not player then return end
        local dx, dy = player.x - self.x, player.y - self.y
        local distance = math.sqrt(dx * dx + dy * dy)
        self.angle = math.atan(dy, dx)
        if distance > 0 then
            self.vx = self.vx + (dx / distance * 120 - self.vx) * 2.0 * dt
            self.vy = self.vy + (dy / distance * 120 - self.vy) * 2.0 * dt
        end

        self.reload = self.reload - dt
        if self.reload <= 0 then
            self.reload = 2.5
            local bullet = world.spawn("bullet", self.x, self.y)
            bullet.hostile = true
            bullet.radius = 4
            bullet.angle = self.angle
            bullet.vx, bullet.vy = math.cos(self.angle) * 350, math.sin(self.angle) * 350
            audio.play("enemyShoot")
        end
    end,

    draw = function()
        local hull = { 14, 0, -10, -10, -4, 0, -10, 10 }
        colors.set("droneFill")
        gfx.polygon("fill", hull)
        colors.set("droneLine")
        gfx.polygon("line", hull)
        colors.set("droneEye")
        gfx.circle("fill", 2, 0, 3)
    end,

    death = function(self)
        explode(self, "droneFill", 25)
    end,
}

-- The wave every game is built from; mods add their own alongside it.
game.wave {
    id = "field",
    run = function(wave)
        for _ = 1, 3 + wave.number * 2 do
            wave:spawn("asteroid_large")
        end
        if wave.number >= 2 then
            for _ = 1, math.min(5, wave.number // 2) do
                wave:spawn("drone", math.random(50, 750), -40)
            end
        end
    end,
}
