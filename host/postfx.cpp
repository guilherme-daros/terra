#include "postfx.hpp"

#include <algorithm>
#include <cmath>

#include "bloom_fs.h"
#include "chromatic_fs.h"
#include "copy_fs.h"
#include "crt_fs.h"
#include "world.hpp"

namespace terra {
namespace {

constexpr float k_super = 2.0F;
constexpr int k_width = static_cast<int>(World::k_width);
constexpr int k_height = static_cast<int>(World::k_height);

auto shader(const unsigned char *source) -> Shader {
  return LoadShaderFromMemory(nullptr, reinterpret_cast<const char *>(source));
}

auto set(Shader &target, const char *name, const void *value, int type) -> void {
  SetShaderValue(target, GetShaderLocation(target, name), value, type);
}

// Draws one buffer over the whole current target through a shader. Render
// textures are stored upside down, hence the negative source height.
auto pass(const RenderTexture2D &source, const Shader &with, int width, int height) -> void {
  BeginShaderMode(with);
  DrawTexturePro(source.texture,
                 {0.0F, 0.0F, static_cast<float>(source.texture.width), -static_cast<float>(source.texture.height)},
                 {0.0F, 0.0F, static_cast<float>(width), static_cast<float>(height)}, {0.0F, 0.0F}, 0.0F, WHITE);
  EndShaderMode();
}

}  // namespace

auto PostFx::load() -> void {
  scene_ = LoadRenderTexture(static_cast<int>(k_width * k_super), static_cast<int>(k_height * k_super));
  first_ = LoadRenderTexture(k_width, k_height);
  second_ = LoadRenderTexture(k_width, k_height);
  SetTextureFilter(scene_.texture, TEXTURE_FILTER_BILINEAR);
  SetTextureFilter(first_.texture, TEXTURE_FILTER_BILINEAR);
  SetTextureFilter(second_.texture, TEXTURE_FILTER_BILINEAR);
  copy_ = shader(copy_fs);
  bloom_ = shader(bloom_fs);
  chromatic_ = shader(chromatic_fs);
  crt_ = shader(crt_fs);
  const float size[2] = {World::k_width, World::k_height};
  set(bloom_, "screen_size", size, SHADER_UNIFORM_VEC2);
  set(crt_, "screen_size", size, SHADER_UNIFORM_VEC2);
  loaded_ = true;
}

auto PostFx::unload() -> void {
  if (!loaded_) return;
  for (const auto &target : {scene_, first_, second_}) UnloadRenderTexture(target);
  for (const auto &s : {copy_, bloom_, chromatic_, crt_}) UnloadShader(s);
  loaded_ = false;
}

auto PostFx::update(float dt) -> void { aberration_ = std::max(0.0F, aberration_ - dt * 0.15F); }

auto PostFx::aberrate(float amount) -> void { aberration_ = std::max(aberration_, amount); }

auto PostFx::begin() -> void {
  BeginTextureMode(scene_);
  ClearBackground(BLACK);
  BeginMode2D(Camera2D{{0.0F, 0.0F}, {0.0F, 0.0F}, 0.0F, k_super});
}

auto PostFx::end(float time) -> void {
  EndMode2D();
  EndTextureMode();

  BeginTextureMode(first_);
  pass(scene_, bloom ? bloom_ : copy_, k_width, k_height);
  EndTextureMode();

  const RenderTexture2D *result = &first_;
  if (chromatic && aberration_ > 0.0005F) {
    set(chromatic_, "amount", &aberration_, SHADER_UNIFORM_FLOAT);
    BeginTextureMode(second_);
    pass(first_, chromatic_, k_width, k_height);
    EndTextureMode();
    result = &second_;
  }

  set(crt_, "time", &time, SHADER_UNIFORM_FLOAT);
  pass(*result, crt ? crt_ : copy_, k_width, k_height);
}

auto PostFx::unwarp(float x, float y) const -> std::pair<float, float> {
  if (!crt) return {x, y};
  float u = (x / World::k_width - 0.5F) * 2.0F;
  float v = (y / World::k_height - 0.5F) * 2.0F;
  u *= 1.0F + std::pow(std::abs(v) / 5.0F, 2.0F);
  v *= 1.0F + std::pow(std::abs(u) / 4.0F, 2.0F);
  return {(u / 2.0F + 0.5F) * World::k_width, (v / 2.0F + 0.5F) * World::k_height};
}

}  // namespace terra
