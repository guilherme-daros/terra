#include "gfx.hpp"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <optional>
#include <string>
#include <vector>

#include <raylib.h>
#include <rlgl.h>

#include "fonts.hpp"
#include "luakit/enums.hpp"
#include "luakit/library.hpp"

namespace terra {
enum class Mode { fill, line };
enum class Align { left, center, right };
}  // namespace terra

template <>
struct luakit::EnumNames<terra::Mode> {
  static constexpr luakit::EnumEntry<terra::Mode> k_values[] = {{"fill", terra::Mode::fill}, {"line", terra::Mode::line}};
};

template <>
struct luakit::EnumNames<terra::Align> {
  static constexpr luakit::EnumEntry<terra::Align> k_values[] = {
      {"left", terra::Align::left}, {"center", terra::Align::center}, {"right", terra::Align::right}};
};

namespace terra {
namespace {

Color g_color = WHITE;
float g_line_width = 1.0F;

auto channel(float v) -> unsigned char { return static_cast<unsigned char>(std::clamp(v, 0.0F, 1.0F) * 255.0F + 0.5F); }

auto clear(float r, float g, float b) -> void { ClearBackground({channel(r), channel(g), channel(b), 255}); }

auto set_color(float r, float g, float b, std::optional<float> a) -> void {
  g_color = {channel(r), channel(g), channel(b), channel(a.value_or(1.0F))};
}

auto set_line_width(float width) -> void { g_line_width = width; }

auto segment(Vector2 a, Vector2 b) -> void { DrawLineEx(a, b, g_line_width, g_color); }

auto outline(const std::vector<Vector2> &points) -> void {
  for (std::size_t i = 0; i < points.size(); ++i) segment(points[i], points[(i + 1) % points.size()]);
}

auto cross(Vector2 o, Vector2 a, Vector2 b) -> float { return (a.x - o.x) * (b.y - o.y) - (a.y - o.y) * (b.x - o.x); }

// Ear clipping, so that the concave ships and asteroids fill correctly.
auto fill_polygon(const std::vector<Vector2> &points) -> void {
  std::vector<std::size_t> ring(points.size());
  std::iota(ring.begin(), ring.end(), std::size_t{0});

  float area = 0.0F;
  for (std::size_t i = 0; i < points.size(); ++i) {
    const Vector2 a = points[i];
    const Vector2 b = points[(i + 1) % points.size()];
    area += a.x * b.y - b.x * a.y;
  }
  const float winding = area < 0.0F ? -1.0F : 1.0F;

  const auto emit = [&](Vector2 a, Vector2 b, Vector2 c) {
    // raylib only draws one winding.
    if (cross(a, b, c) > 0.0F) std::swap(b, c);
    DrawTriangle(a, b, c, g_color);
  };

  while (ring.size() > 3) {
    bool clipped = false;
    for (std::size_t i = 0; i < ring.size() && !clipped; ++i) {
      const std::size_t n = ring.size();
      const Vector2 a = points[ring[(i + n - 1) % n]];
      const Vector2 b = points[ring[i]];
      const Vector2 c = points[ring[(i + 1) % n]];
      if (cross(a, b, c) * winding <= 0.0F) continue;  // reflex corner
      const bool contains = std::any_of(ring.begin(), ring.end(), [&](std::size_t k) {
        const Vector2 p = points[k];
        if (k == ring[(i + n - 1) % n] || k == ring[i] || k == ring[(i + 1) % n]) return false;
        return cross(a, b, p) * winding >= 0.0F && cross(b, c, p) * winding >= 0.0F && cross(c, a, p) * winding >= 0.0F;
      });
      if (contains) continue;
      emit(a, b, c);
      ring.erase(ring.begin() + static_cast<std::ptrdiff_t>(i));
      clipped = true;
    }
    if (!clipped) break;  // self-intersecting: draw what we have
  }
  if (ring.size() == 3) emit(points[ring[0]], points[ring[1]], points[ring[2]]);
}

auto polygon(Mode mode, const std::vector<float> &xy) -> void {
  if (xy.size() < 6 || xy.size() % 2 != 0) throw luakit::Error("polygon needs at least three x, y pairs");
  std::vector<Vector2> points;
  for (std::size_t i = 0; i < xy.size(); i += 2) points.push_back({xy[i], xy[i + 1]});
  if (mode == Mode::fill) {
    fill_polygon(points);
  } else {
    outline(points);
  }
}

auto line(float x1, float y1, float x2, float y2) -> void { segment({x1, y1}, {x2, y2}); }

auto rectangle(Mode mode, float x, float y, float w, float h, std::optional<float> radius) -> void {
  if (w <= 0.0F || h <= 0.0F) return;
  const float round = radius ? std::min(1.0F, 2.0F * *radius / std::min(w, h)) : 0.0F;
  if (round > 0.0F) {
    if (mode == Mode::fill) {
      DrawRectangleRounded({x, y, w, h}, round, 6, g_color);
    } else {
      DrawRectangleRoundedLinesEx({x, y, w, h}, round, 6, g_line_width, g_color);
    }
  } else if (mode == Mode::fill) {
    DrawRectangleRec({x, y, w, h}, g_color);
  } else {
    DrawRectangleLinesEx({x, y, w, h}, g_line_width, g_color);
  }
}

auto ellipse(Mode mode, float x, float y, float rx, float ry) -> void {
  std::vector<Vector2> points;
  constexpr int k_segments = 32;
  for (int i = 0; i < k_segments; ++i) {
    const float t = 2.0F * PI * static_cast<float>(i) / k_segments;
    points.push_back({x + std::cos(t) * rx, y + std::sin(t) * ry});
  }
  if (mode == Mode::fill) {
    fill_polygon(points);
  } else {
    outline(points);
  }
}

auto circle(Mode mode, float x, float y, float radius) -> void { ellipse(mode, x, y, radius, radius); }

auto push() -> void { rlPushMatrix(); }
auto pop() -> void { rlPopMatrix(); }
auto translate(float x, float y) -> void { rlTranslatef(x, y, 0.0F); }
auto rotate(float radians) -> void { rlRotatef(radians * RAD2DEG, 0.0F, 0.0F, 1.0F); }
auto scale(float x, float y) -> void { rlScalef(x, y, 1.0F); }

auto print(const std::string &text, float x, float y, FontId font) -> void { draw_text(font, text, x, y, g_color); }

// Each line of the text is aligned on its own within `limit`.
auto printf_(const std::string &text, float x, float y, float limit, Align align, FontId font) -> void {
  std::size_t start = 0;
  while (start <= text.size()) {
    std::size_t end = text.find('\n', start);
    if (end == std::string::npos) end = text.size();
    const std::string line = text.substr(start, end - start);
    const float spare = limit - text_width(font, line);
    const float shift = align == Align::left ? 0.0F : (align == Align::center ? spare / 2.0F : spare);
    draw_text(font, line, x + shift, y, g_color);
    y += line_height(font);
    start = end + 1;
  }
}

// A glyph centred on a point, for icons inside circles.
auto icon(const std::string &glyph, float x, float y, FontId font) -> void { draw_glyph(font, glyph, x, y, g_color); }

}  // namespace

auto open_gfx(luakit::core::State *L) -> int {
  return luakit::Library(L, "gfx")
      .fn<clear>("clear")
      .fn<set_color>("setColor")
      .fn<set_line_width>("setLineWidth")
      .fn<line>("line")
      .fn<rectangle>("rectangle")
      .fn<circle>("circle")
      .fn<ellipse>("ellipse")
      .fn<polygon>("polygon")
      .fn<push>("push")
      .fn<pop>("pop")
      .fn<translate>("translate")
      .fn<rotate>("rotate")
      .fn<scale>("scale")
      .fn<print>("print")
      .fn<printf_>("printf")
      .fn<icon>("icon")
      .build_module();
}

}  // namespace terra
