#include "world.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

#include <raylib.h>
#include <rlgl.h>

#include "gfx.hpp"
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
  stale_.erase(definition.id);
  auto &slot = definitions_[definition.id];
  // Replaced in place, so entities that already exist pick up the new hooks.
  if (slot) {
    *slot = std::move(definition);
  } else {
    slot = std::make_unique<Definition>(std::move(definition));
  }
}

auto World::define_weapon(const std::string &id, Weapon weapon) -> void {
  weapons_[id] = std::make_shared<const Weapon>(std::move(weapon));
}

auto World::define_wave(WaveScript wave) -> void {
  for (auto &existing : wave_scripts_) {
    if (existing.id == wave.id) {
      existing = std::move(wave);
      return;
    }
  }
  wave_scripts_.push_back(std::move(wave));
}

auto World::qualify(std::string_view name) const -> std::string {
  if (current_.empty() || name.find(':') != std::string_view::npos) return std::string(name);
  const std::string own = current_ + ":" + std::string(name);
  if (definitions_.contains(own) || weapons_.contains(own)) return own;
  for (const auto &ship : ships_) {
    if (ship->id == own) return own;
  }
  return std::string(name);
}

// Lets a mod write `player.weapon = "zap"` for its own weapon.
auto World::qualify_player() -> void {
  Player *p = current_.empty() ? nullptr : player();
  if (p == nullptr) return;
  if (!p->weapon.empty()) p->weapon = qualify(p->weapon);
  if (!p->ship.empty()) p->ship = qualify(p->ship);
}

auto World::fail(const std::string &mod, const std::string &message) -> void {
  remove_mod(mod);
  if (on_mod_error) on_mod_error(mod, message);
}

auto World::retire(const std::string &id) -> void {
  const auto it = definitions_.find(id);
  if (it == definitions_.end()) return;
  for (auto &slot : slots_) {
    if (slot->definition == it->second.get()) slot->entity->remove();
  }
  retired_.push_back(std::move(it->second));
  definitions_.erase(it);
}

auto World::drop_extras(const std::string &mod) -> void {
  std::erase_if(weapons_, [&](const auto &entry) { return entry.second->mod == mod; });
  std::erase_if(ships_, [&](const auto &ship) { return ship->mod == mod; });
  std::erase_if(wave_scripts_, [&](const WaveScript &wave) { return wave.mod == mod; });
}

auto World::remove_mod(const std::string &mod) -> void {
  if (mod.empty()) return;
  removed_.insert(mod);
  std::vector<std::string> ids;
  for (const auto &[id, definition] : definitions_) {
    if (definition->mod == mod) ids.push_back(id);
  }
  for (const auto &id : ids) retire(id);
  drop_extras(mod);
  if (Player *p = player()) {
    if (p->weapon.starts_with(mod + ":")) p->weapon.clear();
    if (p->ship.starts_with(mod + ":")) p->ship = ships_.empty() ? std::string() : ships_.front()->id;
  }
}

auto World::begin_reload(const std::string &mod) -> void {
  stale_.clear();
  for (const auto &[id, definition] : definitions_) {
    if (definition->mod == mod) stale_.insert(id);
  }
  drop_extras(mod);
  std::erase_if(waves_, [&](const auto &wave) { return wave->mod == mod; });
}

auto World::end_reload() -> void {
  for (const auto &id : stale_) retire(id);
  stale_.clear();
}

auto World::start_wave(int number) -> void {
  waves_.clear();
  for (const auto &script : wave_scripts_) {
    if (number < script.after) continue;
    auto *L = L_;
    script.run.push(L);
    auto wave = std::make_unique<RunningWave>(
        RunningWave{script.mod, 0.0F, number, 0.0F, false, luakit::Coroutine::from_stack(L, -1)});
    luakit::core::pop(L, 1);
    waves_.push_back(std::move(wave));
  }
}

// Each resume is its own call from C++, so a wave script has its own budget.
auto World::run_waves(float dt) -> void {
  for (std::size_t i = 0; i < waves_.size(); ++i) {
    RunningWave &wave = *waves_[i];
    if (is_removed(wave.mod)) continue;
    wave.age += dt;
    wave.sleeping -= dt;
    if (wave.sleeping > 0.0F || wave.coroutine.done()) continue;
    const std::string previous = std::exchange(current_, wave.mod);
    try {
      const auto pause = wave.started ? wave.coroutine.resume<float>() : wave.coroutine.resume<float>(Wave{wave.number});
      wave.started = true;
      wave.sleeping = pause.value_or(0.0F);
    } catch (const luakit::Error &error) {
      current_ = previous;
      if (wave.mod.empty()) throw;
      fail(wave.mod, error.what());
      continue;
    }
    qualify_player();
    current_ = previous;
  }
  std::erase_if(waves_, [this](const std::unique_ptr<RunningWave> &wave) {
    // A mod may not hold the next wave back for ever.
    return is_removed(wave->mod) || wave->coroutine.done() || (!wave->mod.empty() && wave->age > 60.0F);
  });
}

auto World::spawn_at_edge(std::string_view id) -> Entity * {
  std::uniform_real_distribution<float> unit(0.0F, 1.0F);
  const bool side = unit(rng_) < 0.5F;
  const bool far = unit(rng_) < 0.5F;
  const float x = side ? (far ? k_width + 30.0F : -30.0F) : unit(rng_) * k_width;
  const float y = side ? unit(rng_) * k_height : (far ? k_height + 30.0F : -30.0F);
  return spawn(id, x, y);
}

auto World::define_ship(Ship ship) -> void {
  auto added = std::make_shared<const Ship>(std::move(ship));
  for (auto &existing : ships_) {
    if (existing->id == added->id) {
      existing = std::move(added);
      return;
    }
  }
  ships_.push_back(std::move(added));
}

auto World::ships() const -> std::vector<std::string> {
  std::vector<std::string> ids;
  for (const auto &ship : ships_) ids.push_back(ship->id);
  return ids;
}

auto World::ship(std::string_view id) const -> const Ship & {
  for (const auto &ship : ships_) {
    if (ship->id == id) return *ship;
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
  const Definition &definition = find(qualify(id));
  if (slots_.size() >= k_max_entities) throw luakit::Error("too many entities");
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
  // A mod's hook never runs inside someone else's call: its error or runaway
  // loop would be charged to them. It runs at the next step instead.
  if (definition.spawn) {
    if (definition.mod.empty() || definition.mod == current_) {
      invoke(definition.mod, definition.spawn, entity);
    } else {
      pending_.push_back(entity);
    }
  }
  return entity;
}

auto World::step(float dt, const luakit::Function &collide) -> void {
  std::vector<Entity *> pending;
  pending.swap(pending_);
  for (Entity *entity : pending) {
    if (!entity->alive) continue;
    for (std::size_t i = 0; i < slots_.size(); ++i) {
      if (slots_[i]->entity.get() == entity) {
        const Definition &definition = *slots_[i]->definition;
        invoke(definition.mod, definition.spawn, entity);
        break;
      }
    }
  }
  run_waves(dt);

  // Hooks may spawn, which grows slots_, so index up to the size we started at.
  const std::size_t count = slots_.size();
  for (std::size_t i = 0; i < count; ++i) {
    Entity &entity = *slots_[i]->entity;
    if (!entity.alive) continue;
    entity.x += entity.vx * dt;
    entity.y += entity.vy * dt;
    const Definition &definition = *slots_[i]->definition;
    invoke(definition.mod, definition.update, &entity, dt);
    if (entity.kind == Kind::player && entity.alive) run_player(static_cast<Player &>(entity), dt);
  }

  for (const auto &[a, b] : collisions()) {
    if (!a->alive || !b->alive) continue;
    if (a->kind == Kind::pickup) {
      const Definition &definition = find(a->type);
      // A mod removed earlier this frame has no definition left, and its
      // pickups are already dead, so this lookup cannot miss.
      invoke(definition.mod, definition.apply, b);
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
  if (it == weapons_.end()) {
    player.weapon.clear();  // unknown, or its mod is gone
    return;
  }
  const std::shared_ptr<const Weapon> weapon = it->second;
  player.cooldown = weapon->interval;
  invoke(weapon->mod, weapon->fire, &player);
}

auto World::collisions() const -> std::vector<std::pair<Entity *, Entity *>> {
  // A uniform grid. Entities are bucketed by centre, and each one searches as
  // many cells around it as the largest radius requires.
  constexpr float k_cell = 64.0F;
  std::map<std::pair<int, int>, std::vector<Entity *>> grid;
  float largest = 0.0F;
  // Scripts can write any number into a position or radius; bound them so that
  // none can stall the search.
  const auto bounded = [](float v, float low, float high) { return std::isfinite(v) ? std::clamp(v, low, high) : low; };
  const auto cell = [&](float v) { return static_cast<int>(std::floor(bounded(v, -2000.0F, 3000.0F) / k_cell)); };
  const auto size = [&](const Entity &e) { return bounded(e.radius, 0.0F, 200.0F); };

  for (const auto &slot : slots_) {
    Entity *e = slot->entity.get();
    if (!e->alive) continue;
    grid[{cell(e->x), cell(e->y)}].push_back(e);
    largest = std::max(largest, size(*e));
  }

  std::vector<std::pair<Entity *, Entity *>> pairs;
  for (const auto &slot : slots_) {
    Entity *a = slot->entity.get();
    if (!a->alive || a->kind == Kind::player) continue;
    const float reach = size(*a) + largest;
    for (int cx = cell(a->x - reach); cx <= cell(a->x + reach); ++cx) {
      for (int cy = cell(a->y - reach); cy <= cell(a->y + reach); ++cy) {
        const auto it = grid.find({cx, cy});
        if (it == grid.end()) continue;
        for (Entity *b : it->second) {
          if (!collides(*a, *b)) continue;
          const float dx = a->x - b->x;
          const float dy = a->y - b->y;
          const float r = size(*a) + size(*b);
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
    invoke(slot.definition->mod, slot.definition->death, slot.entity.get());
  }

  std::erase_if(slots_, [this](const std::unique_ptr<Slot> &slot) {
    if (slot->entity->alive) return false;
    std::erase(pending_, slot->entity.get());
    // A script still holding the object gets an error, not freed memory.
    luakit::Userdata<Entity>::invalidate(L_, slot->entity.get());
    return true;
  });
}

// Whatever the script leaves on the transform stack is undone.
auto World::draw_part(const std::string &owner, const luakit::Function &function, Entity *entity) -> void {
  const int depth = transform_depth();
  set_transform_floor(depth);
  invoke(owner, function, entity);
  unwind_transforms(depth);
  set_transform_floor(0);
}

auto World::draw_slot(const Slot &slot) -> void {
  Entity *entity = slot.entity.get();
  rlPushMatrix();
  rlTranslatef(entity->x, entity->y, 0.0F);
  rlRotatef(entity->angle * RAD2DEG, 0.0F, 0.0F, 1.0F);
  draw_part(slot.definition->mod, slot.definition->draw, entity);
  if (entity->kind == Kind::player) {
    const std::string hull = static_cast<Player *>(entity)->ship;
    for (const auto &candidate : ships_) {
      if (candidate->id != hull) continue;
      const std::shared_ptr<const Ship> chosen = candidate;
      draw_part(chosen->mod, chosen->draw, entity);
      break;
    }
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
  waves_.clear();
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
