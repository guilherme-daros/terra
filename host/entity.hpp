#pragma once

#include <algorithm>
#include <string>

#include "luakit/class.hpp"
#include "luakit/enums.hpp"

namespace terra {

enum class Kind { player, enemy, bullet, pickup };

// Anything that lives in the world. The engine owns entities and lends them to
// scripts; scripts may also keep their own fields on them.
struct Entity {
  virtual ~Entity() = default;

  Kind kind = Kind::enemy;
  std::string type;  // id of the definition it was spawned from
  float x = 0.0F;
  float y = 0.0F;
  float vx = 0.0F;
  float vy = 0.0F;
  float angle = 0.0F;
  float radius = 8.0F;
  bool alive = true;
  bool killed = false;  // destroy() rather than remove(): the death hook runs

  auto destroy() -> void {
    if (alive) killed = true;
    alive = false;
  }
  auto remove() -> void { alive = false; }
};

struct Player : Entity {
  float health = 100.0F;
  float max_health = 100.0F;
  int lives = 3;
  float invulnerable = 0.0F;  // seconds after a hit or respawn
  float shield = 0.0F;        // seconds of shield from a powerup
  std::string ship;           // id of the hull being flown
  std::string weapon;         // id of the weapon being fired
  float weapon_time = 0.0F;   // seconds until the default weapon returns
  bool firing = false;        // the trigger is held
  float cooldown = 0.0F;

  // Returns true if the hit counted.
  auto hurt(float amount) -> bool {
    if (invulnerable > 0.0F || shield > 0.0F) return false;
    health -= amount;
    return true;
  }
  auto heal(float amount) -> void { health = std::min(max_health, health + amount); }
};

struct Enemy : Entity {
  int hp = 1;
  int score = 0;
  float contact_damage = 10.0F;
};

struct Bullet : Entity {
  bool hostile = false;
};

struct Pickup : Entity {
  float life = 12.0F;  // seconds before it disappears
};

}  // namespace terra

template <>
struct luakit::EnumNames<terra::Kind> {
  static constexpr luakit::EnumEntry<terra::Kind> k_values[] = {
      {"player", terra::Kind::player},
      {"enemy", terra::Kind::enemy},
      {"bullet", terra::Kind::bullet},
      {"pickup", terra::Kind::pickup},
  };
};

template <>
struct luakit::Metatable<terra::Entity> {
  static constexpr const char *k_name = "terra.Entity";
};
template <>
struct luakit::Metatable<terra::Player> {
  static constexpr const char *k_name = "terra.Player";
  using bases = luakit::Bases<terra::Entity>;
};
template <>
struct luakit::Metatable<terra::Enemy> {
  static constexpr const char *k_name = "terra.Enemy";
  using bases = luakit::Bases<terra::Entity>;
};
template <>
struct luakit::Metatable<terra::Bullet> {
  static constexpr const char *k_name = "terra.Bullet";
  using bases = luakit::Bases<terra::Entity>;
};
template <>
struct luakit::Metatable<terra::Pickup> {
  static constexpr const char *k_name = "terra.Pickup";
  using bases = luakit::Bases<terra::Entity>;
};
