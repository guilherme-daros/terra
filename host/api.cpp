#include <algorithm>
#include <cstdio>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

#include "engine.hpp"
#include "gfx.hpp"
#include "luakit/coroutine.hpp"
#include "luakit/doc.hpp"
#include "luakit/function.hpp"
#include "luakit/variadic.hpp"
#include "luakit/class.hpp"
#include "luakit/library.hpp"

namespace terra {
enum class Effect { crt, bloom, chromatic };
}  // namespace terra

template <>
struct luakit::EnumNames<terra::Effect> {
  static constexpr luakit::EnumEntry<terra::Effect> k_values[] = {
      {"crt", terra::Effect::crt}, {"bloom", terra::Effect::bloom}, {"chromatic", terra::Effect::chromatic}};
};

namespace terra {
namespace {

// The bound functions are free functions, so they reach the engine through this.
Engine *g_engine = nullptr;

auto spawn(const std::string &id, float x, float y) -> Entity * { return g_engine->world.spawn(id, x, y); }
auto player() -> Player * { return g_engine->world.player(); }
auto list(Kind kind) -> std::vector<Entity *> { return g_engine->world.list(kind); }
auto count(Kind kind) -> int { return g_engine->world.count(kind); }
auto clear() -> void { g_engine->world.clear(); }
auto ships() -> std::vector<std::string> { return g_engine->world.ships(); }
auto ship_name(const std::string &id) -> std::string { return g_engine->world.ship(id).name; }
auto powerups() -> std::vector<std::string> { return g_engine->world.powerups(); }

// Content registered by a mod is named "mod:id", and only while it loads.
auto own_id(const luakit::Table &spec) -> std::string {
  const auto id = spec.get<std::string>("id");
  const std::string &mod = g_engine->world.current_mod();
  if (mod.empty()) return id;
  if (!g_engine->mods.loading()) throw luakit::Error("content can only be registered while the mod loads");
  if (id.empty() || id.find(':') != std::string::npos) throw luakit::Error("bad id '" + id + "'");
  return mod + ":" + id;
}

auto define_weapon(const luakit::Table &spec) -> void {
  const float interval = std::clamp(spec.get_or<float>("interval", 0.15F), 0.03F, 10.0F);
  g_engine->world.define_weapon(own_id(spec), {g_engine->world.current_mod(), interval, spec.get<luakit::Function>("fire")});
}
auto define_ship(const luakit::Table &spec) -> void {
  const auto id = own_id(spec);
  g_engine->world.define_ship(
      {id, g_engine->world.current_mod(), spec.get_or<std::string>("name", id), spec.get<luakit::Function>("draw")});
}
auto define_wave(const luakit::Table &spec) -> void {
  g_engine->world.define_wave(
      {own_id(spec), g_engine->world.current_mod(), spec.get_or<int>("after", 1), spec.get<luakit::Function>("run")});
}

auto start_wave(int number) -> void { g_engine->world.start_wave(number); }
auto waves_running() -> bool { return g_engine->world.waves_running(); }

auto wave_spawn(Wave &, const std::string &id, std::optional<float> x, std::optional<float> y) -> Entity * {
  if (x && y) return g_engine->world.spawn(id, *x, *y);
  return g_engine->world.spawn_at_edge(id);
}
// Yields the pause back to the engine, which resumes the script after it.
auto wave_sleep(Wave &, float seconds) -> float { return seconds > 0.0F ? std::min(seconds, 3600.0F) : 0.0F; }

// Mod file access, always relative to the running mod.
auto include_mod(const std::string &path) -> void { g_engine->mods.include(path); }

auto suffix(const std::string &path, std::initializer_list<const char *> allowed) -> std::string {
  for (const char *end : allowed) {
    if (path.ends_with(end)) return end;
  }
  throw luakit::Error("unsupported file type: " + path);
}

auto own_name(const std::string &name) -> std::string {
  const std::string &mod = g_engine->world.current_mod();
  return mod.empty() ? name : mod + ":" + name;
}

auto image(const std::string &path) -> int {
  const std::string extension = suffix(path, {".png"});
  std::string bytes = g_engine->mods.read(path);
  // A tiny file can describe an enormous picture: check the header first.
  if (bytes.size() < 24) throw luakit::Error("not a PNG: " + path);
  const auto size = [&](std::size_t at) {
    std::uint32_t value = 0;
    for (std::size_t i = at; i < at + 4; ++i) value = value << 8 | static_cast<unsigned char>(bytes[i]);
    return value;
  };
  if (size(16) > 2048 || size(20) > 2048) throw luakit::Error(path + " is larger than 2048 pixels");
  return add_image(own_name(path), extension, std::move(bytes));
}

auto emit(float x, float y, int count, float r, float g, float b, float min_speed, float max_speed, float min_life,
          float max_life, float size) -> void {
  const auto channel = [](float v) { return static_cast<unsigned char>(std::clamp(v, 0.0F, 1.0F) * 255.0F); };
  g_engine->particles.emit(x, y, count, {channel(r), channel(g), channel(b), 255}, min_speed, max_speed, min_life,
                           max_life, size);
}
auto update_particles(float dt) -> void { g_engine->particles.update(dt); }
auto draw_particles() -> void { g_engine->particles.draw(); }  // base game only
auto clear_particles() -> void { g_engine->particles.clear(); }
auto draw_stars() -> void { g_engine->stars.draw(); }

auto laser(const std::string &name, float from, float to, float duration) -> void {
  g_engine->audio.laser(own_name(name), from, to, duration);
}
auto noise(const std::string &name, float duration) -> void { g_engine->audio.noise(own_name(name), duration); }
auto tone(const std::string &name, float from, float to, float duration, const std::string &wave) -> void {
  g_engine->audio.tone(own_name(name), from, to, duration, wave);
}
auto arpeggio(const std::string &name, const std::vector<float> &notes, float duration) -> void {
  g_engine->audio.arpeggio(own_name(name), notes, duration);
}
auto load_sound(const std::string &name, const std::string &path) -> void {
  const std::string extension = suffix(path, {".wav", ".ogg"});
  g_engine->audio.decode(own_name(name), extension, g_engine->mods.read(path));
}
// A mod's own sound if it has one by this name, else the base game's.
auto play(const std::string &name) -> void {
  const std::string own = own_name(name);
  g_engine->audio.play(g_engine->audio.has(own) ? own : name);
}

auto mod_ids() -> std::vector<std::string> {
  std::vector<std::string> ids;
  for (const auto &mod : g_engine->mods.list()) ids.push_back(mod.id.empty() ? mod.name : mod.id);
  return ids;
}
auto mod_error(const std::string &id) -> std::string {
  for (const auto &mod : g_engine->mods.list()) {
    if (mod.id == id || (mod.id.empty() && mod.name == id)) return mod.error;
  }
  throw luakit::Error("no mod called '" + id + "'");
}

auto toggle(Effect effect) -> bool {
  PostFx &fx = g_engine->fx;
  bool &flag = effect == Effect::crt ? fx.crt : (effect == Effect::bloom ? fx.bloom : fx.chromatic);
  flag = !flag;
  return flag;
}
auto aberrate(float amount) -> void { g_engine->fx.aberrate(amount); }
auto shake(float magnitude, float duration) -> void { g_engine->shake(magnitude, duration); }

auto own_id(const luakit::Table &spec) -> std::string;

auto define(Kind kind, const luakit::Table &spec) -> void {
  Definition d;
  d.kind = kind;
  d.id = own_id(spec);
  d.mod = g_engine->world.current_mod();
  d.radius = std::clamp(spec.get_or<float>("radius", d.radius), 0.0F, 200.0F);
  d.hp = spec.get_or<int>("hp", d.hp);
  d.score = spec.get_or<int>("score", d.score);
  d.contact_damage = spec.get_or<float>("contact_damage", d.contact_damage);
  d.spawn = spec.get_or<luakit::Function>("spawn", {});
  d.update = spec.get_or<luakit::Function>("update", {});
  d.draw = spec.get_or<luakit::Function>("draw", {});
  d.death = spec.get_or<luakit::Function>("death", {});
  d.apply = spec.get_or<luakit::Function>("apply", {});
  g_engine->world.define(std::move(d));
}

auto define_player(const luakit::Table &spec) -> void { define(Kind::player, spec); }
auto define_enemy(const luakit::Table &spec) -> void { define(Kind::enemy, spec); }
auto define_bullet(const luakit::Table &spec) -> void { define(Kind::bullet, spec); }
auto define_powerup(const luakit::Table &spec) -> void { define(Kind::pickup, spec); }

auto is_down(Key key) -> bool { return g_engine->input.down.contains(key); }
auto mouse_down() -> bool { return g_engine->input.mouse_down; }
auto mouse_position() -> std::tuple<float, float> { return {g_engine->input.mouse_x, g_engine->input.mouse_y}; }

auto quit() -> void { g_engine->quit = true; }
auto log_lines() -> std::vector<std::string> { return {g_engine->log.begin(), g_engine->log.end()}; }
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
      .prop<&Player::shield>("shield")
      .prop<&Player::ship>("ship")
      .prop<&Player::weapon>("weapon")
      .prop<&Player::weapon_time>("weapon_time")
      .prop<&Player::firing>("firing")
      .method<&Player::hurt>("hurt")
      .method<&Player::heal>("heal")
      .build();
  luakit::Class<Enemy>(L, "world")
      .prop<&Enemy::hp>("hp")
      .prop<&Enemy::score>("score")
      .prop<&Enemy::contact_damage>("contact_damage")
      .build();
  luakit::Class<Bullet>(L, "world").prop<&Bullet::hostile>("hostile").build();
  luakit::Class<Pickup>(L, "world").prop<&Pickup::life>("life").build();
  luakit::Class<Wave>(L, "world")
      .accessor<&Wave::get_number>("number")
      .raw_method("spawn", luakit::fn<wave_spawn>)
      .raw_method("sleep", luakit::yielding<wave_sleep>)
      .build();
}

auto open_world(luakit::core::State *L) -> int {
  return luakit::Library(L, "world")
      .fn<spawn>("spawn")
      .fn<player>("player")
      .fn<list>("list")
      .fn<count>("count")
      .fn<clear>("clear")
      .fn<ships>("ships")
      .fn<ship_name>("shipName")
      .fn<powerups>("powerups")
      .fn<start_wave>("startWave")
      .fn<waves_running>("wavesRunning")
      .build_module();
}

auto open_game(luakit::core::State *L) -> int {
  return luakit::Library(L, "game")
      .fn<define_player>("player")
      .fn<define_enemy>("enemy")
      .fn<define_bullet>("bullet")
      .fn<define_powerup>("powerup")
      .fn<define_weapon>("weapon")
      .fn<define_ship>("ship")
      .fn<define_wave>("wave")
      .build_module();
}

auto open_particles(luakit::core::State *L) -> int {
  return luakit::Library(L, "particles")
      .fn<emit>("emit")
      .fn<update_particles>("update")
      .fn<draw_particles>("draw")
      .fn<clear_particles>("clear")
      .build_module();
}

auto open_stars(luakit::core::State *L) -> int { return luakit::Library(L, "stars").fn<draw_stars>("draw").build_module(); }

auto open_audio(luakit::core::State *L) -> int {
  return luakit::Library(L, "audio")
      .fn<laser>("laser")
      .fn<noise>("noise")
      .fn<tone>("tone")
      .fn<arpeggio>("arpeggio")
      .fn<load_sound>("load")
      .fn<play>("play")
      .build_module();
}

auto open_mods(luakit::core::State *L) -> int {
  return luakit::Library(L, "mods").fn<mod_ids>("ids").fn<mod_error>("error").build_module();
}

auto open_fx(luakit::core::State *L) -> int {
  return luakit::Library(L, "fx").fn<toggle>("toggle").fn<aberrate>("aberrate").fn<shake>("shake").build_module();
}

auto open_input(luakit::core::State *L) -> int {
  return luakit::Library(L, "input")
      .fn<is_down>("isDown")
      .fn<mouse_down>("mouseDown")
      .fn<mouse_position>("mousePosition")
      .build_module();
}

auto open_app(luakit::core::State *L) -> int {
  return luakit::Library(L, "app").fn<quit>("quit").fn<time>("time").fn<include>("include").fn<log_lines>("log").build_module();
}

}  // namespace

auto emit_defs(const std::string &directory) -> void {
  for (const char *module : {"world", "game", "gfx", "input", "audio", "particles", "app"}) {
    const std::string path = directory + "/" + module + ".lua";
    const std::unique_ptr<std::FILE, int (*)(std::FILE *)> file(std::fopen(path.c_str(), "wb"), std::fclose);
    const std::string text = luakit::doc::emit_module(module);
    if (!file || std::fwrite(text.data(), 1, text.size(), file.get()) != text.size()) {
      throw luakit::Error("cannot write " + path);
    }
  }
}

auto register_api(Engine &engine) -> void {
  g_engine = &engine;
  register_classes(engine.lua.raw());
  engine.lua.preload({"gfx", open_gfx})
      .preload({"world", open_world})
      .preload({"game", open_game})
      .preload({"input", open_input})
      .preload({"app", open_app})
      .preload({"particles", open_particles})
      .preload({"stars", open_stars})
      .preload({"audio", open_audio})
      .preload({"fx", open_fx})
      .preload({"mods", open_mods});
  engine.lua.script(
      "gfx, world, game, input, app = require('gfx'), require('world'), require('game'), "
      "require('input'), require('app')\n"
      "particles, stars, audio, fx = require('particles'), require('stars'), require('audio'), require('fx')\n"
      "include = app.include\n"
      "mods = require('mods')\n"
      ,
      "=api");
  // Additions that only make sense on tables that exist by now.
  auto gfx = engine.lua.global<luakit::Table>("gfx");
  luakit::core::State *L = engine.lua.raw();
  gfx.push(L);
  luakit::core::pushcfunction(L, luakit::fn<image>);
  luakit::core::setfield(L, -2, "image");
  luakit::core::pop(L, 1);
  luakit::core::pushcfunction(L, luakit::fn<include_mod>);
  luakit::core::setglobal(L, "include_mod");
}

}  // namespace terra
