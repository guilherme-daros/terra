#include <string>
#include <tuple>
#include <vector>

#include "engine.hpp"
#include "gfx.hpp"
#include "luakit/class.hpp"
#include "luakit/library.hpp"

namespace terra {
namespace {

// The bound functions are free functions, so they reach the engine through this.
Engine *g_engine = nullptr;

auto spawn(const std::string &id, float x, float y) -> Entity * { return g_engine->world.spawn(id, x, y); }
auto player() -> Player * { return g_engine->world.player(); }
auto list(Kind kind) -> std::vector<Entity *> { return g_engine->world.list(kind); }
auto count(Kind kind) -> int { return g_engine->world.count(kind); }
auto clear() -> void { g_engine->world.clear(); }

auto define(Kind kind, const luakit::Table &spec) -> void {
  Definition d;
  d.kind = kind;
  d.id = spec.get<std::string>("id");
  d.radius = spec.get_or<float>("radius", d.radius);
  d.hp = spec.get_or<int>("hp", d.hp);
  d.score = spec.get_or<int>("score", d.score);
  d.contact_damage = spec.get_or<float>("contact_damage", d.contact_damage);
  d.spawn = spec.get_or<luakit::Function>("spawn", {});
  d.update = spec.get_or<luakit::Function>("update", {});
  d.draw = spec.get_or<luakit::Function>("draw", {});
  d.death = spec.get_or<luakit::Function>("death", {});
  g_engine->world.define(std::move(d));
}

auto define_player(const luakit::Table &spec) -> void { define(Kind::player, spec); }
auto define_enemy(const luakit::Table &spec) -> void { define(Kind::enemy, spec); }
auto define_bullet(const luakit::Table &spec) -> void { define(Kind::bullet, spec); }

auto is_down(Key key) -> bool { return g_engine->input.down.contains(key); }
auto mouse_down() -> bool { return g_engine->input.mouse_down; }
auto mouse_position() -> std::tuple<float, float> { return {g_engine->input.mouse_x, g_engine->input.mouse_y}; }

auto quit() -> void { g_engine->quit = true; }
auto time() -> float { return g_engine->time; }

// Runs another file of the base game and returns what it returns.
auto include(const std::string &name) -> luakit::Ref {
  return g_engine->lua.load<luakit::Ref>(base_script(name));
}

auto register_classes(luakit::core::State *L) -> void {
  luakit::Class<Entity>(L, "world")
      .prop<&Entity::x>("x")
      .prop<&Entity::y>("y")
      .prop<&Entity::vx>("vx")
      .prop<&Entity::vy>("vy")
      .prop<&Entity::angle>("angle")
      .prop<&Entity::radius>("radius")
      .ro_prop<&Entity::kind>("kind")
      .ro_prop<&Entity::type>("type")
      .ro_prop<&Entity::alive>("alive")
      .method<&Entity::destroy>("destroy")
      .method<&Entity::remove>("remove")
      .build();
  luakit::Class<Player>(L, "world")
      .prop<&Player::health>("health")
      .prop<&Player::max_health>("max_health")
      .prop<&Player::lives>("lives")
      .prop<&Player::invulnerable>("invulnerable")
      .method<&Player::hurt>("hurt")
      .method<&Player::heal>("heal")
      .build();
  luakit::Class<Enemy>(L, "world")
      .prop<&Enemy::hp>("hp")
      .prop<&Enemy::score>("score")
      .prop<&Enemy::contact_damage>("contact_damage")
      .build();
  luakit::Class<Bullet>(L, "world").prop<&Bullet::hostile>("hostile").build();
}

auto open_world(luakit::core::State *L) -> int {
  return luakit::Library(L, "world")
      .fn<spawn>("spawn")
      .fn<player>("player")
      .fn<list>("list")
      .fn<count>("count")
      .fn<clear>("clear")
      .build_module();
}

auto open_game(luakit::core::State *L) -> int {
  return luakit::Library(L, "game")
      .fn<define_player>("player")
      .fn<define_enemy>("enemy")
      .fn<define_bullet>("bullet")
      .build_module();
}

auto open_input(luakit::core::State *L) -> int {
  return luakit::Library(L, "input")
      .fn<is_down>("isDown")
      .fn<mouse_down>("mouseDown")
      .fn<mouse_position>("mousePosition")
      .build_module();
}

auto open_app(luakit::core::State *L) -> int {
  return luakit::Library(L, "app").fn<quit>("quit").fn<time>("time").fn<include>("include").build_module();
}

}  // namespace

auto register_api(Engine &engine) -> void {
  g_engine = &engine;
  register_classes(engine.lua.raw());
  engine.lua.preload({"gfx", open_gfx})
      .preload({"world", open_world})
      .preload({"game", open_game})
      .preload({"input", open_input})
      .preload({"app", open_app});
  engine.lua.script(
      "gfx, world, game, input, app = require('gfx'), require('world'), require('game'), "
      "require('input'), require('app')\n"
      "include = app.include",
      "=api");
}

}  // namespace terra
