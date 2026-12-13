game.enemy { id = "spin", radius = 5, update = function() while true do end end }
game.wave { id = "w", run = function(wave) wave:spawn("spin", 60, 30) end }
