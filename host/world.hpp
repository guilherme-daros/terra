#pragma once

#include <functional>
#include <map>
#include <memory>
#include <random>
#include <set>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "effects.hpp"
#include "entity.hpp"
#include "luakit/callback.hpp"
#include "luakit/coroutine.hpp"
#include "luakit/interpreter.hpp"
#include "luakit/ref.hpp"

namespace terra {

// What a script registered for one type of entity.
struct Definition {
  std::string id;
  std::string mod;  // empty for the base game
  Kind kind = Kind::enemy;
  float radius = 8.0F;
  int hp = 1;
  int score = 0;
  float contact_damage = 10.0F;
  luakit::Function spawn;
  luakit::Function update;
  luakit::Function draw;
  luakit::Function death;
  luakit::Function apply;  // pickups: what collecting one does
};

struct Weapon {
  std::string mod;
  float interval = 0.15F;
  luakit::Function fire;
};

struct Ship {
  std::string id;
  std::string mod;
  std::string name;
  luakit::Function draw;
};

struct WaveScript {
  std::string id;
  std::string mod;
  int after = 1;  // first wave number it takes part in
  luakit::Function run;
};

// What a wave script is handed.
struct Wave {
  int number = 1;
  auto get_number() const -> int { return number; }
};

class World {
 public:
  static constexpr float k_width = 800.0F;
  static constexpr float k_height = 600.0F;
  static constexpr std::size_t k_max_entities = 5000;

  explicit World(luakit::core::State *L) : L_(L) {}

  auto define(Definition definition) -> void;
  auto define_weapon(const std::string &id, Weapon weapon) -> void;
  auto define_ship(Ship ship) -> void;
  auto define_wave(WaveScript wave) -> void;
  auto spawn(std::string_view id, float x, float y) -> Entity *;
  auto spawn_at_edge(std::string_view id) -> Entity *;

  // Which mod's code is running: names resolve to its own content first.
  auto current_mod() const -> const std::string & { return current_; }
  auto set_current_mod(std::string mod) -> void { current_ = std::move(mod); }
  // The id a mod's script means by `name`.
  auto qualify(std::string_view name) const -> std::string;

  // Runs a script function on behalf of its owner. An error in a mod is
  // reported through on_mod_error and returns false; one in the base game
  // propagates.
  template <typename... A>
  auto invoke(const std::string &owner, const luakit::Function &function, A &&...args) -> bool {
    if (!function || is_removed(owner)) return false;
    const std::string previous = std::exchange(current_, owner);
    try {
      function.call<void>(std::forward<A>(args)...);
    } catch (const luakit::Error &error) {
      current_ = previous;
      if (owner.empty()) throw;
      fail(owner, error.what());
      return false;
    }
    qualify_player();
    current_ = previous;
    return true;
  }

  std::function<void(const std::string &mod, const std::string &message)> on_mod_error;

  // Drops everything a mod registered and everything it spawned.
  auto remove_mod(const std::string &mod) -> void;
  auto allow_mod(const std::string &mod) -> void { removed_.erase(mod); }
  // Between these, a mod registers its content again. Entities pick up the new
  // hooks; whatever it no longer registers is dropped with its entities.
  auto begin_reload(const std::string &mod) -> void;
  auto end_reload() -> void;

  auto start_wave(int number) -> void;
  auto waves_running() const -> bool { return !waves_.empty(); }

  auto ships() const -> std::vector<std::string>;
  auto ship(std::string_view id) const -> const Ship &;
  auto powerups() const -> std::vector<std::string>;

  // One frame: move everything, run update hooks, report overlapping pairs to
  // `collide`, then drop whatever died. Every hook is a separate call from C++,
  // so each gets its own instruction budget.
  auto step(float dt, const luakit::Function &collide) -> void;
  auto draw(const Particles &particles) -> void;
  auto clear() -> void;

  auto list(Kind kind) const -> std::vector<Entity *>;
  auto count(Kind kind) const -> int;
  auto player() const -> Player *;

 private:
  struct Slot {
    std::unique_ptr<Entity> entity;
    // Keeps the Lua object alive, and with it the fields scripts set on it.
    luakit::Ref pin;
    const Definition *definition = nullptr;
  };

  auto find(std::string_view id) const -> const Definition &;
  auto retire(const std::string &id) -> void;
  auto drop_extras(const std::string &mod) -> void;  // weapons, ships, waves
  auto is_removed(const std::string &mod) const -> bool { return !mod.empty() && removed_.contains(mod); }
  auto fail(const std::string &mod, const std::string &message) -> void;
  auto qualify_player() -> void;
  auto run_waves(float dt) -> void;
  auto run_player(Player &player, float dt) -> void;
  auto draw_slot(const Slot &slot) -> void;
  auto draw_part(const std::string &owner, const luakit::Function &function, Entity *entity) -> void;
  auto collisions() const -> std::vector<std::pair<Entity *, Entity *>>;
  auto sweep() -> void;

  luakit::core::State *L_;
  std::map<std::string, std::unique_ptr<Definition>, std::less<>> definitions_;
  // Shared, so that one stays valid while its own hook removes its mod.
  std::map<std::string, std::shared_ptr<const Weapon>, std::less<>> weapons_;
  std::vector<std::shared_ptr<const Ship>> ships_;  // in the order they were registered
  std::vector<std::unique_ptr<Slot>> slots_;

  struct RunningWave {
    std::string mod;
    float age = 0.0F;
    int number = 1;
    float sleeping = 0.0F;
    bool started = false;
    luakit::Coroutine coroutine;
  };
  std::vector<WaveScript> wave_scripts_;
  std::vector<std::unique_ptr<RunningWave>> waves_;
  // Spawn hooks owed to mods whose entity someone else created.
  std::vector<Entity *> pending_;
  // Definitions of removed mods, kept while their entities are still around.
  std::vector<std::unique_ptr<Definition>> retired_;
  std::set<std::string> removed_;
  std::set<std::string> stale_;  // ids not yet registered again during a reload
  std::string current_;
  std::mt19937 rng_{std::random_device{}()};
};

}  // namespace terra

template <>
struct luakit::Metatable<terra::Wave> {
  static constexpr const char *k_name = "terra.Wave";
};
