#pragma once

#include <string>

#include "audio.hpp"
#include "effects.hpp"
#include "input.hpp"
#include "luakit/callback.hpp"
#include "luakit/interpreter.hpp"
#include "luakit/script.hpp"
#include "luakit/table.hpp"
#include "mods.hpp"
#include "postfx.hpp"
#include "world.hpp"

namespace terra {

// A file of the base game, packed into the binary (or on disk in TERRA_DEV).
auto base_script(const std::string &name) -> luakit::Script;

// Owns the Lua state, the world and the base game, and runs one frame at a time.
class Engine {
 public:
  explicit Engine(const luakit::Limits &limits);
  Engine(const Engine &) = delete;
  auto operator=(const Engine &) -> Engine & = delete;

  auto load_game() -> void;
  // Loads mods from these directories, after the base game.
  auto load_mods(const std::vector<std::string> &directories) -> void;
  auto update(float dt) -> void;
  auto draw() -> void;   // the scene, which post-processing is applied to
  auto toast() -> void;  // drawn on top of the processed picture
  auto shake(float magnitude, float duration) -> void;

  luakit::Interpreter lua;
  World world;
  Input input;
  Particles particles;
  Starfield stars{World::k_width, World::k_height, 140};
  Audio audio;
  PostFx fx;
  Mods mods{*this};  // uses lua, so must stay below it
  bool quit = false;
  float time = 0.0F;

 private:
  luakit::Function update_;
  luakit::Function collide_;
  luakit::Function keypressed_;
  luakit::Function mousepressed_;
  luakit::Function background_;
  luakit::Function overlay_;
  luakit::Function toast_;
  float shake_time_ = 0.0F;
  float shake_magnitude_ = 0.0F;
};

// Registers classes and the world, game, input, app and include globals.
auto register_api(Engine &engine) -> void;

}  // namespace terra
