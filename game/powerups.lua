local colors = include("colors.lua")
local icons = include("icons.lua")

local function powerup(id, color, icon, apply)
    game.powerup {
        id = id,
        radius = 12,

        spawn = function(self)
            self.vy = 30
        end,

        update = function(self, dt)
            self.life = self.life - dt
            if self.life <= 0 or self.y > 630 then self:remove() end
        end,

        draw = function(self)
            local r = self.radius * (1 + 0.15 * math.sin(app.time() * 8))
            colors.set(color, 0.9)
            gfx.circle("fill", 0, 0, r)
            colors.set("white", 0.9)
            gfx.circle("line", 0, 0, r)
            colors.set("powerupIcon")
            gfx.icon(icon, 0, 0, "medium")
        end,

        apply = function(player)
            apply(player)
            audio.play("powerup")
        end,

        death = function(self)
            colors.burst(self.x, self.y, 10, color, 30, 80, 0.2, 0.5, 3)
        end,
    }
end

powerup("health", "powerupHealth", icons.heart, function(player)
    player:heal(40)
end)

powerup("triple", "powerupTriple", icons.triple, function(player)
    player.weapon = "triple"
    player.weapon_time = player.weapon_time + 10.0 -- stacks
end)

powerup("shield", "powerupShield", icons.shield, function(player)
    player.shield = player.shield + 6.0 -- stacks
end)
