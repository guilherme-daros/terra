#include "engine.hpp"

#include <cstdio>
#include <string_view>

#include <raylib.h>
#include <rlgl.h>

#include "game_scripts.hpp"
#include "gfx.hpp"

namespace terra {

// The generated header defines globals, so only this file may include it.
auto base_script(const std::string &name) -> luakit::Script { return luakit::game::script("game/" + name); }

Engine::Engine(const luakit::Limits &limits) : lua(limits), world(lua.raw()) {
  lua.openlibs();
  lua.on_print([this](std::string_view line) { note(std::string(line)); });
  register_api(*this);
  world.on_mod_error = [this](const std::string &mod, const std::string &message) { mods.disable(mod, message); };
}

auto Engine::load_game() -> void {
  const auto game = lua.load<luakit::Table>(base_script("main.lua"));
  update_ = game.get<luakit::Function>("update");
  collide_ = game.get<luakit::Function>("collide");
  keypressed_ = game.get<luakit::Function>("keypressed");
  mousepressed_ = game.get<luakit::Function>("mousepressed");
  background_ = game.get<luakit::Function>("background");
  overlay_ = game.get<luakit::Function>("overlay");
  toast_ = game.get<luakit::Function>("toast");
}

auto Engine::note(const std::string &line) -> void {
  constexpr std::size_t k_lines = 200;
  constexpr std::size_t k_width = 300;
  std::fprintf(stderr, "terra: %s\n", line.c_str());
  log.push_back(line.substr(0, k_width));
  while (log.size() > k_lines) log.pop_front();
}

auto Engine::load_mods(const std::vector<std::string> &directories) -> void { mods.load(directories); }

auto Engine::update(float dt) -> void {
  time += dt;
  since_check_ += dt;
  if (dev && since_check_ >= 0.5F) {
    since_check_ = 0.0F;
    mods.reload_changed();
  }
  stars.update(dt, time);
  fx.update(dt);
  shake_time_ -= dt;
  for (const Key key : input.pressed) keypressed_.call<void>(key);
  if (input.mouse_pressed) mousepressed_.call<void>();
  // The script says whether the world is running (it is not while paused).
  if (update_.call<bool>(dt)) world.step(dt, collide_);
}

auto Engine::draw() -> void {
  rlPushMatrix();
  if (shake_time_ > 0.0F) {
    const auto offset = [this] { return static_cast<float>(GetRandomValue(-500, 500)) / 1000.0F * shake_magnitude_; };
    rlTranslatef(offset(), offset(), 0.0F);
  }
  set_drawing(true);
  // background() says whether the world should be drawn over it.
  if (background_.call<bool>()) world.draw(particles);
  overlay_.call<void>();
  set_drawing(false);
  rlPopMatrix();
}

auto Engine::toast() -> void {
  set_drawing(true);
  toast_.call<void>();
  set_drawing(false);
}

auto Engine::shake(float magnitude, float duration) -> void {
  shake_magnitude_ = magnitude;
  shake_time_ = duration;
  fx.aberrate(magnitude * 0.002F);
}

}  // namespace terra
