#include "engine.hpp"

#include "game_scripts.hpp"

namespace terra {

// The generated header defines globals, so only this file may include it.
auto base_script(const std::string &name) -> luakit::Script { return luakit::game::script("game/" + name); }

Engine::Engine(const luakit::Limits &limits) : lua(limits), world(lua.raw()) {
  lua.openlibs();
  register_api(*this);
}

auto Engine::load_game() -> void {
  const auto game = lua.load<luakit::Table>(base_script("main.lua"));
  update_ = game.get<luakit::Function>("update");
  collide_ = game.get<luakit::Function>("collide");
  keypressed_ = game.get<luakit::Function>("keypressed");
  mousepressed_ = game.get<luakit::Function>("mousepressed");
  background_ = game.get<luakit::Function>("background");
  overlay_ = game.get<luakit::Function>("overlay");
}

auto Engine::update(float dt) -> void {
  time += dt;
  for (const Key key : input.pressed) keypressed_.call<void>(key);
  if (input.mouse_pressed) mousepressed_.call<void>();
  // The script says whether the world is running (it is not while paused).
  if (update_.call<bool>(dt)) world.step(dt, collide_);
}

auto Engine::draw() -> void {
  // background() says whether the world should be drawn over it.
  if (background_.call<bool>()) world.draw();
  overlay_.call<void>();
}

}  // namespace terra
