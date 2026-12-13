#pragma once

#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "effects.hpp"
#include "entity.hpp"
#include "luakit/callback.hpp"
#include "luakit/interpreter.hpp"
#include "luakit/ref.hpp"

namespace terra {

// What a script registered for one type of entity.
struct Definition {
  std::string id;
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
  float interval = 0.15F;
  luakit::Function fire;
};

struct Ship {
  std::string id;
  std::string name;
  luakit::Function draw;
};

class World {
 public:
  static constexpr float k_width = 800.0F;
  static constexpr float k_height = 600.0F;

  explicit World(luakit::core::State *L) : L_(L) {}

  auto define(Definition definition) -> void;
  auto define_weapon(const std::string &id, Weapon weapon) -> void;
  auto define_ship(Ship ship) -> void;
  auto spawn(std::string_view id, float x, float y) -> Entity *;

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
  auto run_player(Player &player, float dt) -> void;
  auto draw_slot(const Slot &slot) -> void;
  auto collisions() const -> std::vector<std::pair<Entity *, Entity *>>;
  auto sweep() -> void;

  luakit::core::State *L_;
  std::map<std::string, std::unique_ptr<Definition>, std::less<>> definitions_;
  std::map<std::string, Weapon, std::less<>> weapons_;
  std::vector<Ship> ships_;  // in the order they were registered
  std::vector<std::unique_ptr<Slot>> slots_;
};

}  // namespace terra
