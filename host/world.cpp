#include "world.hpp"

#include <cmath>
#include <utility>

#include <raylib.h>
#include <rlgl.h>

#include "luakit/userdata.hpp"

namespace terra {
namespace {

// Pushes the entity as its concrete class and takes a registry reference to it.
template <typename T>
auto pin_as(luakit::core::State *L, Entity *entity) -> luakit::Ref {
  luakit::Userdata<T>::push_ref(L, static_cast<T *>(entity));
  return luakit::Ref::pop(L);
}

// Which pairs matter: the second of each pair is the one being run into.
auto collides(const Entity &a, const Entity &b) -> bool {
  if (a.kind == Kind::bullet) {
    const bool hostile = static_cast<const Bullet &>(a).hostile;
    return hostile ? b.kind == Kind::player : b.kind == Kind::enemy;
  }
  return (a.kind == Kind::enemy || a.kind == Kind::pickup) && b.kind == Kind::player;
}

}  // namespace

auto World::define(Definition definition) -> void {
  auto &slot = definitions_[definition.id];
  // Replaced in place, so entities that already exist pick up the new hooks.
  if (slot) {
    *slot = std::move(definition);
  } else {
    slot = std::make_unique<Definition>(std::move(definition));
  }
}

auto World::define_weapon(const std::string &id, Weapon weapon) -> void { weapons_[id] = std::move(weapon); }

auto World::define_ship(Ship ship) -> void {
  for (auto &existing : ships_) {
    if (existing.id == ship.id) {
      existing = std::move(ship);
      return;
    }
  }
  ships_.push_back(std::move(ship));
}

auto World::ships() const -> std::vector<std::string> {
  std::vector<std::string> ids;
  for (const auto &ship : ships_) ids.push_back(ship.id);
  return ids;
}

auto World::ship(std::string_view id) const -> const Ship & {
  for (const auto &ship : ships_) {
    if (ship.id == id) return ship;
  }
  throw luakit::Error("no ship called '" + std::string(id) + "'");
}

auto World::powerups() const -> std::vector<std::string> {
  std::vector<std::string> ids;
  for (const auto &[id, definition] : definitions_) {
    if (definition->kind == Kind::pickup) ids.push_back(id);
  }
  return ids;
}

auto World::find(std::string_view id) const -> const Definition & {
  const auto it = definitions_.find(id);
  if (it == definitions_.end()) throw luakit::Error("nothing is registered as '" + std::string(id) + "'");
  return *it->second;
}

auto World::spawn(std::string_view id, float x, float y) -> Entity * {
  const Definition &definition = find(id);
  auto slot = std::make_unique<Slot>();
  slot->definition = &definition;

  switch (definition.kind) {
    case Kind::player: slot->entity = std::make_unique<Player>(); break;
    case Kind::bullet: slot->entity = std::make_unique<Bullet>(); break;
    case Kind::pickup: slot->entity = std::make_unique<Pickup>(); break;
    case Kind::enemy: {
      auto enemy = std::make_unique<Enemy>();
      enemy->hp = definition.hp;
      enemy->score = definition.score;
      enemy->contact_damage = definition.contact_damage;
      slot->entity = std::move(enemy);
      break;
    }
  }

  Entity *entity = slot->entity.get();
  entity->kind = definition.kind;
  entity->type = definition.id;
  entity->radius = definition.radius;
  entity->x = x;
  entity->y = y;

  switch (definition.kind) {
    case Kind::player: slot->pin = pin_as<Player>(L_, entity); break;
    case Kind::bullet: slot->pin = pin_as<Bullet>(L_, entity); break;
    case Kind::enemy: slot->pin = pin_as<Enemy>(L_, entity); break;
    case Kind::pickup: slot->pin = pin_as<Pickup>(L_, entity); break;
  }

  slots_.push_back(std::move(slot));
  if (definition.spawn) definition.spawn.call<void>(entity);
  return entity;
}

auto World::step(float dt, const luakit::Function &collide) -> void {
  // Hooks may spawn, which grows slots_, so index up to the size we started at.
  const std::size_t count = slots_.size();
  for (std::size_t i = 0; i < count; ++i) {
    Entity &entity = *slots_[i]->entity;
    if (!entity.alive) continue;
    entity.x += entity.vx * dt;
    entity.y += entity.vy * dt;
    const Definition &definition = *slots_[i]->definition;
    if (definition.update) definition.update.call<void>(&entity, dt);
    if (entity.kind == Kind::player && entity.alive) run_player(static_cast<Player &>(entity), dt);
  }

  for (const auto &[a, b] : collisions()) {
    if (!a->alive || !b->alive) continue;
    if (a->kind == Kind::pickup) {
      const Definition &definition = find(a->type);
      if (definition.apply) definition.apply.call<void>(b);
      a->destroy();
    } else {
      collide.call<void>(a, b);
    }
  }

  sweep();
}

auto World::run_player(Player &player, float dt) -> void {
  player.invulnerable = std::max(0.0F, player.invulnerable - dt);
  player.shield = std::max(0.0F, player.shield - dt);
  player.cooldown -= dt;
  if (player.weapon_time > 0.0F) {
    player.weapon_time -= dt;
    if (player.weapon_time <= 0.0F) {
      player.weapon_time = 0.0F;
      player.weapon.clear();
    }
  }
  if (!player.firing || player.cooldown > 0.0F) return;
  const auto it = weapons_.find(player.weapon.empty() ? std::string("single") : player.weapon);
  if (it == weapons_.end()) throw luakit::Error("no weapon called '" + player.weapon + "'");
  player.cooldown = it->second.interval;
  it->second.fire.call<void>(&player);
}

auto World::collisions() const -> std::vector<std::pair<Entity *, Entity *>> {
  // A uniform grid. Entities are bucketed by centre, and each one searches as
  // many cells around it as the largest radius requires.
  constexpr float k_cell = 64.0F;
  std::map<std::pair<int, int>, std::vector<Entity *>> grid;
  float largest = 0.0F;
  const auto cell = [](float v) { return static_cast<int>(std::floor(v / k_cell)); };

  for (const auto &slot : slots_) {
    Entity *e = slot->entity.get();
    if (!e->alive) continue;
    grid[{cell(e->x), cell(e->y)}].push_back(e);
    largest = std::max(largest, e->radius);
  }

  std::vector<std::pair<Entity *, Entity *>> pairs;
  for (const auto &slot : slots_) {
    Entity *a = slot->entity.get();
    if (!a->alive || a->kind == Kind::player) continue;
    const float reach = a->radius + largest;
    for (int cx = cell(a->x - reach); cx <= cell(a->x + reach); ++cx) {
      for (int cy = cell(a->y - reach); cy <= cell(a->y + reach); ++cy) {
        const auto it = grid.find({cx, cy});
        if (it == grid.end()) continue;
        for (Entity *b : it->second) {
          if (!collides(*a, *b)) continue;
          const float dx = a->x - b->x;
          const float dy = a->y - b->y;
          const float r = a->radius + b->radius;
          if (dx * dx + dy * dy < r * r) pairs.emplace_back(a, b);
        }
      }
    }
  }
  return pairs;
}

auto World::sweep() -> void {
  // Death hooks may spawn (an asteroid splitting), so index rather than iterate.
  for (std::size_t i = 0; i < slots_.size(); ++i) {
    Slot &slot = *slots_[i];
    if (slot.entity->alive || !slot.entity->killed) continue;
    slot.entity->killed = false;
    if (slot.definition->death) slot.definition->death.call<void>(slot.entity.get());
  }

  std::erase_if(slots_, [this](const std::unique_ptr<Slot> &slot) {
    if (slot->entity->alive) return false;
    // A script still holding the object gets an error, not freed memory.
    luakit::Userdata<Entity>::invalidate(L_, slot->entity.get());
    return true;
  });
}

auto World::draw_slot(const Slot &slot) -> void {
  Entity *entity = slot.entity.get();
  rlPushMatrix();
  rlTranslatef(entity->x, entity->y, 0.0F);
  rlRotatef(entity->angle * RAD2DEG, 0.0F, 0.0F, 1.0F);
  if (slot.definition->draw) slot.definition->draw.call<void>(entity);
  if (entity->kind == Kind::player) {
    const auto &hull = static_cast<Player *>(entity)->ship;
    if (!hull.empty()) ship(hull).draw.call<void>(entity);
  }
  rlPopMatrix();
}

auto World::draw(const Particles &particles) -> void {
  const auto layer = [this](Kind kind) {
    for (std::size_t i = 0; i < slots_.size(); ++i) {
      if (slots_[i]->entity->alive && slots_[i]->entity->kind == kind) draw_slot(*slots_[i]);
    }
  };
  layer(Kind::bullet);
  layer(Kind::enemy);
  layer(Kind::pickup);
  particles.draw();
  layer(Kind::player);
}

auto World::clear() -> void {
  for (auto &slot : slots_) slot->entity->remove();
}

auto World::list(Kind kind) const -> std::vector<Entity *> {
  std::vector<Entity *> found;
  for (const auto &slot : slots_) {
    if (slot->entity->alive && slot->entity->kind == kind) found.push_back(slot->entity.get());
  }
  return found;
}

auto World::count(Kind kind) const -> int { return static_cast<int>(list(kind).size()); }

auto World::player() const -> Player * {
  const auto found = list(Kind::player);
  return found.empty() ? nullptr : static_cast<Player *>(found.front());
}

}  // namespace terra
