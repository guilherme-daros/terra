game.enemy { id = "bad", radius = 5, update = function(self) self.no.such = 1 end }
game.wave { id = "w", run = function(wave) wave:spawn("bad", 30, 30) end }
