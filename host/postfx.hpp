#pragma once

#include <optional>
#include <utility>

#include <raylib.h>

namespace terra {

// Bloom, chromatic aberration and CRT curvature. The switches work without a
// window; the GPU resources exist only after load().
class PostFx {
 public:
  bool crt = true;
  bool bloom = true;
  bool chromatic = true;

  auto load() -> void;
  auto unload() -> void;
  auto update(float dt) -> void;
  auto aberrate(float amount) -> void;

  // Drawing between these two goes through the effects and onto the screen.
  auto begin() -> void;
  auto end(float time) -> void;

  // Where in the unwarped picture the given screen point is showing.
  auto unwarp(float x, float y) const -> std::pair<float, float>;

 private:
  float aberration_ = 0.0F;
  bool loaded_ = false;
  RenderTexture2D scene_{};  // drawn at double size, for smooth edges
  RenderTexture2D first_{};
  RenderTexture2D second_{};
  Shader copy_{};
  Shader bloom_{};
  Shader chromatic_{};
  Shader crt_{};
};

}  // namespace terra
