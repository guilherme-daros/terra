-- A new enemy, and a wave that sends it in a stream from the second wave on.
audio.tone("buzz", 180, 90, 0.2, "saw")

game.enemy {
    id = "wasp",
    radius = 10,
    hp = 1,
    score = 150,
    contact_damage = 12,

    spawn = function(self)
        self.phase = math.random() * math.pi * 2
    end,

    update = function(self, dt)
        local player = world.player()
        if not player then return end
        self.phase = self.phase + dt * 9
        local heading = math.atan(player.y - self.y, player.x - self.x) + math.sin(self.phase) * 0.9
        self.vx, self.vy = math.cos(heading) * 170, math.sin(heading) * 170
        self.angle = heading
    end,

    draw = function()
        gfx.setColor(1.0, 0.8, 0.1)
        gfx.polygon("fill", { 12, 0, -8, -6, -4, 0, -8, 6 })
        gfx.setColor(0.1, 0.1, 0.1)
        gfx.line(0, -4, 0, 4)
        gfx.setColor(1, 1, 1, 0.5)
        gfx.ellipse("fill", -1, -7, 6, 3)
        gfx.ellipse("fill", -1, 7, 6, 3)
    end,

    death = function(self)
        particles.emit(self.x, self.y, 12, 1.0, 0.8, 0.1, 40, 160, 0.2, 0.6, 3)
        audio.play("buzz")
    end,
}

game.wave {
    id = "swarm",
    after = 2,
    run = function(wave)
        wave:sleep(3)
        for _ = 1, 4 + wave.number do
            wave:spawn("wasp")
            wave:sleep(0.4) -- hands control back until the pause is over
        end
    end,
}
