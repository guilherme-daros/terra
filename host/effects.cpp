#include "effects.hpp"

#include <algorithm>
#include <cmath>

namespace terra {
namespace {

constexpr std::size_t k_max_particles = 4000;

auto with_alpha(Color color, float alpha) -> Color {
  color.a = static_cast<unsigned char>(std::clamp(alpha, 0.0F, 1.0F) * 255.0F);
  return color;
}

}  // namespace

auto Particles::emit(float x, float y, int count, Color color, float min_speed, float max_speed, float min_life,
                     float max_life, float size) -> void {
  std::uniform_real_distribution<float> unit(0.0F, 1.0F);
  for (int i = 0; i < count && live_.size() < k_max_particles; ++i) {
    const float angle = unit(rng_) * 2.0F * PI;
    const float speed = min_speed + unit(rng_) * (max_speed - min_speed);
    const float life = min_life + unit(rng_) * (max_life - min_life);
    live_.push_back({x, y, std::cos(angle) * speed, std::sin(angle) * speed, size, life, life, color});
  }
}

auto Particles::update(float dt) -> void {
  const float drag = std::pow(0.96F, dt * 60.0F);
  for (auto &p : live_) {
    p.x += p.vx * dt;
    p.y += p.vy * dt;
    p.vx *= drag;
    p.vy *= drag;
    p.life -= dt;
  }
  std::erase_if(live_, [](const Particle &p) { return p.life <= 0.0F; });
}

auto Particles::draw() const -> void {
  for (const auto &p : live_) {
    const float alpha = p.life / p.max_life;
    DrawCircleV({p.x, p.y}, std::max(0.5F, p.size * alpha), with_alpha(p.color, alpha));
  }
}

Starfield::Starfield(float width, float height, int count) : width_(width), height_(height) {
  std::mt19937 rng(1337);
  std::uniform_real_distribution<float> unit(0.0F, 1.0F);
  for (int i = 0; i < count; ++i) {
    stars_.push_back({unit(rng) * width, unit(rng) * height, 10.0F + unit(rng) * 50.0F,
                      unit(rng) < 0.7F ? 1.0F : 2.0F, 0.8F, 1.0F + unit(rng) * 3.0F});
  }
}

auto Starfield::update(float dt, float time) -> void {
  for (auto &s : stars_) {
    s.y += s.speed * dt;
    if (s.y > height_) {
      s.y = 0.0F;
      s.x = std::fmod(s.x * 1.3F + 17.0F, width_);
    }
    s.brightness = 0.5F + 0.5F * std::sin(time * s.twinkle + s.x);
  }
}

auto Starfield::draw() const -> void {
  for (const auto &s : stars_) {
    DrawRectangleRec({s.x, s.y, s.size, s.size}, with_alpha({204, 230, 255, 255}, s.brightness));
  }
}

}  // namespace terra
