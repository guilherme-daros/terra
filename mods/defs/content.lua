---@meta content

-- Hand-written: the shapes of the tables a mod passes to the game, and the few
-- functions the generator does not see. The other files here are generated.

---@class terra.Spec
---@field id string  Your own name for it; other mods cannot clash with it.

---@class terra.EntitySpec : terra.Spec
---@field radius? number
---@field spawn? fun(self: terra.Entity)
---@field update? fun(self: terra.Entity, dt: number)
---@field draw? fun(self: terra.Entity)  Drawn around (0, 0), already rotated.
---@field death? fun(self: terra.Entity)  Only when destroyed, not when removed.

---@class terra.EnemySpec : terra.EntitySpec
---@field hp? integer
---@field score? integer
---@field contact_damage? number
---@field spawn? fun(self: terra.Enemy)
---@field update? fun(self: terra.Enemy, dt: number)

---@class terra.PowerupSpec : terra.EntitySpec
---@field update? fun(self: terra.Pickup, dt: number)  Count `life` down here.
---@field apply fun(player: terra.Player)

---@class terra.WeaponSpec : terra.Spec
---@field interval? number  Seconds between shots, at least 0.03.
---@field fire fun(ship: terra.Player)

---@class terra.ShipSpec : terra.Spec
---@field name? string
---@field draw fun(ship: terra.Player)

---@class terra.WaveSpec : terra.Spec
---@field after? integer  The first wave number it joins.
---@field run fun(wave: terra.Wave)  A coroutine; `wave:sleep` pauses it.

---@class terra.Wave
local Wave = {}

--- Creates an entity, at a screen edge unless a position is given.
---@param id string
---@param x? number
---@param y? number
---@return terra.Entity
function Wave:spawn(id, x, y) end

---@param seconds number
function Wave:sleep(seconds) end

--- Runs another file of your mod.
---@param path string
function include(path) end

---@class gfx_module
local gfx = {}

--- A PNG from your mod, at most 2048 pixels a side.
---@param path string
---@return integer image
function gfx.image(path) end

---@class audio_module
local audio = {}

--- A .wav or .ogg from your mod, at most 10 seconds.
---@param name string
---@param path string
function audio.load(name, path) end

---@class game_module
local game = {}

---@param spec terra.EnemySpec
function game.enemy(spec) end

---@param spec terra.EntitySpec
function game.bullet(spec) end

---@param spec terra.PowerupSpec
function game.powerup(spec) end

---@param spec terra.WeaponSpec
function game.weapon(spec) end

---@param spec terra.ShipSpec
function game.ship(spec) end

---@param spec terra.WaveSpec
function game.wave(spec) end
