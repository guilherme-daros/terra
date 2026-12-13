#pragma once

#include <random>
#include <vector>

#include <raylib.h>

namespace terra {

// Short-lived sparks, and the scrolling starfield behind everything.
class Particles {
 public:
  auto emit(float x, float y, int count, Color color, float min_speed, float max_speed, float min_life, float max_life,
            float size) -> void;
  auto update(float dt) -> void;
  auto draw() const -> void;
  auto clear() -> void { live_.clear(); }
  auto count() const -> int { return static_cast<int>(live_.size()); }

 private:
  struct Particle {
    float x, y, vx, vy, size, life, max_life;
    Color color;
  };

  std::vector<Particle> live_;
  std::mt19937 rng_{7};
};

class Starfield {
 public:
  Starfield(float width, float height, int count);
  auto update(float dt, float time) -> void;
  auto draw() const -> void;

 private:
  struct Star {
    float x, y, speed, size, brightness, twinkle;
  };

  float width_;
  float height_;
  std::vector<Star> stars_;
};

}  // namespace terra
